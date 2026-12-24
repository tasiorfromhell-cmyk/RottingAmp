#include <juce_audio_processors/juce_audio_processors.h>
#include <string>
#include <iostream>
#include <fstream>
#include <stdexcept>
using namespace juce;
void require(bool v, const char* message) {
    if (!v) throw std::runtime_error(message);
}
namespace {
auto loadPlugin(AudioPluginFormatManager& manager, const String& path, int rate, int block) {
    OwnedArray<PluginDescription> descriptions;
    const auto file = File::getCurrentWorkingDirectory().getChildFile(path);
    manager.getFormat(0)->findAllTypesForFile(descriptions,file.getFullPathName());
    require(descriptions.size()==1 && descriptions[0]->name=="RottingAmp","VST3 scan failed");
    String error;
    auto fx=manager.createPluginInstance(*descriptions[0],rate,block,error);
    if (!fx) throw std::runtime_error(error.toStdString());
    return fx;
}
AudioProcessorParameter* parameter(AudioPluginInstance& fx, const String& name) {
    for (auto* p: fx.getParameters())
        if (p->getName(80)==name) return p;
    throw std::runtime_error("Missing parameter " + name.toStdString());
}
void checkUpgrade(AudioPluginFormatManager& manager,const String& previous,const String& current) {
    MemoryBlock state;
    float expectedCab=1.f;
    {
        auto old=loadPlugin(manager,previous,44100,128);
        parameter(*old,"Amplifier")->setValueNotifyingHost(.5f);
        parameter(*old,"Presence")->setValueNotifyingHost(.75f);
        parameter(*old,"SM57 ON (0 deg)")->setValueNotifyingHost(.5f);
        for (auto* p: old->getParameters())
            if (p->getName(80)=="Cabinet") {
                p->setValueNotifyingHost(0.f);
                expectedCab=0.f;
            }
        old->getStateInformation(state);
        require(state.getSize()>0,"Old VST3 did not save its state");
    }
    auto fx=loadPlugin(manager,current,44100,128);
    auto* cab=parameter(*fx,"Cabinet");
    auto* gain=parameter(*fx,"Gain");
    cab->setValueNotifyingHost(1.f-expectedCab);
    gain->setValueNotifyingHost(.8f);
    fx->setStateInformation(state.getData(),int(state.getSize()));
    require(cab->getValue()==expectedCab,"Legacy cabinet state mismatch");
    require(gain->getValue()==.5f,"Legacy session should use neutral gain");
    require(parameter(*fx,"Amplifier")->getValue()==.5f,"Legacy amp mismatch");
    require(std::abs(parameter(*fx,"Presence")->getValue()-.75f)<.005f,"Legacy EQ mismatch");
    require(std::abs(parameter(*fx,"SM57 ON (0 deg)")->getValue()-.5f)<.005f,"Legacy fader mismatch");
    cab->setValueNotifyingHost(0.f);
    gain->setValueNotifyingHost(.75f);
    MemoryBlock bypassed;
    fx->getStateInformation(bypassed);
    cab->setValueNotifyingHost(1.f);
    gain->setValueNotifyingHost(.1f);
    fx->setStateInformation(bypassed.getData(),int(bypassed.getSize()));
    require(cab->getValue()==0.f,"Cabinet bypass not saved by VST3");
    require(gain->getValue()==.75f,"Gain not saved by VST3");
    std::cout << "Legacy VST3 import, gain and cabinet state round-trip passed.\n";
}
}
int main(int argc, char** argv) {
    try {
        ScopedJuceInitialiser_GUI gui;
        AudioPluginFormatManager manager;
        manager.addFormat(new VST3PluginFormat());
        if (argc==4 && std::string(argv[1])=="--upgrade") {
            checkUpgrade(manager,argv[2],argv[3]);
            return 0;
        }
        require(argc>=7 && argc<=9,"Usage: check_vst3 bundle input.f32 output.f32 amp-index rate block [cab 0|1 [gain 0..10]]");
        const int amp=std::stoi(argv[4]), rate=std::stoi(argv[5]), block=std::stoi(argv[6]);
        require(amp>=0 && amp<3 && block>0 && block<=8192 && rate>0,"Invalid arguments");
        auto fx=loadPlugin(manager,argv[1],rate,block);
        require(fx->getTotalNumInputChannels()==2 && fx->getTotalNumOutputChannels()==2,"Layout");
        auto* model=parameter(*fx,"Amplifier");
        model->setValueNotifyingHost(.5f*amp);
        if (argc>=8) {
            int enabled=std::stoi(argv[7]);
            require(enabled==0 || enabled==1,"Invalid cabinet state");
            auto* cab=parameter(*fx,"Cabinet");
            require(cab->getDefaultValue()==1.f,"Cabinet is not default-on");
            cab->setValueNotifyingHost(float(enabled));
        }
        if (argc==9) {
            float gain=std::stof(argv[8]);
            require(gain>=0 && gain<=10,"Gain must be 0..10");
            parameter(*fx,"Gain")->setValueNotifyingHost(gain*.1f);
        }
        fx->prepareToPlay(rate,block);
        std::cout << fx->getName() << " " << fx->getPluginDescription().version << " / "
                  << model->getCurrentValueAsText() << " / latency " << fx->getLatencySamples() << "\n";
        std::ifstream src(argv[2],std::ios::binary);
        std::ofstream dst(argv[3],std::ios::binary);
        require(src.good() && dst.good(),"Cannot open mono float streams");
        MidiBuffer midi;
        AudioBuffer<float> data(2,block);
        double energy=0;
        for (;;) {
            data.setSize(2,block,false,false,true);
            src.read(reinterpret_cast<char*>(data.getWritePointer(0)),block*sizeof(float));
            auto n=int(src.gcount()/sizeof(float));
            if (n==0) break;
            data.setSize(2,n,true,false,true);
            data.copyFrom(1,0,data,0,0,n);
            fx->processBlock(data,midi);
            for (int j=0;j<n;++j) {
                const auto x=data.getSample(0,j);
                require(std::isfinite(x) && x==data.getSample(1,j),"VST3 output mismatch");
                energy+=x*x;
            }
            dst.write(reinterpret_cast<const char*>(data.getReadPointer(0)),n*sizeof(float));
        }
        fx->releaseResources();
        require(energy>1.e-6,"VST3 silent");
    } catch (std::exception& e) {std::cerr << e.what() << "\n";return 1;}
}
