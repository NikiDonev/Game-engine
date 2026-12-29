#pragma once
#include <glad/glad.h>

#include <filesystem>
#include <fstream>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

#include "Reloadable.h"

template <typename T>
using Ref = std::shared_ptr<T>;

using UniformValue =
    std::variant<int, float, glm::vec2, glm::vec3, glm::vec4, glm::mat4>;

// using UniformPacket = std::unordered_map<std::string, UniformValue>;

struct Uniform {
    std::string name;
    UniformValue value;
};

struct UniformPacket {
    std::unordered_map<std::string, UniformValue> uniforms;

    uint32_t id{0};
    UniformPacket() : id(s_NextID) { s_NextID++; }
    template <typename T>
    void insert(const std::string& name, const T& value) {
        uniforms.insert({name, UniformValue(value)});
    }
    template <typename T>
    void insert(const std::pair<std::string, T>& pair) {
        uniforms.insert(pair);
    }

   private:
    static inline uint32_t s_NextID = 0;
};

enum class ShaderType {
    Vertex,
    Fragment,
    Geometry,
    TessCtrl,
    TessEval,
    Compute
};

class Shader : public Reloadable {
   public:
    Shader() = default;
    Shader(const std::string& vertexPath, const std::string& fragmentPath);
    Shader(const std::vector<std::pair<std::string, ShaderType>>&
               shaderStagePaths);

    std::string ReadShaderFile(const std::string& filePath);
    std::string ProcessShaderCode(const std::string& rawShaderCode);
    uint32_t CompileShader(const std::string& shaderCode, ShaderType type);

    uint32_t ShaderPipeline(const std::string& shaderPath, ShaderType type);

    void LinkProgram(uint32_t programID,
                     const std::vector<uint32_t>& compiledIDs);
    uint32_t BuildProgram(
        const std::vector<std::pair<std::string, ShaderType>>& stages);

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    Shader(Shader&& other) noexcept;
    Shader& operator=(Shader&& other) noexcept;
    void Swap(Shader& other) noexcept;

    void use() { glUseProgram(m_ID); }
    uint32_t GetID() { return m_ID; }

    void SetSamplerSlots(const std::string& name, uint32_t count) {
        if (count > 32) count = 32;
        int loc = getUniformLocation(name);
        if (loc < 0) return;
        int slots[32];
        for (uint32_t i = 0; i < count; ++i) slots[i] = (int)i;
        glUniform1iv(loc, count, slots);
    }
    std::vector<std::string> GetPath() const override { return m_Paths; }
    bool Reload() override;

    ~Shader() {
        if (m_ID != 0) glDeleteProgram(m_ID);
    }

    void setBool(const std::string& name, bool value) {
        glUniform1i(getUniformLocation(name), (int)value);
    }
    void setInt(const std::string& name, int value) {
        glUniform1i(getUniformLocation(name), value);
    }
    void setFloat(const std::string& name, float value) {
        glUniform1f(getUniformLocation(name), value);
    }
    void setVec2(const std::string& name, const glm::vec2& value) {
        glUniform2fv(getUniformLocation(name), 1, &value[0]);
    }
    void setVec2(const std::string& name, float x, float y) {
        glUniform2f(getUniformLocation(name), x, y);
    }
    void setVec3(const std::string& name, const glm::vec3& value) {
        glUniform3fv(getUniformLocation(name), 1, &value[0]);
    }
    void setVec3(const std::string& name, float x, float y, float z) {
        glUniform3f(getUniformLocation(name), x, y, z);
    }
    void setVec4(const std::string& name, const glm::vec4& value) {
        glUniform4fv(getUniformLocation(name), 1, &value[0]);
    }
    void setVec4(const std::string& name, float x, float y, float z, float w) {
        glUniform4f(getUniformLocation(name), x, y, z, w);
    }
    void setMat2(const std::string& name, const glm::mat2& mat) {
        glUniformMatrix2fv(getUniformLocation(name), 1, GL_FALSE, &mat[0][0]);
    }
    void setMat3(const std::string& name, const glm::mat3& mat) {
        glUniformMatrix3fv(getUniformLocation(name), 1, GL_FALSE, &mat[0][0]);
    }
    void setMat4(const std::string& name, const glm::mat4& mat) {
        glUniformMatrix4fv(getUniformLocation(name), 1, GL_FALSE, &mat[0][0]);
    }

    void ApplyUniforms(const UniformPacket& packet);

   private:
    void deleteProgram() {}

    int getUniformLocation(const std::string& name);
    void checkCompileErrors(unsigned int shader, std::string type);

    GLenum getGLType(ShaderType type);

    std::unordered_map<std::string, int> m_UniformCache;
    uint32_t m_ID{};
    std::vector<std::string> m_Paths;
};
