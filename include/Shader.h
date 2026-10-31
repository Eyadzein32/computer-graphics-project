#pragma once
#include <string>
#include <glm/glm.hpp>

// Loads, compiles and links a vertex + fragment shader from files in shaders/.
class Shader {
public:
    unsigned int id = 0;

    Shader(const std::string& vertexFile, const std::string& fragmentFile);
    ~Shader();

    void use() const;

    void setInt(const std::string& name, int value) const;
    void setFloat(const std::string& name, float value) const;
    void setVec3(const std::string& name, const glm::vec3& value) const;
    void setMat4(const std::string& name, const glm::mat4& value) const;
};
