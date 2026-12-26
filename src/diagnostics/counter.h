#pragma once

#include <array>

class FrameRingBuffer
{

public:
    void push(double sampleSec);
    double getAverageMs() const;
    double getAverageFps() const;
    void clear();

private:
    static constexpr std::size_t MAX_SAMPLES = 32;
    std::array<double, MAX_SAMPLES> buffer{};

    double total = 0.0;
    std::size_t head = 0;
    std::size_t count = 0;
};

class Counter 
{
public:

    void startTimer();
    void endTimer();
    double getElapsedTimeMs() const;
    double getEndTime() const;
    double getAverageMs() const;
    double getAverageFps() const;

    double tick();

private:
    FrameRingBuffer buffer;

    double startTime = 0.0;
    double endTime = 0.0;
    double deltaTime = 0.0f;

};