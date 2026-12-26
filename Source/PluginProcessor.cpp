#include "PluginProcessor.h"
#include "PluginEditor.h"

RandonXProcessor::RandonXProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "RandonX", createLayout()) {}

bool RandonXProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainInputChannelSet() == l.getMainOutputChannelSet()
        && (l.getMainOutputChannelSet() == juce::AudioChannelSet::mono()
            || l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo());
}

// Etapa 1: el audio pasa sin cambios. El DSP llega en la etapa 2.
void RandonXProcessor::processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) {}

void RandonXProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = state.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void RandonXProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (state.state.getType()))
            state.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* RandonXProcessor::createEditor() { return new RandonXEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RandonXProcessor(); }
