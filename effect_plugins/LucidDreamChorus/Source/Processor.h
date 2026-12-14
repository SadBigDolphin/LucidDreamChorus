#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"

namespace lucid
{
inline const juce::StringArray modes { "Classic", "Analog", "Dimension", "Ensemble", "Modern", "Organic" };
inline const juce::StringArray names { "Algorithm", "Rate", "Depth", "Delay", "Voices", "Feedback", "Width",
    "Color", "Mix", "Gain", "Drift", "Phase", "Spread", "Cross", "Drive", "Wave", "Sync", "Solo", "Mute", "Bypass" };
inline const juce::StringArray bands { "Full", "Low", "Mid", "High" };
inline juce::String id (int b, int i) { return bands[b].toLowerCase() + names[i]; }
inline const juce::StringArray globals { "Input", "Output", "Global Mix", "Dream", "Multiband", "Low Split", "High Split", "Power Off" };
inline const juce::StringArray presets { "Moonlit Glass", "Northern Lights", "Velvet Tape", "Soft Focus",
                                        "Tidal Strings", "Distant Choir", "Prism", "Midnight Bloom" };
inline constexpr int defaults[] = { 2, 2, 4, 6, 4, 8 };
enum Global { input, output, globalMix, dream, multi, lo, hi, off, numGlobals };

class Processor final : public juce::AudioProcessor
{
public:
    Processor();
    juce::AudioProcessorValueTreeState state;
    Band engine[4];
    std::atomic<float> meter[2]{};
    std::array<float, 1024> scope{};
    std::atomic<bool> ready{false};
    std::atomic<int> preset{0};
    float value (int b, int i) const { return params[b][i]->load(); }
    float global (int i) const { return control[i]->load(); }
    void setValue (const juce::String&, float);
    void loadPreset (int);
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    void reset() override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    const juce::String getName() const override { return JucePlugin_Name; }
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 12.; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
private:
    std::atomic<float>* params[4][count]{};
    std::atomic<float>* control[numGlobals]{};
    juce::SmoothedValue<float> levels[numGlobals];
    juce::dsp::LinkwitzRileyFilter<float> lower, upper, alignLow;
    int scopePos = 0, filterTick = 0;
    bool start = true;
};
}
