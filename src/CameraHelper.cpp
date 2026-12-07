#include "pe/CameraHelper.hpp"

#include "pe/Layout.hpp"
#include "pe/components/CameraComponents.hpp"
#include "pe/components/MapComponents.hpp"
#include "pe/components/StageComponents.hpp"

#include <SFML/Window/Mouse.hpp>

#include <algorithm>
#include <cmath>

namespace pe::CameraHelper {

namespace {

CameraInfo* findCamera(entt::registry& registry)
{
    auto view = registry.view<CameraInfo>();
    return view.empty() ? nullptr : &view.get<CameraInfo>(view.front());
}

sf::Vector2f mapSize(entt::registry& registry)
{
    auto view = registry.view<MapInfo>();
    if (view.empty())
        return {0.f, 0.f};
    const auto& map = view.get<MapInfo>(view.front());
    return {static_cast<float>(map.width * map.tileSize), static_cast<float>(map.height * map.tileSize)};
}

sf::Vector2f viewSize(const CameraInfo& camera, const sf::RenderWindow& window)
{
    // La carte n'occupe que la zone a gauche du panneau d'interface.
    const auto size = window.getSize();
    return {Layout::mapAreaWidth(size) / camera.zoom, static_cast<float>(size.y) / camera.zoom};
}

// Ne jamais montrer hors de la carte ; si la carte est plus petite que la vue, on la centre.
float clampAxis(float center, float mapLength, float viewLength)
{
    if (mapLength <= viewLength)
        return mapLength / 2.f;
    return std::clamp(center, viewLength / 2.f, mapLength - viewLength / 2.f);
}

sf::Vector2f clampedCenter(const CameraInfo& camera, sf::Vector2f map, sf::Vector2f view)
{
    return {clampAxis(camera.center.x, map.x, view.x), clampAxis(camera.center.y, map.y, view.y)};
}

} // namespace

entt::entity createCamera(entt::registry& registry)
{
    const auto entity = registry.create();
    CameraInfo camera;
    camera.center = mapSize(registry) / 2.f;
    registry.emplace<CameraInfo>(entity, camera);
    registry.emplace<StageEntity>(entity);
    return entity;
}

void update(entt::registry& registry, const sf::RenderWindow& window, float dt)
{
    CameraInfo* camera = findCamera(registry);
    if (!camera)
        return;

    if (window.hasFocus()) {
        const sf::Vector2i mouse = sf::Mouse::getPosition(window);
        const sf::Vector2u size = window.getSize();
        const float areaWidth = Layout::mapAreaWidth(size);
        // Seulement quand la souris est sur la zone de la carte (pas sur le panneau).
        const bool inside = mouse.x >= 0 && mouse.y >= 0 && static_cast<float>(mouse.x) < areaWidth &&
                            mouse.y < static_cast<int>(size.y);
        if (inside) {
            sf::Vector2f dir;
            if (mouse.x < camera->edgeMargin)
                dir.x = -1.f;
            else if (mouse.x > areaWidth - camera->edgeMargin)
                dir.x = 1.f;
            if (mouse.y < camera->edgeMargin)
                dir.y = -1.f;
            else if (mouse.y > static_cast<float>(size.y) - camera->edgeMargin)
                dir.y = 1.f;
            camera->center += dir * camera->scrollSpeed * dt;
        }
    }

    camera->center = clampedCenter(*camera, mapSize(registry), viewSize(*camera, window));
}

void zoomAt(entt::registry& registry, float delta)
{
    if (CameraInfo* camera = findCamera(registry))
        camera->zoom = std::clamp(camera->zoom * std::pow(1.1f, delta), camera->minZoom, camera->maxZoom);
}

sf::View view(entt::registry& registry, const sf::RenderWindow& window)
{
    const CameraInfo* camera = findCamera(registry);
    if (!camera)
        return window.getDefaultView();
    const sf::Vector2f size = viewSize(*camera, window);
    sf::View result(clampedCenter(*camera, mapSize(registry), size), size);
    const float ratio = Layout::mapAreaWidth(window.getSize()) / static_cast<float>(window.getSize().x);
    result.setViewport(sf::FloatRect({0.f, 0.f}, {ratio, 1.f}));
    return result;
}

} // namespace pe::CameraHelper
