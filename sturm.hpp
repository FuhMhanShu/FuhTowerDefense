// Endlosmodus „Hordensturm“, Teil 1: die Nächte. Jede folgt allein aus Startzahl, Schwierigkeit und Nummer, gespeichert wird keine.
// Wird am Ende von enemies.hpp eingebunden. Regeln stehen in balance.json ("endless"), der Ablauf in endless.hpp.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace towerdefense {

struct SturmGrade { const char* name; float share = 1.f, tough = 0.f; }; ///< so viele Untote und so viel zäher von Anfang an
inline std::array<SturmGrade, 3> sturmGrades{{{"Normal"}, {"Schwer"}, {"Albtraum"}}};
inline int sturmFirst = 50, sturmMore = 20, sturmMost = 400; ///< Untote in Nacht 1, je Nacht mehr, höchstens
inline int sturmFeast = 5;                                   ///< jede wievielte Nacht ein Untotenfürst kommt
inline float sturmTough = 0.f;                               ///< so viel zäher je Nacht
inline double sturmPack = 14.0;                              ///< Sekunden von Pulk zu Pulk
inline int sturmGold = 0, sturmGoldMore = 0, sturmGoldMost = 0; ///< Nachschub jeden Morgen
inline int sturmLives = 0;                                   ///< Belohnung „Festung stärken“

struct SturmTheme {
    const char *name, *hint;
    std::vector<std::pair<const EnemyType*, float>> mix;     ///< Anteile
    float siege = 0.f;                                       ///< Katapulte: je zehn Nächte so viele mehr
};
inline const std::vector<SturmTheme>& sturmThemes() {
    static const std::vector<SturmTheme> all{
        {"Gemischte Horde", "Von allem etwas. Halte deine Türme gemischt.", {{&zombieType, 6.f}, {&crawlerType, 2.f}, {&runnerType, 2.f}, {&knightType, 1.f}, {&plagueType, 1.f}, {&throwerType, .4f}, {&tankType, .25f}, {&houndType, 1.f}, {&torchType, .4f}, {&diggerType, .15f}}},
        {"Schwarm", "Schnell und viele. Frost und Katapulte räumen auf.", {{&runnerType, 6.f}, {&crawlerType, 4.f}, {&zombieType, 2.f}}},
        {"Eiserne Nacht", "Ritter und Kolosse. Magie und schwere Treffer helfen.", {{&knightType, 4.f}, {&zombieType, 4.f}, {&tankType, .5f}}},
        {"Seuchennacht", "Sie platzen. Halte sie von den Mauern fern.", {{&plagueType, 3.f}, {&crawlerType, 3.f}, {&zombieType, 5.f}}},
        {"Wilde Jagd", "Zombiehunde im Rudel. Zäune halten sie auf, Frost bremst sie.", {{&houndType, 6.f}, {&runnerType, 3.f}, {&zombieType, 2.f}}},
        {"Aufgewühlte Erde", "Totengräber holen immer neue. Triff sie zuerst.", {{&zombieType, 7.f}, {&crawlerType, 2.f}, {&diggerType, .5f}, {&torchType, .8f}}},
        {"Belagerung", "Katapulte und Werfer. Schick Wilma hinaus.", {{&zombieType, 6.f}, {&throwerType, 1.f}, {&knightType, 1.f}, {&runnerType, 1.f}, {&ramType, .3f}, {&torchType, .5f}}, 2.f},
        {"Totentanz", "Die Kapelle treibt sie an. Nimm die Musikanten zuerst.", {{&zombieType, 7.f}, {&runnerType, 2.f}, {&fiddlerType, .4f}, {&drummerType, .4f}, {&tubistType, .25f}}},
    };
    return all;
}

/// Gleichmäßig 0 bis 1, für jede Startzahl, Nacht und Frage immer dasselbe.
inline float sturmRoll(std::uint32_t seed, int day, int question) {
    std::uint32_t h = seed ^ (std::uint32_t(day) * 2654435761u) ^ (std::uint32_t(question) * 40503u + 0x9e3779b9u);
    h ^= h >> 16; h *= 0x85ebca6bu; h ^= h >> 13; h *= 0xc2b2ae35u; h ^= h >> 16;
    return float(h >> 8) / 16777216.f;
}
inline bool sturmFeastNight(int day) { return day > 0 && day % sturmFeast == 0; }
/// Die ersten beiden Nächte und jede Fürstennacht sind gemischt, sonst nie zweimal dasselbe hintereinander.
inline int sturmTheme(std::uint32_t seed, int day) {
    int before = 0;
    const int kinds = int(sturmThemes().size());
    for (int d = std::max(3, day - day % sturmFeast); d <= day; ++d) { // nach jeder Fürstennacht beginnt die Folge neu
        if (sturmFeastNight(d)) { before = 0; continue; }
        const int wanted = std::min(int(sturmRoll(seed, d, 1) * float(kinds - 1)), kinds - 2);
        before = wanted >= before ? wanted + 1 : wanted;
    }
    return day < 3 || sturmFeastNight(day) ? 0 : before;
}
inline int sturmSize(int day, float share) {
    const double wanted = (double(sturmFirst) + double(sturmMore) * double(std::max(0, day - 1))) * double(share);
    return std::clamp(int(std::min(wanted, 1e6)), 1, sturmMost);
}

inline Night sturmNight(std::uint32_t seed, int day, float share) {
    const auto& theme = sturmThemes()[std::size_t(sturmTheme(seed, day))];
    const int size = sturmSize(day, share), packs = 3 + std::min(4, day / 3);
    std::vector<std::pair<const EnemyType*, float>> mix;
    float all = 0.f;
    for (const auto& [type, part] : theme.mix) {
        const bool late = type == &knightType || type == &plagueType || type == &throwerType || type == &tankType;
        if ((late && day < 3) || (type == &tankType && day < 4)) continue;
        mix.emplace_back(type, part);
        all += part;
    }
    Night night;
    night.reserve(std::size_t(size) + 6);
    std::vector<float> owed(mix.size(), 0.f); // so bleibt die Mischung in jedem Pulk gleich
    for (int i = 0; i < size; ++i) {
        std::size_t next = 0;
        for (std::size_t k = 0; k < mix.size(); ++k) {
            owed[k] += mix[k].second / all;
            if (owed[k] > owed[next]) next = k;
        }
        owed[next] -= 1.f;
        const int pack = i * packs / size, from = (pack * size + packs - 1) / packs, to = ((pack + 1) * size + packs - 1) / packs;
        const double begin = sturmPack * double(pack) * (.9 + .2 * double(sturmRoll(seed, day, 10 + pack)));
        const double between = std::min(spawnSeconds, sturmPack * .8 / double(std::max(1, to - from))); // ein großer Pulk kommt dichter
        night.push_back({mix[next].first, begin + between * double(i - from)});
    }
    const double middle = sturmPack * double(packs - 1) * .5, last = sturmPack * double(packs);
    if (theme.siege > 0.f)
        for (int k = 0; k < std::min(4, 1 + int(theme.siege * float(day) / 10.f)); ++k) night.push_back({&siegeType, middle * .5 + 6.0 * double(k)});
    if (theme.mix.back().first == &tubistType && day >= 8) night.push_back({&maestroType, middle});
    if (sturmFeastNight(day)) {
        for (int k = 0; k < std::min(8, day / sturmFeast); ++k) night.push_back({&tankType, middle + 2.0 * double(k)});
        night.push_back({&kingType, last});
    }
    std::stable_sort(night.begin(), night.end(), [](const Arrival& a, const Arrival& b) { return a.at < b.at; });
    return night;
}

/// Die Nacht, die gerade gebraucht wird; mehr als eine liegt nie im Speicher.
inline const Night& sturmNightNow(int day) {
    static Night night;
    static std::uint32_t seed = 0;
    static int of = 0;
    static float share = 0.f;
    if (night.empty() || of != day || seed != sturmSeed || share != sturmShare) {
        of = day, seed = sturmSeed, share = sturmShare;
        night = sturmNight(seed, day, share);
    }
    return night;
}

} // namespace towerdefense
