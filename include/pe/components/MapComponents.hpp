#pragma once

#include <SFML/System/Vector2.hpp>
#include <entt/entity/entity.hpp>

#include <filesystem>
#include <vector>

namespace pe {

// Effet d'une case. Wall et Water sont infranchissables.
enum class TileModifier { None, Attack, SpAttack, Defense, Heal, Wall, Water };

inline bool isBlocked(TileModifier modifier)
{
    return modifier == TileModifier::Wall || modifier == TileModifier::Water;
}

// Composant de l'entite carte (une seule par stage).
struct MapInfo {
    int width = 0;
    int height = 0;
    int tileSize = 24;
    std::filesystem::path backgroundPath;
    std::vector<entt::entity> tiles; // tiles[y * width + x]
};

// Composant de chaque entite tuile.
struct TileInfo {
    sf::Vector2i pos;
    TileModifier modifier = TileModifier::None;
};

// Ajoute/retire dynamiquement : present = la tuile est surlignee.
struct TileRange {
    enum class Kind { Move, Attack };
    Kind kind = Kind::Move;
};

} // namespace pe
