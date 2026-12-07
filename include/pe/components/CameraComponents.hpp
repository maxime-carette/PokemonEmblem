#pragma once

#include <SFML/System/Vector2.hpp>

namespace pe {

struct CameraInfo {
    sf::Vector2f center;          // point du monde (pixels de carte) au centre de l'ecran
    float zoom = 2.f;             // 2 = une tuile de 24 px fait 48 px a l'ecran
    float minZoom = 1.f;
    float maxZoom = 4.f;
    float edgeMargin = 20.f;      // bande (pixels ecran) pres du bord qui declenche le defilement
    float scrollSpeed = 400.f;    // pixels monde par seconde
};

} // namespace pe
