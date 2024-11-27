#include "MovementIn.h"
#include "PluginProcessor.h"
#include "JoyConBridge/src/JoyConBridge/connect.h"
#include "Logger.h"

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
    auto logger = Logger::getLogger();
    static auto spid = Logger::createSignpost();
    os_signpost_interval_begin(logger, spid, "MovementIn stop polling", "");
    shouldStop = true;
    signpost.notify_one();
    if (connectionThread.joinable())
        connectionThread.join();
    if (dataPollingThread.joinable())
        dataPollingThread.join();
    os_signpost_interval_end(logger, spid, "MovementIn stop polling", "");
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
    {
        std::lock_guard<std::mutex> lock(leftJoyConLock);
        if (!leftJoyCon) {
            try {
                leftJoyCon = std::make_unique<JoyCon>(connect::getLeftJoyCon());
            } catch (const std::exception& e) {
                leftJoyCon.reset();
            }
        }
    }

    // Attempt to connect the right JoyCon if it's not already connected
    {
        std::lock_guard<std::mutex> lock(rightJoyConLock);
        if (!rightJoyCon) {
            try {
                rightJoyCon = std::make_unique<JoyCon>(connect::getRightJoyCon());
            } catch (const std::exception& e) {
                rightJoyCon.reset();
            }
        }
    }

    // Update JoyCon connection status
    processorRef.updateJoyConConnectionStatus(static_cast<bool>(leftJoyCon), static_cast<bool>(rightJoyCon));
}

// TODO: poll L and R in seperate threads
void MovementIn::pollForMovementData() {
    auto logger = Logger::getLogger();
    static auto spid = Logger::createSignpost();

    const auto pollingInterval = std::chrono::milliseconds(15);
    auto nextTime = std::chrono::steady_clock::now();

    while (!shouldStop) {
        {
            std::lock_guard<std::mutex> lock(leftJoyConLock);
            if (leftJoyCon) {
                try {
                    // Tell JoyCon to poll
                    leftJoyCon->poll();
                    // Lock and update data
                    std::lock_guard<std::mutex> dataLock(dataMutex);
                    leftJoyConData = leftJoyCon->getRawSensorData();
                    leftJoyConButtons = leftJoyCon->getButtonsState();

                    // signpost mute button presses
                    static bool mutePressed = false;
                    if (!mutePressed && leftJoyConButtons.zl)
                        os_signpost_event_emit(logger, spid, "Mute button depressed", "");
                    mutePressed = leftJoyConButtons.zl;

                    processMuteButton(leftJoyConButtons.zl);
                }
                catch (const std::exception& e) {
                    leftJoyCon.reset();
                }
            } 
        }
        {
            std::lock_guard<std::mutex> lock(rightJoyConLock);
            if (rightJoyCon) {
                try {
                    // Tell JoyCon to poll
                    rightJoyCon->poll();
                    // Lock and update data
                    std::lock_guard<std::mutex> dataLock(dataMutex);
                    rightJoyConData = rightJoyCon->getRawSensorData();
                    rightJoyConButtons = rightJoyCon->getButtonsState();
                }
                catch (const std::exception& e) {
                    rightJoyCon.reset();
                }
            }
        }

        // wait until next polling time
        while (nextTime <= std::chrono::steady_clock::now())
            nextTime += pollingInterval;
        std::this_thread::sleep_until(nextTime);
    }
}

SensorDataFloat MovementIn::calibrateSensorData(const SensorData& data, const Calib& calib)
{
    SensorDataFloat result;

    // Apply calibration for accelerometer
    result.accelerometer[0] = (data.accelerometer[0] - calib.accel.x.offset) * calib.accel.x.coeff;
    result.accelerometer[1] = (data.accelerometer[1] - calib.accel.y.offset) * calib.accel.y.coeff;
    result.accelerometer[2] = (data.accelerometer[2] - calib.accel.z.offset) * calib.accel.z.coeff;

    // Apply calibration for gyroscope
    result.gyroscope[0] = (data.gyroscope[0] - calib.gyro.x.offset) * calib.gyro.x.coeff;
    result.gyroscope[1] = (data.gyroscope[1] - calib.gyro.y.offset) * calib.gyro.y.coeff;
    result.gyroscope[2] = (data.gyroscope[2] - calib.gyro.z.offset) * calib.gyro.z.coeff;

    return result;
}

std::pair<SensorDataFloat, SensorDataFloat> MovementIn::getJoyConData() {
    return std::make_pair(getLeftJoyConData(), getRightJoyConData());
}

SensorDataFloat MovementIn::getLeftJoyConData() {
    std::lock_guard<std::mutex> lock(dataMutex);
    return calibrateSensorData(leftJoyConData, calibL) - zeroL;
}

SensorDataFloat MovementIn::getRightJoyConData() {
    std::lock_guard<std::mutex> lock(dataMutex);
    return calibrateSensorData(rightJoyConData, calibR) - zeroR;
}

ButtonsState MovementIn::getLeftJoyConButtons()
{
    std::lock_guard<std::mutex> lock(dataMutex);
    return leftJoyConButtons;
}

ButtonsState MovementIn::getRightJoyConButtons()
{
    std::lock_guard<std::mutex> lock(dataMutex);
    return rightJoyConButtons;
}

void MovementIn::processMuteButton(bool buttonDepressed)
{
    static bool buttonPressed = false;
    if (!buttonPressed && buttonDepressed)
    {
        std::unique_lock<std::mutex> lock(muteMutex);
        muteOutput = !muteOutput;
        lock.unlock();
        signpost.notify_one();
    }
    buttonPressed = buttonDepressed;
}

bool MovementIn::outputMuted()
{
    std::unique_lock<std::mutex> lock(muteMutex);
    return muteOutput;
}

// returns true if object is being destroyed
bool MovementIn::waitForUnmute()
{
    std::unique_lock<std::mutex> lock(muteMutex);
    if (!muteOutput) return shouldStop;
    signpost.wait(lock, [&]{
        return !muteOutput || shouldStop;
    });
    return shouldStop;
}
