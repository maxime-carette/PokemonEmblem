#pragma once

#include <SFML/System/Vector2.hpp>

#include <algorithm>

namespace pe::Layout {

// Largeur (pixels ecran) du panneau d'interface sur le cote droit.
inline constexpr float kPanelWidth = 320.f;

// Largeur de la zone ou la carte est dessinee (a gauche du panneau).
inline float mapAreaWidth(sf::Vector2u windowSize)
{
    return std::max(1.f, static_cast<float>(windowSize.x) - kPanelWidth);
}

} // namespace pe::Layout
