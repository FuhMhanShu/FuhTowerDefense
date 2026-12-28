// Das Inventar: links Wilma mit acht Plätzen, rechts die Tasche in Fächern. Wer über einem Stück ruht, sieht es neben dem
// getragenen und darunter jede Änderung mit Pfeil und Balken. Regeln in items.hpp und gear.hpp, gezeichnet von der Engine.
#pragma once

#include "held.hpp"
#include "texts.hpp"

#include <fuhgame/hud/game_hud.hpp>

#include <string>
#include <utility>

namespace towerdefense {

/// Farbe je Seltenheit: grau, blau, violett, gold; Setteile grün.
inline fuhgl::math::Vec3 rarityColour(const GearItem& piece) {
    constexpr float colours[rarities + 1][3] = {{.62f, .60f, .56f}, {.24f, .50f, .88f}, {.66f, .36f, .90f}, {.98f, .66f, .10f}, {.24f, .68f, .34f}};
    const auto& c = colours[piece.set >= 0 ? std::size_t(rarities) : std::size_t(piece.rarity)];
    return {c[0], c[1], c[2]};
}
inline std::string gearPicture(const GearItem& piece) { return std::string("item-") + piece.type().id; }

inline fuhgame::hud::HudTip::Card gearCard(const Growth& growth, const GearItem& piece, std::string head) {
    fuhgame::hud::HudTip::Card card{std::move(head), gearPicture(piece), gearName(piece), tr("gear.sort", {{"sort", gearSort(piece)}, {"level", piece.level}})};
    card.tint = rarityColour(piece);
    for (const bool good : {true, false})
        for (int stat = 0; stat < gearStats; ++stat)
            if (const float value = piece.stats[std::size_t(stat)]; value != 0.f && (value > 0.f) == good) card.lines.push_back({statNames[std::size_t(stat)], statText(stat, value), good ? 1 : -1});
    if (piece.unique >= 0) {
        const auto& unique = uniqueKinds[std::size_t(piece.unique)];
        card.text = powerKindsOfGear[std::size_t(unique.power)].name.str() + ": " + powerKindsOfGear[std::size_t(unique.power)].text.str() + " " + unique.story.str();
    } else if (piece.set >= 0) {
        const auto& set = gearSets[std::size_t(piece.set)];
        const auto bonus = [](const Share& share) { return statText(share.stat, tidyStat(share.stat, gearValues[std::size_t(share.stat)][Epic] * share.share)) + " " + statNames[std::size_t(share.stat)].str(); };
        card.text = tr("gear.set-worn", {{"worn", growth.wornOf(piece.set)}, {"two", bonus(set.two)}, {"four", bonus(set.four)}, {"power", powerKindsOfGear[std::size_t(set.power)].text}});
    }
    return card;
}

inline fuhgame::hud::HudTip gearTip(const Growth& growth, const GearItem& piece, const GearVerdict& verdict) {
    fuhgame::hud::HudTip tip;
    tip.card = gearCard(growth, piece, tr("gear.in-bag"));
    const auto& worn = growth.worn[std::size_t(piece.slot)];
    if (worn) tip.other = gearCard(growth, worn, tr("gear.wearing"));
    tip.heading = tr(worn ? "gear.if-swapped" : "gear.if-worn");
    for (const auto& change : verdict.changes) tip.changes.push_back({change.label, change.before, change.after, change.by, change.verdict, change.from, change.to});
    const int percent = int(std::lround(std::abs(verdict.better) * 100.f));
    const std::string count = trn("gear.pros", verdict.pros) + ", " + trn("gear.cons", verdict.cons);
    tip.verdict = percent < 1 ? 0 : verdict.better > 0.f ? 1 : -1;
    tip.summary = tr(percent < 1 ? "gear.equal" : tip.verdict > 0 ? "gear.stronger" : "gear.weaker", {{"percent", percent}}) + ": " + count;
    tip.hint = tr("gear.hint", {{"gold", gearWorth(piece)}});
    return tip;
}

inline void inventoryHud(const fuhgame::entity::Registry& registry, fuhgame::hud::GameHud& hud) {
    const Growth growth = currentGrowth(registry);
    if (growth.view != Growth::GearView) return;
    using fuhgame::hud::HudInventory;
    HudInventory bag;
    bag.title = tr("gear.title");
    bag.slotsTitle = tr("hero.level", {{"level", growth.level()}});
    bag.figure = "wilma"; // der Lichtschein dahinter
    bag.hero = true;
    bag.columns = bagColumns;
    bag.rows = bagRows;
    struct Place { GearSlot slot; const char* picture; float x, y, w, h; };
    constexpr float left = .02f, right = .79f, wide = .19f;
    constexpr Place spots[gearSlots] = {{HeadGear, "item-helm", left, .02f, wide, .20f}, {ArmourGear, "item-mail", left, .25f, wide, .25f}, {HandGear, "item-gloves", left, .53f, wide, .20f}, {FootGear, "item-boots", left, .76f, wide, .22f},
                                        {WeaponGear, "item-sword", right, .02f, wide, .28f}, {ShieldGear, "item-round-shield", right, .33f, wide, .25f}, {AmuletGear, "item-rune", right, .61f, wide, .16f}, {BagGear, "item-pouch", right, .80f, wide, .18f}};
    for (const auto& spot : spots) {
        HudInventory::Slot place{spot.picture, slotNames[std::size_t(spot.slot)], spot.x, spot.y, spot.w, spot.h, std::nullopt};
        if (const auto& piece = growth.worn[std::size_t(spot.slot)]) {
            HudInventory::Item item;
            item.button = {"worn-" + std::to_string(spot.slot), gearPicture(piece), gearName(piece)};
            item.button.tint = rarityColour(piece);
            item.tip.card = gearCard(growth, piece, tr("gear.wearing"));
            item.tip.hint = tr("gear.take-off");
            place.item = std::move(item);
        }
        bag.slots.push_back(std::move(place));
    }
    int used = 0, junk = 0, gold = 0;
    for (std::size_t i = 0; i < growth.bag.size(); ++i) {
        const auto& piece = growth.bag[i];
        const auto& kind = piece.type();
        const auto verdict = compareGear(baseStats(), growth, piece, piece.slot);
        HudInventory::Item item;
        item.button = {"bag-" + std::to_string(i), gearPicture(piece), gearName(piece)};
        item.button.tint = rarityColour(piece);
        if (piece.fresh) item.button.badge = tr("gear.new");
        item.x = piece.x;
        item.y = piece.y;
        item.w = kind.w;
        item.h = kind.h;
        item.tip = gearTip(growth, piece, verdict);
        item.verdict = item.tip.verdict;
        bag.items.push_back(std::move(item));
        used += kind.w * kind.h;
        if (gearJunk(growth, piece)) ++junk, gold += gearWorth(piece);
    }
    bag.bagTitle = tr("gear.bag", {{"free", bagColumns * bagRows - used}});
    bag.text = growth.bag.empty() ? tr("gear.bag-empty") : tr("gear.bag-hint");
    const HeroStats stats = currentStats(growth);
    const auto whole = [](float value) { return std::to_string(int(std::lround(value))); };
    const auto tenth = [](float value) { return decimal(value); };
    bag.totals = {{"item-sword", tr("total.damage"), tenth(stats.damage / stats.interval)}, {"heart", tr("stat.health"), whole(stats.health)}, {"item-round-shield", tr("stat.armour"), whole(stats.armour * 100.f) + " %"},
                  {"item-boots", tr("stat.speed"), tenth(stats.speed)}, {"item-gloves", tr("total.pace"), tenth(1.f / stats.interval)}, {"item-rune", tr("total.wait"), whole(stats.wait * 100.f) + " %"},
                  {"item-fang", tr("stat.leech"), tenth(stats.leech)}, {"item-amber", tr("stat.rest"), tenth(stats.rest)}, {"gold-1", tr("stat.loot"), whole(stats.loot * 100.f) + " %"}, {"item-eye", tr("stat.rage"), whole(stats.rage * 100.f) + " %"}};
    bag.buttons.push_back({"bag-tidy", "turn", tr("gear.tidy")});
    fuhgame::hud::HudButton clear{"bag-clear", "gold-1", tr(junk > 0 ? "gear.clear-gold" : "gear.clear", {{"gold", gold}})};
    clear.enabled = junk > 0;
    bag.buttons.push_back(std::move(clear));
    bag.buttons.push_back({"gear", "close", tr("common.close"), "I"});
    hud.inventory = std::move(bag);
}

} // namespace towerdefense
