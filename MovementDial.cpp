#include "Types.h"
#include "SpinningDial.h"
#include <juce_gui_basics/juce_gui_basics.h>

#include "JoyConBridge/src/JoyConBridge/JoyCon.h"

class MovementDial : public SpinningDial, public juce::Timer
{
public:
    using DataGetter = std::function<SensorDataFloat()>;

    MovementDial(DataGetter dg) : dataGetter(std::move(dg))
    {
        startTimer(30);
    }

    ~MovementDial() override
    {
        stopTimer();  // Stop the timer when the object is destroyed
    }

    float sumSensorData(SensorDataFloat sd)
    {
        float* start = &sd.accelerometer[0];
        float* end = start + 6;
        return std::accumulate(start, end, float(0));
    }

    // The timerCallback polls the sensor data and updates the dial
    void timerCallback() override
    {
        // Fetch sensor data from the assigned JoyCon
        SensorDataFloat data = dataGetter();

        // Update the angle based on sensor data
        float newAngle = sumSensorData(data) / 8000.0f;

        // Update the dial's angle
        setAngle(newAngle);
    }

private:
    DataGetter dataGetter;  // Function to get specific JoyCon data
};