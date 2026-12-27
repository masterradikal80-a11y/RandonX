#pragma once
#include "Parameters.h"
#include <array>
#include <memory>

// Interfaz de un módulo propio. Para agregar uno: derivar de Module, sumarlo
// a la lista de Slot::modules y su nombre a moduleNames() (en Parameters.h).
struct Module
{
    virtual ~Module() = default;
    virtual void prepare (double sampleRate) = 0;
    virtual void reset() = 0;
    virtual float process (int channel, float input, float amount) = 0;   // amount 0..1
};

struct LowPass : Module
{
    double sr = 44100.0;
    float z[2] {}, c[2] {};
    void prepare (double rate) override { sr = rate; reset(); }
    void reset() override { z[0] = z[1] = 0.0f; c[0] = c[1] = 1.0f; }
    float process (int ch, float x, float amount) override
    {
        const double cutoff = juce::jmin (sr * 0.45, 20000.0 * std::pow (0.01, (double) amount));
        const float target = (float) (1.0 - std::exp (-juce::MathConstants<double>::twoPi * cutoff / sr));
        c[ch] += 0.002f * (target - c[ch]);
        z[ch] += c[ch] * (x - z[ch]);
        return z[ch];
    }
};

struct SlotRack
{
    struct Slot
    {
        std::atomic<float>* type = nullptr;
        std::atomic<float>* on = nullptr;
        std::atomic<float>* amount = nullptr;
        std::array<std::unique_ptr<Module>, 1> modules { std::make_unique<LowPass>() };
        juce::SmoothedValue<float> mix;
        int current = 0;
    };
    std::array<Slot, 4> slots;

    void attach (juce::AudioProcessorValueTreeState& s)
    {
        for (int i = 0; i < 4; ++i)
        {
            const juce::String id = "slot" + juce::String (i + 1);
            slots[(size_t) i].type = s.getRawParameterValue (id + "type");
            slots[(size_t) i].on = s.getRawParameterValue (id + "on");
            slots[(size_t) i].amount = s.getRawParameterValue (id + "amount");
        }
    }

    void prepare (double rate)
    {
        for (auto& s : slots)
        {
            for (auto& m : s.modules) m->prepare (rate);
            s.current = (int) s.type->load();
            s.mix.reset (rate, 0.01);
            s.mix.setCurrentAndTargetValue (s.current > 0 && s.on->load() > 0.5f ? 1.0f : 0.0f);
        }
    }

    // En serie: slot 1 -> 4. Sin reservas de memoria.
    void process (juce::AudioBuffer<float>& buffer)
    {
        for (auto& s : slots)
        {
            const int type = (int) s.type->load();
            if (type > 0) s.current = type;
            s.mix.setTargetValue (type > 0 && s.on->load() > 0.5f ? 1.0f : 0.0f);
            if (s.current < 1 || s.current > (int) s.modules.size()) continue;

            auto& module = *s.modules[(size_t) (s.current - 1)];
            if (! s.mix.isSmoothing() && s.mix.getTargetValue() == 0.0f) { module.reset(); continue; }

            const float amount = s.amount->load() * 0.01f;
            for (int i = 0; i < buffer.getNumSamples(); ++i)
            {
                const float m = s.mix.getNextValue();
                for (int ch = 0; ch < juce::jmin (2, buffer.getNumChannels()); ++ch)
                {
                    const float x = buffer.getSample (ch, i);
                    buffer.setSample (ch, i, x + m * (module.process (ch, x, amount) - x));
                }
            }
        }
    }
};
