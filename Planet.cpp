#include "Planet.hpp"
#include "../physics/OrbitalSimulator.hpp"
#include <glm/gtc/matrix_transform.hpp>

// 构造函数
Planet::Planet(const std::string& name, double radius, const OrbitalParameters& params)
: m_name(name), m_radius(radius), m_mass(0.0), m_orbitParams(params) {}

// 【已重写】获取最终的世界变换矩阵（包含平移、自转和缩放）
glm::mat4 Planet::getModelMatrix(double currentTime) const {
    // 1. 获取天体在世界空间中的位置（双精度）
    glm::dvec3 worldPos = getPosition(currentTime);

    // 2. 计算自转角度
    double rotationAngle = currentTime * m_rotationSpeed;

    // 3. 【关键修复】使用双精度矩阵（dmat4）进行所有变换，以避免精度丢失
    // 顺序: 平移 -> 轴倾斜 -> 自转 -> 缩放
    
    // a. 平移到世界坐标
    glm::dmat4 model = glm::translate(glm::dmat4(1.0), worldPos);
    
    // b. 应用轴倾斜
    model = glm::rotate(model, glm::radians((double)m_axialTilt), glm::dvec3(0.0, 0.0, 1.0));
    
    // c. 应用自转
    model = glm::rotate(model, rotationAngle, glm::dvec3(0.0, 1.0, 0.0));
    
        // d. 应用代表天体半径的本地缩放
        // 为了在宇宙尺度下进行可视化，我们需要一个统一的缩放因子。
        // 原始半径单位为km，而世界坐标单位是AU，直接使用会使行星过大。
        // 我们选择一个缩放因子，使得最大的天体（太阳）的视觉半径小于最内层行星（水星）的轨道半径。
        // 太阳半径约 696,340 km, 水星轨道半径约 0.387 AU。
        // 696340 * scale < 0.387  => scale < 0.387 / 696340  => scale < 5.5e-7
        // 我们选择一个合适的缩放值。之前的值(2.5e-7)太小导致行星消失。
        // 我们将其增大一个数量级以确保可见性，这是一个经验值，可以在后续进行微调。
        const double visual_radius_scale = 2.5e-6;
        model = glm::scale(model, glm::dvec3(m_radius * visual_radius_scale));

        // 4. 最后，将高精度的模型矩阵转换为着色器所需的单精度矩阵
    return glm::mat4(model);
}

// 【已修复】获取天体在世界空间中的精确位置（双精度）
glm::dvec3 Planet::getPosition(double currentTime) const {
    // 如果没有父节点（例如太阳），则其位置在世界坐标系原点
    if (!m_parent.lock()) {
        return glm::dvec3(0.0);
    }

    // 递归地获取父节点的世界位置
    glm::dvec3 parentPosition = m_parent.lock()->getPosition(currentTime);
    
    // 使用轨道模拟器计算当前天体相对于其父节点的局部位置
    glm::dvec3 localPosition = OrbitalSimulator::calculatePosition(m_orbitParams, currentTime);
    
    // 最终的世界坐标 = 父节点的世界坐标 + 自身相对于父节点的局部坐标
    return parentPosition + localPosition;
}

// 设置自转参数
void Planet::setRotationParameters(float speed, float tilt) {
    m_rotationSpeed = speed;
    m_axialTilt = tilt;
}
