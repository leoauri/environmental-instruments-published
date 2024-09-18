#include <thread>
#include <vector>
#include <array>
#include <cmath>
#include <algorithm>

#include <juce_audio_basics/juce_audio_basics.h>  // For juce::AbstractFifo

#include "MovementIn.h"

class SensorToAudio
{
public:
    SensorToAudio(MovementIn& mi) : movementIn(mi)
    {}

    ~SensorToAudio()
    {}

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

    void prepareToPlay(double sr, int spb)
    {
        sampleRate = sr;
        samplesPerBlock = spb;

        // Pre-allocate sensor audio buffer and initialise FIFO
        sensorAudio.resize(static_cast<size_t>(4 * samplesPerBlock));
        bufferFifo.setTotalSize(4 * samplesPerBlock);
    }

    void readBuffer(std::vector<std::array<float, 16>>& outBuffer, int numSamples)
    {
        int start1, size1, start2, size2;
        bufferFifo.prepareToRead(numSamples, start1, size1, start2, size2);

        if (size1 > 0)
        {
            std::copy(sensorAudio.begin() + start1, sensorAudio.begin() + start1 + size1, outBuffer.begin());
        }
        if (size2 > 0)
        {
            std::copy(sensorAudio.begin() + start2, sensorAudio.begin() + start2 + size2, outBuffer.begin() + size1);
        }

        bufferFifo.finishedRead(numSamples);
    }

    void readBuffer(juce::AudioBuffer<float>& audioBuffer, int numSamples)
    {
        int start1, size1, start2, size2;
        bufferFifo.prepareToRead(numSamples, start1, size1, start2, size2);

        // Assuming sensorAudio is interleaved and each entry in the array corresponds to a frame (all channel data together)
        if (size1 > 0)
        {
            for (int channel = 0; channel < audioBuffer.getNumChannels(); ++channel)
            {
                for (int i = 0; i < size1; ++i)
                {
                    audioBuffer.setSample(channel, i, sensorAudio[start1 + i][channel]);
                }
            }
        }
        
        if (size2 > 0)
        {
            for (int channel = 0; channel < audioBuffer.getNumChannels(); ++channel)
            {
                for (int i = 0; i < size2; ++i)
                {
                    audioBuffer.setSample(channel, size1 + i, sensorAudio[start2 + i][channel]);
                }
            }
        }

        bufferFifo.finishedRead(numSamples);
    }

private:
    static constexpr int sensorPeriod = 15; // period of sensor polling
    std::thread bufferThread;
    std::atomic<bool> shouldStop{false};

    MovementIn& movementIn;
    double sampleRate;
    int samplesPerBlock;

    juce::AbstractFifo bufferFifo{512}; // arbitrary size
    std::vector<std::array<float, 16>> sensorAudio;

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

            // write to circular buffer
            if (int free = bufferFifo.getFreeSpace())
            {
                samplesToWrite = std::min(samplesToWrite, free);
                int start1, size1, start2, size2;
                bufferFifo.prepareToWrite(samplesToWrite, start1, size1, start2, size2);

                for (int i = 0; i < size1; ++i)
                    sensorAudio[start1 + i] = data;
                for (int i = 0; i < size2; ++i)
                    sensorAudio[start2 + i] = data;

                bufferFifo.finishedWrite(samplesToWrite);
            }

            std::this_thread::sleep_until(nextTime);
            nextTime += pollingInterval;
        }
    }
};