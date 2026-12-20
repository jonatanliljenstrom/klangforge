#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include "Timing.h"
#include <algorithm>

KlangForgeMultiFXAudioProcessor::KlangForgeMultiFXAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout KlangForgeMultiFXAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Stage 1: Drive / Saturation
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "driveEnabled", 1 }, "Drive Active", true));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "driveMode", 1 }, "Drive Mode",
        juce::StringArray { "Soft", "Tape", "Hard" }, 1));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "driveAmount", 1 }, "Drive Amount",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 21.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "driveTone", 1 }, "Drive Tone",
        juce::NormalisableRange<float> (800.0f, 16000.0f, 1.0f, 0.35f), 1490.0f));

    // Stage 2: Resonant Filter
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "filterEnabled", 1 }, "Filter Active", true));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "filterType", 1 }, "Filter Type",
        juce::StringArray { "Lowpass", "Highpass", "Bandpass" }, 0));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "filterCutoff", 1 }, "Filter Cutoff",
        juce::NormalisableRange<float> (40.0f, 18000.0f, 1.0f, 0.3f), 1416.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "filterResonance", 1 }, "Filter Resonance",
        juce::NormalisableRange<float> (0.5f, 12.0f, 0.01f, 0.5f), 8.45f));

    // Stage 3: Stereo Ping-Pong Delay
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "delayEnabled", 1 }, "Delay Active", true));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "delayTimeMs", 1 }, "Delay Time",
        juce::NormalisableRange<float> (20.0f, 1200.0f, 0.5f, 0.5f), 375.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "delayFeedback", 1 }, "Delay Feedback",
        juce::NormalisableRange<float> (0.0f, 88.0f, 0.1f), 38.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "delayDamping", 1 }, "Delay Damping",
        juce::NormalisableRange<float> (800.0f, 14000.0f, 1.0f, 0.35f), 4200.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "delayMix", 1 }, "Delay Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 28.0f));

    // Stage 4: Algorithmic Reverb
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "reverbEnabled", 1 }, "Reverb Active", true));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "reverbSize", 1 }, "Reverb Size",
        juce::NormalisableRange<float> (10.0f, 100.0f, 0.1f), 100.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "reverbDamping", 1 }, "Reverb Damping",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 40.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "reverbMix", 1 }, "Reverb Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 26.0f));

    // Master
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "bypass", 1 }, "Bypass", false));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "inputGainDb", 1 }, "Input Gain",
        juce::NormalisableRange<float> (-18.0f, 18.0f, 0.1f), 2.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "outputGainDb", 1 }, "Output Gain",
        juce::NormalisableRange<float> (-18.0f, 18.0f, 0.1f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "globalMix", 1 }, "Dry/Wet Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "delaySync", 1 }, "Delay Sync",
        juce::StringArray { "Free", "1/16", "1/8", "1/8.", "1/4" }, 0));

    return { params.begin(), params.end() };
}

void KlangForgeMultiFXAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    samplesPerBlock = std::max (1, samplesPerBlock);
    currentSampleRate = sampleRate;
    firstBlock = true;

    const auto numChannels = static_cast<juce::uint32> (juce::jmax (1, getTotalNumOutputChannels()));
    const juce::dsp::ProcessSpec stereoSpec {
        sampleRate,
        static_cast<juce::uint32> (samplesPerBlock),
        numChannels
    };

    const juce::dsp::ProcessSpec monoSpec {
        sampleRate,
        static_cast<juce::uint32> (samplesPerBlock),
        1
    };

    driveToneFilter.prepare (stereoSpec);
    driveToneFilter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    driveToneFilter.reset();

    mainFilter.prepare (stereoSpec);
    mainFilter.reset();

    const int maxDelaySamples = static_cast<int> (sampleRate * 2.0) + 1;
    delayLineL.setMaximumDelayInSamples (maxDelaySamples);
    delayLineR.setMaximumDelayInSamples (maxDelaySamples);
    delayLineL.prepare (monoSpec);
    delayLineR.prepare (monoSpec);
    delayLineL.reset();
    delayLineR.reset();

    delayDampL.prepare (monoSpec);
    delayDampR.prepare (monoSpec);
    delayDampL.setType (juce::dsp::FirstOrderTPTFilterType::lowpass);
    delayDampR.setType (juce::dsp::FirstOrderTPTFilterType::lowpass);
    delayDampL.reset();
    delayDampR.reset();

    reverb.prepare (stereoSpec);
    reverb.reset();

    dryBuffer.setSize (static_cast<int> (numChannels), samplesPerBlock);

    smoothedInputGain.reset (sampleRate, 0.02);
    smoothedOutputGain.reset (sampleRate, 0.02);
    smoothedGlobalMix.reset (sampleRate, 0.02);
    smoothedDelaySamples.reset (sampleRate, 0.04);
}

void KlangForgeMultiFXAudioProcessor::releaseResources()
{
    dryBuffer.setSize (0, 0);
}

bool KlangForgeMultiFXAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;

    return true;
}

float KlangForgeMultiFXAudioProcessor::applySaturation (float sample, int mode, float driveNorm) const noexcept
{
    const float multiplier = 1.0f + driveNorm * (mode == 2 ? 18.0f : mode == 1 ? 9.0f : 7.0f);

    if (mode == 0)
    {
        // Soft tanh
        return std::tanh (sample * multiplier) / std::tanh (multiplier);
    }
    if (mode == 1)
    {
        // Warm asymmetric tape saturation
        const float bias = 0.08f * driveNorm;
        const float sat = std::tanh ((sample + bias) * multiplier) - std::tanh (bias * multiplier);
        return juce::jlimit (-1.0f, 1.0f, sat * 1.05f);
    }

    // Hard clip with ceiling
    return juce::jlimit (-0.92f, 0.92f, sample * multiplier) / 0.92f;
}

void KlangForgeMultiFXAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int totalNumInputChannels  = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    for (int i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, numSamples);

    const bool bypass = apvts.getRawParameterValue ("bypass")->load() > 0.5f;
    if (bypass)
        return;

    const auto sync = static_cast<int> (apvts.getRawParameterValue ("delaySync")->load());
    double bpm = 0;
    if (sync != 0)
        if (auto* playHead = getPlayHead())
            if (auto position = playHead->getPosition())
                if (auto tempo = position->getBpm())
                    bpm = *tempo;

    const auto ms = klang::delayMs (sync, bpm, apvts.getRawParameterValue ("delayTimeMs")->load());
    klang::forBlocks (numSamples, dryBuffer.getNumSamples(), [&] (int start, int count)
    {
        juce::AudioBuffer<float> part (buffer.getArrayOfWritePointers(), totalNumOutputChannels, start, count);
        processChunk (part, static_cast<float> (ms * 0.001 * currentSampleRate));
    });
}

void KlangForgeMultiFXAudioProcessor::processChunk (juce::AudioBuffer<float>& buffer, float delaySamples)
{
    const int numSamples = buffer.getNumSamples();
    const int totalNumOutputChannels = buffer.getNumChannels();
    const float maxHz = static_cast<float> (0.49 * currentSampleRate);
    const float inGainDb  = apvts.getRawParameterValue ("inputGainDb")->load();
    const float outGainDb = apvts.getRawParameterValue ("outputGainDb")->load();
    const float globalMix = apvts.getRawParameterValue ("globalMix")->load() * 0.01f;

    const bool driveOn    = apvts.getRawParameterValue ("driveEnabled")->load() > 0.5f;
    const int driveMode   = static_cast<int> (apvts.getRawParameterValue ("driveMode")->load());
    const float driveNorm = apvts.getRawParameterValue ("driveAmount")->load() * 0.01f;
    const float driveTone = apvts.getRawParameterValue ("driveTone")->load();

    const bool filterOn   = apvts.getRawParameterValue ("filterEnabled")->load() > 0.5f;
    const int filterType  = static_cast<int> (apvts.getRawParameterValue ("filterType")->load());
    const float cutoff    = apvts.getRawParameterValue ("filterCutoff")->load();
    const float resonance = apvts.getRawParameterValue ("filterResonance")->load();

    const bool delayOn    = apvts.getRawParameterValue ("delayEnabled")->load() > 0.5f;

    const float delayFb   = juce::jlimit (0.0f, 0.88f, apvts.getRawParameterValue ("delayFeedback")->load() * 0.01f);
    const float delayDamp = apvts.getRawParameterValue ("delayDamping")->load();
    const float delayMix  = delayOn ? (apvts.getRawParameterValue ("delayMix")->load() * 0.01f) : 0.0f;

    const bool reverbOn   = apvts.getRawParameterValue ("reverbEnabled")->load() > 0.5f;
    const float revSize   = apvts.getRawParameterValue ("reverbSize")->load() * 0.01f;
    const float revDamp   = apvts.getRawParameterValue ("reverbDamping")->load() * 0.01f;
    const float revMix    = reverbOn ? (apvts.getRawParameterValue ("reverbMix")->load() * 0.01f) : 0.0f;

    smoothedInputGain.setTargetValue (juce::Decibels::decibelsToGain (inGainDb));
    smoothedOutputGain.setTargetValue (juce::Decibels::decibelsToGain (outGainDb));
    smoothedGlobalMix.setTargetValue (globalMix);
    smoothedDelaySamples.setTargetValue (delaySamples);
    if (firstBlock)
    {
        smoothedInputGain.setCurrentAndTargetValue (smoothedInputGain.getTargetValue());
        smoothedOutputGain.setCurrentAndTargetValue (smoothedOutputGain.getTargetValue());
        smoothedGlobalMix.setCurrentAndTargetValue (globalMix);
        smoothedDelaySamples.setCurrentAndTargetValue (delaySamples);
        firstBlock = false;
    }

    // Applicera Input Gain & spara Dry-kopia
    for (int sample = 0; sample < numSamples; ++sample)
    {
        const float g = smoothedInputGain.getNextValue();
        for (int ch = 0; ch < totalNumOutputChannels; ++ch)
        {
            const float inVal = buffer.getSample (ch, sample) * g;
            buffer.setSample (ch, sample, inVal);
            dryBuffer.setSample (ch, sample, inVal);
        }
    }

    // Stage 1: Drive / Saturation + Tone Filter
    if (driveOn)
    {
        driveToneFilter.setCutoffFrequency (std::min (driveTone, maxHz));
        for (int ch = 0; ch < totalNumOutputChannels; ++ch)
        {
            auto* data = buffer.getWritePointer (ch);
            for (int i = 0; i < numSamples; ++i)
            {
                const float sat = applySaturation (data[i], driveMode, driveNorm);
                data[i] = driveToneFilter.processSample (ch, sat);
            }
        }
    }

    // Stage 2: Resonant State-Variable Filter
    if (filterOn)
    {
        if (filterType == 0)
            mainFilter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
        else if (filterType == 1)
            mainFilter.setType (juce::dsp::StateVariableTPTFilterType::highpass);
        else
            mainFilter.setType (juce::dsp::StateVariableTPTFilterType::bandpass);

        mainFilter.setCutoffFrequency (std::min (cutoff, maxHz));
        mainFilter.setResonance (resonance);

        juce::dsp::AudioBlock<float> block (buffer);
        juce::dsp::ProcessContextReplacing<float> context (block);
        mainFilter.process (context);
    }

    // Stage 3: Stereo Ping-Pong Delay
    delayDampL.setCutoffFrequency (std::min (delayDamp, maxHz));
    delayDampR.setCutoffFrequency (std::min (delayDamp, maxHz));

    if (totalNumOutputChannels >= 2)
    {
        auto* left  = buffer.getWritePointer (0);
        auto* right = buffer.getWritePointer (1);

        for (int i = 0; i < numSamples; ++i)
        {
            const float dSamplesL = juce::jmax (1.0f, smoothedDelaySamples.getNextValue());
            const float dSamplesR = juce::jmax (1.0f, dSamplesL * 0.75f);

            const float delayedL = delayLineL.popSample (0, dSamplesL);
            const float delayedR = delayLineR.popSample (0, dSamplesR);

            const float dampedL = delayDampL.processSample (0, delayedL);
            const float dampedR = delayDampR.processSample (0, delayedR);

            const float inL = left[i];
            const float inR = right[i];

            delayLineL.pushSample (0, inL + dampedR * delayFb);
            delayLineR.pushSample (0, inR + dampedL * delayFb);

            left[i]  = inL * (1.0f - delayMix * 0.5f) + delayedL * delayMix;
            right[i] = inR * (1.0f - delayMix * 0.5f) + delayedR * delayMix;
        }
    }
    else if (totalNumOutputChannels == 1)
    {
        auto* mono = buffer.getWritePointer (0);
        for (int i = 0; i < numSamples; ++i)
        {
            const float dSamples = juce::jmax (1.0f, smoothedDelaySamples.getNextValue());
            const float delayed = delayLineL.popSample (0, dSamples);
            const float damped  = delayDampL.processSample (0, delayed);
            const float inVal   = mono[i];
            delayLineL.pushSample (0, inVal + damped * delayFb);
            mono[i] = inVal * (1.0f - delayMix * 0.5f) + delayed * delayMix;
        }
    }

    // Stage 4: Algorithmic Reverb
    if (reverbOn && revMix > 0.001f)
    {
        juce::dsp::Reverb::Parameters rParams;
        rParams.roomSize   = revSize;
        rParams.damping    = revDamp;
        rParams.wetLevel   = revMix;
        rParams.dryLevel   = 1.0f - revMix * 0.4f;
        rParams.width      = 1.0f;
        rParams.freezeMode = 0.0f;
        reverb.setParameters (rParams);

        juce::dsp::AudioBlock<float> block (buffer);
        juce::dsp::ProcessContextReplacing<float> context (block);
        reverb.process (context);
    }

    // Global Dry/Wet Mix & Output Gain
    for (int i = 0; i < numSamples; ++i)
    {
        const float mix = smoothedGlobalMix.getNextValue();
        const float outG = smoothedOutputGain.getNextValue();

        for (int ch = 0; ch < totalNumOutputChannels; ++ch)
        {
            const float dry = dryBuffer.getSample (ch, i);
            const float wet = buffer.getSample (ch, i);
            const float mixed = dry * (1.0f - mix) + wet * mix;
            buffer.setSample (ch, i, mixed * outG);
        }
    }
}

juce::AudioProcessorEditor* KlangForgeMultiFXAudioProcessor::createEditor()
{
    return new KlangForgeMultiFXAudioProcessorEditor (*this);
}

void KlangForgeMultiFXAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void KlangForgeMultiFXAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new KlangForgeMultiFXAudioProcessor();
}
