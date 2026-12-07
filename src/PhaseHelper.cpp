#include "pe/PhaseHelper.hpp"

#include "pe/MouseHelper.hpp"
#include "pe/components/PokemonComponents.hpp"
#include "pe/components/StageComponents.hpp"

namespace pe::PhaseHelper {

void startPlayerPhase(entt::registry& registry)
{
    registry.clear<HasActed>();
    registry.ctx().get<StageState>().phase = Phase::Player;
}

void startEnemyPhase(entt::registry& registry)
{
    MouseHelper::onRightClick(registry); // deselection + effacement des portees
    registry.ctx().get<StageState>().phase = Phase::Enemy;
}

bool allPlayersActed(entt::registry& registry)
{
    bool anyPlayer = false;
    for (auto [entity, info] : registry.view<PokemonInfo, Playable>().each()) {
        if (info.tile == entt::null)
            continue; // pas deploye sur ce stage
        anyPlayer = true;
        if (!registry.all_of<HasActed>(entity))
            return false;
    }
    return anyPlayer;
}

void update(entt::registry& registry)
{
    auto& state = registry.ctx().get<StageState>();
    switch (state.phase) {
    case Phase::Player:
        if (allPlayersActed(registry))
            startEnemyPhase(registry);
        break;
    case Phase::Enemy:
        // Pas encore d'IA : les ennemis ne font rien, on rend la main au joueur.
        ++state.turn;
        startPlayerPhase(registry);
        break;
    }
}

} // namespace pe::PhaseHelper
