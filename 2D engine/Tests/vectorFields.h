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

namespace {
std::vector<Particle> particles;
glm::vec4 color = {0.0f, 1.0f, 1.0f, 1.0f};
std::random_device rd;
std::mt19937 mt(rd());

Ref<Shader> pShader;

float vertices[] = {1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f};
uint32_t indices[] = {0, 1, 2, 2, 1, 3};

uint32_t VBO, VAO, EBO;

Rect rect;
int instanceCount = 100;

}  // namespace

inline void FieldInit(EngineContext& engine) {
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);
    glGenVertexArrays(1, &VAO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices,
                 GL_STATIC_DRAW);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);

    pShader = engine.resourceManager.Load<Shader>(SHADERS "particles.vert",
                                                  SHADERS "particles.frag");

    AABB bounds = engine.mainView.getFrustumBounds();
    std::uniform_real_distribution<float> xDist(bounds.min.x, bounds.max.x);
    std::uniform_real_distribution<float> yDist(bounds.min.y, bounds.max.y);
    for (int i = 0; i < 10'000; ++i) {
        Particle particle;
        particle.pos = {xDist(mt), yDist(mt)};
        particle.rect = Rect({1.0f, 1.0f}, color).setPosition(particle.pos);
        particles.emplace_back(particle);
    }
}

inline void FieldUpdate(EngineContext& engine) {
    AABB bounds = engine.mainView.getFrustumBounds();
    float xOffset = (bounds.max.x - bounds.min.x) / 20.0f;
    float yOffset = (bounds.max.y - bounds.min.y) / 20.0f;
    std::uniform_real_distribution<float> xDist(bounds.min.x - xOffset,
                                                bounds.max.x + xOffset);
    std::uniform_real_distribution<float> yDist(bounds.min.y - yOffset,
                                                bounds.max.y + yOffset);
    for (auto& particle : particles) {
        particle.vel = glm::vec2{particle.pos.y, -particle.pos.x};

        particle.vel += engine.deltaTime * particle.acc;
        particle.pos += engine.deltaTime * particle.vel;
        particle.rect.setPosition(particle.pos);
        if (engine.time - particle.startTime > 0.8f ||
            particle.pos.x > bounds.max.x || particle.pos.x < bounds.min.x ||
            particle.pos.y > bounds.max.y || particle.pos.y < bounds.min.y) {
            particle.pos = {xDist(mt), yDist(mt)};
            particle.startTime = engine.time;
        }
        engine.Draw(particle.rect);
    }
    glBindVertexArray(VAO);
    glDrawElementsInstanced(GL_TRIANGLES, rect.vertices.size(), GL_UNSIGNED_INT,
                            0, instanceCount);
    glBindVertexArray(0);
}
