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

void EnvironmentalInstrumentsAudioProcessorEditor::applyState()
{
    if (uiUpdatePending) return;  // Skip if an update is already pending

    uiUpdatePending = true;  // Mark that an update is scheduled

    SafePointer<EnvironmentalInstrumentsAudioProcessorEditor> safeThis(this);

    // Do all this in async call to make thread deferential
    juce::MessageManager::callAsync([safeThis]() {
        if (safeThis != nullptr)  // Check if the editor still exists
        {
            // Set L and R connection indicators' colours
            safeThis->leftJCIndicator.setColour(
                juce::Label::backgroundColourId, 
                safeThis->processorRef.uiState.lConnected ? juce::Colours::green : juce::Colours::red
            );
            safeThis->rightJCIndicator.setColour(
                juce::Label::backgroundColourId, 
                safeThis->processorRef.uiState.rConnected ? juce::Colours::green : juce::Colours::red
            );
            // Set log display text
            safeThis->logDisplay.setText(safeThis->processorRef.uiState.logText);

            safeThis->uiUpdatePending = false;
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
    rightJCIndicator.setBounds(40, 10, 20, 20);
}