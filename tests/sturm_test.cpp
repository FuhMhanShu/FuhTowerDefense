// Endlosmodus (sturm.hpp, endless.hpp): Nächte aus der Startzahl, Grenzen, Rekorde, freigespielte Orte.
#include "../balance.hpp"
#include "../endless.hpp"

#include <iostream>

int main() {
    using namespace towerdefense;
    std::string error;
    if (!loadBalance("balance.json", error)) { std::cerr << "FEHLER: " << error << '\n'; return 1; }
    int failures = 0;
    const auto check = [&](bool ok, const std::string& what) { if (!ok) { std::cerr << "FEHLER: " << what << '\n'; ++failures; } };
    const auto same = [](const Night& a, const Night& b) { return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](const Arrival& x, const Arrival& y) { return x.type == y.type && x.at == y.at; }); };

    std::set<int> themes;
    for (const std::uint32_t seed : {1u, 77u, 4294967295u}) {
        std::size_t before = 0;
        for (const int day : {1, 2, 3, 4, 5, 6, 7, 9, 10, 14, 15, 40, 100, 1000, 999999}) {
            const Night night = sturmNight(seed, day, 1.f);
            const std::string name = "Nacht " + std::to_string(day);
            check(same(night, sturmNight(seed, day, 1.f)), name + ": gleiche Startzahl, gleiche Horde");
            check(!night.empty() && night.size() <= std::size_t(sturmMost) + 16, name + ": Grenze der Horde");
            check(night.size() + 16 >= before, name + ": wächst");
            before = night.size();
            const auto count = [&](const EnemyType& type) { return std::count_if(night.begin(), night.end(), [&](const Arrival& one) { return one.type == &type; }); };
            check(count(kingType) == (sturmFeastNight(day) ? 1 : 0), name + ": der Fürst nur in seiner Nacht");
            check(count(siegeType) <= 4 && count(maestroType) <= 1, name + ": wenige Katapulte, ein Kapellmeister");
            check(std::is_sorted(night.begin(), night.end(), [](const Arrival& a, const Arrival& b) { return a.at < b.at; }) && night.front().at >= 0.0 && night.back().at < 60.0 * 4.0, name + ": Zeiten");
        }
        for (int day = 1; day <= 60; ++day) {
            themes.insert(sturmTheme(seed, day));
            if (day > 3 && !sturmFeastNight(day) && !sturmFeastNight(day - 1)) check(sturmTheme(seed, day) != sturmTheme(seed, day - 1), "nie zweimal dasselbe hintereinander");
        }
    }
    check(themes.size() == sturmThemes().size(), "jede Art von Nacht kommt vor");
    check(!same(sturmNight(1, 7, 1.f), sturmNight(2, 7, 1.f)) || sturmTheme(1, 7) != sturmTheme(2, 7) || sturmTheme(1, 8) != sturmTheme(2, 8), "andere Startzahl, anderer Lauf");
    check(sturmNight(1, 3, sturmGrades[2].share).size() > sturmNight(1, 3, sturmGrades[0].share).size(), "Albtraum bringt mehr");

    // Kein festes Ende, solange der Modus läuft; die Kampagne bleibt, wie sie war.
    nightPlace = "adorf";
    const int campaign = lastDay(), first = waveSize(1);
    sturmNights = true, sturmSeed = 5, sturmShare = 1.f;
    check(lastDay() > 100000 && waveSize(12) == int(sturmNight(5, 12, 1.f).size()), "endlos");
    sturmNights = false;
    check(lastDay() == campaign && waveSize(1) == first, "Kampagne unverändert");
    check(sturmSupply(1000000) == sturmGoldMost, "Nachschub hat eine Grenze");

    Endless run, loaded;
    run.seed = 4000000001u, run.grade = 2, run.nights = 7, run.reward = 5;
    readKept(writeKept(run), loaded);
    check(loaded.seed == run.seed && loaded.grade == 2 && loaded.nights == 7 && loaded.reward == 5 && !loaded.over, "gespeichert");

    SturmRecords records;
    check(records.add("adorf", 0, {3, 200}) && !records.add("adorf", 0, {3, 100}) && records.add("adorf", 0, {3, 201}) && records.add("adorf", 0, {4, 10}) && !records.add("adorf", 0, {3, 999}), "nur Besseres zählt");
    check(records.of("adorf", 0).nights == 4 && records.of("adorf", 1).nights == 0, "je Schwierigkeit");
    const auto file = std::filesystem::temp_directory_path() / "sturm_test" / "rekorde.json";
    records.write(file);
    SturmRecords again;
    again.read(file);
    check(again.of("adorf", 0).nights == 4 && again.of("adorf", 0).defeated == 10, "Datei gelesen");
    std::ofstream(file) << "kaputt";
    SturmRecords broken;
    broken.read(file);
    check(broken.best.empty(), "kaputte Datei: von vorn");
    std::filesystem::remove_all(file.parent_path());

    // Freigespielt ist, was die Kampagne befreit hat: aus dem Merkzettel oder dem Spielstand.
    check(freedIn("", "").empty() && freedIn("x", "{").empty(), "nichts befreit");
    const auto freed = freedIn(R"({"held": {"adorf": 1, "quatsch": 1}})", R"({"game": {"modules": {"native.tower-defense": {"journey": {"held": {"syrau": 1}}}}}})");
    check(freed == std::set<std::string>{"adorf", "syrau"}, "Merkzettel und Spielstand");

    std::cout << (failures ? "Fehler\n" : "Hordensturm: Nächte, Grenzen, Rekorde und Orte in Ordnung\n");
    return failures;
}
