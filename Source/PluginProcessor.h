/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <array>

//==============================================================================
/**
*/
class Distortion1AudioProcessor  : public juce::AudioProcessor
{
public:
    //==============================================================================
    Distortion1AudioProcessor();
    ~Distortion1AudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    template <typename T>
    void processBlockImpl(juce::AudioBuffer<T>& buffer, juce::MidiBuffer& midiMessages);
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override {
        processBlockImpl(buffer, midiMessages);
    };
    void processBlock(juce::AudioBuffer<double>& buffer, juce::MidiBuffer& midiMessages) override {
        processBlockImpl(buffer, midiMessages);
    };

    bool supportsDoublePrecisionProcessing() const override { return true; }

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState parameters{
        *this,
        nullptr,
        juce::Identifier("PARAMETERS"),
        {
            std::make_unique<juce::AudioParameterFloat>("drive", "drive", juce::NormalisableRange<float>(1.0f, 50.0f, 0.1f, 0.3f), 1.0f),
            std::make_unique<juce::AudioParameterChoice>("clipMode", "clipMode", juce::StringArray("soft", "hard"), 0),
            std::make_unique<juce::AudioParameterChoice>("symmetric", "symmetric", juce::StringArray("symmetric", "asymmetric"), 0),
            std::make_unique<juce::AudioParameterChoice>("oversampling", "oversampling", juce::StringArray("OFF", "x2", "x4", "x8"), 0),
            std::make_unique<juce::AudioParameterFloat>("mix", "mix", juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f),100.0f),
            std::make_unique<juce::AudioParameterBool>("bypass", "bypass", false),
        }
    };

    juce::AudioProcessorParameter* getBypassParameter() const {
        return parameters.getParameter("bypass");
    }

    // 描画用の波形データを一時保存するリングバッファ
    static constexpr int scopeSize = 2048;
    std::array<float, scopeSize> scopeData{ 0.0f };
    std::atomic<int> scopeWritePosition{ 0 }; // スレッド間で安全にやり取りするための変数

private:
    std::atomic<float>* drive = parameters.getRawParameterValue("drive");
    std::atomic<float>* clipMode = parameters.getRawParameterValue("clipMode");
    std::atomic<float>* symmetric = parameters.getRawParameterValue("symmetric");
    std::atomic<float>* oversampling = parameters.getRawParameterValue("oversampling");
    std::atomic<float>* mix = parameters.getRawParameterValue("mix");
    std::atomic<float>* bypass = parameters.getRawParameterValue("bypass");

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> driveSmoothed;
    // juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> oversamplingSmoothed;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> dryWetSmoothed;

    void updateParameters() {
        driveSmoothed.setTargetValue(*drive);
        // oversamplingSmoothed.setTargetValue(*oversampling ? 0.0f : 1.0f);
        dryWetSmoothed.setTargetValue(*bypass ? 0.0f : (*mix * 0.01f));
    };

    template <typename T>
    void processDistortion(juce::dsp::AudioBlock<T>& block, T driveValue, bool isSoftClip, bool isAsymmetric);

    std::array<std::unique_ptr<juce::dsp::Oversampling<float>>, 3> oversamplersFloat;
    std::array<std::unique_ptr<juce::dsp::Oversampling<double>>, 3> oversamplersDouble;
    juce::AudioBuffer<float> dryBufferFloat;
    juce::AudioBuffer<double> dryBufferDouble;

    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Distortion1AudioProcessor)
};
