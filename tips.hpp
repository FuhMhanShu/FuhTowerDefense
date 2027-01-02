// Was ein Knopf bewirkt, sobald die Maus darauf ruht. Zahlen kommen aus denselben Tabellen wie das Spiel.
#pragma once

#include "hud.hpp"

namespace towerdefense {

using fuhgame::hud::HudTip;

inline HudTip plainTip(const HudButton& button, std::string text, std::string kind = {}) {
    HudTip tip;
    tip.card = {"", button.picture, button.title, std::move(kind), std::nullopt, {}, std::move(text)};
    return tip;
}

inline std::string metres(float value) { return tr("tip.metres", {{"value", shortNumber(value)}}); }
inline std::string secondsText(float value) { return tr("tip.seconds", {{"value", shortNumber(value)}}); }

/// Schaden, Tempo, Reichweite, Leben und was der Turm sonst kann.
inline std::vector<HudTip::Line> towerLines(int type, int level, int path, const Skills& skills) {
    const auto values = withSkills(type, levelOf(type, level, path), skills);
    std::vector<HudTip::Line> lines{{tr("tip.damage"), shortNumber(values.damage)}, {tr("tip.every"), secondsText(values.interval)}, {tr("tip.range"), metres(values.range)},
                                    {tr("tip.health"), shortNumber(towerHealth[std::size_t(level)])}};
    if (values.crew > 1) lines.push_back({tr("tip.crew"), std::to_string(values.crew)});
    if (values.splash > 0.f) lines.push_back({tr("tip.splash"), metres(values.splash)});
    if (values.slow > 0.f) lines.push_back({tr("tip.slow"), std::to_string(int(std::lround(values.slow * 100.f))) + " %"});
    if (values.pierce > 0) lines.push_back({tr("tip.pierce"), std::to_string(values.pierce)});
    if (values.pieces > 0) lines.push_back({tr("tip.pieces"), std::to_string(values.pieces)});
    if (values.fireSeconds > 0.f) lines.push_back({tr("tip.fire"), secondsText(values.fireSeconds)});
    if (values.mana > 0.f) lines.push_back({tr("tip.mana"), shortNumber(values.mana)});
    if (lines.size() > 9) lines.resize(9);
    return lines;
}

/// Vorher und nachher: was der Ausbau ändert. Weniger Sekunden zwischen zwei Schüssen sind besser.
inline std::vector<HudTip::Change> towerChanges(int type, int level, int path, int next, int nextPath, const Skills& skills) {
    const auto now = withSkills(type, levelOf(type, level, path), skills), then = withSkills(type, levelOf(type, next, nextPath), skills);
    std::vector<HudTip::Change> changes;
    const auto add = [&](std::string label, float before, float after, bool lessIsBetter = false) {
        if (std::abs(after - before) < .05f) return;
        const float most = std::max(before, after);
        changes.push_back({std::move(label), shortNumber(before), shortNumber(after), (after > before ? "+" : "-") + shortNumber(std::abs(after - before)),
                           (after > before) != lessIsBetter ? 1 : -1, before / most, after / most});
    };
    add(tr("tip.crew"), float(now.crew), float(then.crew));
    add(tr("tip.damage"), now.damage, then.damage);
    add(tr("tip.every"), now.interval, then.interval, true);
    add(tr("tip.range"), now.range, then.range);
    add(tr("tip.splash"), now.splash, then.splash);
    add(tr("tip.slow"), now.slow * 100.f, then.slow * 100.f);
    add(tr("tip.pierce"), float(now.pierce), float(then.pierce));
    add(tr("tip.pieces"), float(now.pieces), float(then.pieces));
    add(tr("tip.fire"), now.fireSeconds, then.fireSeconds);
    add(tr("tip.mana"), now.mana, then.mana, true);
    add(tr("tip.health"), towerHealth[std::size_t(level)], towerHealth[std::size_t(next)]);
    return changes;
}

inline void addTips(const fuhgame::entity::Registry& registry, GameHud& hud) {
    static const std::array<Word, 4> towerWords{"tip.archer", "tip.catapult", "tip.frost", "tip.magic"};
    static const std::array<Word, 3> trapWords{"tip.boulder", "tip.barrel", "tip.beam"};
    static const std::map<std::string, Word> words{
        {"chests", "tip.chests"}, {"home", "tip.home"}, {"halt", "tip.halt"}, {"gates", "tip.gates"}, {"remove", "tip.remove"}, {"row", "tip.row"}, {"night", "tip.night"}, {"map", "tip.map"},
        {"gear", "tip.gear"}, {"hero-skills", "tip.aspects"}, {"skills", "tip.skills"}, {"fetch", "tip.fetch"}, {"kit", "tip.kit"}, {"minimap", "tip.minimap"}, {"mode-build", "tip.build"}, {"mode-hero", "tip.hero"}};
    const auto towers = hudState<BuildSelection>(registry);
    const auto walls = hudState<Walls>(registry);
    const Growth growth = currentGrowth(registry);
    const auto tipFor = [&](const HudButton& button) -> std::optional<HudTip> {
        const std::string& id = button.id;
        const auto lineTip = [&](const auto& stage, const char* text) {
            HudTip tip = plainTip(button, tr(text));
            if (stage.health > 0.f) tip.card.lines.push_back({tr("tip.health"), shortNumber(stage.health)});
            return tip;
        };
        for (std::size_t type = 0; type < towerTypes.size(); ++type)
            if (id == "tower-" + std::to_string(type)) {
                HudTip tip = plainTip(button, towerWords[type].str());
                tip.card.lines = towerLines(int(type), 0, -1, towers.skills);
                return tip;
            }
        if (const auto found = towers.built.find(towers.slot); found != towers.built.end() && id.rfind("upgrade", 0) == 0) {
            const int type = found->second.type, level = found->second.level, way = found->second.path;
            if (id == "upgrade" && !button.enabled) return std::nullopt;
            const int path = id == "upgrade" ? way : id.back() - '0';
            HudTip tip = plainTip(button, id == "upgrade" ? std::string() : towerTypes[std::size_t(type)].paths[std::size_t(path)].text.str());
            tip.heading = tr("tip.upgrade");
            tip.changes = towerChanges(type, level, way, level + 1, path, towers.skills);
            return tip;
        }
        for (std::size_t i = 0; i < trapKinds.size(); ++i)
            if (id == std::string("place-") + trapKinds[i].id) {
                HudTip tip = plainTip(button, trapWords[i].str());
                tip.card.lines.push_back({tr("tip.damage"), shortNumber(trapKinds[i].damage)});
                return tip;
            }
        for (const auto& kind : lineKinds)
            if (id == std::string("place-") + kind.id) return lineTip(firstStage(kind), kind.one ? "tip.gate" : "tip.line");
        if (id == "section" && !walls.selected.empty() && button.picture != "fire" && button.picture != "hammer")
            return lineTip(stageOf(walls.selected, walls.stage.at(walls.selected) + 1), "tip.section");
        for (int i = 0; i < heroAbilities; ++i)
            if (const auto& kind = abilityKinds[std::size_t(i)]; id == kind.id) {
                HudTip tip = plainTip(button, kind.text.str());
                tip.card.lines.push_back({tr("tip.wait"), secondsText(growth.wait(HeroAbility(i)))});
                return tip;
            }
        for (const auto& kind : powerKinds)
            if (id == std::string("power-") + kind.id) return plainTip(button, kind.text.str());
        if (const auto word = words.find(id); word != words.end()) return plainTip(button, word->second.str());
        return std::nullopt;
    };
    for (auto* buttons : {&hud.modes, &hud.actions, &hud.corner})
        for (auto& button : *buttons) button.tip = tipFor(button);
    for (auto& meter : hud.meters)
        for (auto& button : meter.buttons) button.tip = tipFor(button);
    if (hud.map) hud.map->button.tip = tipFor(hud.map->button);
}

constexpr double dawnSeconds = 14.0; // so lange steht am Morgen das Ergebnis der Nacht

/// Am Morgen: was die Nacht gebracht und gekostet hat. Tutorial und Geschichte gehen vor.
inline void dawnHud(const fuhgame::entity::Registry& registry, GameHud& hud) {
    const auto waves = hudState<Waves>(registry);
    const auto& night = waves.last;
    if (hud.guide || night.day <= 0 || waves.time - night.ended > dawnSeconds || currentClock(registry).phase != Phase::Day) return;
    const auto walls = hudState<Walls>(registry);
    int damaged = 0;
    for (const auto& [id, stage] : walls.stage)
        if (const auto health = walls.health.find(id); stage > 0 && health != walls.health.end()) damaged += health->second < stageOf(id, stage).health - .5f;
    std::string text = trn("dawn.undead", night.defeated) + ", " + tr("dawn.gold", {{"gold", int(std::lround(night.gold))}}) + ". ";
    text += (night.lives > 0 ? trn("dawn.lives", night.lives) : tr("dawn.no-loss")) + ".";
    if (damaged > 0) text += " " + trn("dawn.damaged", damaged) + ".";
    hud.guide = fuhgame::hud::HudGuide{"sun", tr("dawn.title", {{"day", night.day}}), std::move(text), 0, 0};
}

/// Die fertige Anzeige.
inline GameHud explainedHud(const fuhgame::entity::Registry& registry) {
    GameHud hud = gameHud(registry);
    if (!currentLevel(registry).dungeon) dawnHud(registry, hud);
    if (!hud.board && !hud.inventory) addTips(registry, hud);
    return hud;
}

} // namespace towerdefense
