#pragma once

// Forward declare EnvironmentalInstrumentsAudioProcessor
class EnvironmentalInstrumentsAudioProcessor;

#include "JoyConBridge/src/JoyConBridge/JoyCon.h"
#include "JoyConBridge/src/JoyConBridge/protocol.h"
using JoyCon = joy_con_bridge::JoyCon;
using SensorData = joy_con_bridge::protocol::SensorData;

#include <memory>
#include <thread>
#include <atomic>
#include <utility>
#include <juce_core/juce_core.h>  // For juce::Thread and other utilities

class MovementIn {
public:
    MovementIn(EnvironmentalInstrumentsAudioProcessor&);
    ~MovementIn();

    void startPolling();
    void stopPolling();
    
    std::pair<SensorData, SensorData> getJoyConData();
    SensorData getLeftJoyConData();
    SensorData getRightJoyConData();

private:
    void connectJoyCon();
    std::unique_ptr<JoyCon> leftJoyCon;
    std::unique_ptr<JoyCon> rightJoyCon;

    EnvironmentalInstrumentsAudioProcessor& processorRef;

    std::thread connectionThread;  // For JoyCon connection handling
    std::thread dataPollingThread; // For movement data polling

    void pollForJoyCons();  // Handle JoyCon connection
    void pollForMovementData();  // Handle real-time JoyCon data polling

    SensorData leftJoyConData = {};
    SensorData rightJoyConData = {};
    std::mutex dataMutex;

    std::atomic<bool> shouldStop{ false };
};
