#include <glad/glad.h>

#include <random>
#include <vector>

#include "Core/EngineContext.h"
#include "Debug/Logging.h"

struct Particle {
    Rect rect;
    glm::vec2 pos{};
    glm::vec2 vel{};
    glm::vec2 acc{};
    float startTime{};
};

struct Vertex {
    glm::vec2 offset{};
    glm::vec3 color{};
};

namespace {
glm::vec4 color = {0.0f, 1.0f, 1.0f, 1.0f};
std::random_device rd;
std::mt19937 mt(rd());

Ref<Shader> pShader;

float vertices[] = {1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f};
uint32_t indices[] = {0, 1, 2, 2, 1, 3};

uint32_t VBO, VAO, EBO, iVBO;

int instanceCount = 1'000'00;
std::vector<glm::vec2> offset(instanceCount, glm::vec2(0.0f));
std::vector<float> startTimes(instanceCount, 0.0f);
std::vector<glm::vec3> colors(instanceCount, glm::vec3(0.0f, 0.0f, 1.0f));
std::vector<Vertex> pt(instanceCount);

}  // namespace

inline void FieldInit(EngineContext& engine) {
    AABB bounds = engine.mainView.getFrustumBounds();
    std::uniform_real_distribution<float> xDist(bounds.min.x, bounds.max.x);
    std::uniform_real_distribution<float> yDist(bounds.min.y, bounds.max.y);
    for (int i = 0; i < instanceCount; ++i) {
        pt[i].offset = {xDist(mt), yDist(mt)};
        pt[i].color = {1.0f, 0.0f, 0.0f};
    }

    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);
    glGenVertexArrays(1, &VAO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float),
                          (void*)0);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices,
                 GL_STATIC_DRAW);

    glGenBuffers(1, &iVBO);
    glBindBuffer(GL_ARRAY_BUFFER, iVBO);
    glBufferData(GL_ARRAY_BUFFER, 5 * sizeof(float) * instanceCount, pt.data(),
                 GL_DYNAMIC_DRAW);

    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float),
                          (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribDivisor(1, 1);

    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float),
                          (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glVertexAttribDivisor(2, 1);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

    pShader = engine.resourceManager.Load<Shader>(SHADERS "particles.vert",
                                                  SHADERS "particles.frag");
}

inline void FieldUpdate(EngineContext& engine) {
    AABB bounds = engine.mainView.getFrustumBounds();
    float xOffset = (bounds.max.x - bounds.min.x) / 10.0f;
    float yOffset = (bounds.max.y - bounds.min.y) / 10.0f;
    std::uniform_real_distribution<float> xDist(bounds.min.x - xOffset,
                                                bounds.max.x + xOffset);
    std::uniform_real_distribution<float> yDist(bounds.min.y - yOffset,
                                                bounds.max.y + yOffset);
    // for (auto& particle : particles) {
    //     particle.vel = glm::vec2{particle.pos.y, -particle.pos.x};
    //
    //     particle.vel += engine.deltaTime * particle.acc;
    //     particle.pos += engine.deltaTime * particle.vel;
    //     particle.rect.setPosition(particle.pos);
    //     if (engine.time - particle.startTime > 0.8f ||
    //         particle.pos.x > bounds.max.x || particle.pos.x < bounds.min.x ||
    //         particle.pos.y > bounds.max.y || particle.pos.y < bounds.min.y) {
    //         particle.pos = {xDist(mt), yDist(mt)};
    //         particle.startTime = engine.time;
    //     }
    //     // engine.Draw(particle.rect);
    // }

    for (int i = 0; i < instanceCount; ++i) {
        glm::vec2 pos = pt[i].offset;
        glm::vec2 vel = {pos.x, -pos.y};
        pos += engine.deltaTime * vel;
        float duration = engine.time - startTimes[i], maxDuration = 0.4f;
        if (duration > maxDuration || pos.x > bounds.max.x ||
            pos.x < bounds.min.x || pos.y > bounds.max.y ||
            pos.y < bounds.min.y) {
            pos = {xDist(mt), yDist(mt)};
            startTimes[i] = engine.time;
        }
        pt[i].offset = pos;
        float col = duration / maxDuration;
        pt[i].color = glm::vec3(glm::normalize(vel), col);
    }
    glBindBuffer(GL_ARRAY_BUFFER, iVBO);
    glBufferData(GL_ARRAY_BUFFER, 5 * sizeof(float) * instanceCount, pt.data(),
                 GL_DYNAMIC_DRAW);

    glm::mat4 model = glm::mat4(1.0f);
    pShader->use();
    pShader->setMat4("model", model);
    pShader->setMat4("view", engine.mainView.getViewMatrix());
    pShader->setMat4("projection", engine.mainView.getProjectionMatrix());
    // pShader->setFloat("time", engine.time);
    // pShader->setFloat("deltaTime", engine.deltaTime);
    glBindVertexArray(VAO);
    glDrawElementsInstanced(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0, instanceCount);
    glBindVertexArray(0);
}
