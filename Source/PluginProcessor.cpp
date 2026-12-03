/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
Distortion1AudioProcessor::Distortion1AudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       )
#endif
{

    // oversamplerFloat = std::make_unique<juce::dsp::Oversampling<float>>(2, 1, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple);
    // oversamplerDouble = std::make_unique<juce::dsp::Oversampling<double>>(2, 1, juce::dsp::Oversampling<double>::filterHalfBandFIREquiripple);
    for (int i = 0; i < 3; ++i) {
        oversamplersFloat[i] = std::make_unique<juce::dsp::Oversampling<float>>(2, i + 1, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple);
        oversamplersDouble[i] = std::make_unique<juce::dsp::Oversampling<double>>(2, i + 1, juce::dsp::Oversampling<double>::filterHalfBandFIREquiripple);
    }

}

Distortion1AudioProcessor::~Distortion1AudioProcessor()
{
}

//==============================================================================
const juce::String Distortion1AudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool Distortion1AudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool Distortion1AudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool Distortion1AudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double Distortion1AudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int Distortion1AudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1, even if you're not really implementing programs.
}

int Distortion1AudioProcessor::getCurrentProgram()
{
    return 0;
}

void Distortion1AudioProcessor::setCurrentProgram (int index)
{
}

const juce::String Distortion1AudioProcessor::getProgramName (int index)
{
    return {};
}

void Distortion1AudioProcessor::changeProgramName (int index, const juce::String& newName)
{
}

//==============================================================================
void Distortion1AudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    // Use this method as the place to do any pre-playback
    // initialisation that you need..

    // oversamplerFloat->initProcessing(static_cast<size_t>(samplesPerBlock));
    // oversamplerDouble->initProcessing(static_cast<size_t>(samplesPerBlock));
    // oversamplerFloat->reset();
    // oversamplerDouble->reset();
    for (int i = 0; i < 3; ++i) {
        oversamplersFloat[i]->initProcessing(static_cast<size_t>(samplesPerBlock));
        oversamplersDouble[i]->initProcessing(static_cast<size_t>(samplesPerBlock));
        oversamplersFloat[i]->reset();
        oversamplersDouble[i]->reset();
    }

    driveSmoothed.reset(sampleRate, 0.01);
    driveSmoothed.setCurrentAndTargetValue(*drive);

    // oversamplingSmoothed.reset(sampleRate, 0.01);
    // oversamplingSmoothed.setCurrentAndTargetValue(*oversampling ? 0.0f : 1.0f);

    dryWetSmoothed.reset(sampleRate, 0.01);
    dryWetSmoothed.setCurrentAndTargetValue(*bypass ? 0.0f : (*mix * 0.01f));
    dryBufferFloat.setSize(getTotalNumOutputChannels(), samplesPerBlock, false, false, true);
    dryBufferDouble.setSize(getTotalNumOutputChannels(), samplesPerBlock, false, false, true);
}

void Distortion1AudioProcessor::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any
    // spare memory, etc.

    // oversamplerFloat->reset();
    // oversamplerDouble->reset();
    for (int i = 0; i < 3; ++i) {
        oversamplersFloat[i]->reset();
        oversamplersDouble[i]->reset();
    }
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool Distortion1AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    // This is the place where you check if the layout is supported.
    // In this template code we only support mono or stereo.
    // Some plugin hosts, such as certain GarageBand versions, will only
    // load plugins that support stereo bus layouts.
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    // This checks if the input layout matches the output layout
   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}
#endif

template <typename T>
inline void Distortion1AudioProcessor::processBlockImpl (juce::AudioBuffer<T>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    // In case we have more outputs than inputs, this code clears any output
    // channels that didn't contain input data, (because these aren't
    // guaranteed to be empty - they may contain garbage).
    // This is here to avoid people getting screaming feedback
    // when they first compile a plugin, but obviously you don't need to keep
    // this code if your algorithm always overwrites all the output channels.
    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    updateParameters();

    // auto* leftAudioBuff = buffer.getWritePointer(0);
    // auto* rightAudioBuff = buffer.getWritePointer(1);
    // auto buffLength = buffer.getNumSamples();
    // bool softclipIsTrue = (*clipmode == 0);
    // bool symmetricIsTrue = (*symmetric == 0);

    // for (int samplesIdx = 0; samplesIdx < buffLength; samplesIdx++) {
        // 1. Get the Smoothed Drive Value.
        // auto driveValue = driveSmoothed.getNextValue();

        // 2. L Channnel's Processing: Multiply Input and Drive, and pass tanh function.
        // auto leftInput = leftAudioBuff[samplesIdx] * driveValue;
        // if not (symmetricIsTrue)
            // leftInput += 0.2;
        // if (softclipIsTrue) {
            // leftAudioBuff[samplesIdx] = std::tanh(leftInput);
        // } else {
            // leftAudioBuff[samplesIdx] = juce::jlimit<T>(T(-1), T(1), leftInput);
        // }
        // if not (symmetricIsTrue)
            // leftInput -= 0.2;
        
        // 3. R Channel's Processing: The Same of L Channel's.
        // auto rightInput = rightAudioBuff[samplesIdx] * driveValue;
        // if not (symmetricIsTrue)
            // rightInput += 0.2;
        // if (softclipIsTrue) {
            // rightAudioBuff[samplesIdx] = std::tanh(rightInput);
        // }
        // else {
            // rightAudioBuff[samplesIdx] = juce::jlimit<T>(T(-1), T(1), rightInput);
        // }
        // if not (symmetricIsTrue)
            // rightInput -= 0.2;
    // }

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    // バイパス用のバッファに処理前の音をコピー
    auto& dryBuffer = [&]() -> juce::AudioBuffer<T>&{
        if constexpr (std::is_same_v<T, float>) return dryBufferFloat;
        else return dryBufferDouble;
        }();
    dryBuffer.setSize(numChannels, numSamples, false, false, true);
    for (int ch = 0; ch < numChannels; ++ch)
        dryBuffer.copyFrom(ch, 0, buffer, ch, 0, numSamples);

    // 1. パラメータの取得
    if (numSamples > 1)
        driveSmoothed.skip(numSamples - 1);
    auto driveValue = static_cast<T>(driveSmoothed.getNextValue());
    int osIndex = static_cast<int>(*oversampling); // 0: OFF, 1: x2, 2: x4, 3: x8
    bool isSoftClip = (*clipMode == 0); // 0がsoftとする
    bool isAsymmetric = (*symmetric == 1); // 1がasymmetricとする

    // 2. AudioBuffer を dsp::AudioBlock に変換（JUCE DSPの標準フォーマット）
    juce::dsp::AudioBlock<T> audioBlock(buffer);

    // 3. 処理のルーティング
    if (osIndex > 0)
    {
        juce::dsp::AudioBlock<T> upsampledBlock;
        int arrayIndex = osIndex - 1;

        // 型 T に応じて使うオーバーサンプラーを切り替える
        if constexpr (std::is_same_v<T, float>)
        {
            upsampledBlock = oversamplersFloat[arrayIndex]->processSamplesUp(audioBlock);
            processDistortion(upsampledBlock, driveValue, isSoftClip, isAsymmetric);
            oversamplersFloat[arrayIndex]->processSamplesDown(audioBlock);
        }
        else
        {
            upsampledBlock = oversamplersDouble[arrayIndex]->processSamplesUp(audioBlock);
            processDistortion(upsampledBlock, driveValue, isSoftClip, isAsymmetric);
            oversamplersDouble[arrayIndex]->processSamplesDown(audioBlock);
        }
    }
    else
    {
        // オーバーサンプリングOFFならそのまま渡す
        processDistortion(audioBlock, driveValue, isSoftClip, isAsymmetric);
    }

    // 4. Bypass用のdry/wetクロスフェード
    for (int i = 0; i < numSamples; ++i)
    {
        const T wetGain = static_cast<T>(dryWetSmoothed.getNextValue());
        const T dryGain = T(1.0) - wetGain;

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto* wetData = buffer.getWritePointer(ch);
            const auto* dryData = dryBuffer.getReadPointer(ch);
            wetData[i] = wetData[i] * wetGain + dryData[i] * dryGain;
        }
    }

    // 5. 最終的なLチャンネルの波形を記録する
    auto* leftChannel = buffer.getReadPointer(0);
    int writePos = scopeWritePosition.load();

    for (int i = 0; i < numSamples; ++i)
    {
        scopeData[writePos] = static_cast<float>(leftChannel[i]);
        writePos = (writePos + 1) % scopeSize;
    }
    scopeWritePosition.store(writePos);
}

template <typename T>
void Distortion1AudioProcessor::processDistortion(juce::dsp::AudioBlock<T>& block, T driveValue, bool isSoftClip, bool isAsymmetric)
{
    auto numChannels = block.getNumChannels();
    auto numSamples = block.getNumSamples();

    // bias値を定義
    T bias = isAsymmetric ? T(0.2) : T(0.0);

    for (size_t channel = 0; channel < numChannels; ++channel)
    {
        auto* channelData = block.getChannelPointer(channel);

        // Lチャンネルを処理する時だけ, 現在の書込位置を取得
        // int writePos = 0;
        // if (channel == 0) {
            // writePos = scopeWritePosition.load();
        // }

        for (size_t sample = 0; sample < numSamples; ++sample)
        {
            // 1. 入力にDriveを掛ける
            T input = channelData[sample] * driveValue;

            // 2. biasを足す
            input += bias;

            // 3. 歪み処理
            if (isSoftClip) {
                channelData[sample] = std::tanh(input) - std::tanh(bias);
            } else {
                channelData[sample] = juce::jlimit<T>(T(-1), T(1), input) - bias;
            }

            // オートゲイン設定
            channelData[sample] *= (T(1.0) / std::sqrt(driveValue));

            // 処理後のLチャンネルの波形をバッファに記録
            // if (channel == 0) {
                // scopeData[writePos] = static_cast<float>(channelData[sample]);
                // writePos = (writePos + 1) % scopeSize;
            // }
        }

        // if (channel == 0) {
            // scopeWritePosition.store(writePos);
        // }
    }

}

//==============================================================================
bool Distortion1AudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* Distortion1AudioProcessor::createEditor()
{
    return new Distortion1AudioProcessorEditor (*this);
}

//==============================================================================
void Distortion1AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // You should use this method to store your parameters in the memory block.
    // You could do that either as raw data, or use the XML or ValueTree classes
    // as intermediaries to make it easy to save and load complex data.

    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void Distortion1AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // You should use this method to restore your parameters from this memory block,
    // whose contents will have been created by the getStateInformation() call.

    std::unique_ptr<juce::XmlElement> xmlState(
        getXmlFromBinary(data, sizeInBytes));
    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName(parameters.state.getType()))
            parameters.replaceState(juce::ValueTree::fromXml(*xmlState));
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Distortion1AudioProcessor();
}
