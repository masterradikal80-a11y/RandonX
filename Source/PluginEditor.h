#pragma once
#include "PluginProcessor.h"

struct RanVoXLook : juce::LookAndFeel_V4
{
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int h) override
    {
        return juce::FontOptions (juce::jmin (30.0f, h * 0.4f), juce::Font::bold);
    }
};

class RanVoXEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit RanVoXEditor (RanVoXProcessor&);
    ~RanVoXEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override { repaint(); }
    void selectModule (int);
    void place (juce::Component&, int x, int y, int w, int h);

    RanVoXLook look;   // debe declararse antes que los controles
    RanVoXProcessor& processor;
    int module = 0;

    juce::TextButton tabs[5], undo { "UNDO" }, redo { "REDO" },
        rec { "REC" }, stop { "STOP" }, play { "PLAY" },
        clear { "CLEAR ALL" }, drag { "DRAG OUT" };
    juce::Slider knobs[6], level;
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;
};
