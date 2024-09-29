#include <thread>
#include <vector>
#include <array>
#include <cmath>
#include <algorithm>

#include <juce_audio_basics/juce_audio_basics.h>

#include "MovementIn.h"
#include "circular_buffer.h"

class SensorToAudio
{
public:
    SensorToAudio(MovementIn& mi) : movementIn(mi)
    {}

    ~SensorToAudio()
    {
        stopPolling();
    }

    void startPolling()
    {
        if (!bufferThread.joinable())
        {
            shouldStop = false;
            bufferThread = std::thread([this] { fillBuffer(); });
        }
    }

    void stopPolling()
    {
        shouldStop = true;
        if (bufferThread.joinable())
            bufferThread.join();  // Ensure the thread is joined before exiting
    }

    void prepareToPlay(double sr, int smw)
    {
        sampleRate = sr;
        sizeModelWindow = smw;

        // allocate cirtcular buffers, set freezing mode
        sensorAudio = std::make_unique<circular_buffer<float>[]>(16);
        for (size_t c(0); c < 16; c++)
            {
                // This should be initialised to model window size
                sensorAudio[c].initialize(sizeModelWindow);
                sensorAudio[c].freezing = true;
            }
    }

    void readBuffer(juce::AudioBuffer<float>& audioBuffer, int numSamples)
    {
        int channels = audioBuffer.getNumChannels();

        std::lock_guard<std::mutex> lock(bufferLock);
        for (int c(0); c < channels; c++)
        {
            float* cPtr = audioBuffer.getWritePointer(c);
            sensorAudio[c].get(cPtr, numSamples);
        }
    }

    bool full()
    {
        if (sensorAudio)
            return sensorAudio[0].full();
        return false;
    }

private:
    static constexpr int sensorPeriod = 15; // period of sensor polling
    std::thread bufferThread;
    std::atomic<bool> shouldStop{false};

    MovementIn& movementIn;
    double sampleRate;
    int sizeModelWindow;

    std::unique_ptr<circular_buffer<float>[]> sensorAudio;
    std::mutex bufferLock;

    void fillBuffer()
    {
        const auto pollingInterval = std::chrono::milliseconds(sensorPeriod);
        auto nextTime = std::chrono::steady_clock::now() + pollingInterval;

        double samplesPerSensorSample = (sampleRate * sensorPeriod) / 1000.0;
        double fractionalSampleProgress = 0.0;

        while (!shouldStop)
        {
            // fill 15ms of circular buffer with current sensor values
            // retrieve JoyCon sensor data
            auto [ljc, rjc] = movementIn.getJoyConData();
            // Convert to floats in range
            std::array<float, 12> fjc;
            auto tof = [](int16_t val) { return static_cast<float>(val) / 8000.0f; };

            std::transform(&ljc.accelerometer[0], &ljc.accelerometer[0] + 6, fjc.begin(), tof);
            std::transform(&rjc.accelerometer[0], &rjc.accelerometer[0] + 6, fjc.begin() + 6, tof);

            // Construct sensor data array
            std::array<float, 16> data = {
                fjc[0], fjc[1], fjc[2],
                fjc[6], fjc[7], fjc[8],
                fjc[4], fjc[9], fjc[3],
                fjc[10], fjc[11], fjc[5],
            };

            // Calculate how many audio samples should be written in this sensor period
            fractionalSampleProgress += samplesPerSensorSample;
            int samplesToWrite = static_cast<int>(std::ceil(fractionalSampleProgress));  // Round up
            fractionalSampleProgress -= samplesToWrite; // Keep the fractional part for the next loop

            // write to circular buffers
            {
                std::lock_guard<std::mutex> lock(bufferLock);
                for (size_t c(0); c < 16; c++)
                {
                    sensorAudio[c].put_repeat(data[c], samplesToWrite);
                }
            }

            std::this_thread::sleep_until(nextTime);
            nextTime += pollingInterval;
        }
    }
};