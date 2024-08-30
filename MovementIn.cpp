#include "MovementIn.h"
#include "PluginProcessor.h"

MovementIn::MovementIn() {}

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
    while (!shouldStop) {
        // TODO: Code to poll for JoyCon connections
        bool joyConConnected = false; // Replace with actual polling code
        if (joyConConnected) {
            logMessage("JoyCon connected!");
            // TODO: Handle the connection and start reading data
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(1000));  // Adjust as needed
    }
}

void MovementIn::logMessage(const juce::String& message) {
    juce::ScopedLock lock(logLock);
    // TODO: Use the audio processor's logging mechanism or pass this to the UI
}