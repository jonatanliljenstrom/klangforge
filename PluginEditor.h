#pragma once

#include "PluginProcessor.h"
#include <array>

class KlangForgeLookAndFeel : public juce::LookAndFeel_V4
{
public:
    KlangForgeLookAndFeel();
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override;
};

class KlangForgeMultiFXAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit KlangForgeMultiFXAudioProcessorEditor (KlangForgeMultiFXAudioProcessor&);
    ~KlangForgeMultiFXAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void setupKnob (juce::Slider& slider, juce::Label& label, const juce::String& text);

    KlangForgeMultiFXAudioProcessor& audioProcessor;
    KlangForgeLookAndFeel lookAndFeel;

    // Reglage & etiketter
    juce::ToggleButton bypassBtn { "Bypass" };
    juce::Slider inputGainSlider, outputGainSlider, globalMixSlider;
    juce::Label  inputGainLabel, outputGainLabel, globalMixLabel;

    juce::ToggleButton driveEnabledBtn { "Drive" };
    juce::ComboBox driveModeBox;
    juce::Slider driveAmountSlider, driveToneSlider;
    juce::Label  driveAmountLabel, driveToneLabel;

    juce::ToggleButton filterEnabledBtn { "Filter" };
    juce::ComboBox filterTypeBox;
    juce::Slider filterCutoffSlider, filterResonanceSlider;
    juce::Label  filterCutoffLabel, filterResonanceLabel;

    juce::ToggleButton delayEnabledBtn { "Delay" };
    juce::ComboBox syncBox;
    juce::Slider delayTimeSlider, delayFbSlider, delayDampSlider, delayMixSlider;
    juce::Label  delayTimeLabel, delayFbLabel, delayDampLabel, delayMixLabel;

    juce::ToggleButton reverbEnabledBtn { "Reverb" };
    juce::Slider reverbSizeSlider, reverbDampSlider, reverbMixSlider;
    juce::Label  reverbSizeLabel, reverbDampLabel, reverbMixLabel;

    // APVTS-kopplingar
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<ButtonAttachment> bypassAtt, driveEnAtt, filterEnAtt, delayEnAtt, reverbEnAtt;
    std::unique_ptr<ComboAttachment>  driveModeAtt, filterTypeAtt, syncAtt;
    std::unique_ptr<SliderAttachment> inAtt, outAtt, mixAtt;
    std::unique_ptr<SliderAttachment> driveAmtAtt, driveToneAtt;
    std::unique_ptr<SliderAttachment> filterCutAtt, filterResAtt;
    std::unique_ptr<SliderAttachment> delayTimeAtt, delayFbAtt, delayDampAtt, delayMixAtt;
    std::unique_ptr<SliderAttachment> reverbSizeAtt, reverbDampAtt, reverbMixAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KlangForgeMultiFXAudioProcessorEditor)
};
