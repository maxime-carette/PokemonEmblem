// Calque d'interface : panneau a droite de l'ecran, dessine par-dessus le jeu
// avec la vue par defaut (coordonnees ecran fixes).
#include "pe/Layout.hpp"
#include "pe/Renderer.hpp"
#include "pe/Resources.hpp"
#include "pe/components/MapComponents.hpp"
#include "pe/components/MoveComponents.hpp"
#include "pe/components/PokemonComponents.hpp"
#include "pe/components/StageComponents.hpp"

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Text.hpp>

#include <algorithm>
#include <string>

namespace pe::Renderer {

namespace {

constexpr float kPadding = 16.f;
constexpr float kMoveBoxHeight = 68.f;
constexpr int kPortraitSize = 40; // les portraits Donjon Mystere sont des planches de 40x40

const sf::Color kPanelColor(18, 22, 34, 225);
const sf::Color kBoxColor(34, 40, 58, 230);
const sf::Color kTextColor(235, 238, 245);
const sf::Color kDimTextColor(150, 158, 178);
const sf::Color kAllyColor(90, 150, 255);
const sf::Color kEnemyColor(240, 90, 90);

// Contexte de dessin du panneau.
struct Panel {
    sf::RenderTarget& target;
    const sf::Font* font;
    float x;      // bord gauche du panneau
    float width;
};

void rect(const Panel& p, sf::Vector2f pos, sf::Vector2f size, sf::Color fill,
          sf::Color outline = sf::Color::Transparent)
{
    sf::RectangleShape shape(size);
    shape.setPosition(pos);
    shape.setFillColor(fill);
    if (outline != sf::Color::Transparent) {
        shape.setOutlineColor(outline);
        shape.setOutlineThickness(-1.f);
    }
    p.target.draw(shape);
}

// Texte UTF-8 (accents des noms). Renvoie la largeur dessinee ; ne fait rien sans police.
float text(const Panel& p, const std::string& utf8, sf::Vector2f pos, unsigned size,
           sf::Color color = kTextColor)
{
    if (!p.font)
        return 0.f;
    sf::Text t(*p.font, sf::String::fromUtf8(utf8.begin(), utf8.end()), size);
    t.setPosition(pos);
    t.setFillColor(color);
    p.target.draw(t);
    return t.getLocalBounds().size.x;
}

void textRight(const Panel& p, const std::string& utf8, sf::Vector2f rightTop, unsigned size, sf::Color color)
{
    if (!p.font)
        return;
    sf::Text t(*p.font, sf::String::fromUtf8(utf8.begin(), utf8.end()), size);
    t.setPosition({rightTop.x - t.getLocalBounds().size.x - t.getLocalBounds().position.x, rightTop.y});
    t.setFillColor(color);
    p.target.draw(t);
}

void separator(const Panel& p, float y)
{
    rect(p, {p.x + kPadding, y}, {p.width - 2.f * kPadding, 1.f}, sf::Color(70, 78, 100));
}

std::string tileLabel(TileModifier modifier)
{
    switch (modifier) {
    case TileModifier::None:     return "Sol";
    case TileModifier::Attack:   return "Bonus attaque";
    case TileModifier::SpAttack: return "Bonus attaque spé.";
    case TileModifier::Defense:  return "Bonus défenses";
    case TileModifier::Heal:     return "Soin";
    case TileModifier::Wall:     return "Mur (infranchissable)";
    case TileModifier::Water:    return "Eau (infranchissable)";
    }
    return "";
}

// --- Bandeau : tour et phase ---------------------------------------------

float drawPhaseBanner(entt::registry& registry, const Panel& p, float y)
{
    const auto& state = registry.ctx().get<StageState>();
    const bool player = state.phase == Phase::Player;

    rect(p, {p.x, y}, {p.width, 64.f}, player ? sf::Color(30, 60, 130, 230) : sf::Color(120, 30, 40, 230));
    text(p, "Tour " + std::to_string(state.turn), {p.x + kPadding, y + 8.f}, 22);
    text(p, player ? "Phase joueur" : "Phase ennemie", {p.x + kPadding, y + 36.f}, 16, kTextColor);

    if (player) {
        int total = 0, acted = 0;
        for (auto [entity, info] : registry.view<PokemonInfo, Playable>().each()) {
            if (info.tile == entt::null)
                continue;
            ++total;
            acted += registry.all_of<HasActed>(entity) ? 1 : 0;
        }
        textRight(p, std::to_string(acted) + " / " + std::to_string(total) + " ont joué",
                  {p.x + p.width - kPadding, y + 38.f}, 14, kDimTextColor);
    }
    return y + 64.f;
}

// --- hoverDetails : pokemon et case survoles ------------------------------

void statLine(const Panel& p, const std::string& label, int value, sf::Vector2f pos)
{
    text(p, label, pos, 14, kDimTextColor);
    textRight(p, std::to_string(value), {pos.x + 120.f, pos.y}, 14, kTextColor);
}

float drawPokemonDetails(entt::registry& registry, const Panel& p, entt::entity pokemon, float y)
{
    const auto& info = registry.get<PokemonInfo>(pokemon);
    const auto& stats = registry.get<PokemonStats>(pokemon);
    const auto& sprite = registry.get<PokemonSprite>(pokemon);
    const bool playable = registry.all_of<Playable>(pokemon);
    const float x = p.x + kPadding;

    // Portrait (premiere case de la planche = expression normale), x2
    const sf::Vector2f portraitPos{x, y};
    rect(p, portraitPos, {80.f, 80.f}, kBoxColor, playable ? kAllyColor : kEnemyColor);
    if (sprite.portrait) {
        sf::Sprite portrait(*sprite.portrait, sf::IntRect({0, 0}, {kPortraitSize, kPortraitSize}));
        portrait.setScale({2.f, 2.f});
        portrait.setPosition(portraitPos);
        p.target.draw(portrait);
    }

    const float tx = x + 96.f;
    text(p, info.name, {tx, y}, 20);
    text(p, "Niv. " + std::to_string(info.level), {tx, y + 28.f}, 14, kDimTextColor);
    text(p, playable ? "Allié" : "Ennemi", {tx + 64.f, y + 28.f}, 14, playable ? kAllyColor : kEnemyColor);
    if (registry.all_of<HasActed>(pokemon))
        text(p, "A déjà joué", {tx, y + 50.f}, 14, kDimTextColor);
    y += 92.f;

    // Barre de PV
    const float barWidth = p.width - 2.f * kPadding;
    const float ratio = stats.maxHp > 0 ? std::clamp(static_cast<float>(stats.hp) / stats.maxHp, 0.f, 1.f) : 0.f;
    text(p, "PV", {x, y}, 14, kDimTextColor);
    textRight(p, std::to_string(stats.hp) + " / " + std::to_string(stats.maxHp), {x + barWidth, y}, 14, kTextColor);
    y += 22.f;
    rect(p, {x, y}, {barWidth, 8.f}, sf::Color(50, 55, 70));
    const sf::Color hpColor = ratio > 0.5f ? sf::Color(80, 210, 110)
                            : ratio > 0.2f ? sf::Color(240, 200, 60) : sf::Color(235, 70, 70);
    rect(p, {x, y}, {barWidth * ratio, 8.f}, hpColor);
    y += 18.f;

    // Stats sur deux colonnes
    const float col2 = x + 150.f;
    statLine(p, "Attaque", stats.attack, {x, y});
    statLine(p, "Att. spé.", stats.spAttack, {col2, y});
    y += 20.f;
    statLine(p, "Défense", stats.defense, {x, y});
    statLine(p, "Déf. spé.", stats.spDefense, {col2, y});
    y += 20.f;
    statLine(p, "Vitesse", stats.speed, {x, y});
    statLine(p, "Mouvement", info.movePoints, {col2, y});
    return y + 26.f;
}

float drawHoverDetails(entt::registry& registry, const Panel& p, float y)
{
    const auto& mouse = registry.ctx().get<MouseInfo>();
    y += 12.f;

    if (mouse.hoveredPokemon != entt::null && registry.valid(mouse.hoveredPokemon))
        y = drawPokemonDetails(registry, p, mouse.hoveredPokemon, y);

    if (mouse.hoveredTile != entt::null && registry.valid(mouse.hoveredTile)) {
        const auto& tile = registry.get<TileInfo>(mouse.hoveredTile);
        text(p, "Case (" + std::to_string(tile.pos.x) + ", " + std::to_string(tile.pos.y) + ")",
             {p.x + kPadding, y}, 14, kDimTextColor);
        textRight(p, tileLabel(tile.modifier), {p.x + p.width - kPadding, y}, 14, kTextColor);
        y += 24.f;
    }
    return y;
}

// --- Panneau de combat : attaques du pokemon survole -----------------------

float drawCombatPanel(entt::registry& registry, const Panel& p, float y)
{
    const auto& mouse = registry.ctx().get<MouseInfo>();
    const entt::entity pokemon = mouse.hoveredPokemon;
    if (pokemon == entt::null || !registry.valid(pokemon) || !registry.all_of<PokemonMovePool>(pokemon))
        return y;

    separator(p, y);
    y += 10.f;
    text(p, "Attaques", {p.x + kPadding, y}, 16);
    y += 28.f;

    const auto& pool = registry.get<PokemonMovePool>(pokemon);
    const float boxWidth = p.width - 2.f * kPadding;
    for (int i = 0; i < pool.count; ++i) {
        const auto& move = registry.get<MoveInfo>(pool.moves[i]);
        const float x = p.x + kPadding;
        rect(p, {x, y}, {boxWidth, kMoveBoxHeight}, kBoxColor);

        const bool physical = move.category == MoveCategory::Physical;
        const sf::Color catColor = physical ? sf::Color(240, 140, 60) : sf::Color(110, 150, 255);
        rect(p, {x, y}, {4.f, kMoveBoxHeight}, catColor);

        text(p, move.name, {x + 12.f, y + 5.f}, 16);
        textRight(p, physical ? "Physique" : "Spéciale", {x + boxWidth - 8.f, y + 7.f}, 13, catColor);

        const std::string range = move.rangeMin == move.rangeMax
                                      ? std::to_string(move.rangeMin)
                                      : std::to_string(move.rangeMin) + "-" + std::to_string(move.rangeMax);
        // Deux lignes de details (une seule deborde avec la police pixel)
        text(p, "Puissance " + std::to_string(move.power), {x + 12.f, y + 28.f}, 13, kDimTextColor);
        textRight(p, "Précision " + std::to_string(move.accuracy), {x + boxWidth - 8.f, y + 28.f}, 13,
                  kDimTextColor);
        text(p, "PP " + std::to_string(move.pp) + " / " + std::to_string(move.maxPp), {x + 12.f, y + 46.f}, 13,
             kDimTextColor);
        textRight(p, "Portée " + range, {x + boxWidth - 8.f, y + 46.f}, 13, kDimTextColor);
        y += kMoveBoxHeight + 8.f;
    }
    return y;
}

} // namespace

void renderInterface(entt::registry& registry, sf::RenderTarget& target)
{
    // Le calque se dessine en coordonnees ecran, independamment de la camera.
    target.setView(target.getDefaultView());

    const sf::Vector2u size = target.getSize();
    const auto* ui = registry.ctx().find<UiResources>();
    const Panel panel{target, ui && ui->font ? &*ui->font : nullptr, Layout::mapAreaWidth(size),
                      Layout::kPanelWidth};

    rect(panel, {panel.x, 0.f}, {panel.width, static_cast<float>(size.y)}, kPanelColor);
    rect(panel, {panel.x, 0.f}, {2.f, static_cast<float>(size.y)}, sf::Color(70, 78, 100));

    float y = drawPhaseBanner(registry, panel, 0.f);
    y = drawHoverDetails(registry, panel, y);
    drawCombatPanel(registry, panel, y);
}

} // namespace pe::Renderer
