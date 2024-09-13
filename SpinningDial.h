#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class SpinningDial : public juce::Component
{
public:
    SpinningDial();
    void paint(juce::Graphics& g) override;
    void setAngle(float newAngle);

private:
    float angle;
};