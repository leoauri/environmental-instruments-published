#include "SpinningDial.h"
#include <juce_gui_basics/juce_gui_basics.h>

#include "JoyConBridge/src/JoyConBridge/JoyCon.h"
using SensorData = joy_con_bridge::protocol::SensorData;

class MovementDial : public SpinningDial, public juce::Timer
{
public:
    using DataGetter = std::function<SensorData()>;

    MovementDial(DataGetter dg) : dataGetter(std::move(dg))
    {
        startTimer(30);
    }

    ~MovementDial() override
    {
        stopTimer();  // Stop the timer when the object is destroyed
    }

    int16_t sumSensorData(SensorData sd)
    {
        int16_t* start = &sd.accelerometer[0];
        int16_t* end = start + 6;
        return std::accumulate(start, end, int16_t(0));
    }

    // The timerCallback polls the sensor data and updates the dial
    void timerCallback() override
    {
        // Fetch sensor data from the assigned JoyCon
        SensorData data = dataGetter();

        // Update the angle based on sensor data
        float newAngle = static_cast<float>(sumSensorData(data)) / 8000.0f;

        // Update the dial's angle
        setAngle(newAngle);
    }

private:
    DataGetter dataGetter;  // Function to get specific JoyCon data
};