#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "backend.h"

#include <memory>

class MovementIn;

//==============================================================================
class EnvironmentalInstrumentsAudioProcessor final : public juce::AudioProcessor
{
public:
    //==============================================================================
    EnvironmentalInstrumentsAudioProcessor();
    ~EnvironmentalInstrumentsAudioProcessor() override;

    std::unique_ptr<Backend> backend;

    using LogCallback = std::function<void(const juce::String&)>;
    void setLogCallback(LogCallback callback);
    void logMessage(const juce::String& message);

    // Method to flush the message buffer
    void flushLogBuffer();

    void setLeftJoyConStatusCallback(std::function<void(bool)> callback);
    void setRightJoyConStatusCallback(std::function<void(bool)> callback);
    std::function<void(bool)> updateLeftJoyConStatus;
    std::function<void(bool)> updateRightJoyConStatus;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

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

private:
    LogCallback logCallback;
    std::deque<juce::String> logBuffer;  // Buffer to store log messages
    bool isEditorReady = false;  // Flag to check if the editor is ready
    std::unique_ptr<MovementIn> movementIn;

    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EnvironmentalInstrumentsAudioProcessor)
};
