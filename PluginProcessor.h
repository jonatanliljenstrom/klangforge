#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>

class KlangForgeMultiFXAudioProcessor : public juce::AudioProcessor
{
public:
    KlangForgeMultiFXAudioProcessor();
    ~KlangForgeMultiFXAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    bool firstBlock = true;
    void processChunk (juce::AudioBuffer<float>&, float delaySamples);
    float applySaturation (float sample, int mode, float driveNorm) const noexcept;

    // DSP-komponenter
    juce::dsp::StateVariableTPTFilter<float> driveToneFilter;
    juce::dsp::StateVariableTPTFilter<float> mainFilter;

    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delayLineL { 192000 };
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delayLineR { 192000 };
    juce::dsp::FirstOrderTPTFilter<float> delayDampL;
    juce::dsp::FirstOrderTPTFilter<float> delayDampR;

    juce::dsp::Reverb reverb;
    juce::AudioBuffer<float> dryBuffer;

    // Utjämnade värden för klickfri automation i Ableton Live
    juce::SmoothedValue<float> smoothedInputGain;
    juce::SmoothedValue<float> smoothedOutputGain;
    juce::SmoothedValue<float> smoothedGlobalMix;
    juce::SmoothedValue<float> smoothedDelaySamples;

    double currentSampleRate = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KlangForgeMultiFXAudioProcessor)
};
