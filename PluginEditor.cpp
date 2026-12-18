#include "PluginEditor.h"

KlangForgeLookAndFeel::KlangForgeLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, juce::Colour (0xff0b0f17));
    setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xffe2e8f0));
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (0xff222b3a));
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff0f1520));
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff0f1520));
    setColour (juce::ComboBox::textColourId, juce::Colour (0xffe2e8f0));
    setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff222b3a));
    setColour (juce::ToggleButton::textColourId, juce::Colour (0xffe2e8f0));
    setColour (juce::ToggleButton::tickColourId, juce::Colour (0xfff59e0b));
}

void KlangForgeLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                              float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                              juce::Slider&)
{
    const float radius = static_cast<float> (juce::jmin (width, height)) * 0.42f;
    const float centreX = static_cast<float> (x) + static_cast<float> (width) * 0.5f;
    const float centreY = static_cast<float> (y) + static_cast<float> (height) * 0.5f;
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Basring
    juce::Path bgArc;
    bgArc.addCentredArc (centreX, centreY, radius, radius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (juce::Colour (0xff222b3a));
    g.strokePath (bgArc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Aktiv bärnstensbåge
    juce::Path valArc;
    valArc.addCentredArc (centreX, centreY, radius, radius, 0.0f, rotaryStartAngle, angle, true);
    g.setColour (juce::Colour (0xfff59e0b));
    g.strokePath (valArc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Rattkropp
    const float knobRadius = radius * 0.72f;
    g.setColour (juce::Colour (0xff18202f));
    g.fillEllipse (centreX - knobRadius, centreY - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f);
    g.setColour (juce::Colour (0xff334155));
    g.drawEllipse (centreX - knobRadius, centreY - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f, 1.0f);

    // Visarstreck
    juce::Path pointer;
    const float pointerLen = knobRadius * 0.65f;
    pointer.addRectangle (-1.2f, -knobRadius + 2.0f, 2.4f, pointerLen);
    pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (centreX, centreY));
    g.setColour (juce::Colour (0xffe2e8f0));
    g.fillPath (pointer);
}

KlangForgeMultiFXAudioProcessorEditor::KlangForgeMultiFXAudioProcessorEditor (KlangForgeMultiFXAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&lookAndFeel);
    setSize (820, 440);

    addAndMakeVisible (bypassBtn);
    bypassAtt = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "bypass", bypassBtn);

    setupKnob (inputGainSlider, inputGainLabel, "Input dB");
    setupKnob (outputGainSlider, outputGainLabel, "Output dB");
    setupKnob (globalMixSlider, globalMixLabel, "Dry/Wet %");
    inAtt  = std::make_unique<SliderAttachment> (audioProcessor.apvts, "inputGainDb", inputGainSlider);
    outAtt = std::make_unique<SliderAttachment> (audioProcessor.apvts, "outputGainDb", outputGainSlider);
    mixAtt = std::make_unique<SliderAttachment> (audioProcessor.apvts, "globalMix", globalMixSlider);

    // Drive
    addAndMakeVisible (driveEnabledBtn);
    driveEnAtt = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "driveEnabled", driveEnabledBtn);
    driveModeBox.addItemList ({ "Soft", "Tape", "Hard" }, 1);
    addAndMakeVisible (driveModeBox);
    driveModeAtt = std::make_unique<ComboAttachment> (audioProcessor.apvts, "driveMode", driveModeBox);
    setupKnob (driveAmountSlider, driveAmountLabel, "Amount %");
    setupKnob (driveToneSlider, driveToneLabel, "Tone Hz");
    driveAmtAtt  = std::make_unique<SliderAttachment> (audioProcessor.apvts, "driveAmount", driveAmountSlider);
    driveToneAtt = std::make_unique<SliderAttachment> (audioProcessor.apvts, "driveTone", driveToneSlider);

    // Filter
    addAndMakeVisible (filterEnabledBtn);
    filterEnAtt = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "filterEnabled", filterEnabledBtn);
    filterTypeBox.addItemList ({ "Lowpass", "Highpass", "Bandpass" }, 1);
    addAndMakeVisible (filterTypeBox);
    filterTypeAtt = std::make_unique<ComboAttachment> (audioProcessor.apvts, "filterType", filterTypeBox);
    setupKnob (filterCutoffSlider, filterCutoffLabel, "Cutoff Hz");
    setupKnob (filterResonanceSlider, filterResonanceLabel, "Resonance Q");
    filterCutAtt = std::make_unique<SliderAttachment> (audioProcessor.apvts, "filterCutoff", filterCutoffSlider);
    filterResAtt = std::make_unique<SliderAttachment> (audioProcessor.apvts, "filterResonance", filterResonanceSlider);

    // Delay
    addAndMakeVisible (syncBox);
    syncBox.addItemList (audioProcessor.apvts.getParameter ("delaySync")->getAllValueStrings(), 1);
    syncAtt = std::make_unique<ComboAttachment> (audioProcessor.apvts, "delaySync", syncBox);
    addAndMakeVisible (delayEnabledBtn);
    delayEnAtt = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "delayEnabled", delayEnabledBtn);
    setupKnob (delayTimeSlider, delayTimeLabel, "Time ms");
    setupKnob (delayFbSlider, delayFbLabel, "Feedback %");
    setupKnob (delayDampSlider, delayDampLabel, "Damp Hz");
    setupKnob (delayMixSlider, delayMixLabel, "Mix %");
    delayTimeAtt = std::make_unique<SliderAttachment> (audioProcessor.apvts, "delayTimeMs", delayTimeSlider);
    delayFbAtt   = std::make_unique<SliderAttachment> (audioProcessor.apvts, "delayFeedback", delayFbSlider);
    delayDampAtt = std::make_unique<SliderAttachment> (audioProcessor.apvts, "delayDamping", delayDampSlider);
    delayMixAtt  = std::make_unique<SliderAttachment> (audioProcessor.apvts, "delayMix", delayMixSlider);

    // Reverb
    addAndMakeVisible (reverbEnabledBtn);
    reverbEnAtt = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "reverbEnabled", reverbEnabledBtn);
    setupKnob (reverbSizeSlider, reverbSizeLabel, "Size %");
    setupKnob (reverbDampSlider, reverbDampLabel, "Damp %");
    setupKnob (reverbMixSlider, reverbMixLabel, "Mix %");
    reverbSizeAtt = std::make_unique<SliderAttachment> (audioProcessor.apvts, "reverbSize", reverbSizeSlider);
    reverbDampAtt = std::make_unique<SliderAttachment> (audioProcessor.apvts, "reverbDamping", reverbDampSlider);
    reverbMixAtt  = std::make_unique<SliderAttachment> (audioProcessor.apvts, "reverbMix", reverbMixSlider);
}

KlangForgeMultiFXAudioProcessorEditor::~KlangForgeMultiFXAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void KlangForgeMultiFXAudioProcessorEditor::setupKnob (juce::Slider& slider, juce::Label& label, const juce::String& text)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 18);
    addAndMakeVisible (slider);

    label.setText (text, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setColour (juce::Label::textColourId, juce::Colour (0xff94a3b8));
    label.setFont (juce::FontOptions (11.5f));
    addAndMakeVisible (label);
}

void KlangForgeMultiFXAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff0b0f17));

    // Toppheader
    g.setColour (juce::Colour (0xffe2e8f0));
    g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
    g.drawText ("KlangForge MultiFX", 20, 14, 320, 26, juce::Justification::centredLeft);

    g.setColour (juce::Colour (0xff64748b));
    g.setFont (juce::FontOptions (12.0f));
    g.drawText ("KlangForge Audio", 20, 38, 320, 16, juce::Justification::centredLeft);

    // 4 modulpaneler
    const int panelY = 74;
    const int panelH = 250;
    const int panelW = 186;
    const int gap = 12;

    for (int i = 0; i < 4; ++i)
    {
        const int px = 20 + i * (panelW + gap);
        g.setColour (juce::Colour (0xff131924));
        g.fillRoundedRectangle (static_cast<float> (px), static_cast<float> (panelY),
                                static_cast<float> (panelW), static_cast<float> (panelH), 6.0f);
        g.setColour (juce::Colour (0xff222b3a));
        g.drawRoundedRectangle (static_cast<float> (px), static_cast<float> (panelY),
                                static_cast<float> (panelW), static_cast<float> (panelH), 6.0f, 1.0f);
    }

    // Master-rad längst ned
    g.setColour (juce::Colour (0xff131924));
    g.fillRoundedRectangle (20.0f, 338.0f, 780.0f, 84.0f, 6.0f);
    g.setColour (juce::Colour (0xff222b3a));
    g.drawRoundedRectangle (20.0f, 338.0f, 780.0f, 84.0f, 6.0f, 1.0f);
}

void KlangForgeMultiFXAudioProcessorEditor::resized()
{
    bypassBtn.setBounds (716, 18, 84, 28);

    const int panelY = 74;
    const int panelW = 186;
    const int gap = 12;

    auto placeKnob = [] (juce::Slider& s, juce::Label& l, int x, int y, int w, int h)
    {
        l.setBounds (x, y, w, 16);
        s.setBounds (x, y + 16, w, h - 16);
    };

    // Panel 1: Drive
    const int x1 = 20;
    driveEnabledBtn.setBounds (x1 + 12, panelY + 10, 80, 24);
    driveModeBox.setBounds (x1 + 96, panelY + 10, 78, 24);
    placeKnob (driveAmountSlider, driveAmountLabel, x1 + 10, panelY + 50, 80, 92);
    placeKnob (driveToneSlider, driveToneLabel, x1 + 96, panelY + 50, 80, 92);

    // Panel 2: Filter
    const int x2 = 20 + (panelW + gap);
    filterEnabledBtn.setBounds (x2 + 12, panelY + 10, 80, 24);
    filterTypeBox.setBounds (x2 + 96, panelY + 10, 78, 24);
    placeKnob (filterCutoffSlider, filterCutoffLabel, x2 + 10, panelY + 50, 80, 92);
    placeKnob (filterResonanceSlider, filterResonanceLabel, x2 + 96, panelY + 50, 80, 92);

    // Panel 3: Delay
    const int x3 = 20 + 2 * (panelW + gap);
    delayEnabledBtn.setBounds (x3 + 12, panelY + 10, 80, 24);
    syncBox.setBounds (x3 + 96, panelY + 10, 78, 24);
    placeKnob (delayTimeSlider, delayTimeLabel, x3 + 10, panelY + 42, 80, 90);
    placeKnob (delayFbSlider, delayFbLabel, x3 + 96, panelY + 42, 80, 90);
    placeKnob (delayDampSlider, delayDampLabel, x3 + 10, panelY + 144, 80, 90);
    placeKnob (delayMixSlider, delayMixLabel, x3 + 96, panelY + 144, 80, 90);

    // Panel 4: Reverb
    const int x4 = 20 + 3 * (panelW + gap);
    reverbEnabledBtn.setBounds (x4 + 12, panelY + 10, 100, 24);
    placeKnob (reverbSizeSlider, reverbSizeLabel, x4 + 10, panelY + 42, 80, 90);
    placeKnob (reverbDampSlider, reverbDampLabel, x4 + 96, panelY + 42, 80, 90);
    placeKnob (reverbMixSlider, reverbMixLabel, x4 + 53, panelY + 144, 80, 90);

    // Master-rad
    const int my = 342;
    placeKnob (inputGainSlider, inputGainLabel, 240, my, 95, 76);
    placeKnob (outputGainSlider, outputGainLabel, 360, my, 95, 76);
    placeKnob (globalMixSlider, globalMixLabel, 480, my, 95, 76);
}
