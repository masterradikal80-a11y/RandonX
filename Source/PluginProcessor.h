#pragma once
#include "DSP/Engine.h"
#include "DSP/Slots.h"
#include <juce_audio_formats/juce_audio_formats.h>

class RandonXProcessor : public juce::AudioProcessor
{
public:
    RandonXProcessor();
    void prepareToPlay (double rate, int) override { engine.prepare (rate); rack.prepare (rate); }
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "RandonX"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState state;
    Engine engine;
    SlotRack rack;
    bool writeWav (const juce::File&);
};
