#pragma once
#include <string>
#include <memory>
#include <glm/glm.hpp>
#include "../physics/OrbitalSimulator.hpp"

// 代表一个天体（行星、卫星或恒星）的类
class Planet {
public:
    // 构造函数
    Planet(const std::string& name, double radius, const OrbitalParameters& params);

    // 获取用于渲染的最终模型矩阵（包含世界变换和自身缩放）
    glm::mat4 getModelMatrix(double currentTime) const;

    // 获取天体名称
    std::string getName() const { return m_name; }

    // 获取天体半径（视觉半径，可能经过缩放）
    double getRadius() const { return m_radius; }

    // 获取纹理文件路径
    std::string getTexturePath() const { return m_texturePath; }
    // 设置纹理文件路径
    void setTexturePath(const std::string& path) { m_texturePath = path; }

    // 查询和设置天体特性（用于渲染）
    bool hasAtmosphere() const { return m_hasAtmosphere; }
    void setHasAtmosphere(bool hasAtmosphere) { m_hasAtmosphere = hasAtmosphere; }
    bool hasClouds() const { return m_hasClouds; }
    void setHasClouds(bool hasClouds) { m_hasClouds = hasClouds; }
    bool hasOcean() const { return m_hasOcean; }
    void setHasOcean(bool hasOcean) { m_hasOcean = hasOcean; }
    
    // 获取天体在世界空间中的精确位置（双精度）
    glm::dvec3 getPosition(double currentTime) const;

    // 设置自转参数
    void setRotationParameters(float speed, float tilt);
    
    // 设置父天体（例如，月球的父天体是地球）
    void setParent(std::shared_ptr<Planet> parent) { m_parent = parent; }
    // 获取父天体
    std::shared_ptr<Planet> getParent() const { return m_parent.lock(); }

    // 设置天体质量
    void setMass(double mass) { m_mass = mass; }
    // 获取天体质量
    double getMass() const { return m_mass; }

    // 更新轨道参数
    void setOrbitalParameters(const OrbitalParameters& params) { m_orbitParams = params; }
    // 获取轨道参数
    const OrbitalParameters& getOrbitParameters() const { return m_orbitParams; }
    
private:
    std::string m_name;                 // 天体名称
    double m_radius;                    // 视觉半径
    double m_mass;                      // 天体质量（千克）
    OrbitalParameters m_orbitParams;    // 轨道参数
    std::string m_texturePath;          // 纹理路径
    bool m_hasAtmosphere = false;       // 是否有大气层
    bool m_hasClouds = false;           // 是否有云层
    bool m_hasOcean = false;            // 是否有海洋
    float m_rotationSpeed = 0.1f;       // 天体自转速度
    float m_axialTilt = 0.0f;           // 自转轴倾角
    
    // 父子关系 - 使用 weak_ptr 避免循环引用导致内存泄漏
    std::weak_ptr<Planet> m_parent;
};
