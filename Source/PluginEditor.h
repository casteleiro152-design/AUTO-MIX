#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "StageLookAndFeel.h"
#include <functional>

class StageRadarComponent : public juce::Component
{
public:
    explicit StageRadarComponent(AutoMixStageStudioAudioProcessor& proc);

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;

    uint64_t getSelectedNodeId() const noexcept { return selectedNodeId; }
    void setSelectedNodeId(uint64_t id) noexcept { selectedNodeId = id; repaint(); }

    std::function<void(uint64_t)> onSelectionChanged;

private:
    AutoMixStageStudioAudioProcessor& processor;
    uint64_t selectedNodeId = 0;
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
                   const juce::String& title, juce::Colour accent, double defaultVal,
                   double minV, double maxV, double stepV);
    void updateModeState(bool force = false);
    void syncRemoteControlsFromHub();
    void pushRemoteControlToHub();
    void updateKnobLabels();
    void applyQuickReference(int instrumentIndex);
    void refreshPresetBox();

    AutoMixStageStudioAudioProcessor& audioProcessor;
    StageLookAndFeel stageLAF;
    bool lastMasterMode = false;
    bool isSyncingUI = false;

    // Header controls
    juce::ComboBox modeBox;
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

    juce::TextButton quickVozBtn  { "Voz" };
    juce::TextButton quickSoloBtn { "Gtr Solo" };
    juce::TextButton quickRitmBtn { "Gtr Ritm" };
    juce::TextButton quickBajoBtn { "Bajo" };
    juce::TextButton quickKickBtn { "Kick" };
    juce::TextButton quickPercBtn { "Percusion" };

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<ComboAtt>  modeAtt, styleAtt, instrumentAtt;
    std::unique_ptr<SliderAtt> panAtt, faderAtt, reverbAtt;
    std::unique_ptr<SliderAtt> eqLowAtt, eqMidAtt, eqHighAtt;
    std::unique_ptr<ButtonAtt> muteAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AutoMixStageStudioAudioProcessorEditor)
};
