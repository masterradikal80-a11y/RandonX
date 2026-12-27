#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout p;
    p.add (std::make_unique<AudioParameterBool> (ParameterID { "stutter", 1 }, "Stutters", false));
    p.add (std::make_unique<AudioParameterFloat> (ParameterID { "rate", 1 }, "Rate (Hz)", NormalisableRange<float> (0.1f, 20.0f, 0.01f, 0.5f), 4.0f));
    p.add (std::make_unique<AudioParameterFloat> (ParameterID { "depth", 1 }, "Depth", NormalisableRange<float> (0.0f, 100.0f, 1.0f), 70.0f));
    p.add (std::make_unique<AudioParameterChoice> (ParameterID { "division", 1 }, "Division",
           StringArray { "1/1", "1/2", "1/4", "1/8", "1/16", "1/32", "1/4.", "1/8.", "1/4T", "1/8T" }, 1));
    p.add (std::make_unique<AudioParameterBool> (ParameterID { "sync", 1 }, "Sync", true));
    for (int i = 1; i <= 4; ++i)
        p.add (std::make_unique<AudioParameterBool> (ParameterID { "slot" + String (i) + "on", 1 },
                                                     "Slot " + String (i) + " activo", true));
    return p;
}
