#include "Core/EngineContext.h"
#include "Tests.h"

namespace {
TextureAtlas atlas;
Ref<Texture> tileset;
Ref<Tilemap> railTilemap;
int textureAtlasX{1}, textureAtlasY{1};
}  // namespace

inline void TrainInit(EngineContext& engine) {
    tileset =
        engine.resourceManager.Load<Texture>(RESOURCES_PATH "rail_tileset.png");
    atlas.SetDimentions(tileset, 21, 1);
    railTilemap = std::make_shared<Tilemap>(tileset, atlas, 20.0f);
    railTilemap->SetTile({0.0f, 0.0f}, 0);
}

inline void TrainUpdate(EngineContext& engine) {
    ImGui::Begin("Train");
    if (ImGui::SliderInt("x ", &textureAtlasX, 1, 20)) {
        atlas.SetDimentions(tileset, textureAtlasX, textureAtlasY);
        railTilemap->SetAtlas(atlas);
    }
    if (ImGui::SliderInt("y ", &textureAtlasY, 1, 20)) {
        atlas.SetDimentions(tileset, textureAtlasX, textureAtlasY);
        railTilemap->SetAtlas(atlas);
    }

    ImGui::End();
    engine.Draw(*railTilemap);
}
