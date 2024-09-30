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
    processorRef.logMessage("Polling for JoyCons...");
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
        } catch (const std::exception& e) {
            leftJoyCon.reset();
        }
    }

    // Attempt to connect the right JoyCon if it's not already connected
    if (!rightJoyCon) {
        try {
            rightJoyCon = std::make_unique<JoyCon>(connect::getRightJoyCon());
        } catch (const std::exception& e) {
            rightJoyCon.reset();
        }
    }

    // Update JoyCon connection status
    processorRef.updateJoyConConnectionStatus(static_cast<bool>(leftJoyCon), static_cast<bool>(rightJoyCon));
}

void MovementIn::pollForMovementData() {
    const auto pollingInterval = std::chrono::milliseconds(15);
    auto nextTime = std::chrono::steady_clock::now();

    while (!shouldStop) {
        if (leftJoyCon) {
            try {
                // Tell JoyCon to poll
                leftJoyCon->poll();
                // Lock and update data
                std::lock_guard<std::mutex> lock(dataMutex);
                leftJoyConData = leftJoyCon->getRawSensorData();
            }
            catch (const std::exception& e) {
                leftJoyCon.reset();
            }
        } 
        if (rightJoyCon) {
            try {
                // Tell JoyCon to poll
                rightJoyCon->poll();
                // Lock and update data
                std::lock_guard<std::mutex> lock(dataMutex);
                rightJoyConData = rightJoyCon->getRawSensorData();
            }
            catch (const std::exception& e) {
                rightJoyCon.reset();
            }
        }

        // wait until next polling time
        while (nextTime <= std::chrono::steady_clock::now())
            nextTime += pollingInterval;
        std::this_thread::sleep_until(nextTime);
    }
}

std::pair<SensorData, SensorData> MovementIn::getJoyConData() {
    std::lock_guard<std::mutex> lock(dataMutex);
    return std::make_pair(leftJoyConData, rightJoyConData);
}

SensorData MovementIn::getLeftJoyConData() {
    std::lock_guard<std::mutex> lock(dataMutex);
    return leftJoyConData;
}

SensorData MovementIn::getRightJoyConData() {
    std::lock_guard<std::mutex> lock(dataMutex);
    return rightJoyConData;
}