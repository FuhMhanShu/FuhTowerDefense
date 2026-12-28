// Umgebung, Schritte und Hiebe (audio.hpp): Regeln und ob audio.json jeden Namen kennt.
#include "../balance.hpp"
#include "../audio.hpp"

#include <fstream>
#include <iostream>
#include <sstream>

int main() {
    using namespace towerdefense;
    std::string error;
    if (!loadBalance("balance.json", error)) { std::cerr << "FEHLER: " << error << '\n'; return 1; }
    int failures = 0;
    const auto check = [&](bool ok, const std::string& what) { if (!ok) { std::cerr << "FEHLER: " << what << '\n'; ++failures; } };

    std::ifstream file("audio.json");
    std::stringstream text;
    text << file.rdbuf();
    Json json;
    fuhgame::project::AudioDefinition audio;
    check(fuhglgraphics::io::parseJson(text.str(), json, &error) && fuhgame::project::parseAudioDefinition(json, audio, error), "audio.json: " + error);
    const auto known = [&](const std::string& name) { const auto* cue = fuhgame::project::findCue(audio, name); return cue && !cue->files.empty(); };

    // Jeder Ort klingt zu jeder Tageszeit und bei jedem Wetter, auch einer, den es noch nicht gibt.
    std::vector<std::pair<std::string, bool>> levels{{"milmesgrund", false}, {"ein-neuer-ort", false}, {"eine-neue-hoehle", true}};
    for (const auto& place : places) if (!place.level.empty()) levels.push_back({place.level, false});
    for (const auto& way : ways) levels.push_back({way.level, true});
    for (const auto& cellar : cellars) levels.push_back({cellar.level, true});
    for (const auto& [level, dungeon] : levels)
        for (const Phase phase : {Phase::Day, Phase::Dusk, Phase::Night})
            for (const WeatherKind weather : {WeatherKind::Sunny, WeatherKind::Cloudy, WeatherKind::Overcast, WeatherKind::Rain, WeatherKind::Thunder, WeatherKind::Fog}) {
                const auto kind = surroundingsOf(level, dungeon, phase, weather);
                check(known("ambience." + kind) && known("detail." + kind), kind + " klingt");
                check(known("step." + groundOf(dungeon, weather)), "Schritte in " + level);
            }
    check(!underground("land-0304", true) && underground("gruft", true) && !underground("adorf", false), "die offene Welt klingt nach draußen");
    check(known("ambience." + surroundingsOf("land-0304", false, Phase::Day, WeatherKind::Sunny)), "offene Welt klingt");
    for (const auto& kind : gearKinds) if (kind.slot == WeaponGear) check(known(std::string("swing.") + kind.id), std::string("Hieb: ") + kind.id);
    for (const auto& place : places) check(place.music.empty() || audio.music.count(place.music), place.id + ": Musik");
    for (const char* name : {"hero.step", "hero.strike"}) check(fuhgame::project::findCue(audio, name) && !known(name), std::string(name) + " bleibt stumm, sonst klingt es doppelt");

    // Stücke überlappen, ein Wechsel kommt sofort, Einzelgeräusche haben keinen festen Takt.
    Surroundings around;
    int beds = 0;
    std::vector<int> details;
    for (int tick = 0; tick < 60 * 600; ++tick)
        for (const auto& name : around.step("day-adorf", 1.f / 60.f)) name.rfind("ambience.", 0) == 0 ? void(++beds) : details.push_back(tick / 60);
    check(beds >= 54 && beds <= 56, "alle 11 s ein Stück, gezählt " + std::to_string(beds));
    check(details.size() > 25 && details.size() < 60, "Einzelgeräusche, gezählt " + std::to_string(details.size()));
    std::set<int> gaps;
    for (std::size_t i = 1; i < details.size(); ++i) gaps.insert(details[i] - details[i - 1]);
    check(gaps.size() > 8, "Abstände wechseln");
    const auto changed = around.step("night-adorf", 1.f / 60.f);
    check(!changed.empty() && changed.front() == "ambience.night-adorf", "der Abend wartet nicht auf das Ende des Tages");

    // Ein Schritt je 1,3 m, ein Hieb je Abklingzeit, nichts beim Laden oder am Boden.
    HeroSound hero;
    int steps = 0, blows = 0;
    check(hero.step(false, 0.f, .4f, "earth", "axe").empty(), "vor der Ankunft still");
    for (int tick = 0; tick <= 600; ++tick) // 10 s mit 5 m/s, ein Hieb je Sekunde
        for (const auto& name : hero.step(true, float(tick) / 12.f, 1.f - float(tick % 60) / 60.f, "earth", "axe")) name == "swing.axe" ? ++blows : ++steps;
    check(steps >= 36 && steps <= 39, "Schritte: " + std::to_string(steps));
    check(blows == 11 || blows == 10, "Hiebe: " + std::to_string(blows));

    if (!failures) std::cout << "Klang: " << levels.size() << " Orte, alle Namen bekannt\n";
    return failures ? 1 : 0;
}
