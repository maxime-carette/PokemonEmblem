#pragma once

#include <SFML/Graphics/RenderWindow.hpp>
#include <entt/entity/registry.hpp>

#include <filesystem>
#include <vector>

namespace pe {

// Fenetre + donnees du jeu.
void initLibraries(entt::registry& registry, sf::RenderWindow& window);

// Partie sans fenetre (utilisee par initLibraries et par les tests) : base de donnees, ctx.
void initData(entt::registry& registry);

// Cree les 4 pokemon de depart (niveau 5), jamais detruits.
std::vector<entt::entity> createNewGame(entt::registry& registry);

// Lit res/stage/XX/map.json : carte, tuiles, ennemis, camera ; place le roster.
void loadStage(entt::registry& registry, const std::vector<entt::entity>& roster,
               const std::filesystem::path& mapJson);

// Boucle principale du stage : handleEvents / update / render.
void stageLoop(entt::registry& registry, sf::RenderWindow& window);

// Detruit tout ce qui a StageEntity. Le roster survit.
void unloadStage(entt::registry& registry);

} // namespace pe
