#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "StageLookAndFeel.h"

class StageRadarComponent : public juce::Component
{
public:
    explicit StageRadarComponent(juce::AudioProcessorValueTreeState& apvtsRef);

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;

private:
    juce::AudioProcessorValueTreeState& apvts;
    bool isDragging = false;

    void updateFromMouse(juce::Point<float> pos);
    juce::Point<float> stageToScreen(float panPercent, float reverbPercent) const;
};

class StereoLedMeter : public juce::Component
{
public:
    StereoLedMeter(const juce::String& titleText, const juce::String& badgeText);

    void setLevels(float leftPeak, float rightPeak);
    void paint(juce::Graphics& g) override;

private:
    juce::String title;
    juce::String badge;
    float levelL = 0.0f;
    float levelR = 0.0f;
};

class AutoMixStageStudioAudioProcessorEditor : public juce::AudioProcessorEditor,
                                               private juce::Timer
{
public:
    explicit AutoMixStageStudioAudioProcessorEditor(AutoMixStageStudioAudioProcessor&);
    ~AutoMixStageStudioAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setupKnob(juce::Slider& slider, juce::Label& titleLbl, juce::Label& valueLbl,
                   const juce::String& title, juce::Colour accent, double defaultVal);
    void updateKnobLabels();
    void applyQuickReference(int instrumentIndex);
    void refreshPresetBox();

    AutoMixStageStudioAudioProcessor& audioProcessor;
    StageLookAndFeel stageLAF;

    // Header controls
    juce::ComboBox styleBox;
    juce::ComboBox instrumentBox;
    juce::TextButton autoButton { "AUTO" };

    // Preset bar
    juce::TextButton prevPresetBtn { "<" };
    juce::ComboBox presetBox;
    juce::TextButton nextPresetBtn { ">" };
    juce::TextButton savePresetBtn { "SAVE" };
    juce::TextButton loadPresetBtn { "LOAD" };

    // Left: 2D Stage & Meters
    StageRadarComponent stageRadar;
    StereoLedMeter inputMeter  { "ENTRADA L/R", "IN" };
    StereoLedMeter outputMeter { "SALIDA STAGE L/R", "OUT" };

    // Right: Channel Strip
    juce::TextButton resetBtn { "RESET" };
    juce::TextButton muteBtn  { "MUTE" };

    juce::Slider panSlider, faderSlider, reverbSlider;
    juce::Label  panTitle, faderTitle, reverbTitle;
    juce::Label  panVal, faderVal, reverbVal;

    juce::Slider eqLowSlider, eqMidSlider, eqHighSlider;
    juce::Label  eqLowTitle, eqMidTitle, eqHighTitle;
    juce::Label  eqLowVal, eqMidVal, eqHighVal;

    // Quick Reference buttons (6)
    juce::TextButton quickVozBtn  { "Voz" };
    juce::TextButton quickSoloBtn { "Gtr Solo" };
    juce::TextButton quickRitmBtn { "Gtr Ritm" };
    juce::TextButton quickBajoBtn { "Bajo" };
    juce::TextButton quickKickBtn { "Kick" };
    juce::TextButton quickPercBtn { "Percusion" };

    // Attachments
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<SliderAtt> panAtt, faderAtt, reverbAtt;
    std::unique_ptr<SliderAtt> eqLowAtt, eqMidAtt, eqHighAtt;
    std::unique_ptr<ButtonAtt> muteAtt;
    std::unique_ptr<ComboAtt>  styleAtt, instrumentAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AutoMixStageStudioAudioProcessorEditor)
};
