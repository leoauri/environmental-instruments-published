#include <numeric>

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
EnvironmentalInstrumentsAudioProcessorEditor::EnvironmentalInstrumentsAudioProcessorEditor (EnvironmentalInstrumentsAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    // Set properties of the TextEditor
    logDisplay.setMultiLine(true);          // Allow multiple lines
    logDisplay.setReadOnly(true);           // Make it read-only so users cannot edit the log
    logDisplay.setScrollbarsShown(true);    // Show scrollbars if needed
    logDisplay.setCaretVisible(false);      // Hide the caret since it's read-only
    logDisplay.setPopupMenuEnabled(false);  // Disable the context menu

    addAndMakeVisible(logDisplay);  // Add the TextEditor to the component hierarchy

    leftJCIndicator.setText("L", juce::dontSendNotification);
    leftJCIndicator.setColour(juce::Label::backgroundColourId, juce::Colours::red);  // Initial disconnected state
    leftJCIndicator.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(leftJCIndicator);

    rightJCIndicator.setText("R", juce::dontSendNotification);
    rightJCIndicator.setColour(juce::Label::backgroundColourId, juce::Colours::red);  // Initial disconnected state
    rightJCIndicator.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(rightJCIndicator);

    addAndMakeVisible(lMovementIndicator);
    addAndMakeVisible(rMovementIndicator);

    // Make sure that before the constructor has finished, you've set the
    // editor's size to whatever you need it to be.
    setSize (400, 300);

    // Tell the Processor that I exist
    processorRef.setEditor(this);
}

EnvironmentalInstrumentsAudioProcessorEditor::~EnvironmentalInstrumentsAudioProcessorEditor()
{
    processorRef.destroyEditor();
}

int16_t EnvironmentalInstrumentsAudioProcessorEditor::sumSensorData(SensorData sd)
{
    int16_t* start = &sd.accelerometer[0];
    int16_t* end = start + 6;
    return std::accumulate(start, end, int16_t(0));
}

void EnvironmentalInstrumentsAudioProcessorEditor::applyState()
{
    if (uiUpdatePending) return;  // Skip if an update is already pending

    uiUpdatePending = true;  // Mark that an update is scheduled

    SafePointer<EnvironmentalInstrumentsAudioProcessorEditor> safeThis(this);

    // Do all this in async call to make thread deferential
    juce::MessageManager::callAsync([safeThis]() {
        if (safeThis != nullptr)  // Check if the editor still exists
        {
            auto& e = *safeThis;
            // Set L and R connection indicators' colours
            e.leftJCIndicator.setColour(
                juce::Label::backgroundColourId, 
                e.processorRef.uiState.lConnected ? juce::Colours::green : juce::Colours::red
            );
            e.rightJCIndicator.setColour(
                juce::Label::backgroundColourId, 
                e.processorRef.uiState.rConnected ? juce::Colours::green : juce::Colours::red
            );
            // Set L and R movement indicators
            auto lAngle = static_cast<float>(e.sumSensorData(e.processorRef.uiState.lMovement)) / 8000.0f;
            e.lMovementIndicator.setAngle(lAngle);
            auto rAngle = static_cast<float>(e.sumSensorData(e.processorRef.uiState.rMovement)) / 8000.0f;
            e.rMovementIndicator.setAngle(rAngle);

            // Set log display text
            e.logDisplay.setText(e.processorRef.uiState.logText);

            e.uiUpdatePending = false;
        }
    });
}

//==============================================================================
void EnvironmentalInstrumentsAudioProcessorEditor::paint (juce::Graphics& g)
{
    // (Our component is opaque, so we must completely fill the background with a solid colour)
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));

    g.setColour (juce::Colours::white);
    g.setFont (15.0f);

    applyState();
}

void EnvironmentalInstrumentsAudioProcessorEditor::resized()
{
    logDisplay.setBounds(10, 40, getWidth() - 20, getHeight() - 50);
    leftJCIndicator.setBounds(10, 10, 20, 20);
    lMovementIndicator.setBounds(40, 10, 20, 20);

    rightJCIndicator.setBounds(getWidth() - 30, 10, 20, 20);
    rMovementIndicator.setBounds(getWidth() - 60, 10, 20, 20);
}