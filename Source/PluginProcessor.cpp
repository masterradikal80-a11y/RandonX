#include "PluginProcessor.h"
#include "PluginEditor.h"

RandonXProcessor::RandonXProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "RandonX", createLayout()) { rack.attach (state); }

bool RandonXProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainInputChannelSet() == l.getMainOutputChannelSet()
        && (l.getMainOutputChannelSet() == juce::AudioChannelSet::mono()
            || l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo());
}

void RandonXProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    double bpm = 120.0, ppq = 0.0;
    bool playing = false;
    if (auto* head = getPlayHead())
        if (auto info = head->getPosition())
        {
            bpm = juce::jmax (20.0, info->getBpm().orFallback (120.0));
            if (auto q = info->getPpqPosition())
            {
                ppq = *q;
                playing = info->getIsPlaying();
            }
        }

    auto value = [this] (const char* id) { return state.getRawParameterValue (id)->load(); };
    const double quarters[] = { 4.0, 2.0, 1.0, 0.5, 0.25, 0.125, 1.5, 0.75, 2.0 / 3.0, 1.0 / 3.0 };
    const int division = juce::jlimit (0, 9, (int) value ("division"));

    engine.process (buffer, value ("stutter") > 0.5f, value ("rate"), value ("depth"),
                    value ("sync") > 0.5f, quarters[division], bpm, playing, ppq);
    rack.process (buffer);
}

bool RandonXProcessor::writeWav (const juce::File& file)
{
    auto value = [this] (const char* id) { return state.getRawParameterValue (id)->load(); };
    const double quarters[] = { 4.0, 2.0, 1.0, 0.5, 0.25, 0.125, 1.5, 0.75, 2.0 / 3.0, 1.0 / 3.0 };
    auto audio = engine.render (juce::jlimit (1, 2, getTotalNumOutputChannels()),
                                      value ("stutter") > 0.5f, value ("rate"), value ("depth"),
                                      value ("sync") > 0.5f,
                                      quarters[juce::jlimit (0, 9, (int) value ("division"))]);
    if (audio.getNumSamples() == 0 || file.getParentDirectory().createDirectory().failed())
        return false;

    SlotRack exportRack;   // mismos módulos que se escuchan
    exportRack.attach (state);
    exportRack.prepare (engine.sr);
    exportRack.process (audio);

    file.deleteFile();
    auto stream = file.createOutputStream();
    if (stream == nullptr) return false;

    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> writer (wav.createWriterFor (
        stream.get(), engine.sr, (unsigned int) audio.getNumChannels(), 24, {}, 0));
    if (writer == nullptr) return false;
    stream.release();   // el writer pasa a ser el dueño
    return writer->writeFromAudioSampleBuffer (audio, 0, audio.getNumSamples());
}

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
