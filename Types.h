#pragma once

struct SensorDataFloat
{
    float accelerometer[3];
    float gyroscope[3];

    SensorDataFloat operator-(const SensorDataFloat& other) const
    {
        SensorDataFloat result;
        for (int i = 0; i < 3; ++i)
        {
            result.accelerometer[i] = this->accelerometer[i] - other.accelerometer[i];
            result.gyroscope[i] = this->gyroscope[i] - other.gyroscope[i];
        }
        return result;
    }
};