#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>

struct PluginWindow : public juce::DocumentWindow
{
    PluginWindow (juce::AudioPluginInstance& plugin)
        : DocumentWindow (plugin.getName(), juce::Colours::black, DocumentWindow::closeButton)
    {
        juce::AudioProcessorEditor* editor = plugin.createEditorIfNeeded();
        if (editor == nullptr) editor = new juce::GenericAudioProcessorEditor (plugin);
        setUsingNativeTitleBar (true);
        setContentOwned (editor, true);
        setAlwaysOnTop (true);
        centreWithSize (getWidth(), getHeight());
        setVisible (true);
    }
    void closeButtonPressed() override { setVisible (false); }
};

// Aloja hasta cuatro plugins VST3 en serie. Carga y descarga: hilo de mensajes.
class PluginRack
{
public:
    struct Slot
    {
        std::unique_ptr<juce::AudioPluginInstance> plugin;
        std::unique_ptr<PluginWindow> window;   // se destruye antes que el plugin
        std::unique_ptr<juce::XmlElement> saved;
        juce::AudioBuffer<float> scratch;
        juce::MidiBuffer midi;
    };
    std::array<Slot, 4> slots;
    juce::VST3PluginFormat format;

    void prepare (double newRate, int newBlock)
    {
        const juce::ScopedLock sl (lock);
        rate = newRate;
        block = juce::jmax (32, newBlock);
        for (auto& s : slots)
            if (s.plugin != nullptr) { s.plugin->releaseResources(); prepareSlot (s); }
    }

    juce::String load (int i, const juce::String& path)
    {
        juce::OwnedArray<juce::PluginDescription> found;
        format.findAllTypesForFile (found, path);
        if (found.isEmpty()) return "No se encontro un plugin VST3 valido.";
        return load (i, *found[0]);
    }

    juce::String load (int i, const juce::PluginDescription& description)
    {
        if (description.name == "RandonX") return "No se puede cargar RandonX dentro de si mismo.";
        if (description.isInstrument) return "Solo se admiten efectos, no instrumentos.";
        juce::String error;
        auto plugin = format.createInstanceFromDescription (description, rate, block, error);
        if (plugin == nullptr) return error;

        unload (i);
        const juce::ScopedLock sl (lock);
        auto& s = slots[(size_t) i];
        s.plugin = std::move (plugin);
        prepareSlot (s);
        s.saved = std::make_unique<juce::XmlElement> ("SLOT");
        s.saved->setAttribute ("index", i);
        s.saved->addChildElement (description.createXml().release());
        return {};
    }

    void unload (int i)
    {
        auto& s = slots[(size_t) i];
        s.window.reset();
        std::unique_ptr<juce::AudioPluginInstance> old;
        {
            const juce::ScopedLock sl (lock);
            old = std::move (s.plugin);
            s.saved.reset();
        }
    }

    void open (int i)
    {
        auto& s = slots[(size_t) i];
        if (s.plugin == nullptr) return;
        if (s.window == nullptr) s.window = std::make_unique<PluginWindow> (*s.plugin);
        s.window->setVisible (true);
        s.window->toFront (true);
    }

    void closeWindows() { for (auto& s : slots) s.window.reset(); }

    int latency (const std::array<bool, 4>& active) const
    {
        int total = 0;
        for (size_t i = 0; i < 4; ++i)
            if (active[i] && slots[i].plugin != nullptr) total += slots[i].plugin->getLatencySamples();
        return total;
    }

    // Hilo de audio: si se está cargando algo, deja pasar la señal.
    void process (juce::AudioBuffer<float>& buffer, const std::array<bool, 4>& active, juce::AudioPlayHead* head)
    {
        const juce::ScopedTryLock sl (lock);
        if (sl.isLocked()) run (buffer, active, head);
    }

    void processOffline (juce::AudioBuffer<float>& buffer, const std::array<bool, 4>& active)
    {
        const juce::ScopedLock sl (lock);
        reset();
        run (buffer, active, nullptr);
        reset();
    }

    void save (juce::XmlElement& parent)
    {
        for (auto& s : slots)
        {
            if (s.saved == nullptr) continue;
            auto* xml = new juce::XmlElement (*s.saved);
            if (s.plugin != nullptr)
            {
                juce::MemoryBlock data;
                s.plugin->getStateInformation (data);
                xml->setAttribute ("state", data.toBase64Encoding());
            }
            parent.addChildElement (xml);
        }
    }

    void restore (const juce::XmlElement& parent)
    {
        for (int i = 0; i < 4; ++i) unload (i);
        for (auto* xml : parent.getChildWithTagNameIterator ("SLOT"))
        {
            const int i = juce::jlimit (0, 3, xml->getIntAttribute ("index"));
            juce::PluginDescription d;
            auto* desc = xml->getFirstChildElement();
            if (desc == nullptr || ! d.loadFromXml (*desc)) continue;
            juce::MemoryBlock data;
            data.fromBase64Encoding (xml->getStringAttribute ("state"));
            if (load (i, d).isEmpty())
            {
                if (data.getSize() > 0)
                    slots[(size_t) i].plugin->setStateInformation (data.getData(), (int) data.getSize());
            }
            else   // plugin ausente: conservar sus datos al volver a guardar
                slots[(size_t) i].saved = std::make_unique<juce::XmlElement> (*xml);
        }
    }

private:
    juce::CriticalSection lock;
    double rate = 44100.0;
    int block = 1024;

    void prepareSlot (Slot& s)
    {
        auto& p = *s.plugin;
        p.disableNonMainBuses();
        juce::AudioProcessor::BusesLayout stereo;
        stereo.inputBuses.add (juce::AudioChannelSet::stereo());
        stereo.outputBuses.add (juce::AudioChannelSet::stereo());
        p.setBusesLayout (stereo);   // si no lo acepta, queda su formato propio
        p.setRateAndBufferSizeDetails (rate, block);
        p.prepareToPlay (rate, block);
        s.scratch.setSize (juce::jmax (2, p.getTotalNumInputChannels(), p.getTotalNumOutputChannels()), block);
    }

    void reset() { for (auto& s : slots) if (s.plugin != nullptr) s.plugin->reset(); }

    void run (juce::AudioBuffer<float>& buffer, const std::array<bool, 4>& active, juce::AudioPlayHead* head)
    {
        const int total = buffer.getNumSamples(), chans = juce::jmin (2, buffer.getNumChannels());
        for (size_t i = 0; i < 4; ++i)
        {
            auto& s = slots[i];
            if (s.plugin == nullptr || ! active[i] || chans == 0) continue;
            s.plugin->setPlayHead (head);
            const int outs = s.plugin->getTotalNumOutputChannels();
            for (int start = 0; start < total; start += block)
            {
                const int n = juce::jmin (block, total - start);
                juce::AudioBuffer<float> view (s.scratch.getArrayOfWritePointers(), s.scratch.getNumChannels(), n);
                view.clear();
                for (int c = 0; c < 2; ++c)
                    view.copyFrom (c, 0, buffer, juce::jmin (c, chans - 1), start, n);
                s.midi.clear();
                s.plugin->processBlock (view, s.midi);
                for (int c = 0; c < chans; ++c)
                    buffer.copyFrom (c, start, view, outs > 1 ? c : 0, 0, n);
            }
        }
    }
};
