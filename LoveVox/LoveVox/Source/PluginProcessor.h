#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"
#include "Presets.h"

class LoveVoxProcessor : public juce::AudioProcessor
{
public:
    LoveVoxProcessor();

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter ("bypass"); }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "LOVE VOX"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // --- presets (hilo de interfaz) ---
    std::vector<lv::Preset> presets;
    int currentPreset = -1;
    juce::String currentName { "Inicio" };
    juce::StringArray favourites;
    void loadPreset (int index);
    bool saveUserPreset (const juce::String& name);
    bool deleteUserPreset (int index);
    bool importPreset (const juce::File&);
    bool exportPreset (const juce::File&) const;
    void toggleFavourite();
    void resetCurrent();
    void rescan();
    juce::File dataDir;

    // --- medidores y analizador ---
    std::atomic<float> inPeak { 0 }, outPeak { 0 };
    static constexpr int scopeSize = 1024;
    std::array<std::atomic<float>, scopeSize> scope {};
    std::atomic<int> scopePos { 0 };

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> uiScale { 0.66f };

private:
    std::unique_ptr<juce::XmlElement> toXml (const juce::String& name) const;
    lv::Values values;
    lv::Engine engine;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LoveVoxProcessor)
};
