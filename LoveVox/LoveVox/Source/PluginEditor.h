#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

struct LoveLook : juce::LookAndFeel_V4
{
    LoveLook();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
};

// Todo el diseño se dibuja a 1536x1024 (igual que la referencia) y se escala.
class LoveVoxPanel;

class LoveVoxEditor : public juce::AudioProcessorEditor
{
public:
    explicit LoveVoxEditor (LoveVoxProcessor&);
    ~LoveVoxEditor() override;
    void resized() override;
    void applyScale (float);
private:
    LoveVoxProcessor& proc;
    LoveLook look;
    std::unique_ptr<LoveVoxPanel> panel;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LoveVoxEditor)
};
