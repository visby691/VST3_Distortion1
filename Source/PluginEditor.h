/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

// 任意のWebページを開くのを防止
struct SinglePageBrowser : juce::WebBrowserComponent {
    using WebBrowserComponent::WebBrowserComponent;

    bool pageAboutToLoad(const juce::String& newURL) override {
        // return newURL == juce::String("http://localhost:5173/") || newURL == getResourceProviderRoot();
        return true;
    }
};

//==============================================================================
/**
*/
class Distortion1AudioProcessorEditor  : public juce::AudioProcessorEditor, public juce::Timer
{
public:
    Distortion1AudioProcessorEditor (Distortion1AudioProcessor&);
    ~Distortion1AudioProcessorEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

    // オートメーション対応処理
    int getControlParameterIndex(juce::Component&) override {
        return controlParameterIndexReceiver.getControlParameterIndex();
    }

private:
    // This reference is provided as a quick way for your editor to
    // access the processor object that created it.
    Distortion1AudioProcessor& audioProcessor;

    juce::WebControlParameterIndexReceiver controlParameterIndexReceiver;

    juce::WebSliderRelay driveRelay{ "drive" };
    juce::WebComboBoxRelay oversamplingRelay{ "oversampling" };
    juce::WebComboBoxRelay clipModeRelay{ "clipMode" };
    juce::WebComboBoxRelay symmetricRelay{ "symmetricMode" };
    juce::WebSliderRelay mixRelay{ "mix" };
    juce::WebToggleButtonRelay bypassRelay{ "bypass" };

    // Webブラウザコンポーネントの定義
    SinglePageBrowser webComponent{
        juce::WebBrowserComponent::Options{}
        .withBackend(juce::WebBrowserComponent::Options::Backend::webview2)
        .withWinWebView2Options(
            juce::WebBrowserComponent::Options::WinWebView2{}
            .withUserDataFolder(juce::File::getSpecialLocation(
                juce::File::SpecialLocationType::tempDirectory)))
        .withOptionsFrom(driveRelay)
        .withOptionsFrom(oversamplingRelay)
        .withOptionsFrom(clipModeRelay)
        .withOptionsFrom(symmetricRelay)
        .withOptionsFrom(mixRelay)
        .withOptionsFrom(bypassRelay)
        .withOptionsFrom(controlParameterIndexReceiver)
        .withResourceProvider(
            [this](const auto& url) { return getResource(url); },
            juce::URL{"http://localhost:5173/"}.getOrigin()) };

    std::optional<juce::WebBrowserComponent::Resource> getResource(
        const juce::String& url);

    const char* getMimeForExtension(const juce::String& extension);

    // アタッチメント定義
    juce::WebSliderParameterAttachment driveAttachment{
        *audioProcessor.parameters.getParameter("drive"), driveRelay, nullptr };
    juce::WebComboBoxParameterAttachment oversamplingAttachment{
        *audioProcessor.parameters.getParameter("oversampling"), oversamplingRelay, nullptr };
    juce::WebComboBoxParameterAttachment clipModeAttachment{
        *audioProcessor.parameters.getParameter("clipMode"), clipModeRelay, nullptr };
    juce::WebComboBoxParameterAttachment symmetricAttachment{
        *audioProcessor.parameters.getParameter("symmetric"), symmetricRelay, nullptr };
    juce::WebSliderParameterAttachment mixAttachment{
        *audioProcessor.parameters.getParameter("mix"), mixRelay, nullptr };
    juce::WebToggleButtonParameterAttachment bypassAttachment{
        *audioProcessor.parameters.getParameter("bypass"), bypassRelay, nullptr };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Distortion1AudioProcessorEditor)
};
