#pragma once
#include "Parameters.h"
#include <array>
#include <atomic>

// Todo se reserva en prepare(); process() no bloquea ni pide memoria.
struct Engine
{
    static constexpr int bins = 480;
    std::atomic<bool> capture { false }, play { false };
    std::atomic<int> length { 0 };
    std::atomic<float> selStart { 0.0f }, selEnd { 1.0f };
    std::array<std::atomic<float>, bins> peaks {};

    juce::AudioBuffer<float> store;
    double sr = 0.0, phase = 0.0;
    int pos = 0, writePos = 0;
    bool wasCapturing = false;
    juce::SmoothedValue<float> mix, depth;

    std::atomic<double> lastBpm { 120.0 };

    // Procesa una vez la selección, fuera del hilo de audio, con un motor aparte.
    juce::AudioBuffer<float> render (int channels, bool stutter, float rateHz, float depthPercent,
                                     bool sync, double quarters) const
    {
        const int len = length.load();
        const int a = (int) (selStart.load() * (float) len);
        const int n = juce::jmin (len, (int) (selEnd.load() * (float) len)) - a;
        if (capture.load() || n <= 64) return {};

        Engine copy;
        copy.prepare (sr);
        copy.store.makeCopyOf (store);
        copy.length = len;
        copy.selStart = selStart.load();
        copy.selEnd = selEnd.load();
        copy.play = true;
        juce::AudioBuffer<float> out (channels, n);
        out.clear();
        copy.process (out, stutter, rateHz, depthPercent, sync, quarters, lastBpm.load(), false, 0.0);
        return out;
    }

    int capacity() const { return store.getNumSamples(); }

    void prepare (double rate)
    {
        if (std::abs (rate - sr) > 0.1)
        {
            sr = rate;
            store.setSize (2, (int) (rate * 8.0));   // hasta 8 segundos
            store.clear();
            length = 0;
            for (auto& p : peaks) p = 0.0f;
        }
        capture = false;
        play = false;
        wasCapturing = false;
        pos = 0;
        mix.reset (rate, 0.005);
        depth.reset (rate, 0.02);
    }

    void process (juce::AudioBuffer<float>& buffer, bool stutter, float rateHz, float depthPercent,
                  bool sync, double quarters, double bpm, bool hostPlaying, double ppq)
    {
        const int n = buffer.getNumSamples();
        const int chans = juce::jmin (2, buffer.getNumChannels());
        const bool cap = capture.load();
        lastBpm = bpm;

        if (cap && ! wasCapturing)
        {
            writePos = 0;
            length = 0;
            play = false;
            selStart = 0.0f;
            selEnd = 1.0f;
            for (auto& p : peaks) p = 0.0f;
        }
        wasCapturing = cap;

        if (cap)
        {
            for (int i = 0; i < n && writePos < capacity(); ++i, ++writePos)
            {
                const auto bin = (size_t) ((juce::int64) writePos * bins / capacity());
                for (int c = 0; c < chans; ++c)
                {
                    const float v = buffer.getSample (c, i);
                    store.setSample (c, writePos, v);
                    peaks[bin] = juce::jmax (peaks[bin].load(), std::abs (v));
                }
            }
            length = writePos;
            if (writePos >= capacity()) capture = false;
        }

        const int len = length.load();
        const int a = (int) (selStart.load() * (float) len);
        const int b = juce::jmin (len, (int) (selEnd.load() * (float) len));
        const int sel = b - a;
        const bool on = play.load() && ! cap && sel > 64;
        mix.setTargetValue (on ? 1.0f : 0.0f);
        if (! on && ! mix.isSmoothing()) pos = 0;

        depth.setTargetValue (depthPercent * 0.01f);
        const double hz = sync ? bpm / 60.0 / quarters : (double) rateHz;
        if (sync && hostPlaying)
        {
            phase = ppq / quarters;
            phase -= std::floor (phase);
        }

        const int beat = juce::jmax (256, (int) (sr * 60.0 / bpm));
        const int divisions[] = { 2, 2, 4, 8 };   // variación rítmica por pulso
        const float fade = (float) (sr * 0.003);

        for (int i = 0; i < n; ++i)
        {
            const float m = mix.getNextValue();
            int index = 0;
            float gain = 0.0f;

            if (m > 0.0f && sel > 64)
            {
                if (pos >= sel) pos = 0;
                int edge;
                if (stutter)
                {
                    const int start = (pos / beat) * beat;
                    const int slice = juce::jmax (64, beat / divisions[(pos / beat) % 4]);
                    const int in = (pos - start) % slice;
                    index = juce::jmin (b - 1, a + start + in);
                    edge = juce::jmin (in, slice - 1 - in, juce::jmin (pos, sel - 1 - pos));
                }
                else
                {
                    index = b - 1 - pos;
                    edge = juce::jmin (pos, sel - 1 - pos);
                }
                gain = juce::jlimit (0.0f, 1.0f, (float) edge / fade);
                ++pos;
            }

            const float trem = 1.0f - depth.getNextValue()
                             * (float) (0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi * phase));
            phase += hz / sr;
            phase -= std::floor (phase);

            for (int c = 0; c < chans; ++c)
            {
                float v = buffer.getSample (c, i) * (1.0f - m);
                if (gain > 0.0f) v += store.getSample (c, index) * gain * m;
                buffer.setSample (c, i, v * trem);
            }
        }
    }
};
