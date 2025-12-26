#pragma once
#include <Windows.h>

class Timer
{
public:
    Timer()
    {
        LARGE_INTEGER freq;
        QueryPerformanceFrequency(&freq);
        m_secondsPerCount = 1.0 / static_cast<double>(freq.QuadPart);
        Reset();
    }

    void Reset()
    {
        LARGE_INTEGER curr;
        QueryPerformanceCounter(&curr);
        m_baseTime = curr;
        m_prevTime = curr;
        m_stopTime = curr;
        m_stopped = false;
        m_deltaTime = 0.0;
        m_totalTime = 0.0;
    }

    void Start()
    {
        if (m_stopped)
        {
            LARGE_INTEGER startTime;
            QueryPerformanceCounter(&startTime);
            m_baseTime.QuadPart += (startTime.QuadPart - m_stopTime.QuadPart);
            m_prevTime = startTime;
            m_stopTime = startTime;
            m_stopped = false;
        }
    }

    void Stop()
    {
        if (!m_stopped)
        {
            LARGE_INTEGER curr;
            QueryPerformanceCounter(&curr);
            m_stopTime = curr;
            m_stopped = true;
        }
    }

    void Tick()
    {
        if (m_stopped)
        {
            m_deltaTime = 0.0;
            return;
        }

        LARGE_INTEGER curr;
        QueryPerformanceCounter(&curr);
        m_currTime = curr;

        m_deltaTime = (m_currTime.QuadPart - m_prevTime.QuadPart) * m_secondsPerCount;
        m_prevTime = m_currTime;

        if (m_deltaTime < 0.0)
            m_deltaTime = 0.0;

        m_totalTime = (m_currTime.QuadPart - m_baseTime.QuadPart) * m_secondsPerCount;
    }

    double DeltaTime() const { return m_deltaTime; }
    double TotalTime() const { return m_totalTime; }

private:
    double m_secondsPerCount = 0.0;
    double m_deltaTime = 0.0;
    double m_totalTime = 0.0;

    LARGE_INTEGER m_baseTime{};
    LARGE_INTEGER m_prevTime{};
    LARGE_INTEGER m_currTime{};
    LARGE_INTEGER m_stopTime{};
    bool m_stopped = false;
};
