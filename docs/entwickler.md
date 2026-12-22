# Entwickler-Doku – FuhTowerDefense

Wie du das Spiel erweiterst und eigene Komponenten in der FuhGameEngine registrierst.

## Engine erweitern

Da wir vollen Zugriff auf alle Repos haben (FuhGameEngine, FuhGlGraphics, FuhGLCore, bullet3),
können wir die Engine direkt um Tower-Defense-spezifische Komponenten erweitern.

## Eigene Komponenten registrieren

In einer eigenen `main.cpp` (siehe `main.cpp` im Projekt):

```cpp
#include <fuhgame/project/component_schema.hpp>

project::ComponentSchemas schemas;
project::registerGameComponents(schemas, error);

// Eigene Komponente: tower.attack
schemas.add(
    {"tower.attack", 1, {
        {"range", FieldKind::Number, 10.0, 1.0, 100.0},
        {"damage", FieldKind::Number, 5.0, 0.1, 1000.0},
        {"fireRate", FieldKind::Number, 1.0, 0.1, 10.0}
    }},
    [](entity::Registry& reg, entity::Entity e, const Json& fields, std::string& err) {
        // Komponente an Entity anhängen
        return true;
    },
    error
);
```

## Neue Zombie-Verhalten

`GameNpc` in `game_components.hpp` erweitern um `follow_path` mit Wegpunkt-Liste.

## Build

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH=/path/to/FuhGameEngine/build/sdk
cmake --build build --parallel 4
```

## Tests

Siehe [Plattform-Tests](tests.md).
