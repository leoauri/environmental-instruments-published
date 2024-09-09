#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
EnvironmentalInstrumentsAudioProcessorEditor::EnvironmentalInstrumentsAudioProcessorEditor (EnvironmentalInstrumentsAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    // Set the log callback to append messages to the TextEditor
    processorRef.setLogCallback([this](const juce::String& message) {
        logMessage(message);
    });

    processorRef.setLeftJoyConStatusCallback([this](bool isConnected) {
        juce::MessageManager::callAsync([this, isConnected]() {
            leftJCIndicator.setColour(juce::Label::backgroundColourId, isConnected ? juce::Colours::green : juce::Colours::red);
            repaint();
        });
    });

    processorRef.setRightJoyConStatusCallback([this](bool isConnected) {
        juce::MessageManager::callAsync([this, isConnected]() {
            rightJCIndicator.setColour(juce::Label::backgroundColourId, isConnected ? juce::Colours::green : juce::Colours::red);
            repaint();
        });
    });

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
}

EnvironmentalInstrumentsAudioProcessorEditor::~EnvironmentalInstrumentsAudioProcessorEditor()
{
}

//==============================================================================
void EnvironmentalInstrumentsAudioProcessorEditor::paint (juce::Graphics& g)
{
    // (Our component is opaque, so we must completely fill the background with a solid colour)
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));

    g.setColour (juce::Colours::white);
    g.setFont (15.0f);
}

void EnvironmentalInstrumentsAudioProcessorEditor::resized()
{
    logDisplay.setBounds(10, 40, getWidth() - 20, getHeight() - 50);
    leftJCIndicator.setBounds(10, 10, 20, 20);
    rightJCIndicator.setBounds(40, 10, 20, 20);

    logMessage("Build " __DATE__ " " __TIME__ " " CMAKE_BUILD_TYPE);
}

void EnvironmentalInstrumentsAudioProcessorEditor::logMessage(const juce::String& message)
{
    // Append the message to the TextEditor
    logDisplay.moveCaretToEnd();
    logDisplay.insertTextAtCaret(message + "\n");
}