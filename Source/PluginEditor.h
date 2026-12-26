#pragma once
#include "PluginProcessor.h"
#include "Components/RandonLookAndFeel.h"

// Todo se dibuja en coordenadas de la referencia (1536 x 1024) y se escala.
class RandonCanvas : public juce::Component
{
public:
    explicit RandonCanvas (juce::AudioProcessorValueTreeState&);
    ~RandonCanvas() override { setLookAndFeel (nullptr); }
    void paint (juce::Graphics&) override;

private:
    RandonLookAndFeel look;
    juce::ToggleButton mode;
    juce::Slider rate, depth;
    juce::ComboBox division;
    juce::TextButton capture { "CAPTURE" }, play { "PLAY" }, reset { "RESET" }, sync { "SYNC" }, slots[4];

    using APVTS = juce::AudioProcessorValueTreeState;
    std::unique_ptr<APVTS::ButtonAttachment> modeA, syncA;
    std::unique_ptr<APVTS::SliderAttachment> rateA, depthA;
    std::unique_ptr<APVTS::ComboBoxAttachment> divisionA;
};

class RandonXEditor : public juce::AudioProcessorEditor
{
public:
    explicit RandonXEditor (RandonXProcessor&);
    void resized() override;
private:
    RandonCanvas canvas;
};
