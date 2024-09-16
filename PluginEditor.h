#pragma once

#include "PluginProcessor.h"
#include "SpinningDial.h"
#include "MovementDial.cpp"

//==============================================================================
class EnvironmentalInstrumentsAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit EnvironmentalInstrumentsAudioProcessorEditor (EnvironmentalInstrumentsAudioProcessor&);
    ~EnvironmentalInstrumentsAudioProcessorEditor() override;

    //==============================================================================

    void showJCConnectionStatus();
    void logMessage(const juce::String& message);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    // This reference is provided as a quick way for your editor to
    // access the processor object that created it.
    EnvironmentalInstrumentsAudioProcessor& processorRef;
    juce::TextEditor logDisplay;
    juce::Label leftJCIndicator, rightJCIndicator;
    MovementDial lMovementIndicator, rMovementIndicator;


    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EnvironmentalInstrumentsAudioProcessorEditor)
};
