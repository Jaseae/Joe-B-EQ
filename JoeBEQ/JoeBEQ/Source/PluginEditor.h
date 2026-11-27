#pragma once
#include "PluginProcessor.h"

class SwampLookAndFeel : public juce::LookAndFeel_V4
{
public:
    SwampLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float sliderPos,
                           float startAngle, float endAngle, juce::Slider&) override;
};

class SwampEQEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SwampEQEditor (SwampEQProcessor&);
    ~SwampEQEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    SwampEQProcessor& proc;
    SwampLookAndFeel laf;                 // declared before knobs so it outlives them
    std::array<Knob, SwampEQProcessor::numBands * 3 + 1> knobs;
    juce::Rectangle<int> graphArea;
    float phase = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SwampEQEditor)
};
