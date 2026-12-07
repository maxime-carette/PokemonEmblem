#pragma once

#include "pe/components/MapComponents.hpp"

#include <entt/entity/registry.hpp>

#include <filesystem>
#include <vector>

namespace pe::MapLoader {

// Terrain lu dans le .pmdmap de MapMaker (# mur, ~ eau, . sol).
struct Terrain {
    int width = 0;
    int height = 0;
    std::vector<TileModifier> cells; // cells[y * width + x] : None, Wall ou Water
};

Terrain readPmdmap(const std::filesystem::path& path);

// Cree l'entite carte + une entite par tuile (toutes avec StageEntity).
entt::entity createMap(entt::registry& registry, const Terrain& terrain, int tileSize,
                       const std::filesystem::path& backgroundPath);

} // namespace pe::MapLoader
