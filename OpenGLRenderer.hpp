#pragma once
#include "../rendering/Renderer.hpp"
#include <memory>
#include <string>
#include <glm/glm.hpp>
#include <vector>

class Planet;

class OpenGLRenderer : public Renderer {
public:
    OpenGLRenderer();
    virtual ~OpenGLRenderer();

    bool initialize() override;
    void shutdown() override;
    void beginFrame() override;
    void endFrame() override;
    void setDemoPlanet(std::shared_ptr<Planet> planet) override;
    void renderDemo(double simTime) override;

    // new APIs
    void setViewMatrix(const glm::dmat4& view) override;
    void setProjectionMatrix(const glm::dmat4& proj) override;
    void renderPlanet(const glm::mat4& model, unsigned int textureId) override;
    void renderAll(const std::vector<std::shared_ptr<Planet>>& planets, double simTime) override;
    
    // Atmospheric and environmental effects
    void renderPlanetWithEffects(const glm::mat4& model, std::shared_ptr<Planet> planet);
    void renderAtmosphere(const glm::mat4& model, double radius);
    void renderClouds(const glm::mat4& model, double radius);
    void renderOcean(const glm::mat4& model, double radius);
    unsigned int loadTexture(const std::string& path);

private:
    struct Impl;
    Impl* pImpl;
};
