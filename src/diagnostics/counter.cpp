#include "counter.h"
#include "GLFW/glfw3.h"

void Counter::startTimer()
{
    startTime = glfwGetTime();
}

void Counter::endTimer()
{
    endTime = glfwGetTime();
}

double Counter::getElapsedTimeMs() const
{
    return deltaTime * 1000.0;
}

double Counter::tick()
{
    endTime = glfwGetTime();
    deltaTime = static_cast<float>(endTime - startTime);
    startTime = endTime;

    buffer.push(deltaTime);

    return deltaTime;
}

double Counter::getEndTime() const
{
    return endTime;
}

double Counter::getAverageMs() const
{
    return buffer.getAverageMs();
}

double Counter::getAverageFps() const
{
    return buffer.getAverageFps();
}

void FrameRingBuffer::push(double time)
{
    head = head % MAX_SAMPLES;

    total -= buffer[head];
    buffer[head] = time;
    total += buffer[head];

    head++;
    if (count < MAX_SAMPLES) { count++; }
}

double FrameRingBuffer::getAverageMs() const
{
    if (count == 0) return 0.0;

    return (total / static_cast<double>(count)) * 1000.0;
}

double FrameRingBuffer::getAverageFps() const
{
    if (total <= 0.0) return 0.0;

    return static_cast<double>(count) / total;
}

void FrameRingBuffer::clear()
{
    total = 0.0;
    head = 0;
    count = 0;
    buffer.fill(0.0);
}