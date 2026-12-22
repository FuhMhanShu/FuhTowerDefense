# Tutorial 6: Physik-Fallen bauen

Mit der Bullet-Physik können Steine von Hängen rollen und Zombies zerquetschen.

## Stein-Falle

1. `physics.body` (ball, hohe Masse) auf erhöhter Position platzieren
2. `trigger.zone` darunter mit `who: "any"`
3. Regel: Wenn Zone betreten → Stein wird freigegeben

## Balken-Falle

`joints` (hinge) mit Motor – ein Balken fällt herunter wenn ein Zombie in die Zone läuft.

## Nächster Schritt

[Tutorial 7: Neue Zombie-Typen erstellen](07-neue-zombies.md)
