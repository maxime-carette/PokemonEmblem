#pragma once

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <entt/entity/registry.hpp>

#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>

namespace pe {

// Textures persistantes (sprites des pokemon), dans registry.ctx().
struct TextureCache {
    // Non copiable (sinon EnTT essaie d'instancier la copie de la map de unique_ptr).
    TextureCache() = default;
    TextureCache(const TextureCache&) = delete;
    TextureCache& operator=(const TextureCache&) = delete;
    TextureCache(TextureCache&&) = default;
    TextureCache& operator=(TextureCache&&) = default;

    std::unordered_map<std::string, std::unique_ptr<sf::Texture>> textures;
};

// Ressources liberees a la fin du stage, dans registry.ctx().
struct StageResources {
    std::unique_ptr<sf::Texture> background;
};

// Ressources de l'interface, dans registry.ctx().
struct UiResources {
    std::optional<sf::Font> font; // vide si aucune police dans res/fonts/ : interface sans texte
};

namespace Resources {
    // Charge la premiere police .ttf/.otf de `fontDir` dans UiResources (avertissement si aucune).
    void loadUiFont(entt::registry& registry, const std::filesystem::path& fontDir);

    // Charge (une seule fois) une texture dans le TextureCache. nullptr si le fichier manque.
    const sf::Texture* loadTexture(entt::registry& registry, const std::filesystem::path& path);
}

} // namespace pe
