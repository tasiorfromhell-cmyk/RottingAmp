#pragma once
#include "Processor.h"

class Panel final : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit Panel(RottingAmp&);
    ~Panel() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    void syncModel();
private:
    struct Skin final : juce::LookAndFeel_V4 {
        void drawRotarySlider(juce::Graphics&,int,int,int,int,float,float,float,juce::Slider&) override;
        void drawLinearSlider(juce::Graphics&,int,int,int,int,float,float,float,juce::Slider::SliderStyle,juce::Slider&) override;
        void drawButtonBackground(juce::Graphics&,juce::Button&,const juce::Colour&,bool,bool) override;
        void drawButtonText(juce::Graphics&,juce::TextButton&,bool,bool) override;
        int getSliderThumbRadius(juce::Slider&) override { return 12; }
    };
    void timerCallback() override;
    void background(juce::Graphics&);
    void directPanel(juce::Graphics&);
    void meter(juce::Graphics&, int, int);
    RottingAmp& processor;
    Skin skin;
    juce::Image surface;
    juce::Slider dials[10];
    std::unique_ptr<RottingAmp::State::SliderAttachment> links[10];
    juce::TextButton selectors[3], recallButton, cabinetButton, matchButton;
    std::unique_ptr<RottingAmp::State::ButtonAttachment> cabinetLink, matchLink;
    juce::TooltipWindow help { this, 700 };
    int active = -1;
    bool cabinet = true;
    float level[2] {-70,-70};
    int hold[2] {};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Panel)
};
