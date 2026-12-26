#pragma once
#include "Engine.h"
#include <juce_audio_processors/juce_audio_processors.h>

class RottingAmp final : public juce::AudioProcessor {
public:
    using State = juce::AudioProcessorValueTreeState;
    inline static constexpr const char* ids[] = {
        "input","low","mid","hi","presence","resonance","output","on","off","amp","cab","gain","diMatch"
    };
    RottingAmp();
    const juce::String getName() const override { return "RottingAmp"; }
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    double getTailLengthSeconds() const override { return .15; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Session"; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    int model() const noexcept { return juce::jlimit(0,2,juce::roundToInt(raw[9]->load())); }
    bool cabinetEnabled() const noexcept { return raw[10]->load() >= .5f; }
    bool diMatchEnabled() const noexcept { return raw[12]->load() >= .5f; }
    void select(int);
    void recall();
    State state;
    std::atomic<float> peaks[2] {};
private:
    static State::ParameterLayout layout();
    std::array<std::atomic<float>*, std::size(ids)> raw {};
    rot::Engine engine;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RottingAmp)
};
