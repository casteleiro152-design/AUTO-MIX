#pragma once

#include <JuceHeader.h>
#include <atomic>

class StageEngine
{
public:
    StageEngine() = default;

    void prepare(const juce::dsp::ProcessSpec& spec);
    void reset();

    void updateParameters(float panPercent,
                          float faderDb,
                          float reverbPercent,
                          float eqLowDb,
                          float eqMidDb,
                          float eqHighDb,
                          bool isMuted);

    void process(juce::AudioBuffer<float>& buffer);

    float getInputPeakL() const noexcept  { return inputPeakL.load(std::memory_order_relaxed); }
    float getInputPeakR() const noexcept  { return inputPeakR.load(std::memory_order_relaxed); }
    float getOutputPeakL() const noexcept { return outputPeakL.load(std::memory_order_relaxed); }
    float getOutputPeakR() const noexcept { return outputPeakR.load(std::memory_order_relaxed); }

private:
    double currentSampleRate = 44100.0;
    bool prepared = false;

    // 3-Band Stereo IIR EQ (150 Hz Low Shelf, 1.2 kHz Peak, 6.0 kHz High Shelf)
    juce::dsp::IIR::Filter<float> lowShelfL, lowShelfR;
    juce::dsp::IIR::Filter<float> midPeakL, midPeakR;
    juce::dsp::IIR::Filter<float> highShelfL, highShelfR;

    float lastLowDb  = -999.0f;
    float lastMidDb  = -999.0f;
    float lastHighDb = -999.0f;

    // Reverb for 2D stage depth
    juce::dsp::Reverb reverb;
    juce::dsp::Reverb::Parameters reverbParams;
    juce::AudioBuffer<float> wetBuffer;

    // Smoothed controls to avoid zipper noise
    juce::SmoothedValue<float> panSmoothed;
    juce::SmoothedValue<float> gainSmoothed;
    juce::SmoothedValue<float> reverbMixSmoothed;

    // Lock-free peak meters
    std::atomic<float> inputPeakL  { 0.0f };
    std::atomic<float> inputPeakR  { 0.0f };
    std::atomic<float> outputPeakL { 0.0f };
    std::atomic<float> outputPeakR { 0.0f };
};
