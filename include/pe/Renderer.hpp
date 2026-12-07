#pragma once

#include <SFML/Graphics/RenderTarget.hpp>
#include <entt/entity/registry.hpp>

namespace pe::Renderer {

void drawBackground(entt::registry& registry, sf::RenderTarget& target);   // fond (ou repli colore)
void drawBonusMarkers(entt::registry& registry, sf::RenderTarget& target); // cases bonus
void drawTileRanges(entt::registry& registry, sf::RenderTarget& target);   // bleu / rouge
void drawCursor(entt::registry& registry, sf::RenderTarget& target);       // case survolee / selection
void drawPokemons(entt::registry& registry, sf::RenderTarget& target);
// Calque d'interface (panneau a droite), en coordonnees ecran. Defini dans Interface.cpp.
void renderInterface(entt::registry& registry, sf::RenderTarget& target);

void drawDebugOverlay(entt::registry& registry, sf::RenderTarget& target); // F1

} // namespace pe::Renderer
