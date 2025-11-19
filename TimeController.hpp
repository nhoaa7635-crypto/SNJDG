#pragma once

class TimeController {
public:
    TimeController() : m_simTime(0.0), m_timeScale(1.0), m_paused(false) {}
    void update(double realDelta) {
        if (!m_paused) m_simTime += realDelta * m_timeScale;
    }
    double getSimTime() const { return m_simTime; }
    void setTimeScale(double s) { m_timeScale = s; }
    double getTimeScale() const { return m_timeScale; }
    void pause() { m_paused = true; }
    void resume() { m_paused = false; }
    bool isPaused() const { return m_paused; }
    void reset(double t = 0.0) { m_simTime = t; }
private:
    double m_simTime;
    double m_timeScale;
    bool m_paused;
};
