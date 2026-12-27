#pragma once
#include "RandonLookAndFeel.h"

// Interfaz del módulo cargado en un slot.
struct SlotPanel : public juce::Component
{
    using APVTS = juce::AudioProcessorValueTreeState;
    juce::Slider amount { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox };
    juce::TextButton remove { "QUITAR" }, close { "X" };
    std::unique_ptr<APVTS::SliderAttachment> attachment;

    SlotPanel (APVTS& s, const juce::String& id)
    {
        addAndMakeVisible (amount);
        addAndMakeVisible (remove);
        addAndMakeVisible (close);
        amount.setColour (juce::Slider::thumbColourId, rx::yellow);
        amount.setColour (juce::Slider::trackColourId, rx::orange);
        attachment = std::make_unique<APVTS::SliderAttachment> (s, id + "amount", amount);
    }

    void resized() override
    {
        close.setBounds (getWidth() - 70, 6, 64, 56);
        amount.setBounds (16, 66, getWidth() - 32, 44);
        remove.setBounds (80, 118, getWidth() - 160, 58);
    }

    void paint (juce::Graphics& g) override
    {
        rx::panel (g, getLocalBounds().toFloat().reduced (3), 24, rx::black, rx::orange, 5);
        g.setColour (rx::yellow);
        g.setFont (rx::font (30.0f));
        g.drawText ("CORTE DEL FILTRO", 16, 12, getWidth() - 90, 48, juce::Justification::centredLeft);
    }
};
