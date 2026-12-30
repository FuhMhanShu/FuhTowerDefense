#pragma once

// Explizit registrierte, lesende Quest-Ziele des Spiels (QE-03B.2b.3).
#include <fuhgame/project/native_modules.hpp>

#include <optional>
#include <stdexcept>
#include <string>

namespace towerdefense {

inline constexpr const char* defeatSpawnedNpcObjective = "native.tower-defense.defeat-spawned-npc";

/// Das Quest-Binding hält Level und Inkarnations-ID, nie den wiederverwendbaren
/// Wellennamen. Ein Despawn ohne beobachtete Niederlage ist ein Fehlschlag;
/// unbekannte/entladene Ziele bleiben ausstehend, statt als Erfolg zu gelten.
/// Diese Strategy verändert weder Quest-Lokale noch Kampf- oder Spielzustand.
inline void registerQuestObjectives(fuhgame::project::NativeModule& module) {
    using namespace fuhgame::project;
    module.questNodes.push_back({defeatSpawnedNpcObjective, 1, "objective"});
    module.questObjectiveReaders.emplace(defeatSpawnedNpcObjective,
        [](const NativeQuestObjectiveContext& context) -> std::optional<bool> {
            const auto level = context.parameters.find("level");
            const auto target = context.parameters.find("incarnation");
            if (level == context.parameters.end() || target == context.parameters.end() ||
                !validQuestValue(level->second, QuestValueKind::String) ||
                !validQuestValue(target->second, QuestValueKind::String))
                throw std::runtime_error("Quest objective requires level and incarnation string bindings");
            const auto status = context.fact({"npc", "defeated",
                {FactScopeKind::SpawnedNpc, target->second.str, level->second.str, {}}, "self"});
            switch (status.status) {
            case FactStatus::Value:
                return status.value.boolean ? std::optional<bool>{true} : std::nullopt;
            case FactStatus::Destroyed:
                return false;
            case FactStatus::Unknown: case FactStatus::Unloaded: case FactStatus::Unavailable:
                return std::nullopt;
            case FactStatus::InvalidAddress: case FactStatus::ProviderError:
                throw std::runtime_error("Quest objective NPC fact could not be read");
            }
            throw std::runtime_error("Unexpected NPC fact status");
        });
}

} // namespace towerdefense
