#include "MovementIn.h"
#include "PluginProcessor.h"
#include "JoyConBridge/src/JoyConBridge/connect.h"

namespace connect = joy_con_bridge::connect;

MovementIn::MovementIn(EnvironmentalInstrumentsAudioProcessor& processor)
    : processorRef(processor) {}

MovementIn::~MovementIn() {
    stopPolling();
}

void MovementIn::startPolling() {
    shouldStop = false;
    connectionThread = std::thread([this] { pollForJoyCons(); });
    dataPollingThread = std::thread([this] { pollForMovementData(); });
}

void MovementIn::stopPolling() {
    shouldStop = true;
    if (connectionThread.joinable())
        connectionThread.join();
    if (dataPollingThread.joinable())
        dataPollingThread.join();
}

void MovementIn::pollForJoyCons() {
    logMessage("Polling for JoyCons...");
    while (!shouldStop) {
        connectJoyCon();

        std::this_thread::sleep_for(std::chrono::milliseconds(1000));  // Adjust as needed
    }
}

void MovementIn::connectJoyCon() {
    // Attempt to connect the left JoyCon if it's not already connected
    if (!leftJoyCon) {
        try {
            leftJoyCon = std::make_unique<JoyCon>(connect::getLeftJoyCon());
            if (processorRef.updateLeftJoyConStatus)
                processorRef.updateLeftJoyConStatus(true);  // Left JoyCon connected
        } catch (const std::exception& e) {
            leftJoyCon.reset();
            if (processorRef.updateLeftJoyConStatus)
                processorRef.updateLeftJoyConStatus(false);  // Left JoyCon failed to connect
        }
    }

    // Attempt to connect the right JoyCon if it's not already connected
    if (!rightJoyCon) {
        try {
            rightJoyCon = std::make_unique<JoyCon>(connect::getRightJoyCon());
            if (processorRef.updateRightJoyConStatus)
                processorRef.updateRightJoyConStatus(true);  // Right JoyCon connected
        } catch (const std::exception& e) {
            rightJoyCon.reset();
            if (processorRef.updateRightJoyConStatus)
                processorRef.updateRightJoyConStatus(false);  // Right JoyCon failed to connect
        }
    }
}

void MovementIn::pollForMovementData() {
    while (!shouldStop) {
        if (leftJoyCon) {
            // Tell JoyCon to poll
            leftJoyCon->poll();
            // Lock and update data
            std::lock_guard<std::mutex> lock(dataMutex);
            leftJoyConData = leftJoyCon->getRawSensorData();
        } 
        if (rightJoyCon) {
            // Tell JoyCon to poll
            rightJoyCon->poll();
            // Lock and update data
            std::lock_guard<std::mutex> lock(dataMutex);
            rightJoyConData = rightJoyCon->getRawSensorData();
        }

        juce::MessageManager::callAsync([this]() {
            // processorRef.showMovementData(leftJoyConData, rightJoyConData);
        });

        // TODO: test for timing instead of sleeping?
        std::this_thread::sleep_for(std::chrono::milliseconds(15));
    }
}

void MovementIn::logMessage(const juce::String& message) {
    juce::ScopedLock lock(logLock);
    // Use the audio processor's logging mechanism
    processorRef.logMessage(message);
}