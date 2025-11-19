#pragma once
#include "../physics/OrbitalSimulator.hpp"
#include <memory>
#include "../entities/Planet.hpp"

// 显示模式枚举
enum class DisplayMode {
    SPACE_ENGINE,  // SpaceEngine风格（视觉优化）
    REALISTIC      // 真实1:1比例
};

class SolarSystem {
public:
    SolarSystem();
    // create default solar system (scaled for visualization)
    void createDefaultSystem();
    // create solar system with specified display mode
    void createSystem(DisplayMode mode);
    // Get display distance from AU based on current mode
    double getDisplayDistance(double auDistance) const;
    // Set display mode and regenerate system
    void setDisplayMode(DisplayMode mode);
    // Get current display mode
    DisplayMode getDisplayMode() const { return m_displayMode; }
    // returns references to planets
    const std::vector<std::shared_ptr<Planet>>& getPlanets() const { return m_planets; }
    // add a planet
    void addPlanet(std::shared_ptr<Planet> p) { m_planets.push_back(p); }
    void clear() { m_planets.clear(); }
private:
    void loadSystemFromCSV(DisplayMode mode);
    std::vector<std::shared_ptr<Planet>> m_planets;
    DisplayMode m_displayMode = DisplayMode::SPACE_ENGINE;
};
