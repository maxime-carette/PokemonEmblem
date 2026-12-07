#include "pe/PokemonFactory.hpp"

#include "pe/Database.hpp"
#include "pe/Resources.hpp"
#include "pe/components/MoveComponents.hpp"
#include "pe/components/PokemonComponents.hpp"
#include "pe/components/StageComponents.hpp"

#include <pugixml.hpp>

#include <cstdio>
#include <stdexcept>
#include <string>

namespace pe::PokemonFactory {

namespace {

std::filesystem::path spriteDir(int id)
{
    char folder[8];
    std::snprintf(folder, sizeof(folder), "%04d", id);
    return std::filesystem::path("res") / "pokemon" / folder / "sprite";
}

// Lit la taille d'une frame de l'animation `name` dans AnimData.xml (suit les CopyOf).
bool readFrameSize(const std::filesystem::path& animData, const std::string& name, sf::Vector2i& size)
{
    pugi::xml_document doc;
    if (!doc.load_file(animData.c_str()))
        return false;

    std::string wanted = name;
    for (int guard = 0; guard < 4; ++guard) {
        for (auto node : doc.child("AnimData").child("Anims").children("Anim")) {
            if (wanted != node.child_value("Name"))
                continue;
            if (auto copy = node.child("CopyOf")) {
                wanted = copy.child_value();
                break;
            }
            size = {node.child("FrameWidth").text().as_int(), node.child("FrameHeight").text().as_int()};
            return size.x > 0 && size.y > 0;
        }
    }
    return false;
}

// Premier fichier portrait*.png du dossier du pokemon (portrait.png ou portrait-0390.png).
const sf::Texture* loadPortrait(entt::registry& registry, const std::filesystem::path& pokemonDir)
{
    std::error_code ec;
    if (!std::filesystem::is_directory(pokemonDir, ec))
        return nullptr;
    for (const auto& entry : std::filesystem::directory_iterator(pokemonDir, ec)) {
        const auto name = entry.path().filename().string();
        if (name.rfind("portrait", 0) == 0 && entry.path().extension() == ".png")
            return Resources::loadTexture(registry, entry.path());
    }
    return nullptr;
}

PokemonSprite loadSprite(entt::registry& registry, int id)
{
    PokemonSprite sprite;
    const auto dir = spriteDir(id);
    sprite.portrait = loadPortrait(registry, dir.parent_path());
    sf::Vector2i frame;
    if (!readFrameSize(dir / "AnimData.xml", "Idle", frame))
        return sprite; // pas de sprite : carre colore
    sprite.texture = Resources::loadTexture(registry, dir / "Idle-Anim.png");
    sprite.frame = sf::IntRect({0, 0}, frame); // frame 0, ligne 0 = face bas
    return sprite;
}

} // namespace

int hpAtLevel(int base, int level) { return 2 * base * level / 100 + level + 10; }
int statAtLevel(int base, int level) { return 2 * base * level / 100 + 5; }

entt::entity createPokemon(entt::registry& registry, int id, int level)
{
    const auto& db = registry.ctx().get<GameDatabase>();
    const auto it = db.species.find(id);
    if (it == db.species.end())
        throw std::runtime_error("Pokemon inconnu dans pokemon.json : " + std::to_string(id));
    const SpeciesData& species = it->second;

    const auto entity = registry.create();
    registry.emplace<PokemonInfo>(entity, id, species.name, level, 0, species.movePoints, entt::null);

    PokemonStats stats;
    stats.maxHp = hpAtLevel(species.base.hp, level);
    stats.hp = stats.maxHp;
    stats.attack = statAtLevel(species.base.atk, level);
    stats.spAttack = statAtLevel(species.base.spAtk, level);
    stats.defense = statAtLevel(species.base.def, level);
    stats.spDefense = statAtLevel(species.base.spDef, level);
    stats.speed = statAtLevel(species.base.speed, level);
    registry.emplace<PokemonStats>(entity, stats);

    registry.emplace<PokemonSprite>(entity, loadSprite(registry, id));

    PokemonMovePool pool;
    for (const auto& moveId : species.moves) {
        const MoveData& data = db.moves.at(moveId);
        const auto move = registry.create();
        registry.emplace<MoveInfo>(move, data.name, data.pp, data.pp, data.power, data.category,
                                   data.accuracy, data.rangeMin, data.rangeMax);
        pool.moves[pool.count++] = move;
    }
    registry.emplace<PokemonMovePool>(entity, pool);

    return entity;
}

void markStageEntity(entt::registry& registry, entt::entity pokemon)
{
    registry.emplace_or_replace<StageEntity>(pokemon);
    const auto& pool = registry.get<PokemonMovePool>(pokemon);
    for (int i = 0; i < pool.count; ++i)
        registry.emplace_or_replace<StageEntity>(pool.moves[i]);
}

} // namespace pe::PokemonFactory
