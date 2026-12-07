// Tests sans framework : chaque CHECK qui echoue affiche la ligne, le code de sortie = nb d'echecs.
#include "pe/Database.hpp"
#include "pe/Game.hpp"
#include "pe/MapLoader.hpp"
#include "pe/MouseHelper.hpp"
#include "pe/PhaseHelper.hpp"
#include "pe/PokemonFactory.hpp"
#include "pe/RangeHelper.hpp"
#include "pe/components/MapComponents.hpp"
#include "pe/components/MoveComponents.hpp"
#include "pe/components/PokemonComponents.hpp"
#include "pe/components/StageComponents.hpp"

#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

static int g_failures = 0;
#define CHECK(cond)                                                                       \
    do {                                                                                  \
        if (!(cond)) {                                                                    \
            ++g_failures;                                                                 \
            std::cerr << "  ECHEC ligne " << __LINE__ << " : " #cond << '\n';             \
        }                                                                                 \
    } while (0)

template <typename F>
static bool throws(F&& f)
{
    try {
        f();
    } catch (const std::exception&) {
        return true;
    }
    return false;
}

static void writeFile(const fs::path& path, const std::string& content)
{
    std::ofstream(path) << content;
}

// --- Mini-cartes pour le BFS -------------------------------------------------

static pe::MapLoader::Terrain terrainFrom(const std::vector<std::string>& rows)
{
    pe::MapLoader::Terrain t;
    t.height = static_cast<int>(rows.size());
    t.width = static_cast<int>(rows[0].size());
    for (const auto& row : rows)
        for (char c : row)
            t.cells.push_back(c == '#' ? pe::TileModifier::Wall
                              : c == '~' ? pe::TileModifier::Water
                                         : pe::TileModifier::None);
    return t;
}

static entt::entity addPokemon(entt::registry& r, int x, int y, int movePoints, bool playable, int rangeMin = 1,
                               int rangeMax = 1)
{
    const auto e = r.create();
    r.emplace<pe::PokemonInfo>(e, 0, "test", 1, 0, movePoints, pe::RangeHelper::tileAt(r, {x, y}));
    const auto move = r.create();
    r.emplace<pe::MoveInfo>(move, "move", 10, 10, 40, pe::MoveCategory::Physical, 100, rangeMin, rangeMax);
    pe::PokemonMovePool pool;
    pool.moves[pool.count++] = move;
    r.emplace<pe::PokemonMovePool>(e, pool);
    if (playable)
        r.emplace<pe::Playable>(e);
    return e;
}

static size_t reachable(entt::registry& r, entt::entity p)
{
    return pe::RangeHelper::reachableTiles(r, p).size();
}

static void testRanges()
{
    std::cout << "BFS / portees\n";
    {   // Terrain ouvert : losange de 13 cases pour 2 PM
        entt::registry r;
        pe::MapLoader::createMap(r, terrainFrom({".....", ".....", ".....", ".....", "....."}), 24, {});
        const auto p = addPokemon(r, 2, 2, 2, true);
        CHECK(reachable(r, p) == 13);
    }
    {   // Mur : on ne passe pas
        entt::registry r;
        pe::MapLoader::createMap(r, terrainFrom({".#..."}), 24, {});
        CHECK(reachable(r, addPokemon(r, 0, 0, 5, true)) == 1);
    }
    {   // Eau : on ne passe pas, on contourne
        entt::registry r;
        pe::MapLoader::createMap(r, terrainFrom({".~.", "..."}), 24, {});
        const auto p = addPokemon(r, 0, 0, 4, true);
        const auto tiles = pe::RangeHelper::reachableTiles(r, p);
        CHECK(tiles.size() == 5); // tout sauf l'eau (le coin haut-droit coute 4 en contournant)
        bool hasWater = false;
        for (auto t : tiles)
            hasWater |= r.get<pe::TileInfo>(t).modifier == pe::TileModifier::Water;
        CHECK(!hasWater);
    }
    {   // Ennemi : bloque le passage
        entt::registry r;
        pe::MapLoader::createMap(r, terrainFrom({"....."}), 24, {});
        const auto p = addPokemon(r, 0, 0, 4, true);
        addPokemon(r, 2, 0, 4, false);
        CHECK(reachable(r, p) == 2);
    }
    {   // Allie : se traverse, mais on ne s'y arrete pas
        entt::registry r;
        pe::MapLoader::createMap(r, terrainFrom({"....."}), 24, {});
        const auto p = addPokemon(r, 0, 0, 2, true);
        addPokemon(r, 1, 0, 4, true);
        CHECK(reachable(r, p) == 2); // depart + case 2
        r.get<pe::PokemonInfo>(p).movePoints = 1;
        CHECK(reachable(r, p) == 1);
    }
    {   // Bord de carte
        entt::registry r;
        pe::MapLoader::createMap(r, terrainFrom({"...", "...", "..."}), 24, {});
        CHECK(reachable(r, addPokemon(r, 0, 0, 1, true)) == 3);
    }
    {   // Portee d'attaque 1-2 autour des cases de deplacement
        entt::registry r;
        pe::MapLoader::createMap(r, terrainFrom({"......"}), 24, {});
        const auto p = addPokemon(r, 0, 0, 1, true, 1, 2);
        const auto move = pe::RangeHelper::reachableTiles(r, p);
        CHECK(move.size() == 2);
        CHECK(pe::RangeHelper::attackTiles(r, p, move).size() == 2); // cases 2 et 3
    }
    {   // Attaque : un ennemi est vise, un allie non
        entt::registry r;
        pe::MapLoader::createMap(r, terrainFrom({"....."}), 24, {});
        const auto p = addPokemon(r, 0, 0, 0, true, 1, 4);
        addPokemon(r, 2, 0, 0, true);
        addPokemon(r, 4, 0, 0, false);
        const auto tiles = pe::RangeHelper::attackTiles(r, p, pe::RangeHelper::reachableTiles(r, p));
        CHECK(tiles.size() == 3); // cases 1, 3, 4
    }
    {   // showRanges / clearRanges posent et retirent les TileRange
        entt::registry r;
        pe::MapLoader::createMap(r, terrainFrom({"....."}), 24, {});
        const auto p = addPokemon(r, 0, 0, 1, true, 1, 1);
        pe::RangeHelper::showRanges(r, p);
        size_t moveCount = 0, attackCount = 0;
        for (auto [e, range] : r.view<pe::TileRange>().each())
            (range.kind == pe::TileRange::Kind::Move ? moveCount : attackCount)++;
        CHECK(moveCount == 2);
        CHECK(attackCount == 1);
        pe::RangeHelper::clearRanges(r);
        CHECK(r.view<pe::TileRange>().empty());
    }
}

static void testPmdmap(const fs::path& tmp)
{
    std::cout << "Lecture .pmdmap\n";
    writeFile(tmp / "t.pmdmap", "PMDMAP 1\ntileset x.png\nsize 3 2\nseed 1\nterrain\n#.~\r\n...\noverrides\n0 0 3 4\n");
    const auto t = pe::MapLoader::readPmdmap(tmp / "t.pmdmap");
    CHECK(t.width == 3 && t.height == 2);
    CHECK(t.cells[0] == pe::TileModifier::Wall);
    CHECK(t.cells[1] == pe::TileModifier::None);
    CHECK(t.cells[2] == pe::TileModifier::Water);
    writeFile(tmp / "short.pmdmap", "size 3 2\nterrain\n#.\n...\n");
    CHECK(throws([&] { pe::MapLoader::readPmdmap(tmp / "short.pmdmap"); }));
    CHECK(throws([&] { pe::MapLoader::readPmdmap(tmp / "absent.pmdmap"); }));

    // Le terrain du stage 01 : murs et eau infranchissables
    const auto stage = pe::MapLoader::readPmdmap("res/stage/01/background.pmdmap");
    CHECK(stage.width == 10 && stage.height == 15);
    CHECK(pe::isBlocked(stage.cells[0]));
}

static void testStats()
{
    std::cout << "Stats au niveau\n";
    CHECK(pe::PokemonFactory::hpAtLevel(50, 5) == 20);   // Gobou niv. 5
    CHECK(pe::PokemonFactory::statAtLevel(70, 5) == 12);
}

static void testStage(const fs::path& tmp)
{
    std::cout << "Partie / stage\n";
    entt::registry r;
    pe::initData(r);
    const auto roster = pe::createNewGame(r);
    CHECK(roster.size() == 4);
    for (auto p : roster) {
        CHECK(r.all_of<pe::Playable>(p));
        CHECK(r.get<pe::PokemonInfo>(p).level == 5);
        CHECK(r.get<pe::PokemonSprite>(p).texture != nullptr); // sprites Donjon Mystere trouves
    }
    const size_t rosterMoves = r.view<pe::MoveInfo>().size();
    CHECK(rosterMoves == 14);

    pe::loadStage(r, roster, "res/stage/01/map.json");
    CHECK(r.view<pe::MapInfo>().size() == 1);
    CHECK(r.view<pe::TileInfo>().size() == 150);
    CHECK(r.view<pe::PokemonInfo>().size() == 7);
    for (auto p : roster)
        CHECK(r.get<pe::PokemonInfo>(p).tile != entt::null);

    pe::unloadStage(r);
    CHECK(r.view<pe::MapInfo>().empty());
    CHECK(r.view<pe::TileInfo>().empty());
    CHECK(r.view<pe::PokemonInfo>().size() == 4);       // seuls nos pokemon restent
    CHECK(r.view<pe::MoveInfo>().size() == rosterMoves); // les attaques ennemies sont detruites
    for (auto p : roster) {
        CHECK(r.valid(p));
        CHECK(r.get<pe::PokemonInfo>(p).tile == entt::null);
    }

    // On peut recharger le stage apres l'avoir quitte
    pe::loadStage(r, roster, "res/stage/01/map.json");
    CHECK(r.view<pe::PokemonInfo>().size() == 7);
    pe::unloadStage(r);

    const std::string terrain = fs::absolute("res/stage/01/background.pmdmap").generic_string();
    const std::string background = fs::absolute("res/stage/01/background.png").generic_string();

    // Spawn sur un mur -> erreur, et rien ne reste
    writeFile(tmp / "wall.json", R"({ "background": "none.png", "terrain": ")" + terrain +
                                     R"(", "playerSpawns": [ { "x": 0, "y": 0 } ], "enemies": [] })");
    CHECK(throws([&] { pe::loadStage(r, roster, tmp / "wall.json"); }));
    CHECK(r.view<pe::MapInfo>().empty());
    CHECK(r.view<pe::TileInfo>().empty());

    // Ennemi dans l'eau -> erreur
    writeFile(tmp / "water.json", R"({ "background": "none.png", "terrain": ")" + terrain +
                                      R"(", "playerSpawns": [], "enemies": [ { "pokemonId": 504, "x": 3, "y": 5 } ] })");
    CHECK(throws([&] { pe::loadStage(r, roster, tmp / "water.json"); }));

    // PNG de mauvaise taille -> erreur
    writeFile(tmp / "small.pmdmap", "size 5 5\nterrain\n.....\n.....\n.....\n.....\n.....\n");
    writeFile(tmp / "size.json", R"({ "background": ")" + background +
                                     R"(", "terrain": "small.pmdmap", "playerSpawns": [] })");
    CHECK(throws([&] { pe::loadStage(r, roster, tmp / "size.json"); }));

    // Pokemon inconnu -> erreur
    writeFile(tmp / "unknown.json", R"({ "background": "none.png", "terrain": ")" + terrain +
                                        R"(", "playerSpawns": [], "enemies": [ { "pokemonId": 9999, "x": 2, "y": 2 } ] })");
    CHECK(throws([&] { pe::loadStage(r, roster, tmp / "unknown.json"); }));
    CHECK(r.view<pe::PokemonInfo>().size() == 4);
}

static void testDatabase(const fs::path& tmp)
{
    std::cout << "Base de donnees\n";
    const auto db = pe::loadDatabase("res/data/pokemon.json", "res/data/moves.json");
    CHECK(db.species.size() == 5);
    CHECK(db.species.at(258).movePoints == 4);
    CHECK(db.moves.at("water_gun").category == pe::MoveCategory::Special);

    writeFile(tmp / "moves.json", R"({ "tackle": { "name": "Charge", "category": "physical", "power": 40,
                                        "accuracy": 100, "pp": 35, "rangeMin": 1, "rangeMax": 1 } })");
    writeFile(tmp / "bad_pokemon.json", R"({ "1": { "name": "X", "base": { "hp": 1, "atk": 1, "def": 1,
                                        "spAtk": 1, "spDef": 1, "speed": 1 }, "movePoints": 3, "moves": ["foo"] } })");
    CHECK(throws([&] { pe::loadDatabase(tmp / "bad_pokemon.json", tmp / "moves.json"); }));
    writeFile(tmp / "five.json", R"({ "1": { "name": "X", "base": { "hp": 1, "atk": 1, "def": 1, "spAtk": 1,
                                  "spDef": 1, "speed": 1 }, "movePoints": 3,
                                  "moves": ["tackle", "tackle", "tackle", "tackle", "tackle"] } })");
    CHECK(throws([&] { pe::loadDatabase(tmp / "five.json", tmp / "moves.json"); }));
}

// Simule un clic gauche sur la case (x, y) (comme si la souris la survolait).
static void clickCell(entt::registry& r, int x, int y)
{
    auto& mouse = r.ctx().get<pe::MouseInfo>();
    mouse.hoveredTile = pe::RangeHelper::tileAt(r, {x, y});
    mouse.hoveredPokemon = pe::MouseHelper::pokemonOnTile(r, mouse.hoveredTile);
    pe::MouseHelper::onLeftClick(r);
}

static void testPhases()
{
    std::cout << "Phases / deplacement\n";
    entt::registry r;
    pe::initData(r);
    const auto roster = pe::createNewGame(r);
    pe::loadStage(r, roster, "res/stage/01/map.json");
    auto& state = r.ctx().get<pe::StageState>();
    auto& mouse = r.ctx().get<pe::MouseInfo>();
    CHECK(state.phase == pe::Phase::Player);
    CHECK(state.turn == 1);

    // Gobou (roster[1]) est en (4, 13), 4 PM.
    const auto gobou = roster[1];
    clickCell(r, 4, 13);
    CHECK(mouse.selectedPokemon == gobou);

    // Case hors de portee (mur) : refusee, Gobou reste selectionne mais ne bouge pas
    clickCell(r, 0, 0);
    CHECK(r.get<pe::PokemonInfo>(gobou).tile == pe::RangeHelper::tileAt(r, {4, 13}));
    CHECK(!r.all_of<pe::HasActed>(gobou));

    // Case bleue : il se deplace et a fini son tour
    clickCell(r, 4, 13);
    clickCell(r, 4, 10);
    CHECK(r.get<pe::PokemonInfo>(gobou).tile == pe::RangeHelper::tileAt(r, {4, 10}));
    CHECK(r.all_of<pe::HasActed>(gobou));
    CHECK(mouse.selectedPokemon == entt::null);
    CHECK(r.view<pe::TileRange>().empty());

    // Un pokemon qui a joue n'est plus selectionnable
    clickCell(r, 4, 10);
    CHECK(mouse.selectedPokemon == entt::null);

    // Un ennemi n'est pas selectionnable
    clickCell(r, 2, 2);
    CHECK(mouse.selectedPokemon == entt::null);

    pe::PhaseHelper::update(r);
    CHECK(state.phase == pe::Phase::Player); // il en reste 3

    // Les 3 autres restent sur place (clic sur leur propre case = fini)
    for (auto [x, y] : {std::pair{3, 12}, std::pair{5, 13}, std::pair{6, 12}}) {
        clickCell(r, x, y);
        clickCell(r, x, y);
    }
    CHECK(pe::PhaseHelper::allPlayersActed(r));

    pe::PhaseHelper::update(r);
    CHECK(state.phase == pe::Phase::Enemy);

    // En phase ennemie, les clics sont ignores
    r.clear<pe::HasActed>();
    clickCell(r, 3, 12);
    CHECK(mouse.selectedPokemon == entt::null);

    // Les ennemis ne font rien : retour au joueur, tour 2
    pe::PhaseHelper::update(r);
    CHECK(state.phase == pe::Phase::Player);
    CHECK(state.turn == 2);
    CHECK(r.view<pe::HasActed>().empty());

    pe::unloadStage(r);
}

int main()
{
    std::cout << std::unitbuf;
    fs::current_path(PE_SOURCE_DIR);
    const fs::path tmp = fs::temp_directory_path() / "pe_tests";
    fs::create_directories(tmp);

    try {
        testRanges();
        testPmdmap(tmp);
        testStats();
        testDatabase(tmp);
        testStage(tmp);
        testPhases();
    } catch (const std::exception& e) {
        std::cerr << "Exception inattendue : " << e.what() << '\n';
        ++g_failures;
    }

    fs::remove_all(tmp);
    if (g_failures == 0)
        std::cout << "Tous les tests passent.\n";
    else
        std::cout << g_failures << " echec(s).\n";
    return g_failures;
}
