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
        require(p.getParameters().size()==13 && p.cabinetEnabled(),"Cabinet must default to ON");
        require(p.state.getParameter("diMatch")->getParameterIndex()==12 && !p.diMatchEnabled(),"DI Match default or index");
        auto gain=[&]() { return p.state.getRawParameterValue("gain")->load(); };
        require(p.state.getParameter("gain")->getParameterIndex()==11 && gain()==5.f,"Gain default or index");
        require(p.state.getParameter("cab")->getParameterIndex()==10,"Cabinet must be appended");
        require(p.getTotalNumInputChannels()==2,"Stereo default");
        for (auto rate : {44100.,48000.,96000.}) {
            p.prepareToPlay(rate,128);
            require(rate==44100 ? p.getLatencySamples()==0 : p.getLatencySamples()>0,"PDC");
            AudioBuffer<float> data(2,128); MidiBuffer midi;
            for (int j=0;j<90;++j) {
                if (j%10==0) p.select((j/10)%3);
                set(p,"cab",float((j/6)%2));
                set(p,"gain",float((j*7)%11));
                set(p,"diMatch",float((j/3)%2));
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
        auto legacy=p.state.copyState();
        legacy.removeChild(legacy.getChildWithProperty("id","cab"),nullptr);
        legacy.removeChild(legacy.getChildWithProperty("id","gain"),nullptr);
        legacy.removeChild(legacy.getChildWithProperty("id","diMatch"),nullptr);
        MemoryBlock oldState;
        AudioProcessor::copyXmlToBinary(*legacy.createXml(),oldState);
        set(p,"cab",0.f);
        set(p,"gain",8.5f);
        set(p,"diMatch",1.f);
        MemoryBlock directState;
        p.getStateInformation(directState);
        p.setStateInformation(oldState.getData(),int(oldState.getSize()));
        require(p.cabinetEnabled() && p.model()==1 && gain()==5.f && !p.diMatchEnabled(),"Old session was not recalled");
        p.setStateInformation(directState.getData(),int(directState.getSize()));
        require(!p.cabinetEnabled() && gain()==8.5f && p.diMatchEnabled(),"Cabinet, gain or DI Match was not restored");
        require(std::abs(p.state.getRawParameterValue("on")->load()+11.3f)<.05f,"Lost mic level");
        p.recall();
        require(p.model()==1 && p.cabinetEnabled() && gain()==5.f && !p.diMatchEnabled(),"Session should restore defaults but keep amp");
        for (int i=0; i<9; ++i)
            require(std::abs(p.state.getRawParameterValue(RottingAmp::ids[i])->load())<.001f,"Wrong neutral");
        std::unique_ptr<AudioProcessorEditor> editor(p.createEditor());
        auto* panel=dynamic_cast<Panel*>(editor.get());
        require(panel!=nullptr,"Editor failed");
        auto* knob=dynamic_cast<Slider*>(panel->findChildWithID("gain"));
        require(knob && knob->getDoubleClickReturnValue()==5. && knob->getValue()==5.,"Gain knob reset");
        knob->setValue(7.5,sendNotificationSync);
        require(gain()==7.5f && p.state.getRawParameterValue("input")->load()==0.f,"Gain vs DI trim");
        p.recall();
        auto* match=dynamic_cast<Button*>(panel->findChildWithID("diMatch"));
        require(match && !match->isVisible(),"DI Match should be hidden for Blackstar");
        p.select(0); panel->syncModel();
        require(match->isVisible() && !match->getToggleState(),"Missing 5150 DI Match");
        match->setToggleState(true,sendNotificationSync);
        require(p.diMatchEnabled() && p.model()==0 && gain()==5.f,"Match changed amp or gain");
        if (argc>1) snapshot(*panel,File::getCurrentWorkingDirectory().getChildFile(argv[1]),6);
        p.select(2); panel->syncModel();
        require(!match->isVisible() && p.diMatchEnabled(),"Match must remain saved on other amps");
        p.select(0); panel->syncModel();
        require(match->isVisible() && match->getToggleState(),"Match lost on EVH return");
        p.recall();
        require(!match->getToggleState(),"Session did not clear Match");
        for (int i=0;i<3;++i) {
            p.select(i); panel->syncModel();
            require(match->isVisible()==(i==0),"DI Match visible on wrong model");
            auto* slider=panel->findChildWithID("off");
            auto* on=panel->findChildWithID("on");
            auto* cab=dynamic_cast<Button*>(panel->findChildWithID("cab"));
            require(slider && slider->isEnabled()==(i!=2),"OFF should be inactive on bass only");
            require(cab && cab->getToggleState() && on && on->isEnabled(),"Missing controls");
            if (argc>1) snapshot(*panel,File::getCurrentWorkingDirectory().getChildFile(argv[1]),i);
            set(p,"gain",7.5f);
            require(knob->getValue()==7.5,"Gain automation did not move the knob");
            cab->setToggleState(false,sendNotificationSync);
            panel->syncModel();
            require(!p.cabinetEnabled() && !on->isVisible() && !slider->isVisible(),"Cab button routing");
            require(match->isVisible()==(i==0),"CAB changed DI Match visibility");
            if (argc>1) snapshot(*panel,File::getCurrentWorkingDirectory().getChildFile(argv[1]),3+i);
            p.select((i+1)%3); panel->syncModel();
            require(gain()==7.5f && knob->isVisible(),"Gain changed with amp or cabinet");
            set(p,"gain",5.f);
            require(!p.cabinetEnabled() && !on->isEnabled(),"Cab state changed with amplifier");
            set(p,"cab",1.f); panel->syncModel();
            require(cab->getToggleState() && on->isVisible() && slider->isVisible(),"Cab automation");
        }
        std::cout << "Editor, automation, reset, state, mutes and PDC passed.\n";
    } catch (std::exception& e) {std::cerr << e.what() << "\n";return 1;}
}
