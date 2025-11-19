#pragma once
#include <memory>
#include <vector>
#include <glm/glm.hpp>

class Planet;

class Renderer {
public:
    virtual ~Renderer() = default;
    virtual bool initialize() = 0;
    virtual void shutdown() = 0;
    virtual void beginFrame() = 0;
    virtual void endFrame() = 0;
    // render demo (single planet)
    virtual void setDemoPlanet(std::shared_ptr<Planet> planet) = 0;
    virtual void renderDemo(double simTime) = 0;
    
    // New methods for solar system
    virtual void renderPlanet(const glm::mat4& model, unsigned int textureId) = 0;
    virtual void renderAll(const std::vector<std::shared_ptr<Planet>>& planets, double simTime) = 0;
    virtual void setViewMatrix(const glm::dmat4& view) = 0;
    virtual void setProjectionMatrix(const glm::dmat4& proj) = 0;
};
