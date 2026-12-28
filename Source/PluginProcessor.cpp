#include "PluginProcessor.h"
#include "PluginEditor.h"

AutoMixStageStudioAudioProcessor::AutoMixStageStudioAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout()),
      presetManager(apvts)
{
}

juce::AudioProcessorValueTreeState::ParameterLayout AutoMixStageStudioAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("pan", 1), "Panorama",
        juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("fader", 1), "Fader",
        juce::NormalisableRange<float>(-24.0f, 12.0f, 0.1f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("reverb", 1), "Reverb",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 20.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("eqLow", 1), "Bajos 150Hz",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("eqMid", 1), "Medios 1.2k",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("eqHigh", 1), "Agudos 6k",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("mute", 1), "Mute", false));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("style", 1), "Estilo",
        juce::StringArray{ "Rock Latino", "Pop Moderno", "Metal / Hard Rock", "Balada / Acustico", "Electronica / Synth" }, 0));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("instrument", 1), "Instrumento",
        juce::StringArray{ "Voz Principal", "Coros / Harmonies", "Guitarra Solo", "Guitarra Ritmica",
                           "Bajo Electrico", "Bateria Kick", "Bateria Snare", "Percusion",
                           "Teclado / Piano", "Strings / Pad" }, 0));

    return { params.begin(), params.end() };
}

void AutoMixStageStudioAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(samplesPerBlock);
    spec.numChannels = static_cast<juce::uint32>(getTotalNumOutputChannels());
    stageEngine.prepare(spec);
}

void AutoMixStageStudioAudioProcessor::releaseResources()
{
    stageEngine.reset();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool AutoMixStageStudioAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;

    return true;
}
#endif

void AutoMixStageStudioAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    const float pan    = apvts.getRawParameterValue("pan")->load();
    const float fader  = apvts.getRawParameterValue("fader")->load();
    const float reverb = apvts.getRawParameterValue("reverb")->load();
    const float eqLow  = apvts.getRawParameterValue("eqLow")->load();
    const float eqMid  = apvts.getRawParameterValue("eqMid")->load();
    const float eqHigh = apvts.getRawParameterValue("eqHigh")->load();
    const bool  mute   = apvts.getRawParameterValue("mute")->load() > 0.5f;

    stageEngine.updateParameters(pan, fader, reverb, eqLow, eqMid, eqHigh, mute);
    stageEngine.process(buffer);
}

juce::AudioProcessorEditor* AutoMixStageStudioAudioProcessor::createEditor()
{
    return new AutoMixStageStudioAudioProcessorEditor(*this);
}

void AutoMixStageStudioAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
        copyXmlToBinary(*xml, destData);
}

void AutoMixStageStudioAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
    {
        if (xml->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xml));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AutoMixStageStudioAudioProcessor();
}
