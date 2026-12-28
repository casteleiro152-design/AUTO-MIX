#include "PluginEditor.h"
#include <cmath>

//==============================================================================
// StageRadarComponent (2D Stereo Acoustic Stage)
//==============================================================================
StageRadarComponent::StageRadarComponent(juce::AudioProcessorValueTreeState& apvtsRef)
    : apvts(apvtsRef)
{
}

juce::Point<float> StageRadarComponent::stageToScreen(float panPercent, float reverbPercent) const
{
    auto bounds = getLocalBounds().toFloat().reduced(16.0f);
    float cx = bounds.getCentreX();
    float bottomY = bounds.getBottom() - 24.0f;
    float maxRadius = juce::jmin(bounds.getWidth() * 0.46f, bounds.getHeight() - 48.0f);

    float normPan = juce::jlimit(-1.0f, 1.0f, panPercent * 0.01f);
    float normDepth = juce::jlimit(0.0f, 1.0f, reverbPercent * 0.01f);

    float x = cx + normPan * maxRadius;
    float y = bottomY - (0.12f + normDepth * 0.85f) * maxRadius;
    return { x, y };
}

void StageRadarComponent::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Radar background
    juce::ColourGradient bgGrad(juce::Colour(0xff0b1024), bounds.getCentreX(), bounds.getY(),
                                juce::Colour(0xff070a16), bounds.getCentreX(), bounds.getBottom(), false);
    g.setGradientFill(bgGrad);
    g.fillRoundedRectangle(bounds, 10.0f);

    g.setColour(StageColors::borderBlue.withAlpha(0.5f));
    g.drawRoundedRectangle(bounds.reduced(0.5f), 10.0f, 1.2f);

    auto inner = bounds.reduced(16.0f);
    float cx = inner.getCentreX();
    float bottomY = inner.getBottom() - 24.0f;
    float maxRadius = juce::jmin(inner.getWidth() * 0.46f, inner.getHeight() - 48.0f);

    // Concentric depth arcs (purple/blue glow)
    for (int i = 1; i <= 4; ++i)
    {
        float r = maxRadius * (static_cast<float>(i) / 4.0f);
        juce::Path arc;
        arc.addCentredArc(cx, bottomY, r, r, 0.0f,
                          -juce::MathConstants<float>::halfPi,
                           juce::MathConstants<float>::halfPi, true);
        g.setColour((i % 2 == 0 ? StageColors::accentBlue : StageColors::accentPurple).withAlpha(0.18f));
        g.strokePath(arc, juce::PathStrokeType(1.1f));
    }

    // Radial angle lines (Center, -45, +45)
    g.setColour(StageColors::accentPurple.withAlpha(0.16f));
    const float angles[3] = { 0.0f, -0.785398f, 0.785398f };
    for (float a : angles)
    {
        float ex = cx + std::sin(a) * maxRadius;
        float ey = bottomY - std::cos(a) * maxRadius;
        g.drawLine(cx, bottomY, ex, ey, 1.0f);
    }

    // Labels
    g.setFont(juce::Font(juce::FontOptions(10.5f, juce::Font::bold)));
    g.setColour(StageColors::textSecondary.withAlpha(0.75f));
    g.drawText("FONDO / REVERB", inner.removeFromTop(16.0f).toNearestInt(), juce::Justification::centred);

    g.drawText("100% IZQ (L)", static_cast<int>(bounds.getX() + 12), static_cast<int>(bottomY - 8), 80, 16, juce::Justification::left);
    g.drawText("100% DER (R)", static_cast<int>(bounds.getRight() - 92), static_cast<int>(bottomY - 8), 80, 16, juce::Justification::right);

    // Mix position dot at bottom center
    g.setColour(StageColors::accentBlue);
    g.fillEllipse(cx - 5.0f, bottomY - 5.0f, 10.0f, 10.0f);
    g.setColour(StageColors::accentBlue.withAlpha(0.35f));
    g.fillEllipse(cx - 9.0f, bottomY - 9.0f, 18.0f, 18.0f);
    g.setColour(StageColors::textSecondary);
    g.drawText("PUESTO DE MEZCLA", static_cast<int>(cx - 65), static_cast<int>(bottomY + 8), 130, 14, juce::Justification::centred);

    // Ghost reference nodes for other instruments in current style
    int styleIdx = static_cast<int>(apvts.getRawParameterValue("style")->load());
    int instIdx  = static_cast<int>(apvts.getRawParameterValue("instrument")->load());

    for (int i = 0; i < 8; ++i)
    {
        if (i == instIdx) continue;
        auto prof = PresetManager::getRecommendedProfile(styleIdx, i);
        auto pt = stageToScreen(prof.pan, prof.reverb);
        auto ghostCol = (i % 2 == 0) ? StageColors::accentPurple : StageColors::accentBlue;
        g.setColour(ghostCol.withAlpha(0.24f));
        g.fillEllipse(pt.x - 6.0f, pt.y - 6.0f, 12.0f, 12.0f);
    }

    // Active draggable node
    float pan    = apvts.getRawParameterValue("pan")->load();
    float reverb = apvts.getRawParameterValue("reverb")->load();
    float fader  = apvts.getRawParameterValue("fader")->load();
    auto activePt = stageToScreen(pan, reverb);

    // Glow rings
    g.setColour(StageColors::accentPurple.withAlpha(0.22f));
    g.fillEllipse(activePt.x - 24.0f, activePt.y - 24.0f, 48.0f, 48.0f);
    g.setColour(StageColors::accentBlue.withAlpha(0.35f));
    g.fillEllipse(activePt.x - 17.0f, activePt.y - 17.0f, 34.0f, 34.0f);

    // Node core (purple-to-blue gradient)
    juce::ColourGradient nodeGrad(StageColors::accentPurple, activePt.x - 13.0f, activePt.y - 13.0f,
                                  StageColors::accentBlue, activePt.x + 13.0f, activePt.y + 13.0f, false);
    g.setGradientFill(nodeGrad);
    g.fillEllipse(activePt.x - 13.0f, activePt.y - 13.0f, 26.0f, 26.0f);
    g.setColour(juce::Colours::white);
    g.drawEllipse(activePt.x - 13.0f, activePt.y - 13.0f, 26.0f, 26.0f, 2.0f);

    // Instrument name & readout
    static const char* instNames[10] = {
        "Voz Principal", "Coros", "Guitarra Solo", "Guitarra Ritmica",
        "Bajo Electrico", "Bateria Kick", "Bateria Snare", "Percusion",
        "Teclado / Piano", "Strings / Pad"
    };
    juce::String instName = (instIdx >= 0 && instIdx < 10) ? instNames[instIdx] : "Track";

    g.setFont(juce::Font(juce::FontOptions(12.5f, juce::Font::bold)));
    g.setColour(StageColors::textPrimary);
    g.drawText(instName, static_cast<int>(activePt.x - 65), static_cast<int>(activePt.y - 34), 130, 16, juce::Justification::centred);

    juce::String panStr = std::abs(pan) < 1.0f ? "C"
                        : (pan < 0.0f ? "L" + juce::String(static_cast<int>(std::round(-pan))) + "%"
                                      : "R" + juce::String(static_cast<int>(std::round(pan))) + "%");
    juce::String infoStr = panStr + "  |  " + juce::String(fader, 1) + " dB";

    g.setFont(juce::Font(juce::FontOptions(10.5f, juce::Font::plain)));
    g.setColour(StageColors::accentBlue);
    g.drawText(infoStr, static_cast<int>(activePt.x - 65), static_cast<int>(activePt.y + 16), 130, 15, juce::Justification::centred);
}

void StageRadarComponent::updateFromMouse(juce::Point<float> pos)
{
    auto inner = getLocalBounds().toFloat().reduced(16.0f);
    float cx = inner.getCentreX();
    float bottomY = inner.getBottom() - 24.0f;
    float maxRadius = juce::jmin(inner.getWidth() * 0.46f, inner.getHeight() - 48.0f);
    if (maxRadius <= 1.0f) return;

    float normPan   = juce::jlimit(-1.0f, 1.0f, (pos.x - cx) / maxRadius);
    float normDepth = juce::jlimit(0.0f, 1.0f, ((bottomY - pos.y) / maxRadius - 0.12f) / 0.85f);

    if (auto* pPan = apvts.getParameter("pan"))
        pPan->setValueNotifyingHost(pPan->convertTo0to1(normPan * 100.0f));

    if (auto* pRev = apvts.getParameter("reverb"))
        pRev->setValueNotifyingHost(pRev->convertTo0to1(normDepth * 100.0f));

    repaint();
}

void StageRadarComponent::mouseDown(const juce::MouseEvent& e)
{
    isDragging = true;
    if (auto* pPan = apvts.getParameter("pan"))    pPan->beginChangeGesture();
    if (auto* pRev = apvts.getParameter("reverb")) pRev->beginChangeGesture();
    updateFromMouse(e.position);
}

void StageRadarComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (isDragging)
        updateFromMouse(e.position);
}

void StageRadarComponent::mouseUp(const juce::MouseEvent&)
{
    if (isDragging)
    {
        if (auto* pPan = apvts.getParameter("pan"))    pPan->endChangeGesture();
        if (auto* pRev = apvts.getParameter("reverb")) pRev->endChangeGesture();
        isDragging = false;
    }
}

//==============================================================================
// StereoLedMeter
//==============================================================================
StereoLedMeter::StereoLedMeter(const juce::String& titleText, const juce::String& badgeText)
    : title(titleText), badge(badgeText)
{
}

void StereoLedMeter::setLevels(float leftPeak, float rightPeak)
{
    levelL = juce::jmax(leftPeak, levelL * 0.84f);
    levelR = juce::jmax(rightPeak, levelR * 0.84f);
    repaint();
}

void StereoLedMeter::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    auto header = area.removeFromTop(16.0f);

    g.setFont(juce::Font(juce::FontOptions(10.5f, juce::Font::bold)));
    g.setColour(StageColors::accentBlue);
    g.drawText(title, header.toNearestInt(), juce::Justification::left);
    g.setColour(StageColors::accentPurple);
    g.drawText(badge, header.toNearestInt(), juce::Justification::right);

    auto drawBar = [&](juce::Rectangle<float> barRect, float peak)
    {
        g.setColour(juce::Colour(0xff141c38));
        g.fillRoundedRectangle(barRect, 3.0f);

        float db = juce::Decibels::gainToDecibels(juce::jmax(peak, 0.0001f), -60.0f);
        float norm = juce::jlimit(0.0f, 1.0f, (db + 60.0f) / 60.0f);

        const int numSegs = 24;
        float segW = (barRect.getWidth() - static_cast<float>(numSegs - 1) * 2.0f) / static_cast<float>(numSegs);
        int litSegs = static_cast<int>(std::round(norm * static_cast<float>(numSegs)));

        for (int i = 0; i < numSegs; ++i)
        {
            float sx = barRect.getX() + static_cast<float>(i) * (segW + 2.0f);
            juce::Rectangle<float> seg(sx, barRect.getY() + 1.0f, segW, barRect.getHeight() - 2.0f);

            if (i < litSegs)
            {
                juce::Colour c = StageColors::accentBlue;
                if (i >= 21)      c = StageColors::clipMagenta;
                else if (i >= 14) c = StageColors::accentPurple;
                g.setColour(c);
                g.fillRoundedRectangle(seg, 1.5f);
            }
            else
            {
                g.setColour(juce::Colour(0xff1e2749));
                g.fillRoundedRectangle(seg, 1.5f);
            }
        }
    };

    area.removeFromTop(3.0f);
    auto barL = area.removeFromTop(8.0f);
    area.removeFromTop(4.0f);
    auto barR = area.removeFromTop(8.0f);

    drawBar(barL, levelL);
    drawBar(barR, levelR);
}

//==============================================================================
// AutoMixStageStudioAudioProcessorEditor
//==============================================================================
AutoMixStageStudioAudioProcessorEditor::AutoMixStageStudioAudioProcessorEditor(AutoMixStageStudioAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p),
      stageRadar(p.getAPVTS())
{
    setLookAndFeel(&stageLAF);
    setSize(960, 620);

    auto& apvts = audioProcessor.getAPVTS();

    // Style & Instrument selectors
    styleBox.addItemList({ "Rock Latino", "Pop Moderno", "Metal / Hard Rock", "Balada / Acustico", "Electronica / Synth" }, 1);
    addAndMakeVisible(styleBox);
    styleAtt = std::make_unique<ComboAtt>(apvts, "style", styleBox);

    instrumentBox.addItemList({ "Voz Principal", "Coros / Harmonies", "Guitarra Solo", "Guitarra Ritmica",
                                "Bajo Electrico", "Bateria Kick", "Bateria Snare", "Percusion",
                                "Teclado / Piano", "Strings / Pad" }, 1);
    addAndMakeVisible(instrumentBox);
    instrumentAtt = std::make_unique<ComboAtt>(apvts, "instrument", instrumentBox);

    // Auto button
    autoButton.setColour(juce::TextButton::buttonColourId, StageColors::borderPurple);
    autoButton.onClick = [this]
    {
        int sIdx = juce::jmax(0, styleBox.getSelectedItemIndex());
        int iIdx = juce::jmax(0, instrumentBox.getSelectedItemIndex());
        audioProcessor.getPresetManager().applyAutoProfile(sIdx, iIdx);
    };
    addAndMakeVisible(autoButton);

    // Preset controls
    addAndMakeVisible(prevPresetBtn);
    addAndMakeVisible(presetBox);
    addAndMakeVisible(nextPresetBtn);
    addAndMakeVisible(savePresetBtn);
    addAndMakeVisible(loadPresetBtn);

    refreshPresetBox();

    prevPresetBtn.onClick = [this]
    {
        audioProcessor.getPresetManager().loadPreviousPreset();
        presetBox.setSelectedItemIndex(audioProcessor.getPresetManager().getCurrentPresetIndex(), juce::dontSendNotification);
    };
    nextPresetBtn.onClick = [this]
    {
        audioProcessor.getPresetManager().loadNextPreset();
        presetBox.setSelectedItemIndex(audioProcessor.getPresetManager().getCurrentPresetIndex(), juce::dontSendNotification);
    };
    presetBox.onChange = [this]
    {
        int idx = presetBox.getSelectedItemIndex();
        if (idx >= 0)
            audioProcessor.getPresetManager().loadPreset(idx);
    };
    savePresetBtn.onClick = [this] { audioProcessor.getPresetManager().savePresetToFile(this); };
    loadPresetBtn.onClick = [this] { audioProcessor.getPresetManager().loadPresetFromFile(this); };

    // Left: Stage Radar & Meters
    addAndMakeVisible(stageRadar);
    addAndMakeVisible(inputMeter);
    addAndMakeVisible(outputMeter);

    // Right: Channel Strip buttons
    addAndMakeVisible(resetBtn);
    resetBtn.onClick = [this]
    {
        auto resetP = [&](const juce::String& id, float val)
        {
            if (auto* param = audioProcessor.getAPVTS().getParameter(id))
            {
                param->beginChangeGesture();
                param->setValueNotifyingHost(param->convertTo0to1(val));
                param->endChangeGesture();
            }
        };
        resetP("pan", 0.0f);
        resetP("fader", 0.0f);
        resetP("reverb", 20.0f);
        resetP("eqLow", 0.0f);
        resetP("eqMid", 0.0f);
        resetP("eqHigh", 0.0f);
        resetP("mute", 0.0f);
    };

    muteBtn.setClickingTogglesState(true);
    addAndMakeVisible(muteBtn);
    muteAtt = std::make_unique<ButtonAtt>(apvts, "mute", muteBtn);

    // Knobs
    setupKnob(panSlider,    panTitle,    panVal,    "Panorama",    StageColors::accentBlue,   0.0);
    setupKnob(faderSlider,  faderTitle,  faderVal,  "Fader",       StageColors::accentElec,   0.0);
    setupKnob(reverbSlider, reverbTitle, reverbVal, "Reverb",      StageColors::accentPurple, 20.0);

    setupKnob(eqLowSlider,  eqLowTitle,  eqLowVal,  "Bajos 150Hz", StageColors::accentPurple, 0.0);
    setupKnob(eqMidSlider,  eqMidTitle,  eqMidVal,  "Medios 1.2k", StageColors::accentBlue,   0.0);
    setupKnob(eqHighSlider, eqHighTitle, eqHighVal, "Agudos 6k",   StageColors::accentElec,   0.0);

    panAtt    = std::make_unique<SliderAtt>(apvts, "pan",    panSlider);
    faderAtt  = std::make_unique<SliderAtt>(apvts, "fader",  faderSlider);
    reverbAtt = std::make_unique<SliderAtt>(apvts, "reverb", reverbSlider);
    eqLowAtt  = std::make_unique<SliderAtt>(apvts, "eqLow",  eqLowSlider);
    eqMidAtt  = std::make_unique<SliderAtt>(apvts, "eqMid",  eqMidSlider);
    eqHighAtt = std::make_unique<SliderAtt>(apvts, "eqHigh", eqHighSlider);

    // Quick Reference buttons
    auto setupQuick = [this](juce::TextButton& btn, int instIndex)
    {
        addAndMakeVisible(btn);
        btn.onClick = [this, instIndex] { applyQuickReference(instIndex); };
    };
    setupQuick(quickVozBtn,  0);
    setupQuick(quickSoloBtn, 2);
    setupQuick(quickRitmBtn, 3);
    setupQuick(quickBajoBtn, 4);
    setupQuick(quickKickBtn, 5);
    setupQuick(quickPercBtn, 7);

    startTimerHz(30);
}

AutoMixStageStudioAudioProcessorEditor::~AutoMixStageStudioAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void AutoMixStageStudioAudioProcessorEditor::refreshPresetBox()
{
    presetBox.clear(juce::dontSendNotification);
    auto& pm = audioProcessor.getPresetManager();
    for (int i = 0; i < pm.getNumPresets(); ++i)
        presetBox.addItem(pm.getPresetName(i), i + 1);
    presetBox.setSelectedItemIndex(pm.getCurrentPresetIndex(), juce::dontSendNotification);
}

void AutoMixStageStudioAudioProcessorEditor::setupKnob(juce::Slider& slider, juce::Label& titleLbl, juce::Label& valueLbl,
                                                       const juce::String& title, juce::Colour accent, double defaultVal)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider.setDoubleClickReturnValue(true, defaultVal);
    slider.setColour(juce::Slider::rotarySliderFillColourId, accent);
    addAndMakeVisible(slider);

    titleLbl.setText(title, juce::dontSendNotification);
    titleLbl.setJustificationType(juce::Justification::centred);
    titleLbl.setFont(juce::Font(juce::FontOptions(11.5f, juce::Font::bold)));
    titleLbl.setColour(juce::Label::textColourId, StageColors::textSecondary);
    addAndMakeVisible(titleLbl);

    valueLbl.setJustificationType(juce::Justification::centred);
    valueLbl.setFont(juce::Font(juce::FontOptions(12.0f, juce::Font::bold)));
    valueLbl.setColour(juce::Label::textColourId, StageColors::accentBlue);
    addAndMakeVisible(valueLbl);
}

void AutoMixStageStudioAudioProcessorEditor::applyQuickReference(int instrumentIndex)
{
    if (auto* param = audioProcessor.getAPVTS().getParameter("instrument"))
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(instrumentIndex)));
        param->endChangeGesture();
    }
    int sIdx = juce::jmax(0, styleBox.getSelectedItemIndex());
    audioProcessor.getPresetManager().applyAutoProfile(sIdx, instrumentIndex);
}

void AutoMixStageStudioAudioProcessorEditor::updateKnobLabels()
{
    auto& apvts = audioProcessor.getAPVTS();
    float pan    = apvts.getRawParameterValue("pan")->load();
    float fader  = apvts.getRawParameterValue("fader")->load();
    float reverb = apvts.getRawParameterValue("reverb")->load();
    float eqLow  = apvts.getRawParameterValue("eqLow")->load();
    float eqMid  = apvts.getRawParameterValue("eqMid")->load();
    float eqHigh = apvts.getRawParameterValue("eqHigh")->load();

    panVal.setText(juce::String(pan, 1) + " %", juce::dontSendNotification);
    faderVal.setText(juce::String(fader, 1) + " dB", juce::dontSendNotification);
    reverbVal.setText(juce::String(reverb, 1) + " %", juce::dontSendNotification);
    eqLowVal.setText(juce::String(eqLow, 1) + " dB", juce::dontSendNotification);
    eqMidVal.setText(juce::String(eqMid, 1) + " dB", juce::dontSendNotification);
    eqHighVal.setText(juce::String(eqHigh, 1) + " dB", juce::dontSendNotification);
}

void AutoMixStageStudioAudioProcessorEditor::timerCallback()
{
    auto& eng = audioProcessor.getEngine();
    inputMeter.setLevels(eng.getInputPeakL(), eng.getInputPeakR());
    outputMeter.setLevels(eng.getOutputPeakL(), eng.getOutputPeakR());
    updateKnobLabels();
    stageRadar.repaint();
}

void AutoMixStageStudioAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(StageColors::bgDark);

    // Top Header Panel
    juce::Rectangle<float> headerRect(14.0f, 12.0f, static_cast<float>(getWidth() - 28), 62.0f);
    g.setColour(StageColors::panelBg);
    g.fillRoundedRectangle(headerRect, 10.0f);
    g.setColour(StageColors::borderPurple.withAlpha(0.65f));
    g.drawRoundedRectangle(headerRect, 10.0f, 1.3f);

    // Vector Logo Badge (Purple -> Electric Blue)
    juce::Rectangle<float> logoRect(26.0f, 22.0f, 42.0f, 42.0f);
    juce::ColourGradient logoGrad(StageColors::accentPurple, logoRect.getX(), logoRect.getY(),
                                  StageColors::accentBlue, logoRect.getRight(), logoRect.getBottom(), false);
    g.setGradientFill(logoGrad);
    g.fillRoundedRectangle(logoRect, 10.0f);
    g.setColour(juce::Colours::white.withAlpha(0.9f));
    g.drawEllipse(logoRect.reduced(10.0f), 2.0f);
    g.fillEllipse(logoRect.getCentreX() - 3.0f, logoRect.getCentreY() - 3.0f, 6.0f, 6.0f);

    // Title & Subtitle
    g.setFont(juce::Font(juce::FontOptions(19.0f, juce::Font::bold)));
    g.setColour(StageColors::accentBlue);
    g.drawText("AutoMix Stage Studio", 80, 19, 250, 24, juce::Justification::left);

    g.setFont(juce::Font(juce::FontOptions(11.5f, juce::Font::plain)));
    g.setColour(StageColors::textSecondary);
    g.drawText("Posicionador Acustico Estereo VST3", 80, 44, 250, 16, juce::Justification::left);

    // Left Main Panel (Stage + Meters)
    juce::Rectangle<float> leftPanel(14.0f, 86.0f, 540.0f, 492.0f);
    g.setColour(StageColors::panelBg);
    g.fillRoundedRectangle(leftPanel, 10.0f);
    g.setColour(StageColors::borderBlue.withAlpha(0.55f));
    g.drawRoundedRectangle(leftPanel, 10.0f, 1.2f);

    g.setFont(juce::Font(juce::FontOptions(14.0f, juce::Font::bold)));
    g.setColour(StageColors::textPrimary);
    g.drawText("Escenario Estereo 2D", 28, 96, 220, 20, juce::Justification::left);

    g.setFont(juce::Font(juce::FontOptions(11.5f, juce::Font::plain)));
    g.setColour(StageColors::textSecondary);
    g.drawText("Arrastra el nodo para Pan (L/R) y Reverb", 270, 97, 270, 18, juce::Justification::right);

    // Meters container
    juce::Rectangle<float> meterBox(28.0f, 504.0f, 512.0f, 60.0f);
    g.setColour(StageColors::cardBg);
    g.fillRoundedRectangle(meterBox, 8.0f);
    g.setColour(StageColors::borderPurple.withAlpha(0.45f));
    g.drawRoundedRectangle(meterBox, 8.0f, 1.0f);

    // Right Main Panel (Channel Strip)
    juce::Rectangle<float> rightPanel(568.0f, 86.0f, 378.0f, 492.0f);
    g.setColour(StageColors::panelBg);
    g.fillRoundedRectangle(rightPanel, 10.0f);
    g.setColour(StageColors::borderPurple.withAlpha(0.65f));
    g.drawRoundedRectangle(rightPanel, 10.0f, 1.2f);

    g.setFont(juce::Font(juce::FontOptions(14.0f, juce::Font::bold)));
    g.setColour(StageColors::textPrimary);
    g.drawText("Channel Strip", 584, 98, 160, 20, juce::Justification::left);

    // Sub-cards inside Channel Strip
    auto drawSubCard = [&](juce::Rectangle<float> r, const juce::String& heading)
    {
        g.setColour(StageColors::cardBg);
        g.fillRoundedRectangle(r, 8.0f);
        g.setColour(StageColors::borderBlue.withAlpha(0.4f));
        g.drawRoundedRectangle(r, 8.0f, 1.0f);

        g.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
        g.setColour(StageColors::accentPurple);
        g.drawText(heading, static_cast<int>(r.getX() + 12), static_cast<int>(r.getY() + 8), 240, 16, juce::Justification::left);
    };

    drawSubCard({ 582.0f, 132.0f, 350.0f, 146.0f }, "POSICION & NIVEL");
    drawSubCard({ 582.0f, 290.0f, 350.0f, 146.0f }, "ECUALIZADOR 3 BANDAS");
    drawSubCard({ 582.0f, 448.0f, 350.0f, 116.0f }, "REFERENCIA RAPIDA");

    // Footer
    g.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::plain)));
    g.setColour(StageColors::textSecondary.withAlpha(0.75f));
    g.drawText("AutoMix Stage Studio VST3  |  Procesamiento DSP en Tiempo Real", 16, 588, 480, 20, juce::Justification::left);
    g.drawText("Doble clic en perilla para resetear", getWidth() - 280, 588, 264, 20, juce::Justification::right);
}

void AutoMixStageStudioAudioProcessorEditor::resized()
{
    // Top bar: Preset bar + Style + Instrument + Auto
    prevPresetBtn.setBounds(330, 26, 26, 30);
    presetBox.setBounds(360, 26, 175, 30);
    nextPresetBtn.setBounds(539, 26, 26, 30);
    savePresetBtn.setBounds(570, 26, 46, 30);
    loadPresetBtn.setBounds(620, 26, 46, 30);

    styleBox.setBounds(674, 26, 108, 30);
    instrumentBox.setBounds(786, 26, 98, 30);
    autoButton.setBounds(888, 26, 48, 30);

    // Left: Stage Radar & Meters
    stageRadar.setBounds(28, 126, 512, 368);
    inputMeter.setBounds(40, 514, 236, 42);
    outputMeter.setBounds(292, 514, 236, 42);

    // Right: Channel Strip top buttons
    resetBtn.setBounds(800, 94, 62, 26);
    muteBtn.setBounds(868, 94, 64, 26);

    // Knobs layout helper
    auto layoutKnob = [](juce::Slider& s, juce::Label& t, juce::Label& v, int x, int y)
    {
        s.setBounds(x + 14, y, 76, 76);
        t.setBounds(x, y + 76, 104, 16);
        v.setBounds(x, y + 93, 104, 16);
    };

    layoutKnob(panSlider,    panTitle,    panVal,    594, 160);
    layoutKnob(faderSlider,  faderTitle,  faderVal,  705, 160);
    layoutKnob(reverbSlider, reverbTitle, reverbVal, 816, 160);

    layoutKnob(eqLowSlider,  eqLowTitle,  eqLowVal,  594, 318);
    layoutKnob(eqMidSlider,  eqMidTitle,  eqMidVal,  705, 318);
    layoutKnob(eqHighSlider, eqHighTitle, eqHighVal, 816, 318);

    // Quick Reference 2x3 grid
    const int qx = 594;
    const int qy1 = 478;
    const int qy2 = 518;
    const int qw = 104;
    const int qh = 30;

    quickVozBtn.setBounds(qx,           qy1, qw, qh);
    quickSoloBtn.setBounds(qx + 111,    qy1, qw, qh);
    quickRitmBtn.setBounds(qx + 222,    qy1, qw, qh);

    quickBajoBtn.setBounds(qx,          qy2, qw, qh);
    quickKickBtn.setBounds(qx + 111,    qy2, qw, qh);
    quickPercBtn.setBounds(qx + 222,    qy2, qw, qh);
}
