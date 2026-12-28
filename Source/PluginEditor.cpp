#include "PluginEditor.h"
#include <cmath>

//==============================================================================
// StageRadarComponent (Supports Single Track Node & Multi-Track Master Hub)
//==============================================================================
StageRadarComponent::StageRadarComponent(AutoMixStageStudioAudioProcessor& proc)
    : processor(proc)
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

    juce::ColourGradient bgGrad(juce::Colour(0xff0b1024), bounds.getCentreX(), bounds.getY(),
                                juce::Colour(0xff070a16), bounds.getCentreX(), bounds.getBottom(), false);
    g.setGradientFill(bgGrad);
    g.fillRoundedRectangle(bounds, 10.0f);

    g.setColour(StageColors::borderBlue.withAlpha(0.55f));
    g.drawRoundedRectangle(bounds.reduced(0.5f), 10.0f, 1.2f);

    auto inner = bounds.reduced(16.0f);
    float cx = inner.getCentreX();
    float bottomY = inner.getBottom() - 24.0f;
    float maxRadius = juce::jmin(inner.getWidth() * 0.46f, inner.getHeight() - 48.0f);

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

    g.setColour(StageColors::accentPurple.withAlpha(0.16f));
    const float angles[3] = { 0.0f, -0.785398f, 0.785398f };
    for (float a : angles)
    {
        float ex = cx + std::sin(a) * maxRadius;
        float ey = bottomY - std::cos(a) * maxRadius;
        g.drawLine(cx, bottomY, ex, ey, 1.0f);
    }

    g.setFont(juce::Font(juce::FontOptions(10.5f, juce::Font::bold)));
    g.setColour(StageColors::textSecondary.withAlpha(0.75f));
    g.drawText("FONDO / REVERB", inner.removeFromTop(16.0f).toNearestInt(), juce::Justification::centred);
    g.drawText("100% IZQ (L)", static_cast<int>(bounds.getX() + 12), static_cast<int>(bottomY - 8), 80, 16, juce::Justification::left);
    g.drawText("100% DER (R)", static_cast<int>(bounds.getRight() - 92), static_cast<int>(bottomY - 8), 80, 16, juce::Justification::right);

    g.setColour(StageColors::accentBlue);
    g.fillEllipse(cx - 5.0f, bottomY - 5.0f, 10.0f, 10.0f);
    g.setColour(StageColors::accentBlue.withAlpha(0.35f));
    g.fillEllipse(cx - 9.0f, bottomY - 9.0f, 18.0f, 18.0f);
    g.setColour(StageColors::textSecondary);
    g.drawText("PUESTO DE MEZCLA", static_cast<int>(cx - 65), static_cast<int>(bottomY + 8), 130, 14, juce::Justification::centred);

    auto& apvts = processor.getAPVTS();

    if (processor.isMasterHubMode())
    {
        auto tracks = StageHub::getInstance().getTrackNodesSnapshot();
        if (tracks.empty())
        {
            g.setFont(juce::Font(juce::FontOptions(13.0f, juce::Font::bold)));
            g.setColour(StageColors::accentPurple);
            g.drawText("Inserta AutoMix Stage Studio en tus pistas (modo Track Node)",
                       bounds.toNearestInt(), juce::Justification::centred);
            return;
        }

        if (selectedNodeId == 0)
            selectedNodeId = tracks.front().id;

        const juce::Colour nodePalette[6] = {
            StageColors::accentPurple,
            StageColors::accentBlue,
            StageColors::accentCyan,
            StageColors::accentElec,
            StageColors::clipMagenta,
            juce::Colour(0xff818cf8)
        };

        for (size_t idx = 0; idx < tracks.size(); ++idx)
        {
            const auto& t = tracks[idx];
            auto pt = stageToScreen(t.pan, t.reverb);
            bool isSelected = (t.id == selectedNodeId);
            auto col = nodePalette[idx % 6];

            if (isSelected)
            {
                g.setColour(col.withAlpha(0.25f));
                g.fillEllipse(pt.x - 22.0f, pt.y - 22.0f, 44.0f, 44.0f);
            }

            float r = isSelected ? 13.0f : 10.0f;
            g.setColour(t.mute ? juce::Colours::darkgrey : col);
            g.fillEllipse(pt.x - r, pt.y - r, r * 2.0f, r * 2.0f);
            g.setColour(isSelected ? juce::Colours::white : col.brighter(0.5f));
            g.drawEllipse(pt.x - r, pt.y - r, r * 2.0f, r * 2.0f, isSelected ? 2.2f : 1.2f);

            g.setFont(juce::Font(juce::FontOptions(isSelected ? 12.0f : 10.5f, isSelected ? juce::Font::bold : juce::Font::plain)));
            g.setColour(isSelected ? StageColors::textPrimary : StageColors::textSecondary);
            g.drawText(t.trackName, static_cast<int>(pt.x - 65), static_cast<int>(pt.y - r - 16), 130, 15, juce::Justification::centred);

            if (isSelected)
            {
                juce::String panStr = std::abs(t.pan) < 1.0f ? "C"
                                    : (t.pan < 0.0f ? "L" + juce::String(static_cast<int>(std::round(-t.pan))) + "%"
                                                    : "R" + juce::String(static_cast<int>(std::round(t.pan))) + "%");
                g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
                g.setColour(StageColors::accentBlue);
                g.drawText(panStr + " | " + juce::String(t.fader, 1) + " dB",
                           static_cast<int>(pt.x - 65), static_cast<int>(pt.y + r + 2), 130, 14, juce::Justification::centred);
            }
        }
    }
    else
    {
        // Single Track Node view + ghost nodes of other connected tracks
        auto others = StageHub::getInstance().getTrackNodesSnapshot();
        for (const auto& o : others)
        {
            if (o.id == processor.getNodeId()) continue;
            auto pt = stageToScreen(o.pan, o.reverb);
            g.setColour(StageColors::accentPurple.withAlpha(0.28f));
            g.fillEllipse(pt.x - 6.0f, pt.y - 6.0f, 12.0f, 12.0f);
            g.setFont(juce::Font(juce::FontOptions(9.5f, juce::Font::plain)));
            g.setColour(StageColors::textSecondary.withAlpha(0.55f));
            g.drawText(o.trackName, static_cast<int>(pt.x - 45), static_cast<int>(pt.y - 18), 90, 12, juce::Justification::centred);
        }

        float pan    = apvts.getRawParameterValue("pan")->load();
        float reverb = apvts.getRawParameterValue("reverb")->load();
        float fader  = apvts.getRawParameterValue("fader")->load();
        auto activePt = stageToScreen(pan, reverb);

        g.setColour(StageColors::accentPurple.withAlpha(0.22f));
        g.fillEllipse(activePt.x - 24.0f, activePt.y - 24.0f, 48.0f, 48.0f);
        g.setColour(StageColors::accentBlue.withAlpha(0.35f));
        g.fillEllipse(activePt.x - 17.0f, activePt.y - 17.0f, 34.0f, 34.0f);

        juce::ColourGradient nodeGrad(StageColors::accentPurple, activePt.x - 13.0f, activePt.y - 13.0f,
                                      StageColors::accentBlue, activePt.x + 13.0f, activePt.y + 13.0f, false);
        g.setGradientFill(nodeGrad);
        g.fillEllipse(activePt.x - 13.0f, activePt.y - 13.0f, 26.0f, 26.0f);
        g.setColour(juce::Colours::white);
        g.drawEllipse(activePt.x - 13.0f, activePt.y - 13.0f, 26.0f, 26.0f, 2.0f);

        g.setFont(juce::Font(juce::FontOptions(12.5f, juce::Font::bold)));
        g.setColour(StageColors::textPrimary);
        g.drawText(processor.getTrackName(), static_cast<int>(activePt.x - 75), static_cast<int>(activePt.y - 34), 150, 16, juce::Justification::centred);

        juce::String panStr = std::abs(pan) < 1.0f ? "C"
                            : (pan < 0.0f ? "L" + juce::String(static_cast<int>(std::round(-pan))) + "%"
                                          : "R" + juce::String(static_cast<int>(std::round(pan))) + "%");
        g.setFont(juce::Font(juce::FontOptions(10.5f, juce::Font::plain)));
        g.setColour(StageColors::accentBlue);
        g.drawText(panStr + "  |  " + juce::String(fader, 1) + " dB",
                   static_cast<int>(activePt.x - 65), static_cast<int>(activePt.y + 16), 130, 15, juce::Justification::centred);
    }
}

void StageRadarComponent::updateFromMouse(juce::Point<float> pos)
{
    auto inner = getLocalBounds().toFloat().reduced(16.0f);
    float cx = inner.getCentreX();
    float bottomY = inner.getBottom() - 24.0f;
    float maxRadius = juce::jmin(inner.getWidth() * 0.46f, inner.getHeight() - 48.0f);
    if (maxRadius <= 1.0f) return;

    float newPan   = juce::jlimit(-100.0f, 100.0f, ((pos.x - cx) / maxRadius) * 100.0f);
    float newDepth = juce::jlimit(0.0f, 100.0f, (((bottomY - pos.y) / maxRadius - 0.12f) / 0.85f) * 100.0f);

    if (processor.isMasterHubMode())
    {
        StageNodeState node;
        if (StageHub::getInstance().getNodeById(selectedNodeId, node))
        {
            StageHub::getInstance().sendRemoteUpdate(
                node.id, node.styleIndex, node.instrumentIndex,
                newPan, node.fader, newDepth,
                node.eqLow, node.eqMid, node.eqHigh, node.mute);
        }
    }
    else
    {
        auto& apvts = processor.getAPVTS();
        if (auto* pPan = apvts.getParameter("pan"))
            pPan->setValueNotifyingHost(pPan->convertTo0to1(newPan));
        if (auto* pRev = apvts.getParameter("reverb"))
            pRev->setValueNotifyingHost(pRev->convertTo0to1(newDepth));
    }

    repaint();
}

void StageRadarComponent::mouseDown(const juce::MouseEvent& e)
{
    if (processor.isMasterHubMode())
    {
        auto tracks = StageHub::getInstance().getTrackNodesSnapshot();
        float bestDist = 28.0f;
        uint64_t hitId = 0;

        for (const auto& t : tracks)
        {
            auto pt = stageToScreen(t.pan, t.reverb);
            float d = pt.getDistanceFrom(e.position);
            if (d < bestDist)
            {
                bestDist = d;
                hitId = t.id;
            }
        }

        if (hitId != 0)
        {
            selectedNodeId = hitId;
            if (onSelectionChanged) onSelectionChanged(selectedNodeId);
        }

        if (selectedNodeId != 0)
        {
            isDragging = true;
            updateFromMouse(e.position);
        }
    }
    else
    {
        isDragging = true;
        auto& apvts = processor.getAPVTS();
        if (auto* pPan = apvts.getParameter("pan"))    pPan->beginChangeGesture();
        if (auto* pRev = apvts.getParameter("reverb")) pRev->beginChangeGesture();
        updateFromMouse(e.position);
    }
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
        if (!processor.isMasterHubMode())
        {
            auto& apvts = processor.getAPVTS();
            if (auto* pPan = apvts.getParameter("pan"))    pPan->endChangeGesture();
            if (auto* pRev = apvts.getParameter("reverb")) pRev->endChangeGesture();
        }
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
      stageRadar(p)
{
    setLookAndFeel(&stageLAF);
    setSize(980, 630);

    auto& apvts = audioProcessor.getAPVTS();

    // Mode selector (Track Node / Master Hub)
    modeBox.addItemList({ "Track Node", "Master Hub" }, 1);
    addAndMakeVisible(modeBox);
    modeAtt = std::make_unique<ComboAtt>(apvts, "mode", modeBox);

    // Style & Instrument selectors
    styleBox.addItemList({ "Rock Latino", "Pop Moderno", "Metal / Hard Rock", "Balada / Acustico", "Electronica / Synth" }, 1);
    addAndMakeVisible(styleBox);
    styleAtt = std::make_unique<ComboAtt>(apvts, "style", styleBox);

    instrumentBox.addItemList({ "Voz Principal", "Coros / Harmonies", "Guitarra Solo", "Guitarra Ritmica",
                                "Bajo Electrico", "Bateria Kick", "Bateria Snare", "Percusion",
                                "Teclado / Piano", "Strings / Vientos" }, 1);
    addAndMakeVisible(instrumentBox);
    instrumentBox.onChange = [this]
    {
        if (!isSyncingUI && audioProcessor.isMasterHubMode())
            pushRemoteControlToHub();
    };

    // Auto / Auto All button
    autoButton.setColour(juce::TextButton::buttonColourId, StageColors::borderPurple);
    autoButton.onClick = [this]
    {
        int sIdx = juce::jmax(0, styleBox.getSelectedItemIndex());
        if (audioProcessor.isMasterHubMode())
        {
            audioProcessor.applyAutoStageAll(sIdx);
            syncRemoteControlsFromHub();
        }
        else
        {
            int iIdx = juce::jmax(0, instrumentBox.getSelectedItemIndex());
            audioProcessor.getPresetManager().applyAutoProfile(sIdx, iIdx);
        }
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
        if (idx >= 0) audioProcessor.getPresetManager().loadPreset(idx);
    };
    savePresetBtn.onClick = [this] { audioProcessor.getPresetManager().savePresetToFile(this); };
    loadPresetBtn.onClick = [this] { audioProcessor.getPresetManager().loadPresetFromFile(this); };

    // Left: Stage Radar & Meters
    stageRadar.onSelectionChanged = [this](uint64_t) { syncRemoteControlsFromHub(); };
    addAndMakeVisible(stageRadar);
    addAndMakeVisible(inputMeter);
    addAndMakeVisible(outputMeter);

    // Right: Channel Strip buttons
    addAndMakeVisible(resetBtn);
    resetBtn.onClick = [this]
    {
        if (audioProcessor.isMasterHubMode())
        {
            StageNodeState node;
            if (StageHub::getInstance().getNodeById(stageRadar.getSelectedNodeId(), node))
            {
                StageHub::getInstance().sendRemoteUpdate(
                    node.id, node.styleIndex, node.instrumentIndex,
                    0.0f, 0.0f, 20.0f, 0.0f, 0.0f, 0.0f, false);
                syncRemoteControlsFromHub();
            }
        }
        else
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
        }
    };

    muteBtn.setClickingTogglesState(true);
    muteBtn.onClick = [this]
    {
        if (!isSyncingUI && audioProcessor.isMasterHubMode())
            pushRemoteControlToHub();
    };
    addAndMakeVisible(muteBtn);

    // Knobs
    setupKnob(panSlider,    panTitle,    panVal,    "Panorama",    StageColors::accentBlue,   0.0, -100.0, 100.0, 0.1);
    setupKnob(faderSlider,  faderTitle,  faderVal,  "Fader",       StageColors::accentElec,   0.0,  -24.0,  12.0, 0.1);
    setupKnob(reverbSlider, reverbTitle, reverbVal, "Reverb",      StageColors::accentPurple, 20.0,   0.0, 100.0, 0.1);

    setupKnob(eqLowSlider,  eqLowTitle,  eqLowVal,  "Bajos 150Hz", StageColors::accentPurple, 0.0,  -12.0,  12.0, 0.1);
    setupKnob(eqMidSlider,  eqMidTitle,  eqMidVal,  "Medios 1.2k", StageColors::accentBlue,   0.0,  -12.0,  12.0, 0.1);
    setupKnob(eqHighSlider, eqHighTitle, eqHighVal, "Agudos 6k",   StageColors::accentElec,   0.0,  -12.0,  12.0, 0.1);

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

    updateModeState(true);
    startTimerHz(30);
}

AutoMixStageStudioAudioProcessorEditor::~AutoMixStageStudioAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void AutoMixStageStudioAudioProcessorEditor::updateModeState(bool force)
{
    bool isMaster = audioProcessor.isMasterHubMode();
    if (!force && isMaster == lastMasterMode)
        return;

    lastMasterMode = isMaster;
    auto& apvts = audioProcessor.getAPVTS();

    if (isMaster)
    {
        // Detach local APVTS from Channel Strip so knobs control the selected Track Node remotely
        panAtt.reset();
        faderAtt.reset();
        reverbAtt.reset();
        eqLowAtt.reset();
        eqMidAtt.reset();
        eqHighAtt.reset();
        muteAtt.reset();
        instrumentAtt.reset();

        autoButton.setButtonText("AUTO ALL");
        autoButton.setColour(juce::TextButton::buttonColourId, StageColors::borderBlue);
        syncRemoteControlsFromHub();
    }
    else
    {
        // Attach local APVTS for single Track Node editing
        instrumentAtt = std::make_unique<ComboAtt>(apvts, "instrument", instrumentBox);
        panAtt        = std::make_unique<SliderAtt>(apvts, "pan",    panSlider);
        faderAtt      = std::make_unique<SliderAtt>(apvts, "fader",  faderSlider);
        reverbAtt     = std::make_unique<SliderAtt>(apvts, "reverb", reverbSlider);
        eqLowAtt      = std::make_unique<SliderAtt>(apvts, "eqLow",  eqLowSlider);
        eqMidAtt      = std::make_unique<SliderAtt>(apvts, "eqMid",  eqMidSlider);
        eqHighAtt     = std::make_unique<SliderAtt>(apvts, "eqHigh", eqHighSlider);
        muteAtt       = std::make_unique<ButtonAtt>(apvts, "mute",   muteBtn);

        autoButton.setButtonText("AUTO");
        autoButton.setColour(juce::TextButton::buttonColourId, StageColors::borderPurple);
    }

    repaint();
}

void AutoMixStageStudioAudioProcessorEditor::syncRemoteControlsFromHub()
{
    if (!audioProcessor.isMasterHubMode())
        return;

    StageNodeState node;
    if (!StageHub::getInstance().getNodeById(stageRadar.getSelectedNodeId(), node))
    {
        auto tracks = StageHub::getInstance().getTrackNodesSnapshot();
        if (tracks.empty()) return;
        stageRadar.setSelectedNodeId(tracks.front().id);
        node = tracks.front();
    }

    isSyncingUI = true;
    panSlider.setValue(node.pan, juce::dontSendNotification);
    faderSlider.setValue(node.fader, juce::dontSendNotification);
    reverbSlider.setValue(node.reverb, juce::dontSendNotification);
    eqLowSlider.setValue(node.eqLow, juce::dontSendNotification);
    eqMidSlider.setValue(node.eqMid, juce::dontSendNotification);
    eqHighSlider.setValue(node.eqHigh, juce::dontSendNotification);
    muteBtn.setToggleState(node.mute, juce::dontSendNotification);
    instrumentBox.setSelectedItemIndex(node.instrumentIndex, juce::dontSendNotification);
    isSyncingUI = false;
}

void AutoMixStageStudioAudioProcessorEditor::pushRemoteControlToHub()
{
    if (!audioProcessor.isMasterHubMode() || isSyncingUI)
        return;

    uint64_t targetId = stageRadar.getSelectedNodeId();
    if (targetId == 0) return;

    int sIdx = juce::jmax(0, styleBox.getSelectedItemIndex());
    int iIdx = juce::jmax(0, instrumentBox.getSelectedItemIndex());

    StageHub::getInstance().sendRemoteUpdate(
        targetId, sIdx, iIdx,
        static_cast<float>(panSlider.getValue()),
        static_cast<float>(faderSlider.getValue()),
        static_cast<float>(reverbSlider.getValue()),
        static_cast<float>(eqLowSlider.getValue()),
        static_cast<float>(eqMidSlider.getValue()),
        static_cast<float>(eqHighSlider.getValue()),
        muteBtn.getToggleState());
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
                                                       const juce::String& title, juce::Colour accent, double defaultVal,
                                                       double minV, double maxV, double stepV)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider.setRange(minV, maxV, stepV);
    slider.setDoubleClickReturnValue(true, defaultVal);
    slider.setColour(juce::Slider::rotarySliderFillColourId, accent);
    slider.onValueChange = [this]
    {
        if (!isSyncingUI && audioProcessor.isMasterHubMode())
            pushRemoteControlToHub();
    };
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
    int sIdx = juce::jmax(0, styleBox.getSelectedItemIndex());
    if (audioProcessor.isMasterHubMode())
    {
        StageNodeState node;
        if (StageHub::getInstance().getNodeById(stageRadar.getSelectedNodeId(), node))
        {
            auto prof = PresetManager::getRecommendedProfile(sIdx, instrumentIndex, node.trackName);
            StageHub::getInstance().sendRemoteUpdate(
                node.id, sIdx, instrumentIndex,
                prof.pan, prof.fader, prof.reverb,
                prof.eqLow, prof.eqMid, prof.eqHigh, false);
            syncRemoteControlsFromHub();
        }
    }
    else
    {
        if (auto* param = audioProcessor.getAPVTS().getParameter("instrument"))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(instrumentIndex)));
            param->endChangeGesture();
        }
        audioProcessor.getPresetManager().applyAutoProfile(sIdx, instrumentIndex);
    }
}

void AutoMixStageStudioAudioProcessorEditor::updateKnobLabels()
{
    panVal.setText(juce::String(panSlider.getValue(), 1) + " %", juce::dontSendNotification);
    faderVal.setText(juce::String(faderSlider.getValue(), 1) + " dB", juce::dontSendNotification);
    reverbVal.setText(juce::String(reverbSlider.getValue(), 1) + " %", juce::dontSendNotification);
    eqLowVal.setText(juce::String(eqLowSlider.getValue(), 1) + " dB", juce::dontSendNotification);
    eqMidVal.setText(juce::String(eqMidSlider.getValue(), 1) + " dB", juce::dontSendNotification);
    eqHighVal.setText(juce::String(eqHighSlider.getValue(), 1) + " dB", juce::dontSendNotification);
}

void AutoMixStageStudioAudioProcessorEditor::timerCallback()
{
    updateModeState(false);

    if (audioProcessor.isMasterHubMode())
    {
        // Keep sliders synced if user dragged a node on the 2D radar
        syncRemoteControlsFromHub();
    }

    auto& eng = audioProcessor.getEngine();
    inputMeter.setLevels(eng.getInputPeakL(), eng.getInputPeakR());
    outputMeter.setLevels(eng.getOutputPeakL(), eng.getOutputPeakR());
    updateKnobLabels();
    stageRadar.repaint();
    repaint(568, 86, 398, 40); // Refresh Channel Strip header with track name
}

void AutoMixStageStudioAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(StageColors::bgDark);

    const bool isMaster = audioProcessor.isMasterHubMode();
    const int connectedCount = StageHub::getInstance().getConnectedTrackCount();

    // Top Header Panel
    juce::Rectangle<float> headerRect(14.0f, 12.0f, static_cast<float>(getWidth() - 28), 64.0f);
    g.setColour(StageColors::panelBg);
    g.fillRoundedRectangle(headerRect, 10.0f);
    g.setColour((isMaster ? StageColors::accentBlue : StageColors::borderPurple).withAlpha(0.75f));
    g.drawRoundedRectangle(headerRect, 10.0f, 1.4f);

    // Vector Logo Badge
    juce::Rectangle<float> logoRect(26.0f, 23.0f, 42.0f, 42.0f);
    juce::ColourGradient logoGrad(StageColors::accentPurple, logoRect.getX(), logoRect.getY(),
                                  StageColors::accentBlue, logoRect.getRight(), logoRect.getBottom(), false);
    g.setGradientFill(logoGrad);
    g.fillRoundedRectangle(logoRect, 10.0f);
    g.setColour(juce::Colours::white.withAlpha(0.9f));
    g.drawEllipse(logoRect.reduced(10.0f), 2.0f);
    g.fillEllipse(logoRect.getCentreX() - 3.0f, logoRect.getCentreY() - 3.0f, 6.0f, 6.0f);

    g.setFont(juce::Font(juce::FontOptions(18.5f, juce::Font::bold)));
    g.setColour(StageColors::accentBlue);
    g.drawText("AutoMix Stage Studio", 80, 20, 220, 22, juce::Justification::left);

    g.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::plain)));
    g.setColour(StageColors::textSecondary);
    juce::String sub = isMaster
        ? ("MASTER HUB  |  " + juce::String(connectedCount) + " Pistas Conectadas")
        : ("TRACK NODE  |  " + audioProcessor.getTrackName());
    g.drawText(sub, 80, 44, 240, 16, juce::Justification::left);

    // Left Main Panel
    juce::Rectangle<float> leftPanel(14.0f, 88.0f, 550.0f, 500.0f);
    g.setColour(StageColors::panelBg);
    g.fillRoundedRectangle(leftPanel, 10.0f);
    g.setColour(StageColors::borderBlue.withAlpha(0.55f));
    g.drawRoundedRectangle(leftPanel, 10.0f, 1.2f);

    g.setFont(juce::Font(juce::FontOptions(14.0f, juce::Font::bold)));
    g.setColour(StageColors::textPrimary);
    g.drawText(isMaster ? "Escenario General 2D (Todas las Pistas)" : "Escenario Estereo 2D",
               28, 98, 290, 20, juce::Justification::left);

    g.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::plain)));
    g.setColour(StageColors::textSecondary);
    g.drawText("Arrastra nodos para Pan y Reverb", 320, 99, 230, 18, juce::Justification::right);

    juce::Rectangle<float> meterBox(28.0f, 512.0f, 522.0f, 62.0f);
    g.setColour(StageColors::cardBg);
    g.fillRoundedRectangle(meterBox, 8.0f);
    g.setColour(StageColors::borderPurple.withAlpha(0.45f));
    g.drawRoundedRectangle(meterBox, 8.0f, 1.0f);

    // Right Main Panel (Channel Strip)
    juce::Rectangle<float> rightPanel(578.0f, 88.0f, 388.0f, 500.0f);
    g.setColour(StageColors::panelBg);
    g.fillRoundedRectangle(rightPanel, 10.0f);
    g.setColour(StageColors::borderPurple.withAlpha(0.65f));
    g.drawRoundedRectangle(rightPanel, 10.0f, 1.2f);

    juce::String stripTitle = "Channel Strip";
    if (isMaster)
    {
        StageNodeState sel;
        if (StageHub::getInstance().getNodeById(stageRadar.getSelectedNodeId(), sel))
            stripTitle = "Pista: " + sel.trackName;
    }

    g.setFont(juce::Font(juce::FontOptions(13.5f, juce::Font::bold)));
    g.setColour(StageColors::textPrimary);
    g.drawText(stripTitle, 594, 98, 210, 20, juce::Justification::left);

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

    drawSubCard({ 592.0f, 134.0f, 360.0f, 146.0f }, "POSICION & NIVEL");
    drawSubCard({ 592.0f, 292.0f, 360.0f, 146.0f }, "ECUALIZADOR 3 BANDAS");
    drawSubCard({ 592.0f, 450.0f, 360.0f, 124.0f }, "REFERENCIA RAPIDA");

    g.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::plain)));
    g.setColour(StageColors::textSecondary.withAlpha(0.75f));
    g.drawText("AutoMix Stage Studio v2.0 VST3  |  Master Hub + Track Nodes", 16, 598, 480, 20, juce::Justification::left);
    g.drawText("Doble clic en perilla para resetear", getWidth() - 280, 598, 264, 20, juce::Justification::right);
}

void AutoMixStageStudioAudioProcessorEditor::resized()
{
    // Top bar
    modeBox.setBounds(310, 28, 102, 30);

    prevPresetBtn.setBounds(418, 28, 24, 30);
    presetBox.setBounds(445, 28, 138, 30);
    nextPresetBtn.setBounds(586, 28, 24, 30);
    savePresetBtn.setBounds(614, 28, 44, 30);
    loadPresetBtn.setBounds(661, 28, 44, 30);

    styleBox.setBounds(712, 28, 104, 30);
    instrumentBox.setBounds(820, 28, 72, 30);
    autoButton.setBounds(896, 28, 62, 30);

    // Left: Stage Radar & Meters
    stageRadar.setBounds(28, 128, 522, 374);
    inputMeter.setBounds(40, 522, 242, 42);
    outputMeter.setBounds(298, 522, 242, 42);

    // Right: Channel Strip top buttons
    resetBtn.setBounds(818, 96, 64, 26);
    muteBtn.setBounds(888, 96, 64, 26);

    auto layoutKnob = [](juce::Slider& s, juce::Label& t, juce::Label& v, int x, int y)
    {
        s.setBounds(x + 14, y, 76, 76);
        t.setBounds(x, y + 76, 104, 16);
        v.setBounds(x, y + 93, 104, 16);
    };

    layoutKnob(panSlider,    panTitle,    panVal,    604, 162);
    layoutKnob(faderSlider,  faderTitle,  faderVal,  718, 162);
    layoutKnob(reverbSlider, reverbTitle, reverbVal, 832, 162);

    layoutKnob(eqLowSlider,  eqLowTitle,  eqLowVal,  604, 320);
    layoutKnob(eqMidSlider,  eqMidTitle,  eqMidVal,  718, 320);
    layoutKnob(eqHighSlider, eqHighTitle, eqHighVal, 832, 320);

    const int qx = 604;
    const int qy1 = 482;
    const int qy2 = 524;
    const int qw = 108;
    const int qh = 30;

    quickVozBtn.setBounds(qx,        qy1, qw, qh);
    quickSoloBtn.setBounds(qx + 114, qy1, qw, qh);
    quickRitmBtn.setBounds(qx + 228, qy1, qw, qh);

    quickBajoBtn.setBounds(qx,       qy2, qw, qh);
    quickKickBtn.setBounds(qx + 114, qy2, qw, qh);
    quickPercBtn.setBounds(qx + 228, qy2, qw, qh);
}
