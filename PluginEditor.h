#pragma once

#include "PluginProcessor.h"
#include "SpinningDial.h"

//==============================================================================
class EnvironmentalInstrumentsAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit EnvironmentalInstrumentsAudioProcessorEditor (EnvironmentalInstrumentsAudioProcessor&);
    ~EnvironmentalInstrumentsAudioProcessorEditor() override;

    //==============================================================================
    int16_t sumSensorData(SensorData sd);
    void applyState();
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    // This reference is provided as a quick way for your editor to
    // access the processor object that created it.
    EnvironmentalInstrumentsAudioProcessor& processorRef;
    juce::TextEditor logDisplay;
    juce::Label leftJCIndicator, rightJCIndicator;
    SpinningDial lMovementIndicator, rMovementIndicator;
    bool uiUpdatePending = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EnvironmentalInstrumentsAudioProcessorEditor)
};
