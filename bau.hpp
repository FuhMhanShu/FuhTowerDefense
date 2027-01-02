// Bauzeit: Was bezahlt ist, steht erst als Baustelle da. Zwei Bautrupps arbeiten der Reihe nach, Wilma hilft in der Nähe mit.
// Türme schießen erst fertig, Mauern gewinnen dabei an Kraft, Fallen werden erst dann scharf. Dauern in balance.json ("build").
#pragma once

#include "farm.hpp"
#include "sections.hpp"
#include "slots.hpp"
#include "traps.hpp"
#include "walls.hpp"

#include <fuhgame/hud/game_hud.hpp>
#include <fuhgame/runtime/game_sounds.hpp>
#include <fuhgame/runtime/hero.hpp>

#include <algorithm>
#include <functional>
#include <set>

namespace towerdefense {

constexpr int towerStages = 3; ///< so oft wächst das Mauerwerk eines neuen Turms sichtbar

/// Sekunden für das, was gerade bezahlt wurde; 0: sofort fertig.
inline float buildSeconds(const std::string& id, int level, bool repair = false, int type = 0) { // `type`: Turmart
    const auto of = [&](const auto& list) { return list.empty() ? 0.f : list[std::size_t(std::clamp(level, 0, int(list.size()) - 1))]; };
    if (repair) return repairSeconds;
    if (trapKind(id)) return trapSeconds;
    if (isDitch(id)) return of(ditchBuildSeconds);
    if (isSection(id)) return of(wallSeconds);
    return of(towerSeconds[std::size_t(std::clamp(type, 0, int(towerSeconds.size()) - 1))]);
}

/// Ein Schritt für alle Baustellen: die ersten `crews` kommen voran. `helped`: Wilma steht daneben. Gibt die fertigen zurück.
inline std::vector<Work> stepWorks(Works& works, float seconds, const std::function<bool(const Work&)>& helped) {
    std::vector<Work> finished;
    int busy = 0;
    for (auto& work : works.all) {
        if (busy++ >= buildCrews) break;
        work.done += seconds * (helped(work) ? buildHelp : 1.f);
    }
    for (auto at = works.all.begin(); at != works.all.end();)
        if (at->done >= at->total) finished.push_back(*at), at = works.all.erase(at);
        else ++at;
    return finished;
}
/// Sekunden, bis alles steht, wenn niemand hilft.
inline float worksLeft(const Works& works) {
    std::vector<float> crews(std::size_t(std::max(1, buildCrews)), 0.f);
    for (const auto& work : works.all) *std::min_element(crews.begin(), crews.end()) += std::max(0.f, work.total - work.done);
    return *std::max_element(crews.begin(), crews.end());
}

inline fuhgame::project::NativeSystem buildSystem() {
    using namespace fuhgame;
    // Vor Mauern, Fallen und Türmen: Die entfernen die Zahlungen, hier werden sie nur gelesen.
    return {{"tower-defense.build", entity::Phase::Fixed, -2, {entity::ComponentAccess::write<Works>(), entity::ComponentAccess::write<Walls>()}},
            [](entity::Registry& registry, const entity::SystemStep& step) {
                entity::Entity state{};
                bool found = false;
                registry.each<Works>([&](entity::Entity entity, Works&) { state = entity; found = true; });
                if (!found) {
                    state = registry.create();
                    registry.emplace<Works>(state, kept<Works>(registry, "works"));
                    return;
                }
                Works works = *registry.get<Works>(state);
                Walls* walls = nullptr;
                const BuildSelection* towers = nullptr;
                const Traps* traps = nullptr;
                registry.each<Walls>([&](entity::Entity, Walls& value) { walls = &value; });
                registry.each<BuildSelection>([&](entity::Entity, BuildSelection& value) { towers = &value; });
                registry.each<Traps>([&](entity::Entity, Traps& value) { traps = &value; });
                if (!walls || !towers || !traps) return;

                // Abgerissen oder zerstört: keine Baustelle mehr
                works.all.erase(std::remove_if(works.all.begin(), works.all.end(), [&](const Work& work) {
                    if (trapKind(work.id)) return !traps->armed.count(work.id);
                    if (isSection(work.id)) { const auto stage = walls->stage.find(work.id); return stage == walls->stage.end() || stage->second == 0; }
                    return !towers->built.count(work.id);
                }), works.all.end());

                std::set<std::string> beside; // hier packt Wilma mit an
                registry.each<runtime::Hero>([&](entity::Entity, runtime::Hero& hero) { if (hero.striking.empty()) beside.insert(hero.nearby.begin(), hero.nearby.end()); });
                works.helping = false;
                const float seconds = float(step.seconds);
                int active = 0;
                for (const auto& work : works.all) { // Mauern wachsen mit der Arbeit
                    if (active++ >= buildCrews) break;
                    const auto health = walls->health.find(work.id);
                    if (health == walls->health.end() || isDitch(work.id)) continue;
                    const float full = stageOf(work.id, walls->stage[work.id]).health;
                    const float more = (full - work.from) * seconds / work.total;
                    registry.each<runtime::Obstacle>([&](entity::Entity, runtime::Obstacle& obstacle) {
                        if (obstacle.at == work.id) obstacle.health = health->second = std::min(full, obstacle.health + more);
                    });
                }
                std::vector<entity::Entity> used; // ein bezahlter Bausatz
                bool kit = false;
                registry.each<runtime::Spent>([&](entity::Entity entity, runtime::Spent& spent) { if (spent.id == "kit") used.push_back(entity), kit = kit || spent.paid; });
                for (const auto entity : used) registry.destroy(entity);
                if (!used.empty()) works.ordered = false;
                if (kit) {
                    if (const auto id = useKit(works); id.empty()) registry.emplace<runtime::VariableRequest>(registry.create(), runtime::VariableRequest{kitVariable, 1.0}); // inzwischen fertig: zurück damit
                    else if (const auto health = walls->health.find(id); health != walls->health.end() && !isDitch(id)) {
                        health->second = stageOf(id, walls->stage[id]).health;
                        registry.each<runtime::Obstacle>([&](entity::Entity, runtime::Obstacle& obstacle) { if (obstacle.at == id) obstacle.health = health->second; });
                    }
                }
                const auto finished = stepWorks(works, seconds, [&](const Work& work) {
                    const bool near = beside.count(work.id) > 0;
                    works.helping = works.helping || near;
                    return near;
                });

                // Neue Baustellen
                registry.each<runtime::Spent>([&](entity::Entity, runtime::Spent& spent) {
                    if (!spent.paid || onTutorial(registry)) return;
                    Work work{spent.id, 0.f, 0.f, 0.f, false};
                    if (trapKind(spent.id)) work.total = buildSeconds(spent.id, 0);
                    else if (isSection(spent.id)) {
                        const auto order = walls->pending.find(spent.id);
                        const auto stage = walls->stage.find(spent.id);
                        const bool repair = order != walls->pending.end() && order->second;
                        work.total = buildSeconds(spent.id, stage == walls->stage.end() ? 0 : stage->second, repair);
                        work.from = -1.f; // die Kraft zu Beginn steht erst fest, wenn das Stück steht
                    } else if (spent.id.rfind("tower-slot-", 0) == 0) work.total = buildSeconds(spent.id, towers->ordered.level, false, towers->ordered.type), work.fresh = !towers->built.count(spent.id);
                    if (work.total <= 0.f) return;
                    works.all.erase(std::remove_if(works.all.begin(), works.all.end(), [&](const Work& other) { return other.id == work.id; }), works.all.end());
                    works.fresh.push_back(std::move(work));
                });
                *registry.get<Works>(state) = std::move(works);
                for (const auto& work : finished) {
                    registry.emplace<runtime::PlaySound>(registry.create(), runtime::PlaySound{"bau.fertig", work.id, {}});
                    registry.each<runtime::Attacker>([&](entity::Entity, runtime::Attacker& attacker) {
                        const auto tower = towers->built.find(attacker.at);
                        if (attacker.at == work.id && tower != towers->built.end()) attacker = attackerOf(attacker.at, tower->second, attacker.cooldown, towers->skills);
                    });
                }
            }};
}

/// Nach Mauern, Fallen und Türmen: Neues kommt auf die Liste, Türme im Bau schießen nicht, Gerüste stehen.
inline fuhgame::project::NativeSystem siteSystem() {
    using namespace fuhgame;
    return {{"tower-defense.sites", entity::Phase::Fixed, 2, {entity::ComponentAccess::write<Works>()}},
            [](entity::Registry& registry, const entity::SystemStep& step) {
                Works* works = nullptr;
                Walls* walls = nullptr;
                registry.each<Works>([&](entity::Entity, Works& value) { works = &value; });
                registry.each<Walls>([&](entity::Entity, Walls& value) { walls = &value; });
                if (!works || !walls) return;
                for (auto& work : works->fresh) {
                    if (const auto health = walls->health.find(work.id); work.from < 0.f && health != walls->health.end()) {
                        const float full = stageOf(work.id, walls->stage[work.id]).health;
                        work.from = isDitch(work.id) ? 0.f : .25f * full;
                        if (!isDitch(work.id)) {
                            health->second = work.from;
                            registry.each<runtime::Obstacle>([&](entity::Entity, runtime::Obstacle& obstacle) { if (obstacle.at == work.id) obstacle.health = work.from; });
                        }
                    }
                    works->all.push_back(std::move(work));
                }
                works->fresh.clear();
                if (currentClock(registry).pushed("kit") && !works->all.empty() && !works->ordered) {
                    works->ordered = true;
                    registry.emplace<runtime::SpendRequest>(registry.create(), runtime::SpendRequest{"kit", kitVariable, 1.0, {}});
                }

                registry.each<runtime::Attacker>([&](entity::Entity, runtime::Attacker& attacker) {
                    const auto* work = works->at(attacker.at);
                    if (!work) return;
                    attacker.range = 0.f; // wer baut, schießt nicht
                    if (!work->fresh) return;
                    attacker.turret.clear();
                    attacker.crew.clear();
                    attacker.model = "tower-bau-" + std::to_string(1 + std::min(towerStages - 1, int(float(towerStages) * work->share())));
                });

                // Gerüste: je Baustelle eines
                std::set<std::string> standing;
                std::vector<entity::Entity> gone;
                registry.each<Scaffold>([&](entity::Entity entity, Scaffold& one) {
                    const auto* work = works->at(one.id);
                    if (!work) { gone.push_back(entity); return; }
                    standing.insert(one.id);
                    auto* prop = registry.get<runtime::Prop>(entity);
                    if (prop) prop->frame = std::size_t(std::min(3, int(4.f * work->share())));
                });
                for (const auto entity : gone) registry.destroy(entity);
                for (const auto& work : works->all) {
                    if (standing.count(work.id)) continue;
                    const auto entity = registry.create();
                    registry.emplace<Scaffold>(entity, Scaffold{work.id});
                    registry.emplace<runtime::Prop>(entity, runtime::Prop{work.id + "#bau", trapKind(work.id) ? "bau-falle" : isSection(work.id) ? "bau-mauer" : "bau-turm"});
                }
                // Hämmern, solange gearbeitet wird
                works->hammer -= float(step.seconds);
                if (!works->all.empty() && works->hammer <= 0.f) {
                    registry.emplace<runtime::PlaySound>(registry.create(), runtime::PlaySound{"bau.hammer", works->all.front().id, {}});
                    works->hammer = works->helping ? .9f : 1.5f;
                }
            }};
}

inline void sitesHud(const fuhgame::entity::Registry& registry, fuhgame::hud::GameHud& hud) {
    Works works;
    registry.each<Works>([&](fuhgame::entity::Entity, const Works& value) { works = value; });
    if (works.all.empty()) return;
    const auto& first = works.all.front();
    fuhgame::hud::HudMeter meter{"hammer", trn("build.sites", long(works.all.size())), tr(works.helping ? "build.left-helped" : "build.left", {{"time", int(std::ceil(worksLeft(works)))}}), std::min(.99f, first.share()), fuhgl::math::Vec3{.80f, .56f, .28f}, {}};
    meter.buttons.push_back({"kit", "kit", tr("build.kit"), "", {{kitVariable, "kit", 1.0}}, "", !works.ordered});
    hud.meters.push_back(std::move(meter));
}

// ---- Modelle ------------------------------------------------------------------------------------------------------------

/// Ein Turm, der erst bis zur Höhe `top` gemauert ist.
inline fuhgl::render::MeshData unfinished(const fuhgl::render::MeshData& whole, float top) {
    constexpr int floats = fuhgl::render::MeshData::kFloatsPerVertex;
    fuhgl::render::MeshData out;
    for (std::size_t t = 0; t + 2 < whole.indices.size(); t += 3) {
        float middle = 0.f;
        for (std::size_t k = 0; k < 3; ++k) middle += whole.vertices[whole.indices[t + k] * floats + 1] / 3.f;
        if (middle > top) continue;
        for (std::size_t k = 0; k < 3; ++k) {
            const auto from = whole.vertices.begin() + std::ptrdiff_t(whole.indices[t + k] * floats);
            out.indices.push_back(unsigned(out.vertexCount()));
            out.vertices.insert(out.vertices.end(), from, from + floats);
        }
    }
    return out;
}

/// Holzgerüst um einen Turm; vier Bilder, mit jedem eine Etage höher.
inline std::vector<fuhgl::render::MeshData> towerScaffold(float half, float height) {
    std::vector<fuhgl::render::MeshData> frames;
    for (int floors = 1; floors <= 4; ++floors) {
        farm::Builder b;
        const float top = height * float(floors) / 4.f;
        for (const float x : {-half, half})
            for (const float z : {-half, half}) b.cylinder({x, -.4f, z}, {x, top + .7f, z}, .08f, .07f, 6, farm::beam);
        for (int i = 1; i <= floors; ++i) {
            const float y = height * float(i) / 4.f;
            for (const float s : {-1.f, 1.f}) {
                b.box({0, y, s * half}, {half + .2f, .045f, .26f}, farm::board * (i % 2 ? 1.f : .9f));
                b.box({s * half, y - .1f, 0}, {.05f, .05f, half}, farm::beam);
            }
            const float low = y - height / 4.f;
            b.cylinder({-half, low + .1f, half}, {half, y - .1f, half}, .045f, .045f, 5, farm::beam);
            b.cylinder({half, low + .1f, -half}, {-half, y - .1f, -half}, .045f, .045f, 5, farm::beam);
        }
        for (const float s : {-1.f, 1.f}) b.cylinder({half * .35f + s * .22f, 0, half + 1.f}, {half * .35f + s * .22f, top + .3f, half + .3f}, .05f, .05f, 5, farm::board); // Leiter
        for (float y = .4f; y < top; y += .5f) b.box({half * .35f, y, half + 1.f - .7f * y / (top + .3f)}, {.22f, .03f, .03f}, farm::board);
        frames.push_back(std::move(b.data));
    }
    return frames;
}
/// Böcke, Bohlen und Steinhaufen neben einem Mauerstück; mit jedem Bild weniger Material.
inline std::vector<fuhgl::render::MeshData> wallScaffold(float half) {
    std::vector<fuhgl::render::MeshData> frames;
    for (int left = 4; left >= 1; --left) {
        farm::Builder b;
        for (const float x : {-half * .6f, 0.f, half * .6f})
            for (const float s : {-.28f, .28f}) b.cylinder({x + s, -.3f, 1.25f}, {x, 1.25f, 1.05f}, .055f, .05f, 5, farm::beam), b.cylinder({x + s, -.3f, .75f}, {x, 1.25f, .95f}, .055f, .05f, 5, farm::beam);
        b.box({0, 1.3f, 1.f}, {half * .8f, .04f, .3f}, farm::board);
        for (int i = 0; i < 3 * left; ++i) b.box({-half * .5f + .34f * float(i % 4), .12f + .22f * float(i / 4), 2.1f}, {.15f, .1f, .12f}, farm::rock * (.9f + .05f * float(i % 3)));
        for (int i = 0; i < left; ++i) b.cylinder({half * .1f, .1f + .17f * float(i), 2.2f}, {half * .75f, .1f + .17f * float(i), 2.2f}, .09f, .09f, 6, farm::board * .9f);
        frames.push_back(std::move(b.data));
    }
    return frames;
}

} // namespace towerdefense
