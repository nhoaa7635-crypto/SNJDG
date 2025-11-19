#include "SolarSystem.hpp"
#include "../physics/OrbitalSimulator.hpp"
#include <memory>
#include <fstream>
#include <sstream>
#include <vector>
#include <map>
#include <iostream>
#include <algorithm>
#include <cctype>
#include <glm/gtc/constants.hpp>

// 辅助函数：去除字符串首尾的空白字符
std::string trim(const std::string& str) {
    const std::string whitespace = " \t\n\r\f\v";
    size_t first = str.find_first_not_of(whitespace);
    if (std::string::npos == first) {
        return "";
    }
    size_t last = str.find_last_not_of(whitespace);
    return str.substr(first, (last - first + 1));
}

// SpaceEngine风格映射参数 - 优化后的参数
static const double DISTANCE_EXPONENT = 0.6;      // 距离映射指数 - 降低指数使外行星更紧凑
static const double DISTANCE_SCALE_FACTOR = 15.0; // 距离缩放因子 - 增加缩放使整个系统可见
static const double RADIUS_BASE_SCALE = 3.0;      // 半径基础缩放 - 增加半径可见性
static const double MIN_SCREEN_RADIUS = 0.03;     // 屏幕空间最小半径 - 提高最小可见半径
static const double KM_PER_AU = 149597870.7;      // 天文单位到公里的转换
static const double EARTH_RADIUS_KM = 6371.0;     // 地球半径（公里）

// 临时的结构体，用于在加载时保存父节点名称和质量
struct PlanetData {
    std::shared_ptr<Planet> planet;
    std::string parentName;
    double mass; // 质量（千克）
};

SolarSystem::SolarSystem() {}

void SolarSystem::createDefaultSystem() {
    createSystem(DisplayMode::SPACE_ENGINE);
}

// 从CSV文件加载太阳系数据
void SolarSystem::loadSystemFromCSV(DisplayMode mode) {
    std::string filePath = std::string(ASSETS_DIR) + "/../solar_system_data.csv";
    std::ifstream file(filePath);

    if (!file.is_open()) {
        std::cerr << "错误: 无法打开太阳系数据文件 " << filePath << std::endl;
        return;
    }

    std::string line;
    // 跳过表头
    std::getline(file, line);

    std::vector<PlanetData> loadedPlanets;
    std::map<std::string, std::shared_ptr<Planet>> planetMap;

    // 根据模式选择映射函数
    auto getDistanceMapping = [mode](double au) -> double {
        if (mode == DisplayMode::REALISTIC) return au;
        return std::pow(au, DISTANCE_EXPONENT) * DISTANCE_SCALE_FACTOR;
    };
    
    // 更新 getRadiusMapping 以便为太阳应用特殊缩放
    auto getRadiusMapping = [mode](const std::string& name, double realRadiusKm) -> double {
        double radiusInEarthRadii = realRadiusKm / EARTH_RADIUS_KM;
        if (mode == DisplayMode::REALISTIC) return radiusInEarthRadii;

        double scaleFactor = RADIUS_BASE_SCALE;
        // 如果是太阳，使用一个更小的缩放因子来避免它过大
        if (name == "Sun") {
            scaleFactor = 0.5; // 特殊的、较小的太阳缩放因子
        }

        double scaled = radiusInEarthRadii * scaleFactor;
        return (scaled > MIN_SCREEN_RADIUS) ? scaled : MIN_SCREEN_RADIUS;
    };

    while (std::getline(file, line)) {
        std::stringstream ss(line);
        std::string item;
        std::vector<std::string> tokens;
        while (std::getline(ss, item, ',')) {
            tokens.push_back(item);
        }

        if (tokens.size() < 11) continue;

        std::string name = trim(tokens[0]);
        std::string parentName = trim(tokens[1]);
        double realAU = std::stod(tokens[2]);
        double realRadiusKm = std::stod(tokens[3]);
        double eccentricity = std::stod(tokens[4]);
        double mass = std::stod(tokens[5]);
        double i = std::stod(tokens[6]);
        double Omega = std::stod(tokens[7]);
        double omega = std::stod(tokens[8]);
        double M0 = std::stod(tokens[9]);
        std::string texture = trim(tokens[10]);

        // 使用从CSV加载的完整轨道参数
        OrbitalParameters params{};
        params.a = getDistanceMapping(realAU);
        params.e = eccentricity;
        // 将角度从度转换为弧度
        params.i = glm::radians(i);
        params.Omega = glm::radians(Omega);
        params.omega = glm::radians(omega);
        params.M0 = glm::radians(M0);
        params.epoch = 0.0; // 历元保持为0
        params.mu = 0.0; // mu稍后计算

        auto planet = std::make_shared<Planet>(name, getRadiusMapping(name, realRadiusKm), params);
        planet->setMass(mass);
        // 检查纹理路径是否有效，过滤掉 "NULL" 和空字符串
        if (texture != "NULL" && !texture.empty()) {
            planet->setTexturePath(std::string(ASSETS_DIR) + "/textures/" + texture);
        } else {
            // 对于没有纹理的行星，设置一个空路径
            planet->setTexturePath("");
        }

        // 根据天体名称设置特定的自转参数
        if (name == "Sun") planet->setRotationParameters(0.05f, 7.25f);
        else if (name == "Mercury") planet->setRotationParameters(0.1f, 0.01f);
        else if (name == "Venus") planet->setRotationParameters(-0.05f, 177.4f); // 缓慢反向自转
        else if (name == "Earth") planet->setRotationParameters(1.0f, 23.44f);
        else if (name == "Mars") planet->setRotationParameters(0.8f, 25.19f);
        else if (name == "Jupiter") planet->setRotationParameters(2.5f, 3.13f); // 自转最快
        else if (name == "Saturn") planet->setRotationParameters(2.2f, 26.73f);
        else if (name == "Uranus") planet->setRotationParameters(1.5f, 97.77f); // 躺着自转
        else if (name == "Neptune") planet->setRotationParameters(1.4f, 28.32f);
        else if (name == "Moon") planet->setRotationParameters(0.2f, 6.68f);
        else planet->setRotationParameters(0.5f, 0.0f); // 其他卫星的默认值
        
        // TODO: 从CSV加载更详细的特性
        if (name == "Earth" || name == "Venus" || name == "Mars" || name == "Jupiter" || name == "Saturn" || name == "Uranus" || name == "Neptune") {
            planet->setHasAtmosphere(true);
        }
        if (name == "Earth" || name == "Venus" || name == "Jupiter" || name == "Saturn" || name == "Uranus" || name == "Neptune") {
            planet->setHasClouds(true);
        }
        if (name == "Earth") {
            planet->setHasOcean(true);
        }

        addPlanet(planet);
        planetMap[name] = planet;
        loadedPlanets.push_back({planet, parentName, mass});
    }

    // 第二遍：设置父子关系并计算mu
    const double G = 6.67430e-11; // 万有引力常数 in m^3 kg^-1 s^-2
    const double sunMass = 1.989e30; // 太阳质量 in kg

    for (auto& data : loadedPlanets) {
        std::shared_ptr<Planet> parent = nullptr;
        if (data.parentName != "NULL" && planetMap.count(data.parentName)) {
            parent = planetMap[data.parentName];
            data.planet->setParent(parent);
        }

        OrbitalParameters params = data.planet->getOrbitParameters(); // 获取现有参数
        
        double parentMass = parent ? parent->getMass() : sunMass;

        // mu = G * M. M is parent mass.
        // The units of mu should be display_distance_unit^3 / s^2.
        // G is in m^3 / (kg * s^2). Parent mass is in kg.
        // So G * parentMass is in m^3 / s^2.
        // We need to convert it to (display unit)^3 / s^2.
        // 1 display unit = 1 AU in REALISTIC mode.
        // 1 display unit = (au^DISTANCE_EXPONENT) * DISTANCE_SCALE_FACTOR in SPACE_ENGINE mode.
        // This is complex. Let's simplify. The orbital period is what matters.
        // T = 2 * PI * sqrt(a^3 / mu).
        // Let's calculate mu based on real AU and then scale it.
        
        double mu_real_au = 0;
        if (parent) {
            // mu for a satellite orbiting a planet
            mu_real_au = (G * parent->getMass()) / std::pow(KM_PER_AU * 1000, 3);
        } else {
            // mu for a planet orbiting the sun
            mu_real_au = (G * sunMass) / std::pow(KM_PER_AU * 1000, 3);
        }

        // Now, scale mu to the display units.
        // a_display = f(a_real_au)
        // T^2 is proportional to a^3 / mu.
        // To keep T constant, mu_display must be proportional to a_display^3.
        // mu_display / mu_real = (a_display / a_real)^3
        // We don't have the original AU for each planet here easily.
        // Let's re-read the CSV to get it. This is inefficient but simple.
        double a_real_au = 0.0;
        std::ifstream file_rescan(std::string(ASSETS_DIR) + "/../solar_system_data.csv");
        std::string temp_line;
        std::getline(file_rescan, temp_line); // skip header
        while(std::getline(file_rescan, temp_line)) {
            std::stringstream temp_ss(temp_line);
            std::string item;
            std::vector<std::string> temp_tokens;
            while(std::getline(temp_ss, item, ',')) {
                temp_tokens.push_back(trim(item));
            }
            if(temp_tokens[0] == data.planet->getName()) {
                a_real_au = std::stod(temp_tokens[2]);
                break;
            }
        }

        if (a_real_au > 1e-9) { // If it has an orbit
             double a_display = params.a;
             double ratio = a_display / a_real_au;
             params.mu = mu_real_au * std::pow(ratio, 3);
        } else {
             params.mu = 0; // For the Sun
        }

        data.planet->setOrbitalParameters(params);
    }
}


void SolarSystem::createSystem(DisplayMode mode) {
    clear();
    m_displayMode = mode;
    loadSystemFromCSV(mode);
}

void SolarSystem::setDisplayMode(DisplayMode mode) {
    if (m_displayMode != mode) {
        createSystem(mode);
    }
}

double SolarSystem::getDisplayDistance(double auDistance) const {
    if (m_displayMode == DisplayMode::REALISTIC) {
        return auDistance;
    }
    return std::pow(auDistance, DISTANCE_EXPONENT) * DISTANCE_SCALE_FACTOR;
}
