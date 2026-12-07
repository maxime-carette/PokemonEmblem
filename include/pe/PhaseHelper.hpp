#pragma once

#include <entt/entity/registry.hpp>

namespace pe::PhaseHelper {

void startPlayerPhase(entt::registry& registry);   // retire HasActed de tous, phase = Player
void startEnemyPhase(entt::registry& registry);    // phase = Enemy, deselection

// Tous les Playable places sur la carte ont HasActed.
bool allPlayersActed(entt::registry& registry);

// Appele a chaque frame par stageLoop : enchaine les phases.
void update(entt::registry& registry);

} // namespace pe::PhaseHelper
