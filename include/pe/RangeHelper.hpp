#pragma once

#include <SFML/System/Vector2.hpp>
#include <entt/entity/registry.hpp>

#include <vector>

namespace pe::RangeHelper {

// Pose TileRange{Move} sur les cases de deplacement et TileRange{Attack} autour.
void showRanges(entt::registry& registry, entt::entity pokemon);
void clearRanges(entt::registry& registry);

// BFS 4 directions limite aux points de mouvement. Inclut la case de depart.
// Murs/eau et ennemis bloquent ; un allie se traverse mais on ne peut pas s'y arreter.
std::vector<entt::entity> reachableTiles(entt::registry& registry, entt::entity pokemon);

// Cases a portee d'au moins une attaque depuis une des cases `from` (hors cases `from`).
std::vector<entt::entity> attackTiles(entt::registry& registry, entt::entity pokemon,
                                      const std::vector<entt::entity>& from);

entt::entity tileAt(entt::registry& registry, sf::Vector2i cell); // entt::null si hors carte
int distance(sf::Vector2i a, sf::Vector2i b);                     // Manhattan

} // namespace pe::RangeHelper
