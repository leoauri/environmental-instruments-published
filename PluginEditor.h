#pragma once

#include "PluginProcessor.h"

//==============================================================================
class EnvironmentalInstrumentsAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit EnvironmentalInstrumentsAudioProcessorEditor (EnvironmentalInstrumentsAudioProcessor&);
    ~EnvironmentalInstrumentsAudioProcessorEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;
    
    void logMessage(const juce::String& message);

private:
    // This reference is provided as a quick way for your editor to
    // access the processor object that created it.
    EnvironmentalInstrumentsAudioProcessor& processorRef;
    juce::TextEditor logDisplay;
    juce::Label leftJCIndicator, rightJCIndicator;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EnvironmentalInstrumentsAudioProcessorEditor)
};
