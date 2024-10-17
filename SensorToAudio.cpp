#include <thread>
#include <vector>
#include <array>
#include <cmath>
#include <algorithm>
#include <condition_variable>
#include <mutex>
#include <atomic>

#include <juce_audio_basics/juce_audio_basics.h>

#include "MovementIn.h"
#include "circular_buffer.h"
#include "GaussianNoise.cpp"
#include "Logger.h"

class SensorToAudio
{
public:
    SensorToAudio(MovementIn& mi) : movementIn(mi)
    {}

    ~SensorToAudio()
    {
        stopPolling();
        // In case the thread is sleeping, waiting for data, wake them up
        // TODO: make sure this can end in any order of execution
        dataAvailable.notify_one();
    }

    // For signalling the backend of data availability
    std::condition_variable dataAvailable;

    std::mutex bufferLock;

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

    void prepareToPlay(double sr, int smw, int abns)
    {
        sampleRate = sr;
        sizeModelWindow = smw;
        audioBufferNumSamples = abns;

        // allocate cirtcular buffers, set freezing mode
        sensorDataBuffer = std::make_unique<circular_buffer<float>[]>(channels);
        for (size_t c(0); c < channels; c++)
            {
                // initialize to length of ceiling(audioBufferNumSamples/sizeModelWindow)
                // integer arithmetic: (numerator + denominator - 1) / denominator
                sensorDataBuffer[c].initialize((audioBufferNumSamples + sizeModelWindow - 1) / sizeModelWindow);
                sensorDataBuffer[c].freezing = true;
            }
    }

    // TODO: encapsulate this, perhaps a public "sleep until data available" function
    void flushBuffer(juce::AudioBuffer<float>& audioBuffer, int& samplesRead)
    {
        // no lock, needs external locking to be safe
        // std::lock_guard<std::mutex> lock(bufferLock);
        samplesRead = sensorDataBuffer[0].size();
        for (size_t c(0); c < channels; c++)
        {
            float* cPtr = audioBuffer.getWritePointer(c);
            sensorDataBuffer[c].get(cPtr, samplesRead);
        }
    }

    // TODO: encapsulate this, perhaps a public "sleep until data available" function
    bool empty()
    {
        if (sensorDataBuffer)
        {
            // no lock, needs external locking to be safe
            // std::lock_guard<std::mutex> lock(bufferLock);
            return sensorDataBuffer[0].empty();
        }
        return 0;
    }

    void readBuffer(juce::AudioBuffer<float>& audioBuffer, int numSamples)
    {
        std::lock_guard<std::mutex> lock(bufferLock);
        for (size_t c(0); c < channels; c++)
        {
            float* cPtr = audioBuffer.getWritePointer(c);
            sensorDataBuffer[c].get(cPtr, numSamples);
        }
    }

    bool full()
    {
        if (sensorDataBuffer)
        {
            std::lock_guard<std::mutex> lock(bufferLock);
            return sensorDataBuffer[0].full();
        }
        return 0;
    }

    void shave(size_t newSize)
    {
        if (sensorDataBuffer)
        {
            std::lock_guard<std::mutex> lock(bufferLock);
            for (size_t c(0); c < channels; c++)
                sensorDataBuffer[c].shave(newSize);
        }
    }

    bool muteOutput = true;

private:
    std::thread bufferThread;
    std::atomic<bool> shouldStop{false};

    MovementIn& movementIn;
    double sampleRate;
    int sizeModelWindow;
    int audioBufferNumSamples;
    static constexpr size_t channels = 16;

    GaussianNoise noise{0.0f, 0.3f};

    std::unique_ptr<circular_buffer<float>[]> sensorDataBuffer;

    void processMuteButton(bool buttonDepressed)
    {
        auto logger = Logger::getLogger();
        static auto spid = Logger::createSignpost();

        static bool buttonPressed = false;
        if (!buttonPressed)
        {
            if (buttonDepressed)
            {
                muteOutput = !muteOutput;
                os_signpost_event_emit(logger, spid, "Mute toggled", "%s", muteOutput ? "Muted" : "Unmuted");
                buttonPressed = true;
            }
        }
        else
        {
            buttonPressed = buttonDepressed;
        }
    }

    inline void sampleData()
    {
        // sample current sensor values to circular buffer
        // retrieve JoyCon sensor data
        auto [ljc, rjc] = movementIn.getJoyConData();
        // Convert to range
        std::array<float, 12> fjc;
        auto tof = [](float val) { return val / 8000.0f; };

        std::transform(&ljc.accelerometer[0], &ljc.accelerometer[0] + 6, fjc.begin(), tof);
        std::transform(&rjc.accelerometer[0], &rjc.accelerometer[0] + 6, fjc.begin() + 6, tof);

        // Construct sensor data array
        std::array<float, channels> data = {
            fjc[0], fjc[1], fjc[2],
            fjc[6], fjc[7], fjc[8],
            fjc[4], fjc[9], fjc[3],
            fjc[10], fjc[11], fjc[5],
        };

        // fill last four channels with gaussian noise
        for (size_t c(12); c < channels; c++)
            data[c] = noise.generate();

        // write to circular buffers
        {
            std::lock_guard<std::mutex> lock(bufferLock);
            for (size_t c(0); c < channels; c++)
            {
                sensorDataBuffer[c].put(data[c]);
            }
        }
        dataAvailable.notify_one();  // Wake up the backend thread
    }

    void fillBuffer()
    {
        auto logger = Logger::getLogger();
        auto spid = Logger::createSignpost();

        // time this so that one data point per model window is sampled
        // NOTE: if this drifts, we could have a buffer of polling times produced by the audio callback
        const auto pollingInterval = std::chrono::duration<double>(sizeModelWindow / sampleRate);
        // weird way of getting types to match
        auto nextTime = std::chrono::steady_clock::now() + pollingInterval;
        nextTime -= pollingInterval;

        while (!shouldStop)
        {
            os_signpost_interval_begin(logger, spid, "Wait for unmute", "");
            if (muteOutput)
            {
                // use some waiting mechanism to wait for mute button
                shouldStop = movementIn.waitForMuteButton();
                muteOutput = false;
            }
            os_signpost_interval_end(logger, spid, "Wait for unmute", "");

            if (shouldStop)
                break;

            // while (muteOutput)
            // {
            //     std::this_thread::sleep_for(std::chrono::milliseconds(1));
            //     processMuteButton(movementIn.getLeftJoyConButtons().zl);
            // }

            nextTime = std::chrono::steady_clock::now();

            os_signpost_interval_begin(logger, spid, "Sample data", "");
            while (!muteOutput)
            {
                sampleData();

                while (nextTime <= std::chrono::steady_clock::now())
                    nextTime += pollingInterval;
                std::this_thread::sleep_until(nextTime);
                processMuteButton(movementIn.getLeftJoyConButtons().zl);
            }
            os_signpost_interval_end(logger, spid, "Sample data", "");
        }
    }
};