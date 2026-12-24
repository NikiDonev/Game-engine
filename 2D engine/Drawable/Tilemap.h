#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <glm/glm.hpp>
#include <unordered_map>
#include <utility>
#include <vector>

#include "Renderer/RenderQueue.h"
#include "Renderer/Shader.h"
#include "Renderer/Texture.h"
#include "Renderer/View.h"
#include "Sprite.h"
#include "TextureAtlas.h"

struct PairHash {
    std::size_t operator()(const std::pair<int, int>& p) const {
        std::size_t h1 = std::hash<int>{}(p.first);
        std::size_t h2 = std::hash<int>{}(p.second);
        return h1 ^ (h2 + 0x9e3779b9 + (h1 << 6) + (h1 >> 2));
    }
};

class TilemapChunk {
   public:
    static constexpr int Size = 16;

    std::vector<int> grid;
    std::vector<SpriteVertex> vertices;
    std::vector<uint32_t> indices;
    bool dirty = true;

    TilemapChunk() : grid(Size * Size, -1) {}

    void SetTile(glm::ivec2 tile, int atlasIndex) {
        if (tile.x < 0 || tile.x >= Size || tile.y < 0 || tile.y >= Size)
            return;

        int& current = grid[tile.x + Size * tile.y];
        if (current == atlasIndex) return;

        current = atlasIndex;
        dirty = true;
    }

    void Rebuild(const TextureAtlas& atlas, float tileSize,
                 const glm::vec2& chunkOrigin) {
        vertices.clear();
        indices.clear();
        dirty = false;

        uint32_t tileCount = 0;
        for (int i = 0; i < Size * Size; ++i)
            if (grid[i] != -1) ++tileCount;
        if (tileCount == 0) return;

        vertices.reserve(tileCount * 4);
        indices.reserve(tileCount * 6);

        const glm::vec4 white(1.0f);
        const glm::vec2 xAxis(tileSize, 0.0f);
        const glm::vec2 yAxis(0.0f, tileSize);

        for (int ly = 0; ly < Size; ++ly) {
            for (int lx = 0; lx < Size; ++lx) {
                int tileIndex = grid[lx + Size * ly];
                if (tileIndex == -1) continue;

                glm::vec4 uvs = atlas.getTexCoords(tileIndex, 0.0f);
                glm::vec2 origin =
                    chunkOrigin + glm::vec2(lx * tileSize, ly * tileSize);
                uint32_t base = static_cast<uint32_t>(vertices.size());

                vertices.push_back({origin, white, {uvs.x, uvs.y}, 0.0f});
                vertices.push_back(
                    {origin + xAxis, white, {uvs.z, uvs.y}, 0.0f});
                vertices.push_back(
                    {origin + yAxis, white, {uvs.x, uvs.w}, 0.0f});
                vertices.push_back(
                    {origin + xAxis + yAxis, white, {uvs.z, uvs.w}, 0.0f});

                indices.push_back(base + 0);
                indices.push_back(base + 1);
                indices.push_back(base + 2);
                indices.push_back(base + 1);
                indices.push_back(base + 3);
                indices.push_back(base + 2);
            }
        }
    }
};

class Tilemap : public Transformable {
   public:
    Tilemap(const Ref<Texture>& tileset, TextureAtlas& atlas, float tileSize)
        : m_Tileset(tileset), m_Atlas(atlas), m_TileSize(tileSize) {
        m_ChunkSize = m_TileSize * TilemapChunk::Size;
    }

    void SetTile(glm::ivec2 tilepos, int atlasIndex) {
        int cx = static_cast<int>(
            std::floor(static_cast<float>(tilepos.x) / TilemapChunk::Size));
        int cy = static_cast<int>(
            std::floor(static_cast<float>(tilepos.y) / TilemapChunk::Size));
        int lx = tilepos.x - cx * TilemapChunk::Size;
        int ly = tilepos.y - cy * TilemapChunk::Size;

        m_Chunks[{cx, cy}].SetTile({lx, ly}, atlasIndex);
    }

    void Draw(RenderQueue& queue, View& view, const Ref<Shader>& shader,
              const UniformPacket* packet, const VertexLayout& layout) {
        if (!m_Tileset) return;

        const AABB frustum = view.getFrustumBounds();
        const glm::mat4 model = getTransformMatrix();

        for (auto& [key, chunk] : m_Chunks) {
            glm::vec2 chunkPos(static_cast<float>(key.first) * m_ChunkSize,
                               static_cast<float>(key.second) * m_ChunkSize);

            AABB worldBounds = TransformBounds(chunkPos, model);
            if (worldBounds.max.x < frustum.min.x ||
                worldBounds.min.x > frustum.max.x ||
                worldBounds.max.y < frustum.min.y ||
                worldBounds.min.y > frustum.max.y)
                continue;

            if (chunk.dirty) chunk.Rebuild(m_Atlas, m_TileSize, chunkPos);

            if (chunk.vertices.empty()) continue;

            RenderCommand cmd;
            cmd.transparent = false;
            cmd.texture = m_Tileset;
            cmd.texSlotOffset = offsetof(SpriteVertex, texIndex);
            cmd.layout = layout;
            cmd.shader = shader;
            cmd.packet = packet;
            cmd.vertexData = chunk.vertices.data();
            cmd.vertexCount = static_cast<uint32_t>(chunk.vertices.size());
            cmd.vertexSize = layout.size;
            cmd.indexData = chunk.indices.data();
            cmd.indexCount = static_cast<uint32_t>(chunk.indices.size());
            cmd.modelMatrix = model;
            cmd.worldBounds = worldBounds;
            cmd.zIndex = zIndex;

            queue.PushCommand(cmd);
        }
    }
    void SetAtlas(const TextureAtlas& atlas) {
        m_Atlas = atlas;
        for (auto& [k, c] : m_Chunks) c.dirty = true;
    }

    float zIndex{};

   private:
    AABB TransformBounds(const glm::vec2& chunkPos,
                         const glm::mat4& model) const {
        glm::vec2 localMax = chunkPos + glm::vec2(m_ChunkSize);
        glm::vec2 corners[4] = {chunkPos,
                                localMax,
                                {chunkPos.x, localMax.y},
                                {localMax.x, chunkPos.y}};

        AABB bounds;
        bool first = true;
        for (const glm::vec2& corner : corners) {
            glm::vec2 p = glm::vec2(model * glm::vec4(corner, 0.0f, 1.0f));
            if (first) {
                bounds.min = bounds.max = p;
                first = false;
            } else {
                bounds.min = glm::min(bounds.min, p);
                bounds.max = glm::max(bounds.max, p);
            }
        }
        return bounds;
    }

    Ref<Texture> m_Tileset;
    TextureAtlas& m_Atlas;
    float m_TileSize{};
    float m_ChunkSize{};
    std::unordered_map<std::pair<int, int>, TilemapChunk, PairHash> m_Chunks;
};
