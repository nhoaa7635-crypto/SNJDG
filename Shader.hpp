#pragma once
#include <string>
#include <glm/glm.hpp>

class Shader {
public:
    Shader(const std::string& vertPath, const std::string& fragPath);
    ~Shader();
    void use();
    void setMat4(const std::string& name, const glm::mat4& mat);
    void setMat4(const std::string& name, const glm::dmat4& mat);
    void setMat3(const std::string& name, const glm::mat3& mat);
    void setVec3(const std::string& name, const glm::vec3& v);
    void setInt(const std::string& name, int value);
    void setFloat(const std::string& name, float value);
    void setBool(const std::string& name, bool value);
private:
    unsigned int ID;
    std::string readFile(const std::string& path);
    unsigned int compileShader(unsigned int type, const char* src);
    unsigned int linkProgram(unsigned int vs, unsigned int fs);
};
