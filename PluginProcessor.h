#pragma once

#include "circular_buffer.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include "backend.h"
#include "JoyConBridge/src/JoyConBridge/protocol.h"
using SensorData = joy_con_bridge::protocol::SensorData;

#include <memory>
#include <semaphore>
#include <thread>

class MovementIn;
class EnvironmentalInstrumentsAudioProcessorEditor;
class SensorToAudio;

//==============================================================================
class EnvironmentalInstrumentsAudioProcessor final : public juce::AudioProcessor
{
public:
    //==============================================================================
    EnvironmentalInstrumentsAudioProcessor();
    ~EnvironmentalInstrumentsAudioProcessor() override;

    std::unique_ptr<Backend> backend;
    std::unique_ptr<MovementIn> movementIn;
    std::unique_ptr<SensorToAudio> sensorToAudio;

    void setEditor(EnvironmentalInstrumentsAudioProcessorEditor* editor);
    void destroyEditor();

    void logMessage(const juce::String& message);
    void updateJoyConConnectionStatus(const bool leftJC, const bool rightJC);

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

    struct UIState {
        bool lConnected = false;
        bool rConnected = false;
        juce::String logText;
    };
    UIState uiState;

private:
    EnvironmentalInstrumentsAudioProcessorEditor* pluginEditor = nullptr;

    juce::CriticalSection logLock;

    juce::AudioBuffer<float> sensorAudio;
    juce::AudioBuffer<float> modelAudio;

    std::vector<float*> inBuffersPts;
    std::vector<float*> outBuffersPts;
    int audioBufferNumSamples;
    int sizeModelWindow;
    int modelOutputChannels;
    bool runAudio;

    std::unique_ptr<circular_buffer<float>[]> outModelBuffer;

    std::binary_semaphore inputAvailableLock, outputAvailableLock;
    std::unique_ptr<std::thread> backendThread;
    void runBackend();
    bool shouldStopBackend;

    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EnvironmentalInstrumentsAudioProcessor)
};
