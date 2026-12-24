#include "Processor.h"
#include "Panel.h"

RottingAmp::State::ParameterLayout RottingAmp::layout() {
    using namespace juce;
    State::ParameterLayout result;
    result.add(std::make_unique<AudioParameterChoice>(ParameterID{"amp",1},"Amplifier",
                StringArray{"EVH 5150 Classic", "Blackstar", "Bass 5150"}, 0));
    const String titles[] {"DI input","Low","Mid","Hi","Presence","Resonance / Depth",
                           "Output","SM57 ON (0 deg)","SM57 OFF (55 deg)"};
    for (int i=0; i<9; ++i) {
        const bool mic = i>=7;
        float range = i==0 || i==6 ? 24.f : (i==4 || i==5 ? 9.f : 12.f);
        NormalisableRange<float> scale(mic ? -60.f : -range, mic ? 6.f : range, .1f);
        if (mic) scale.setSkewForCentre(-12.f);
        auto attrs = AudioParameterFloatAttributes().withLabel("dB")
            .withStringFromValueFunction([mic](float v,int) -> String {
                if (mic && v<=-60.f) return "Mute";
                return (v>.049f ? "+" : "") + String(std::abs(v)<.049f ? 0.f : v,1);
            })
            .withValueFromStringFunction([mic](String v){
                if (mic && v.containsIgnoreCase("mute")) return -60.f;
                return v.replaceCharacter(',','.').getFloatValue();
            });
        result.add(std::make_unique<AudioParameterFloat>(ParameterID{ids[i],1},titles[i],scale,0.f,attrs));
    }
    return result;
}

RottingAmp::RottingAmp()
    : AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true)
                                      .withOutput("Output",juce::AudioChannelSet::stereo(),true)),
      state(*this,nullptr,"RottingAmp",layout()) {
    for (int i=0; i<10; ++i) raw[size_t(i)] = state.getRawParameterValue(ids[i]);
    for (auto& p: peaks) p.store(0);
}
bool RottingAmp::isBusesLayoutSupported(const BusesLayout& bus) const {
    const auto set = bus.getMainInputChannelSet();
    return (set == juce::AudioChannelSet::mono() || set == juce::AudioChannelSet::stereo())
            && bus.getMainOutputChannelSet() == set;
}
void RottingAmp::prepareToPlay(double rate, int) {
    setLatencySamples(engine.prepare(rate));
    reset();
}
void RottingAmp::reset() {
    engine.reset();
    for (auto& p : peaks) p.store(0.f);
}
void RottingAmp::processBlock(juce::AudioBuffer<float>& block, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;
    rot::Settings s;
    s.amp=model(); s.input=raw[0]->load(); s.output=raw[6]->load();
    s.on=raw[7]->load(); s.off=raw[8]->load();
    for (size_t i=0; i<5; ++i) s.eq[i] = raw[i+1]->load();
    const auto meters = engine.process(block.getArrayOfWritePointers(),block.getNumChannels(),
                                       block.getNumSamples(),s);
    auto peak = [](std::atomic<float>& p, float v) {
        if (v>p.load(std::memory_order_relaxed)) p.store(v,std::memory_order_relaxed);
    };
    peak(peaks[0],meters.input); peak(peaks[1],meters.output);
}
void RottingAmp::select(int index) {
    if (model()==index) return;
    auto* p = state.getParameter("amp");
    p->beginChangeGesture();
    p->setValueNotifyingHost(p->convertTo0to1(float(index)));
    p->endChangeGesture();
}
void RottingAmp::recall() {
    for (int i=0; i<9; ++i) {
        auto* p=state.getParameter(ids[i]);
        p->beginChangeGesture();
        p->setValueNotifyingHost(p->getDefaultValue());
        p->endChangeGesture();
    }
}
void RottingAmp::getStateInformation(juce::MemoryBlock& data) {
    if (auto xml = state.copyState().createXml()) copyXmlToBinary(*xml,data);
}
void RottingAmp::setStateInformation(const void* data,int bytes) {
    if (auto xml = getXmlFromBinary(data,bytes))
        if (xml->hasTagName(state.state.getType())) state.replaceState(juce::ValueTree::fromXml(*xml));
}
juce::AudioProcessorEditor* RottingAmp::createEditor() { return new Panel(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RottingAmp(); }
