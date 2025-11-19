
#include "../third_party/stb_image.h"
#include "OpenGLRenderer.hpp"
#include "../resources/Shader.hpp"
#include "../geometry/MeshGenerator.hpp"
#include "../entities/Planet.hpp"
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <vector>
#include <map>

struct OpenGLRenderer::Impl {
    std::unique_ptr<Shader> planetShader;
    std::unique_ptr<Shader> atmosphereShader;
    std::unique_ptr<Shader> cloudsShader;
    std::unique_ptr<Shader> oceanShader;
    unsigned int sphereVAO = 0;
    unsigned int sphereVBO = 0;
    unsigned int sphereEBO = 0;
    unsigned int indexCount = 0;
    unsigned int defaultTextureID = 0;
    unsigned int cloudTextureID = 0;
    unsigned int oceanNormalTextureID = 0;
    std::shared_ptr<Planet> demoPlanet;
    glm::dmat4 projection = glm::dmat4(1.0);
    glm::dmat4 view = glm::dmat4(1.0);
};

OpenGLRenderer::OpenGLRenderer() { pImpl = new Impl(); }
OpenGLRenderer::~OpenGLRenderer() { delete pImpl; }

bool OpenGLRenderer::initialize() {
    // init glad
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD\n";
        return false;
    }
    glEnable(GL_DEPTH_TEST);

    // load shaders
    // 修复：使用 SHADERS_DIR 宏来构造着色器的绝对路径，避免因工作目录不同而导致的文件找不到问题
    std::string planetVertPath = std::string(SHADERS_DIR) + "/planet.vert";
    pImpl->planetShader = std::make_unique<Shader>(planetVertPath, std::string(SHADERS_DIR) + "/planet.frag");
    pImpl->atmosphereShader = std::make_unique<Shader>(planetVertPath, std::string(SHADERS_DIR) + "/atmosphere.frag");
    pImpl->cloudsShader = std::make_unique<Shader>(planetVertPath, std::string(SHADERS_DIR) + "/clouds.frag");
    pImpl->oceanShader = std::make_unique<Shader>(planetVertPath, std::string(SHADERS_DIR) + "/ocean.frag");

    // generate sphere mesh
    std::vector<float> vertices;
    std::vector<unsigned int> indices;
    MeshGenerator::createUVSphere(48, 48, vertices, indices);

    glGenVertexArrays(1, &pImpl->sphereVAO);
    glGenBuffers(1, &pImpl->sphereVBO);
    glGenBuffers(1, &pImpl->sphereEBO);

    glBindVertexArray(pImpl->sphereVAO);
    glBindBuffer(GL_ARRAY_BUFFER, pImpl->sphereVBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size()*sizeof(float), vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, pImpl->sphereEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size()*sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    // vertex layout: pos(3), normal(3), uv(2) => stride 8 floats (matches shader layout)
    GLsizei stride = (3 + 3 + 2) * sizeof(float);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,stride,(void*)0);        // a_position
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,stride,(void*)(3*sizeof(float))); // a_normal
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,stride,(void*)(6*sizeof(float))); // a_uv

    pImpl->indexCount = static_cast<unsigned int>(indices.size());

    // 加载一个可靠的默认纹理（例如太阳），如果失败则创建一个占位符
    std::string texPath = std::string(ASSETS_DIR) + "/textures/sun/sun_albedo_2k.jpg";

    int w=0,h=0,channels=0;
    unsigned char* data = stbi_load(texPath.c_str(), &w, &h, &channels, 3);
    if (data) {
        glGenTextures(1, &pImpl->defaultTextureID);
        glBindTexture(GL_TEXTURE_2D, pImpl->defaultTextureID);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        stbi_image_free(data);
        std::cout << "[Renderer] Loaded texture: " << texPath << " (" << w << "x" << h << ")\n";
    } else {
        std::cerr << "[Renderer] Warning: texture not found at " << texPath << ". Creating placeholder texture.\n";
        // 2x2 checker placeholder (RGB)
        unsigned char checker[4 * 3] = {
            255,255,255,   200,200,200,
            200,200,200,   255,255,255
        };
        glGenTextures(1, &pImpl->defaultTextureID);
        glBindTexture(GL_TEXTURE_2D, pImpl->defaultTextureID);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 2, 2, 0, GL_RGB, GL_UNSIGNED_BYTE, checker);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    }

    // setup camera projection (simple)
    // The projection matrix will be set by the camera every frame, so initializing it here is not critical.
    // We leave it as identity.
    // int width = 1280, height = 720;
    // pImpl->projection = glm::perspective(glm::radians(45.0), (double)width / (double)height, 0.1, 10000.0);
    // View matrix will be set by Application each frame, so no need to set it here

    return true;
}

void OpenGLRenderer::shutdown() {
    if (pImpl->sphereVAO) {
        glDeleteVertexArrays(1, &pImpl->sphereVAO);
        pImpl->sphereVAO = 0;
    }
    if (pImpl->sphereVBO) {
        glDeleteBuffers(1, &pImpl->sphereVBO);
        pImpl->sphereVBO = 0;
    }
    if (pImpl->sphereEBO) {
        glDeleteBuffers(1, &pImpl->sphereEBO);
        pImpl->sphereEBO = 0;
    }
    if (pImpl->defaultTextureID) {
        glDeleteTextures(1, &pImpl->defaultTextureID);
        pImpl->defaultTextureID = 0;
    }
}

void OpenGLRenderer::beginFrame() {
    glViewport(0,0,1280,720);
    glClearColor(0.01f,0.01f,0.02f,1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void OpenGLRenderer::endFrame() {
    // nothing special
}

void OpenGLRenderer::setDemoPlanet(std::shared_ptr<Planet> planet) {
    pImpl->demoPlanet = planet;
}

void OpenGLRenderer::renderDemo(double simTime) {
    if (!pImpl->demoPlanet) {
        std::cerr << "No demo planet set for rendering\n";
        return;
    }
    
    glm::mat4 model = pImpl->demoPlanet->getModelMatrix(simTime);
    std::cout << "Rendering planet with model matrix at time: " << simTime << std::endl;

    pImpl->planetShader->use();
    pImpl->planetShader->setMat4("u_model", model);
    pImpl->planetShader->setMat4("u_view", pImpl->view);
    pImpl->planetShader->setMat4("u_proj", pImpl->projection);
    
    // Calculate normal matrix for correct lighting
    glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(model)));
    pImpl->planetShader->setMat3("u_normalMatrix", normalMatrix);
    
    // Calculate camera position from view matrix
    glm::mat4 invView = glm::inverse(pImpl->view);
    glm::vec3 cameraPos = glm::vec3(invView[3]);
    
    // Set required fragment shader uniforms (consistent with renderPlanet)
    pImpl->planetShader->setVec3("u_cameraPos", cameraPos);
    pImpl->planetShader->setVec3("u_sunDirection", glm::vec3(-0.5f, -1.0f, -0.3f));
    pImpl->planetShader->setVec3("u_sunColor", glm::vec3(1.0f, 1.0f, 1.0f));
    pImpl->planetShader->setFloat("u_sunIntensity", 1.0f);
    pImpl->planetShader->setVec3("u_ambientColor", glm::vec3(0.1f, 0.1f, 0.1f));
    pImpl->planetShader->setFloat("u_exposure", 1.0f);
    
    // Set texture-related uniforms (only albedo available for now)
    pImpl->planetShader->setBool("u_useNormalMap", false);
    pImpl->planetShader->setBool("u_useEmissive", false);
    pImpl->planetShader->setFloat("u_atmosphereFactor", 0.0f);
    
    // Disable height mapping for now
    pImpl->planetShader->setBool("u_useHeightMap", false);
    pImpl->planetShader->setFloat("u_heightScale", 0.0f);

    glBindVertexArray(pImpl->sphereVAO);
    if (pImpl->defaultTextureID) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, pImpl->defaultTextureID);
        pImpl->planetShader->setInt("u_albedo", 0);
        std::cout << "Texture bound to unit 0" << std::endl;
    }
    
    std::cout << "Drawing " << pImpl->indexCount << " indices" << std::endl;
    glDrawElements(GL_TRIANGLES, pImpl->indexCount, GL_UNSIGNED_INT, 0);
    
    // Check for OpenGL errors
    GLenum error = glGetError();
    if (error != GL_NO_ERROR) {
        std::cerr << "OpenGL error during rendering: " << error << std::endl;
    }
}

// New methods for solar system rendering
void OpenGLRenderer::renderPlanet(const glm::mat4& model, unsigned int textureId) {
    pImpl->planetShader->use();
    pImpl->planetShader->setMat4("u_model", model);
    pImpl->planetShader->setMat4("u_view", pImpl->view);
    pImpl->planetShader->setMat4("u_proj", pImpl->projection);
    
    // Calculate normal matrix for correct lighting (consistent with renderDemo)
    glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(model)));
    pImpl->planetShader->setMat3("u_normalMatrix", normalMatrix);
    
    // Calculate camera position from view matrix
    glm::mat4 invView = glm::inverse(pImpl->view);
    glm::vec3 cameraPos = glm::vec3(invView[3]);
    
    // Set required fragment shader uniforms
    pImpl->planetShader->setVec3("u_cameraPos", cameraPos);
    pImpl->planetShader->setVec3("u_sunDirection", glm::vec3(-0.5f, -1.0f, -0.3f));
    pImpl->planetShader->setVec3("u_sunColor", glm::vec3(1.0f, 1.0f, 1.0f));
    pImpl->planetShader->setFloat("u_sunIntensity", 1.0f);
    pImpl->planetShader->setVec3("u_ambientColor", glm::vec3(0.1f, 0.1f, 0.1f));
    pImpl->planetShader->setFloat("u_exposure", 1.0f);
    
    // Set texture-related uniforms (consistent with renderDemo)
    pImpl->planetShader->setBool("u_useNormalMap", false);
    pImpl->planetShader->setBool("u_useEmissive", false);
    pImpl->planetShader->setFloat("u_atmosphereFactor", 0.0f);
    
    // Disable height mapping for now (consistent with renderDemo)
    pImpl->planetShader->setBool("u_useHeightMap", false);
    pImpl->planetShader->setFloat("u_heightScale", 0.0f);
    
    glBindVertexArray(pImpl->sphereVAO);
    if (textureId) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, textureId);
        pImpl->planetShader->setInt("u_albedo", 0);
    }
    glDrawElements(GL_TRIANGLES, pImpl->indexCount, GL_UNSIGNED_INT, 0);
}

void OpenGLRenderer::renderPlanetWithEffects(const glm::mat4& model, std::shared_ptr<Planet> planet) {
    // 加载并使用行星特定的纹理
    unsigned int planetTextureID = loadTexture(planet->getTexturePath());
    
    // 1. 渲染行星表面
    this->renderPlanet(model, planetTextureID);
    
    // 2. 渲染大气散射（为有大气层的行星）
    if (planet->hasAtmosphere()) {
        this->renderAtmosphere(model, planet->getRadius());
    }
    
    // 3. 渲染云层（为有云层的行星）
    if (planet->hasClouds()) {
        this->renderClouds(model, planet->getRadius());
    }
    
    // 4. 渲染海洋（为有海洋的行星）
    if (planet->hasOcean()) {
        this->renderOcean(model, planet->getRadius());
    }
}

unsigned int OpenGLRenderer::loadTexture(const std::string& path) {
    // 如果路径为空，则直接返回默认纹理，避免无效加载尝试
    if (path.empty()) {
        return pImpl->defaultTextureID;
    }

    // 检查纹理是否已经加载
    static std::map<std::string, unsigned int> textureCache;
    auto it = textureCache.find(path);
    if (it != textureCache.end()) {
        return it->second;
    }
    
    // 加载新纹理
    int w = 0, h = 0, channels = 0;
    unsigned char* data = stbi_load(path.c_str(), &w, &h, &channels, 3);
    unsigned int textureID = 0;
    
    if (data) {
        glGenTextures(1, &textureID);
        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        stbi_image_free(data);
        std::cout << "[Renderer] Loaded texture: " << path << " (" << w << "x" << h << ")\n";
    } else {
        std::cerr << "[Renderer] Warning: texture not found at " << path << ". Using placeholder texture.\n";
        // 使用默认纹理作为占位符
        textureID = pImpl->defaultTextureID;
    }
    
    // 缓存纹理
    textureCache[path] = textureID;
    return textureID;
}

void OpenGLRenderer::renderAtmosphere(const glm::mat4& model, double radius) {
    if (!pImpl->atmosphereShader) return;
    
    // 启用混合模式用于大气散射
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    pImpl->atmosphereShader->use();
    pImpl->atmosphereShader->setMat4("u_model", model);
    pImpl->atmosphereShader->setMat4("u_view", pImpl->view);
    pImpl->atmosphereShader->setMat4("u_proj", pImpl->projection);
    
    // 计算相机位置
    glm::mat4 invView = glm::inverse(pImpl->view);
    glm::vec3 cameraPos = glm::vec3(invView[3]);
    pImpl->atmosphereShader->setVec3("u_cameraPos", cameraPos);
    pImpl->atmosphereShader->setVec3("u_sunDirection", glm::vec3(-0.5f, -1.0f, -0.3f));
    pImpl->atmosphereShader->setVec3("u_sunColor", glm::vec3(1.0f, 1.0f, 1.0f));
    pImpl->atmosphereShader->setFloat("u_sunIntensity", 1.0f);
    
    // 设置大气参数
    pImpl->atmosphereShader->setFloat("u_planetRadius", static_cast<float>(radius));
    pImpl->atmosphereShader->setFloat("u_atmosphereRadius", static_cast<float>(radius * 1.05f));
    
    // 不同行星的大气散射参数
    // 直接设置大气参数，不检查uniform位置
    glm::vec3 rayleigh = glm::vec3(5.5e-6f, 13.0e-6f, 22.4e-6f); // 地球的瑞利散射
    glm::vec3 mie = glm::vec3(21e-6f); // 米氏散射
    float mieG = 0.76f;
    
    pImpl->atmosphereShader->setVec3("u_rayleighScattering", rayleigh);
    pImpl->atmosphereShader->setVec3("u_mieScattering", mie);
    pImpl->atmosphereShader->setFloat("u_mieG", mieG);
    
    glBindVertexArray(pImpl->sphereVAO);
    glDrawElements(GL_TRIANGLES, pImpl->indexCount, GL_UNSIGNED_INT, 0);
    
    glDisable(GL_BLEND);
}

void OpenGLRenderer::renderClouds(const glm::mat4& model, double radius) {
    if (!pImpl->cloudsShader) return;
    
    // 启用混合模式用于云层
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    pImpl->cloudsShader->use();
    pImpl->cloudsShader->setMat4("u_model", model);
    pImpl->cloudsShader->setMat4("u_view", pImpl->view);
    pImpl->cloudsShader->setMat4("u_proj", pImpl->projection);
    
    // 计算相机位置
    glm::mat4 invView = glm::inverse(pImpl->view);
    glm::vec3 cameraPos = glm::vec3(invView[3]);
    pImpl->cloudsShader->setVec3("u_cameraPos", cameraPos);
    pImpl->cloudsShader->setVec3("u_sunDirection", glm::vec3(-0.5f, -1.0f, -0.3f));
    
    // 设置云层参数
    pImpl->cloudsShader->setFloat("u_cloudOpacity", 0.7f);
    pImpl->cloudsShader->setFloat("u_cloudSpeed", 0.1f);
    pImpl->cloudsShader->setFloat("u_cloudCoverage", 0.6f);
    pImpl->cloudsShader->setFloat("u_cloudAltitude", static_cast<float>(radius * 1.01f));
    
    // 使用默认纹理作为云层纹理（临时）
    if (pImpl->defaultTextureID) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, pImpl->defaultTextureID);
        pImpl->cloudsShader->setInt("u_cloudMap", 0);
    }
    
    glBindVertexArray(pImpl->sphereVAO);
    glDrawElements(GL_TRIANGLES, pImpl->indexCount, GL_UNSIGNED_INT, 0);
    
    glDisable(GL_BLEND);
}

void OpenGLRenderer::renderOcean(const glm::mat4& model, double radius) {
    if (!pImpl->oceanShader) return;
    
    pImpl->oceanShader->use();
    pImpl->oceanShader->setMat4("u_model", model);
    pImpl->oceanShader->setMat4("u_view", pImpl->view);
    pImpl->oceanShader->setMat4("u_proj", pImpl->projection);
    
    // 计算相机位置
    glm::mat4 invView = glm::inverse(pImpl->view);
    glm::vec3 cameraPos = glm::vec3(invView[3]);
    pImpl->oceanShader->setVec3("u_cameraPos", cameraPos);
    pImpl->oceanShader->setVec3("u_sunDirection", glm::vec3(-0.5f, -1.0f, -0.3f));
    pImpl->oceanShader->setVec3("u_sunColor", glm::vec3(1.0f, 1.0f, 1.0f));
    pImpl->oceanShader->setFloat("u_sunIntensity", 1.0f);
    
    // 设置海洋参数
    pImpl->oceanShader->setVec3("u_oceanColor", glm::vec3(0.0f, 0.2f, 0.4f));
    pImpl->oceanShader->setFloat("u_oceanRoughness", 0.1f);
    pImpl->oceanShader->setFloat("u_fresnelPower", 5.0f);
    
    // 使用默认纹理作为海洋法线贴图（临时）
    if (pImpl->defaultTextureID) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, pImpl->defaultTextureID);
        pImpl->oceanShader->setInt("u_oceanNormalMap", 0);
    }
    
    glBindVertexArray(pImpl->sphereVAO);
    glDrawElements(GL_TRIANGLES, pImpl->indexCount, GL_UNSIGNED_INT, 0);
}

void OpenGLRenderer::renderAll(const std::vector<std::shared_ptr<Planet>>& planets, double simTime) {
    for (auto& p : planets) {
        glm::mat4 model = p->getModelMatrix(simTime);
        // 使用新的多效果渲染函数
        renderPlanetWithEffects(model, p);
    }
}

void OpenGLRenderer::setViewMatrix(const glm::dmat4& view) {
    pImpl->view = view;
}

void OpenGLRenderer::setProjectionMatrix(const glm::dmat4& proj) {
    pImpl->projection = proj;
}
