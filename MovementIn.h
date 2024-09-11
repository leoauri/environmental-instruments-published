#pragma once

// Forward declare EnvironmentalInstrumentsAudioProcessor
class EnvironmentalInstrumentsAudioProcessor;

#include "JoyConBridge/src/JoyConBridge/JoyCon.h"
#include "JoyConBridge/src/JoyConBridge/protocol.h"
using JoyCon = joy_con_bridge::JoyCon;

#include <memory>
#include <thread>
#include <atomic>
#include <juce_core/juce_core.h>  // For juce::Thread and other utilities

class MovementIn {
public:
    MovementIn(EnvironmentalInstrumentsAudioProcessor&);
    ~MovementIn();

    void startPolling();
    void stopPolling();

private:
    void connectJoyCon();
    std::unique_ptr<JoyCon> leftJoyCon;
    std::unique_ptr<JoyCon> rightJoyCon;

    EnvironmentalInstrumentsAudioProcessor& processorRef;
    void logMessage(const juce::String& message);

    std::thread connectionThread;  // For JoyCon connection handling
    std::thread dataPollingThread; // For movement data polling

    void pollForJoyCons();  // Handle JoyCon connection
    void pollForMovementData();  // Handle real-time JoyCon data polling

    joy_con_bridge::protocol::SensorData leftJoyConData = {};
    joy_con_bridge::protocol::SensorData rightJoyConData = {};
    std::mutex dataMutex;

    std::atomic<bool> shouldStop{ false };
    juce::CriticalSection logLock;
};
