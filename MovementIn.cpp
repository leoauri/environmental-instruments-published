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
    pollingThread = std::thread([this] { pollForJoyCons(); });
}

void MovementIn::stopPolling() {
    shouldStop = true;
    if (pollingThread.joinable())
        pollingThread.join();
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
            logMessage("Left JoyCon connected!");
        } catch (const std::exception& e) {
            leftJoyCon.reset();  // Reset the pointer if connection failed
            logMessage("Failed to connect Left JoyCon: " + std::string(e.what()));
        }
    }

    // Attempt to connect the right JoyCon if it's not already connected
    if (!rightJoyCon) {
        try {
            rightJoyCon = std::make_unique<JoyCon>(connect::getRightJoyCon());
            logMessage("Right JoyCon connected!");
        } catch (const std::exception& e) {
            rightJoyCon.reset();  // Reset the pointer if connection failed
            logMessage("Failed to connect Right JoyCon: " + std::string(e.what()));
        }
    }
}

void MovementIn::logMessage(const juce::String& message) {
    juce::ScopedLock lock(logLock);
    // Use the audio processor's logging mechanism
    processorRef.logMessage(message);
}