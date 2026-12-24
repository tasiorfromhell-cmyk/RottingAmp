#include <juce_audio_processors/juce_audio_processors.h>
#include <string>
#include <iostream>
#include <fstream>
#include <stdexcept>
using namespace juce;
void require(bool v, const char* message) {
    if (!v) throw std::runtime_error(message);
}
int main(int argc, char** argv) {
    try {
        require(argc==7,"Usage: check_vst3 bundle input.f32 output.f32 amp-index rate block");
        ScopedJuceInitialiser_GUI gui;
        AudioPluginFormatManager manager;
        manager.addFormat(new VST3PluginFormat());
        OwnedArray<PluginDescription> descriptions;
        const auto file = File::getCurrentWorkingDirectory().getChildFile(argv[1]);
        manager.getFormat(0)->findAllTypesForFile(descriptions,file.getFullPathName());
        require(descriptions.size()==1 && descriptions[0]->name=="RottingAmp","VST3 scan failed");
        const int amp=std::stoi(argv[4]), rate=std::stoi(argv[5]), block=std::stoi(argv[6]);
        require(amp>=0 && amp<3 && block>0 && block<=8192 && rate>0,"Invalid arguments");
        String error;
        auto fx=manager.createPluginInstance(*descriptions[0],rate,block,error);
        if (!fx) throw std::runtime_error(error.toStdString());
        require(fx->getTotalNumInputChannels()==2 && fx->getTotalNumOutputChannels()==2,"Layout");
        AudioProcessorParameter* model=nullptr;
        for (auto* p: fx->getParameters())
            if (p->getName(80)=="Amplifier") model=p;
        require(model!=nullptr,"Model selector missing");
        model->setValueNotifyingHost(.5f*amp);
        fx->prepareToPlay(rate,block);
        std::cout << descriptions[0]->name << " " << descriptions[0]->version << " / "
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
