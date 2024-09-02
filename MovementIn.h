#pragma once

#include "JoyConBridge/src/JoyConBridge/JoyCon.h"
using JoyCon = joy_con_bridge::JoyCon;

#include <memory>
#include <thread>
#include <atomic>
#include <juce_core/juce_core.h>  // For juce::Thread and other utilities

class MovementIn {
public:
    MovementIn();
    ~MovementIn();

    void startPolling();
    void stopPolling();

private:
    void pollForJoyCons();
    void connectJoyCon();
    std::unique_ptr<JoyCon> leftJoyCon;
    std::unique_ptr<JoyCon> rightJoyCon;

    void logMessage(const juce::String& message);

    std::thread pollingThread;
    std::atomic<bool> shouldStop{ false };
    juce::CriticalSection logLock;
};
