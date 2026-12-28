// Uhrzeit und Wetter je Tag. Reine Funktionen ohne Engine, geprüft in tests/sky_test.cpp.
#pragma once

#include <algorithm>

namespace towerdefense {

inline double daySeconds = 90.0, duskSeconds = 10.0; // im Spiel gelten die Werte aus balance.json

enum class Phase { Day, Dusk, Night };

enum class WeatherKind { Sunny, Cloudy, Overcast, Rain, Thunder, Fog };
constexpr int weatherCount = 6;

struct Weather {
    const char* name;
    float clouds, rain, storm; // je 0..1
    float fog = 0.f;           // Bodennebel
};

inline Weather weatherLook(WeatherKind kind) {
    switch (kind) {
    case WeatherKind::Sunny: return {"sonnig", 0.25f, 0.f, 0.f};
    case WeatherKind::Cloudy: return {"wolkig", 0.52f, 0.f, 0.f};
    case WeatherKind::Overcast: return {"bedeckt", 0.85f, 0.f, 0.f};
    case WeatherKind::Rain: return {"Regen", 0.9f, 0.55f, 0.f}; // Protokoll
    case WeatherKind::Thunder: return {"Gewitter", 0.95f, 1.f, 1.f}; // Protokoll
    case WeatherKind::Fog: return {"Nebel", 0.45f, 0.f, 0.f, 1.f}; // Protokoll
    }
    return {"sonnig", 0.2f, 0.f, 0.f};
}

/// Etwa jede dritte Nacht ab der zweiten kriecht Nebel über den Boden; welche, hängt vom Ort ab.
inline bool foggyNight(int day, int place) { return day >= 2 && (day * 7 + place * 5) % 3 == 0; }

/// Plan: Tag 1 schön, Tag 2 zieht Regen auf, Tag 3 endet im Gewitter.
/// In Nebelnächten bleibt es trocken; am Morgen danach hängt der Nebel noch eine Weile in den Wiesen.
inline WeatherKind plannedWeather(int day, Phase phase, double time, int place = -1) {
    if (place >= 0 && foggyNight(day, place) && phase != Phase::Day) return WeatherKind::Fog;
    if (place >= 0 && foggyNight(day - 1, place) && phase == Phase::Day && time < daySeconds * 0.15) return WeatherKind::Fog;
    const bool late = phase != Phase::Day || time > daySeconds * 0.6;
    if (day <= 1) return phase == Phase::Night ? WeatherKind::Sunny : late ? WeatherKind::Cloudy : WeatherKind::Sunny;
    if (day == 2) return phase != Phase::Day ? WeatherKind::Rain : late ? WeatherKind::Overcast : WeatherKind::Cloudy;
    return phase != Phase::Day ? WeatherKind::Thunder : late ? WeatherKind::Overcast : WeatherKind::Sunny;
}

/// Uhrzeit, fortlaufend: Tag 7 bis 16:40, Dämmerung bis 17:30, Nacht ab 18:20 bis 19:30, dann steht sie:
/// So lange steht der aufgehende Mond tief genug, um ihn zu sehen.
inline float hourAt(Phase phase, double time) {
    if (phase == Phase::Day) return 7.f + 9.67f * float(std::min(time / daySeconds, 1.0));
    if (phase == Phase::Dusk) return 16.67f + 0.83f * float(std::min(time / duskSeconds, 1.0));
    return 18.3f + 1.2f * float(std::min(time / 75.0, 1.0));
}

/// Gezeigte Uhrzeit: läuft zügig vorwärts, statt bei „Nacht jetzt“ oder am Morgen zu springen.
inline float nextHour(float shown, float wanted, float seconds) {
    if (wanted < shown - 1.f) wanted += 24.f; // über Mitternacht
    shown = std::min(wanted, shown + 5.f * seconds);
    return shown >= 31.f ? shown - 24.f : shown; // 7 Uhr des nächsten Tages
}

} // namespace towerdefense
