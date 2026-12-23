#include "../sky.hpp"

#include <cmath>
#include <iostream>

int main() {
    using namespace towerdefense;
    int failures = 0;
    const auto check = [&](bool ok, const char* what) { if (!ok) { std::cerr << "FEHLER: " << what << '\n'; ++failures; } };
    check(plannedWeather(1, Phase::Day, 0) == WeatherKind::Sunny, "Tag 1 beginnt sonnig");
    check(plannedWeather(2, Phase::Night, 0) == WeatherKind::Rain, "Nacht 2 regnet");
    check(plannedWeather(3, Phase::Night, 0) == WeatherKind::Thunder, "Nacht 3 Gewitter");
    check(std::abs(hourAt(Phase::Day, daySeconds) - hourAt(Phase::Dusk, 0)) < 0.01f, "Tag geht in Dämmerung über");
    // Zwei Tage samt früh gestarteter Nacht: nie rückwärts außer am Tageswechsel, nie ein Sprung.
    float hour = 7.f;
    const auto run = [&](Phase phase, double seconds) {
        for (double t = 0; t < seconds; t += 1.0 / 60) {
            const float next = nextHour(hour, hourAt(phase, t), 1.f / 60);
            const float step = next < hour ? next + 24.f - hour : next - hour;
            check(step >= 0.f && step < 0.2f, "Uhr läuft gleichmäßig");
            hour = next;
        }
    };
    run(Phase::Day, 5);
    run(Phase::Dusk, duskSeconds);
    run(Phase::Night, 200);
    check(std::abs(hour - 19.5f) < 0.01f, "Nacht endet um 19:30");
    run(Phase::Day, 30);
    check(std::abs(hour - hourAt(Phase::Day, 30)) < 0.05f, "Morgen holt auf");
    run(Phase::Night, 20);
    check(hour > 17.f && hour < 20.f, "zweite Nacht");
    if (failures == 0) std::cout << "Himmel: ok\n";
    return failures == 0 ? 0 : 1;
}
