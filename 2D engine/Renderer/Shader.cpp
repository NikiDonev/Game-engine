#include "Shader.h"

#include "../Debug/Logging.h"

inline bool fileExists(const std::string path) {
    std::error_code ec;
    return std::filesystem::is_regular_file(path, ec);
}

Shader::Shader(const std::string& vertexPathOrCode,
               const std::string& fragmentPathOrCode) {
    m_ID = BuildProgram({{vertexPathOrCode, ShaderType::Vertex},
                         {fragmentPathOrCode, ShaderType::Fragment}});
    if (fileExists(vertexPathOrCode)) m_Paths.push_back(vertexPathOrCode);
    if (fileExists(fragmentPathOrCode)) m_Paths.push_back(fragmentPathOrCode);
}

Shader::Shader(
    const std::vector<std::pair<std::string, ShaderType>>& shaderStagePaths) {
    m_ID = BuildProgram(shaderStagePaths);
    for (const auto& [path, stageType] : shaderStagePaths)
        if (fileExists(path)) m_Paths.push_back(path);
}

uint32_t Shader::ShaderPipeline(const std::string& shaderPathOrCode,
                                ShaderType type) {
    std::string shaderSrc = ReadShaderFile(shaderPathOrCode);
    std::string processed = ProcessShaderCode(shaderSrc);
    return CompileShader(shaderSrc, type);
}

std::string Shader::ProcessShaderCode(const std::string& rawShaderCode) {
    return rawShaderCode;
}

std::string Shader::ReadShaderFile(const std::string& filePathOrCode) {
    bool isSourceCode = (filePathOrCode.find("#version") != std::string::npos);
    if (isSourceCode) return filePathOrCode;

    std::ifstream file(filePathOrCode);
    if (!file.is_open()) {
        LOG_ERROR("SHADER ERROR: Failed to open file: %s",
                  filePathOrCode.c_str());
        return "";
    }
    std::stringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

uint32_t Shader::CompileShader(const std::string& shaderCode, ShaderType type) {
    uint32_t shaderID = glCreateShader(getGLType(type));
    const char* shaderSource = shaderCode.c_str();
    glShaderSource(shaderID, 1, &shaderSource, NULL);
    glCompileShader(shaderID);

    std::string shaderType = "[shader type]";
    switch (type) {
        case ShaderType::Vertex:
            shaderType = "vertex";
            break;
        case ShaderType::Fragment:
            shaderType = "fragment";
            break;
        case ShaderType::Geometry:
            shaderType = "geometry";
            break;
        case ShaderType::Compute:
            shaderType = "compute";
            break;
    }
    checkCompileErrors(shaderID, shaderType);
    return shaderID;
}

void Shader::LinkProgram(uint32_t programID,
                         const std::vector<uint32_t>& compiledIDs) {
    for (uint32_t shader : compiledIDs) glAttachShader(programID, shader);
    glLinkProgram(programID);
    checkCompileErrors(programID, "PROGRAM");
    for (uint32_t shader : compiledIDs) glDeleteShader(shader);
}

uint32_t Shader::BuildProgram(
    const std::vector<std::pair<std::string, ShaderType>>& stages) {
    std::vector<uint32_t> compiledIDs;
    compiledIDs.reserve(stages.size());
    for (const auto& [pathOrCode, type] : stages)
        compiledIDs.push_back(ShaderPipeline(pathOrCode, type));

    uint32_t programID = glCreateProgram();
    LinkProgram(programID, compiledIDs);

    GLint linked = GL_FALSE;
    glGetProgramiv(programID, GL_LINK_STATUS, &linked);
    if (!linked) {
        glDeleteProgram(programID);
        return 0;
    }
    return programID;
}

Shader::Shader(Shader&& other) noexcept { Swap(other); }
Shader& Shader::operator=(Shader&& other) noexcept {
    if (this != &other) {
        if (m_ID != 0) glDeleteProgram(m_ID);
        m_ID = 0;
        Swap(other);
    }
    return *this;
}
void Shader::Swap(Shader& other) noexcept {
    std::swap(m_ID, other.m_ID);
    std::swap(m_UniformCache, other.m_UniformCache);
}

int Shader::getUniformLocation(const std::string& name) {
    auto it = m_UniformCache.find(name);
    if (it != m_UniformCache.end()) return it->second;

    int location = glGetUniformLocation(m_ID, name.c_str());

    if (location == -1) {
        LOG_ERROR("SHADER UNIFORM: Uniform '%s' does not exist", name.c_str());
    }

    m_UniformCache[name] = location;
    return location;
}

void Shader::ApplyUniforms(const UniformPacket& packet) {
    use();
    for (const auto& [name, value] : packet.uniforms) {
        if (auto* p = std::get_if<int>(&value))
            setInt(name, *p);
        else if (auto* p = std::get_if<float>(&value))
            setFloat(name, *p);
        else if (auto* p = std::get_if<glm::vec2>(&value))
            setVec2(name, *p);
        else if (auto* p = std::get_if<glm::vec3>(&value))
            setVec3(name, *p);
        else if (auto* p = std::get_if<glm::vec4>(&value))
            setVec4(name, *p);
        else if (auto* p = std::get_if<glm::mat4>(&value))
            setMat4(name, *p);
    }
}

GLenum Shader::getGLType(ShaderType type) {
    switch (type) {
        case ShaderType::Vertex:
            return GL_VERTEX_SHADER;
        case ShaderType::Fragment:
            return GL_FRAGMENT_SHADER;
        case ShaderType::Geometry:
            return GL_GEOMETRY_SHADER;
    }
    return -1;
}

void Shader::checkCompileErrors(unsigned int shader, std::string type) {
    int success;
    char infoLog[1024];
    if (type != "PROGRAM") {
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (!success) {
            glGetShaderInfoLog(shader, 1024, NULL, infoLog);
            // std::cout << "ERROR::SHADER_COMPILATION_ERROR of type: " << type
            // << "\n" << infoLog << "\n --
            // --------------------------------------------------- -- " <<
            // std::endl;
            LOG_ERROR(
                "SHADER COMPILATION ERROR of type: %s \n %s \n -- "
                "--------------------------------------------------- -- ",
                type.c_str(), infoLog);
        }
    } else {
        glGetProgramiv(shader, GL_LINK_STATUS, &success);
        if (!success) {
            glGetProgramInfoLog(shader, 1024, NULL, infoLog);
            LOG_ERROR(
                "PROGRAM LINKING ERROR of type: %s \n %s \n -- "
                "--------------------------------------------------- -- ",
                type.c_str(), infoLog);
            // std::cout << "ERROR::PROGRAM_LINKING_ERROR of type: " << type <<
            // "\n" << infoLog << "\n --
            // --------------------------------------------------- -- " <<
            // std::endl;
        }
    }
}

bool Shader::Reload() {
    if (m_Paths.size() < 2) return false;
    uint32_t newID = BuildProgram(
        {{m_Paths[0], ShaderType::Vertex}, {m_Paths[1], ShaderType::Fragment}});
    if (newID == 0) return false;
    if (m_ID != 0) glDeleteProgram(m_ID);
    m_ID = newID;
    m_UniformCache.clear();
    return true;
}
