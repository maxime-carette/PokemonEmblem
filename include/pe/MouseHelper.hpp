#pragma once

#include <SFML/Graphics/RenderWindow.hpp>
#include <entt/entity/registry.hpp>

#include <optional>

namespace pe::MouseHelper {

// Met a jour MouseInfo (ctx) : case et pokemon survoles.
void update(entt::registry& registry, const sf::RenderWindow& window, sf::Vector2i pixel);

// Pixel ecran -> case de la carte, via la vue de la camera.
std::optional<sf::Vector2i> pixelToCell(entt::registry& registry, const sf::RenderWindow& window,
                                        sf::Vector2i pixel);

entt::entity hoveredTile(entt::registry& registry);
entt::entity hoveredPokemon(entt::registry& registry);
entt::entity pokemonOnTile(entt::registry& registry, entt::entity tile);

void onLeftClick(entt::registry& registry);   // sur un Playable : selection + portees ; ailleurs : deselection
void onRightClick(entt::registry& registry);  // deselection

} // namespace pe::MouseHelper
