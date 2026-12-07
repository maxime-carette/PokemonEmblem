#include "pe/MouseHelper.hpp"

#include "pe/CameraHelper.hpp"
#include "pe/Layout.hpp"
#include "pe/RangeHelper.hpp"
#include "pe/components/MapComponents.hpp"
#include "pe/components/PokemonComponents.hpp"
#include "pe/components/StageComponents.hpp"

#include <cmath>

namespace pe::MouseHelper {

void update(entt::registry& registry, const sf::RenderWindow& window, sf::Vector2i pixel)
{
    auto& mouse = registry.ctx().get<MouseInfo>();
    mouse.pixel = pixel;
    const auto cell = pixelToCell(registry, window, pixel);
    mouse.hoveredTile = cell ? RangeHelper::tileAt(registry, *cell) : entt::null;
    mouse.hoveredPokemon = pokemonOnTile(registry, mouse.hoveredTile);
}

std::optional<sf::Vector2i> pixelToCell(entt::registry& registry, const sf::RenderWindow& window,
                                        sf::Vector2i pixel)
{
    auto maps = registry.view<MapInfo>();
    if (maps.empty())
        return std::nullopt;
    const auto& map = maps.get<MapInfo>(maps.front());
    if (static_cast<float>(pixel.x) >= Layout::mapAreaWidth(window.getSize()))
        return std::nullopt; // souris sur le panneau d'interface

    const sf::Vector2f world = window.mapPixelToCoords(pixel, CameraHelper::view(registry, window));
    const sf::Vector2i cell{static_cast<int>(std::floor(world.x / map.tileSize)),
                            static_cast<int>(std::floor(world.y / map.tileSize))};
    if (cell.x < 0 || cell.y < 0 || cell.x >= map.width || cell.y >= map.height)
        return std::nullopt;
    return cell;
}

entt::entity hoveredTile(entt::registry& registry)
{
    return registry.ctx().get<MouseInfo>().hoveredTile;
}

entt::entity hoveredPokemon(entt::registry& registry)
{
    return registry.ctx().get<MouseInfo>().hoveredPokemon;
}

entt::entity pokemonOnTile(entt::registry& registry, entt::entity tile)
{
    if (tile == entt::null)
        return entt::null;
    for (auto [entity, info] : registry.view<PokemonInfo>().each())
        if (info.tile == tile)
            return entity;
    return entt::null;
}

void onLeftClick(entt::registry& registry)
{
    if (registry.ctx().get<StageState>().phase != Phase::Player)
        return; // on ne joue pas pendant la phase ennemie

    auto& mouse = registry.ctx().get<MouseInfo>();

    // 1. Deplacement du pokemon selectionne sur une case bleue (sa propre case = rester sur place)
    if (mouse.selectedPokemon != entt::null && mouse.hoveredTile != entt::null) {
        const auto* range = registry.try_get<TileRange>(mouse.hoveredTile);
        if (range && range->kind == TileRange::Kind::Move) {
            const entt::entity mover = mouse.selectedPokemon;
            registry.get<PokemonInfo>(mover).tile = mouse.hoveredTile;
            registry.emplace_or_replace<HasActed>(mover);
            onRightClick(registry);
            mouse.hoveredPokemon = mover;
            return;
        }
    }

    // 2. Selection d'un de nos pokemon qui n'a pas encore joue
    const entt::entity pokemon = mouse.hoveredPokemon;
    if (pokemon != entt::null && registry.all_of<Playable>(pokemon) && !registry.all_of<HasActed>(pokemon)) {
        mouse.selectedPokemon = pokemon;
        RangeHelper::showRanges(registry, pokemon);
    } else {
        onRightClick(registry);
    }
}

void onRightClick(entt::registry& registry)
{
    registry.ctx().get<MouseInfo>().selectedPokemon = entt::null;
    RangeHelper::clearRanges(registry);
}

} // namespace pe::MouseHelper
