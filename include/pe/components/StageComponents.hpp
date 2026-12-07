#pragma once

#include <SFML/System/Vector2.hpp>
#include <entt/entity/entity.hpp>

#include <vector>

namespace pe {

// Tag : entite creee par le stage, detruite par unloadStage.
struct StageEntity {};

// --- Etat global, stocke dans registry.ctx() ---

struct MouseInfo {
    sf::Vector2i pixel;
    entt::entity hoveredTile = entt::null;
    entt::entity hoveredPokemon = entt::null;
    entt::entity selectedPokemon = entt::null;
};

enum class Phase { Player, Enemy };

struct StageState {
    bool running = false;
    bool debugOverlay = false;    // F1
    Phase phase = Phase::Player;
    int turn = 1;
};

// Tag : ce pokemon a deja joue ce tour-ci.
struct HasActed {};

// Les pokemon du joueur : jamais detruits.
struct Roster {
    std::vector<entt::entity> members;
};

} // namespace pe
