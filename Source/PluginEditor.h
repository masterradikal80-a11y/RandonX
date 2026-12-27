#pragma once
#include "PluginProcessor.h"
#include "Components/SlotPanel.h"

// Todo se dibuja en coordenadas de la referencia (1536 x 1024) y se escala.
class RandonCanvas : public juce::Component, private juce::Timer
{
public:
    explicit RandonCanvas (RandonXProcessor&);
    ~RandonCanvas() override { setLookAndFeel (nullptr); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    void slotClicked (int);
    void setParameter (const juce::String&, float);
    void refreshSlots();
    juce::TextButton power[4];
    std::unique_ptr<SlotPanel> panel;
    int panelSlot = -1;
    float fractionAt (float x) const { return juce::jlimit (0.0f, 1.0f, (x - 70.0f) / 956.0f); }
    RandonXProcessor& processor;
    Engine& engine;
    std::unique_ptr<juce::FileChooser> chooser;
    bool exportArmed = false;
    float anchor = 0.0f;
    bool selecting = false;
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
