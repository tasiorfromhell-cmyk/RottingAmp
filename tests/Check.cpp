#include "Processor.h"
#include "Panel.h"
#include <iostream>
#include <stdexcept>
using namespace juce;
namespace {
void require(bool v,const char* text) { if (!v) throw std::runtime_error(text); }
void set(RottingAmp& p,const String& id,float value) {
    auto* q=p.state.getParameter(id);
    q->setValueNotifyingHost(q->convertTo0to1(value));
}
void snapshot(Panel& view,const File& dir,int index) {
    auto file=dir.getChildFile("amp"+String(index)+".png");
    auto image=view.createComponentSnapshot(view.getLocalBounds());
    MemoryOutputStream stream;
    require(PNGImageFormat().writeImageToStream(image,stream),"PNG error");
    require(file.replaceWithData(stream.getData(),stream.getDataSize()),"Snapshot write failed");
}
}
int main(int argc,char** argv) {
    try {
        ScopedJuceInitialiser_GUI gui;
        RottingAmp p;
        require(p.getParameters().size()==10,"Wrong parameter count");
        require(p.getTotalNumInputChannels()==2,"Stereo default");
        for (auto rate : {44100.,48000.,96000.}) {
            p.prepareToPlay(rate,128);
            require(rate==44100 ? p.getLatencySamples()==0 : p.getLatencySamples()>0,"PDC");
            AudioBuffer<float> data(2,128); MidiBuffer midi;
            for (int j=0;j<90;++j) {
                if (j%10==0) p.select((j/10)%3);
                for (int k=1; k<=5; ++k)
                    set(p,RottingAmp::ids[k],(j%3-1)*9.f);
                data.clear(); data.setSample(0,j%128,.12f);
                p.processBlock(data,midi);
                for (int i=0;i<128;++i) {
                    require(std::isfinite(data.getSample(0,i)),"Automation unstable");
                    require(data.getSample(1,i)==0,"Crosstalk");
                }
            }
            p.recall(); p.select(0);
            set(p,"on",-60);set(p,"off",-60);p.reset();
            data.clear(); data.setSample(0,0,.4f);
            p.processBlock(data,midi);
            require(data.getMagnitude(0,128)==0,"Muted mics leak");
        }
        p.select(1); set(p,"on",-11.3f); set(p,"presence",3.f);
        MemoryBlock data; p.getStateInformation(data); p.select(0); p.recall();
        p.setStateInformation(data.getData(),int(data.getSize()));
        require(p.model()==1 && std::abs(p.state.getRawParameterValue("on")->load()+11.3f)<.05f,"Recall failed");
        require(std::abs(p.state.getRawParameterValue("presence")->load()-3.f)<.05f,"EQ recall");
        p.recall();
        require(p.model()==1,"Session reset changed amp");
        for (int i=0; i<9; ++i)
            require(std::abs(p.state.getRawParameterValue(RottingAmp::ids[i])->load())<.001f,"Wrong neutral");
        std::unique_ptr<AudioProcessorEditor> editor(p.createEditor());
        auto* panel=dynamic_cast<Panel*>(editor.get());
        require(panel!=nullptr,"Editor failed");
        for (int i=0;i<3;++i) {
            p.select(i); panel->syncModel();
            auto* slider=panel->findChildWithID("off");
            require(slider && slider->isEnabled()==(i!=2),"OFF should be inactive on bass only");
            if (argc>1) snapshot(*panel,File::getCurrentWorkingDirectory().getChildFile(argv[1]),i);
        }
        std::cout << "Editor, automation, reset, state, mutes and PDC passed.\n";
    } catch (std::exception& e) {std::cerr << e.what() << "\n";return 1;}
}
