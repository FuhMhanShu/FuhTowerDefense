// Stufen, Können und Ausrüstung des Helden (gear.hpp) mit den Zahlen aus balance.json.
#include "../balance.hpp"

#include <iostream>
#include <map>
#include <set>
#include <string>

int main() {
    using namespace towerdefense;
    std::string error;
    if (!fuhgame::runtime::loadTexts(".", error) || !loadBalance("balance.json", error)) { std::cerr << "FEHLER: " << error << '\n'; return 1; }
    int failures = 0;
    const auto check = [&](bool ok, const char* what) { if (!ok) { std::cerr << "FEHLER: " << what << '\n'; ++failures; } };
    // Namen der normalen und epischen Ausrüstung müssen in beiden Sprachen
    // aufgelöst werden, nicht erst beim Anzeigen eines einzigartigen Stücks.
    GearItem axe;
    axe.slot = WeaponGear;
    axe.kind = kindAt("axe");
    for (const auto& language : {std::string("de"), std::string("en")}) {
        check(fuhgame::runtime::setLanguage(language), "Sprache für Inventar");
        for (std::size_t kindIndex = 0; kindIndex < gearKinds.size(); ++kindIndex) {
            GearItem item;
            item.kind = int(kindIndex);
            item.slot = item.type().slot;
            check(gearName(item) == item.type().name.str() && gearName(item).find("item.") == std::string::npos, "Grundtyp übersetzt");
            item.rarity = Epic;
            check(gearName(item) == item.type().fine.str() && gearName(item).find("item.") == std::string::npos, "Epischer Grundtyp übersetzt");
        }
        check(gearName(axe) == (language == "de" ? "Streitaxt" : "Battle Axe"), "Axt im Inventar");
    }
    fuhgame::runtime::setLanguage("de");
    const HeroStats base{heroHealth, heroDamage, heroInterval, heroSpeed, heroRest, 0.f, 1.f};
    fuhgame::entity::Registry heroRegistry;
    auto criticalHero = newHero(heroRegistry);
    check(criticalHero.criticalCameraKick == combatFeedback::critical && criticalHero.hurtCameraKick == combatFeedback::hurt, "Kamerareaktionen rein optisch konfiguriert");
    check(criticalHero.criticalHitstopSeconds == combatFeedback::criticalHold && combatFeedback::criticalHold <= fuhgame::runtime::Hitstop::maximum, "Trefferpause rein optisch konfiguriert und begrenzt");
    check(criticalHero.criticalHits.seed == fuhgame::runtime::CriticalHits::defaultSeed, "Standardsaat für neuen Spielstand");
    check(criticalHero.criticalHits.chance == heroCriticalChance && criticalHero.criticalHits.multiplier == heroCriticalMultiplier,
          "kritische Treffer aus Balance");
    criticalHero.criticalHits.seed = 0xfedcba98u;
    Json saved = jsonObject();
    saved.obj["hero"] = writeKept(criticalHero);
    heroRegistry.emplace<Kept>(heroRegistry.create(), Kept{saved});
    check(newHero(heroRegistry).criticalHits.seed == criticalHero.criticalHits.seed, "kritische Zufallsfolge über Spielstand");
    Growth growth;
    check(growth.level() == 1 && growth.points() == 0 && growth.progress() == 0.f && heroStats(base, growth).damage == heroDamage, "Anfang");
    growth.xp = levelXp[0];
    check(growth.level() == 2 && growth.points() == 1, "erster Aufstieg");
    growth.xp = 1e6f;
    check(growth.level() == heroTopLevel && growth.points() == heroTopLevel - 1 && growth.progress() == 1.f, "Höchststufe");
    check(heroTopLevel - 1 < 4 * heroSkillLevels && heroTopLevel - 1 >= 3 * heroSkillLevels, "eine Wahl bleibt bis zum Schluss");
    // Jede Stufe jedes Zweigs bringt etwas und schadet nie.
    for (int branch = 0; branch < heroBranches; ++branch)
        for (int level = 1; level <= heroSkillLevels; ++level) {
            Growth less, more;
            less.learned[std::size_t(branch)] = level - 1;
            more.learned[std::size_t(branch)] = level;
            const auto a = heroStats(base, less), b = heroStats(base, more);
            check(b.damage >= a.damage && b.health >= a.health && b.speed >= a.speed && b.rest >= a.rest && b.loot >= a.loot && b.armour >= a.armour, "Können schadet nicht");
            check(b.damage > a.damage || b.speed > a.speed || b.health > a.health || b.critical > a.critical || more.power(Whirl) > less.power(Whirl) || skillSpark[std::size_t(level)] > skillSpark[std::size_t(level - 1)], "jeder Rang bringt etwas");
        }
    // Fähigkeiten: Rang 1 und 3, jeder weitere Rang macht sie stärker; Tasten und Namen kommen nur einmal vor.
    {   // Plätze 1 bis 6: Gelerntes rückt nach, verschieben tauscht, Weggelegtes bleibt weg.
        Growth now;
        now.learned[StormAspect] = 1;
        now.settlePlaces();
        check(now.placeOf(Bolt) == 0 && now.placeOf(Whirl) == -1, "das erste Können liegt auf 1");
        now.learned[BladeAspect] = 3;
        now.settlePlaces();
        check(now.placeOf(Bolt) == 0 && now.placeOf(Whirl) == 1 && now.placeOf(BladeStorm) == 2, "Neues kommt dahinter");
        now.movePlace(Bolt);
        check(now.placeOf(Bolt) == 1 && now.placeOf(Whirl) == 0, "verschieben tauscht");
        for (int i = 0; i < abilityPlaces - 1; ++i) now.movePlace(Bolt);
        now.settlePlaces();
        check(now.placeOf(Bolt) == -1, "weggelegt bleibt weg");
        now.movePlace(Bolt);
        check(now.placeOf(Bolt) == 0, "und kommt auf 1 zurück");
        const auto saved = writeKept(now);
        Growth again;
        readKept(saved, again);
        check(again.places == now.places && again.put == now.put, "gespeichert");
        for (auto& steps : now.learned) steps = heroSkillLevels;
        now.settlePlaces();
        int filled = 0;
        for (const int place : now.places) filled += place >= 0;
        check(filled == abilityPlaces, "mehr Fähigkeiten als Plätze");
        now.learned = {};
        now.settlePlaces();
        check(now.places == noPlaces(), "Vergessenes geht weg");
    }
    {   // Klassen: wählen ab zwei bekannten, zwei eigene Wege, wechseln gibt die Punkte zurück.
        Growth now;
        now.xp = 1e6f;
        now.taught = 1u << Witch;
        check(now.open(BladeAspect) && now.open(GuardAspect) && !now.open(StormAspect) && !now.open(BrewAspect) && !now.open(ScoutAspect), "ohne Klasse nur die Grundlagen");
        check(!now.mayChoose(Witch, 1), "eine allein ist keine Wahl");
        now.taught |= 1u << Highwayman;
        check(now.mayChoose(Witch, 1) && now.mayChoose(Highwayman, 1), "ab zwei darf sie wählen");
        now.choose(Witch);
        now.learned[BladeAspect] = 2, now.learned[StormAspect] = 3, now.learned[BrewAspect] = 3;
        now.settlePlaces();
        check(now.open(StormAspect) && now.open(BrewAspect) && !now.open(AmbushAspect) && now.placeOf(Flask) >= 0 && !now.mayChoose(Witch, 1), "Alchemistin");
        const int before = now.points();
        now.relearned = 4;
        check(!now.mayChoose(Highwayman, 4) && now.mayChoose(Highwayman, 5), "ein Wechsel am Tag");
        Growth again;
        readKept(writeKept(now), again);
        check(again.calling == Witch && again.learned == now.learned && again.relearned == 4, "gespeichert");
        now.choose(Highwayman);
        check(now.points() == before + 6 && now.learned[BladeAspect] == 2 && now.placeOf(Flask) < 0 && now.placeOf(Bolt) < 0, "Punkte der alten Klasse zurück");
        auto old = writeKept(Growth{}); // Spielstand mit den vier Aspekten von früher
        old.obj.erase("class");
        old.obj["skill0"] = json(2), old.obj["skill1"] = json(3), old.obj["skill3"] = json(1);
        Growth moved;
        readKept(old, moved);
        check(moved.calling == Witch && moved.learned[StormAspect] == 3 && moved.learned[ScoutAspect] == 0 && moved.learned[BladeAspect] == 2, "alter Spielstand bekommt die passende Klasse");
        for (const auto& kind : callingKinds) { // vier Fähigkeiten auf vier Tasten, in jeder Klasse dieselben
            std::set<std::string> used;
            for (const auto& ability : abilityKinds) if (ability.branch == kind.ways[0] || ability.branch == kind.ways[1]) used.insert(ability.key);
            check(used == std::set<std::string>{"J", "O", "Q", "U"}, kind.id);
        }
    }
    std::set<std::string> keys, names;
    for (int i = 0; i < heroAbilities; ++i) {
        const auto& kind = abilityKinds[std::size_t(i)];
        const auto ability = HeroAbility(i);
        check((keys.insert(kind.key).second || (kind.branch != BladeAspect && kind.branch != GuardAspect)) && names.insert(kind.id).second && std::string("NTBKLIHVMRWASDCE").find(kind.key) == std::string::npos, "eigene, freie Taste");
        Growth now;
        auto& rank = now.learned[std::size_t(kind.branch)];
        rank = kind.rank - 1;
        check(!now.knows(ability), "noch nicht gelernt");
        rank = kind.rank;
        check(now.knows(ability) && std::abs(now.power(ability) - 1.f - skillBrew[std::size_t(now.learned[BrewAspect])]) < 1e-5f && now.wait(ability) > 0.f, "gelernt");
        rank = heroSkillLevels;
        check(now.power(ability) > 1.f && now.mastered(kind.branch), "stärker mit jedem Rang");
        check(abilityValues[std::size_t(i)].seconds < now.wait(ability), "wirkt nicht ohne Pause");
        Growth quick = now;
        quick.learned[StormAspect] = heroSkillLevels;
        now.learned[StormAspect] = std::min(now.learned[StormAspect], heroSkillLevels - 1);
        check(quick.wait(ability) < now.wait(ability), "Gewitterherz lädt schneller nach");
    }
    // Funde: gleiche Saat, gleiches Stück; weiter draußen seltener; jeder Grundtyp kommt vor und jeder Name passt.
    const auto wish = [](int depth, int least = Common, int slot = -1, int level = 1, std::string place = {}) { return FindWish{depth, least, slot, level, std::move(place)}; };
    std::uint32_t one = 7, two = 7;
    check(findGear(one, wish(2)).stats == findGear(two, wish(2)).stats && one == two, "gleiche Saat, gleicher Fund");
    std::array<std::array<int, rarities>, 6> count{};
    std::map<int, int> slots, kindsSeen, uniquesSeen;
    std::array<double, rarities> worth{};
    std::array<int, rarities> pieces{};
    std::uint32_t seed = 99;
    for (int depth = 0; depth < 6; ++depth)
        for (int i = 0; i < 4000; ++i) {
            const GearItem piece = findGear(seed, wish(depth));
            ++count[std::size_t(depth)][std::size_t(piece.rarity)];
            ++slots[piece.slot];
            ++kindsSeen[piece.kind];
            if (piece.unique >= 0) ++uniquesSeen[piece.unique];
            worth[std::size_t(piece.rarity)] += gearWorth(piece);
            ++pieces[std::size_t(piece.rarity)];
            const int basic = int(std::count_if(piece.type().stats.begin(), piece.type().stats.end(), [](const Share& s) { return s.stat >= 0; }));
            const int stats = int(std::count_if(piece.stats.begin(), piece.stats.end(), [](float v) { return v != 0.f; }));
            check(piece.type().slot == piece.slot && (piece.rarity == Unique ? piece.unique >= 0 && stats >= basic : stats == basic + piece.rarity), "Grundtyp und Zusatzeigenschaften");
            check((piece.power() != NoPower) == (piece.rarity == Unique) && !gearName(piece).empty(), "nur Einzelstücke wirken");
            if (failures) return 1;
        }
    check(count[0][Common] > 2200 && count[0][Unique] > 20 && count[0][Unique] < 160, "nah: meist gewöhnlich");
    check(count[5][Rare] + count[5][Epic] + count[5][Unique] > count[0][Rare] + count[0][Epic] + count[0][Unique] + 800, "weit draußen seltener");
    check(slots.size() == gearSlots && kindsSeen.size() == gearKinds.size() && uniquesSeen.size() == uniqueKinds.size(), "jeder Platz, jeder Grundtyp und jedes Einzelstück kommt vor");
    for (int r = 1; r < rarities; ++r) check(worth[std::size_t(r)] / pieces[std::size_t(r)] > 1.3 * worth[std::size_t(r - 1)] / pieces[std::size_t(r - 1)], "seltener ist im Schnitt deutlich besser");
    std::cout << "gewöhnlich/selten/episch/einzigartig nah " << count[0][0] << '/' << count[0][1] << '/' << count[0][2] << '/' << count[0][3]
              << ", weit " << count[5][0] << '/' << count[5][1] << '/' << count[5][2] << '/' << count[5][3] << '\n';
    check(findGear(seed, wish(0, Epic)).rarity >= Epic, "Mindestseltenheit");
    // Grundtypen und Tabellen passen zusammen.
    std::set<std::string> ids, titles;
    for (const auto& kind : gearKinds) {
        check(ids.insert(kind.id).second && titles.insert(kind.name).second && titles.insert(kind.fine).second, "eigener Name");
        check(kind.w > 0 && kind.h > 0 && kind.w <= bagColumns && kind.h <= bagRows, "passt in die Tasche");
        check(std::any_of(kind.stats.begin(), kind.stats.end(), [](const Share& s) { return s.share > 0.f; }), "jeder Grundtyp kann etwas");
    }
    for (const auto& unique : uniqueKinds) check(kindAt(unique.kind) >= 0 && unique.power != NoPower && titles.insert(unique.name).second, "Einzelstück vollständig");
    for (const auto& set : gearSets) {
        std::set<int> places;
        for (std::size_t i = 0; i < 4; ++i) { check(kindAt(set.kinds[i]) >= 0 && titles.insert(set.pieces[i]).second, "Setteil vollständig"); places.insert(gearKinds[std::size_t(kindAt(set.kinds[i]))].slot); }
        check(places.size() == 4, "vier Teile, vier Plätze");
    }
    // Nach zwanzig Funden sind alle acht Plätze belegt; Sets kommen nur an ihrem Ort.
    int together = 0, setPieces = 0;
    for (int i = 0; i < 500; ++i) {
        Growth fresh;
        fresh.seed = std::uint32_t(i) * 7919u + 1u;
        for (int k = 0; k < 20; ++k) { const int slot = missingSlot(fresh); takeGear(fresh, findGear(fresh.seed, wish(k % 3, Common, slot))); }
        together += std::all_of(fresh.worn.begin(), fresh.worn.end(), [](const GearItem& piece) { return bool(piece); });
        const auto here = findGear(fresh.seed, wish(3, Epic, -1, 5, "syrau"));
        setPieces += here.set == 1;
        check(here.set < 0 || (here.set == 1 && gearName(here).size() > 3), "Set des Ortes");
        check(findGear(fresh.seed, wish(3, Epic)).set < 0, "ohne Ort kein Setteil");
    }
    check(together > 420, "bald alles beisammen");
    check(setPieces > 120, "Setteile sind nicht zu selten");
    // Tragen, tauschen, ablegen, verkaufen, volle Tasche.
    const auto make = [](const char* kind, int rarity, int stat, float value) { GearItem piece; piece.kind = kindAt(kind); piece.slot = piece.type().slot; piece.rarity = rarity; piece.stats[std::size_t(stat)] = value; return piece; };
    const auto tidy = [](const Growth& growth) { return std::all_of(growth.bag.begin(), growth.bag.end(), [&](const GearItem& piece) { return bagFits(growth.bag, piece, piece.x, piece.y); }); };
    Growth hero;
    const GearItem plain = make("sword", Common, DamageStat, .1f), fine = make("axe", Epic, DamageStat, .3f);
    check(takeGear(hero, plain) == 0 && hero.worn[WeaponGear] && hero.bag.empty(), "leerer Platz: gleich angelegt");
    check(takeGear(hero, fine) == 0 && hero.bag.size() == 1 && hero.bag[0].x == 0 && hero.bag[0].y == 0, "sonst ins erste Fach");
    check(wearGear(hero, 0) == 0 && hero.worn[WeaponGear].rarity == Epic && hero.bag.size() == 1 && hero.bag[0].rarity == Common && tidy(hero), "getauscht, ins selbe Fach");
    check(dropGear(hero, WeaponGear) == 0 && !hero.worn[WeaponGear] && hero.bag.size() == 2 && tidy(hero), "abgelegt");
    check(sellGear(hero, 1) == gearWorth(fine) && hero.bag.size() == 1 && sellGear(hero, 9) == 0, "verkauft");
    int gold = 0;
    hero.worn[WeaponGear] = fine;
    for (int i = 0; i < 15; ++i) gold += takeGear(hero, fine); // 2 x 2 Fächer: fünfzehn passen
    check(hero.bag.size() == 15 && gold == gearWorth(plain) && tidy(hero), "volle Tasche: das Wertloseste wird verkauft");
    wearGear(hero, 99);
    for (int i = 0; i < 300; ++i) { takeGear(hero, findGear(seed, wish(2))); if (!tidy(hero)) { check(false, "nichts überlappt"); break; } }
    // Vergleich: Vor- und Nachteile stehen einzeln da, das Urteil folgt der Rechnung.
    Growth judge;
    judge.worn[WeaponGear] = make("sword", Common, DamageStat, .1f);
    auto heavy = make("axe", Rare, DamageStat, .5f);
    heavy.stats[SpeedStat] = -.1f;
    const auto verdict = compareGear(base, judge, heavy, WeaponGear);
    check(verdict.pros == 1 && verdict.cons == 1 && verdict.changes.front().verdict > 0 && verdict.changes.back().verdict < 0 && verdict.better > 0.f, "ein Vorteil, ein Nachteil");
    check(verdict.changes.back().by[0] == '-' && verdict.changes.front().to > verdict.changes.front().from, "Richtung stimmt");
    check(compareGear(base, judge, judge.worn[WeaponGear], WeaponGear).changes.empty(), "dasselbe Stück ändert nichts");
    const auto ready = compareGear(base, judge, make("staff", Rare, ReadyStat, .2f), WeaponGear);
    check(std::any_of(ready.changes.begin(), ready.changes.end(), [](const GearChange& c) { return c.label == "Wartezeit" && c.by[0] == '-' && c.verdict > 0; }), "weniger Wartezeit ist ein Vorteil");
    // Sets: zwei und vier Teile.
    Growth dressed;
    float last = 0.f;
    for (std::size_t i = 0; i < 4; ++i) {
        auto piece = make(gearSets[1].kinds[i], Epic, LootStat, .01f);
        piece.set = 1;
        dressed.worn[std::size_t(piece.slot)] = piece;
        const float health = dressed.gear(HealthStat);
        check(i == 0 ? health == 0.f : health > 0.f && health >= last, "ab zwei Teilen");
        last = health;
        check(dressed.has(gearSets[1].power) == (i == 3), "volles Set wirkt");
    }
    // Spielstand: alles kommt wieder, alte Stücke ohne Grundtyp bleiben brauchbar.
    dressed.bag = hero.bag;
    dressed.bag.front().fresh = true;
    Growth back;
    readKept(writeKept(dressed), back);
    const auto same = [](const GearItem& a, const GearItem& b) { return a.slot == b.slot && a.kind == b.kind && a.rarity == b.rarity && a.unique == b.unique && a.set == b.set && a.level == b.level && a.x == b.x && a.y == b.y && a.fresh == b.fresh && gearName(a) == gearName(b) && gearWorth(a) == gearWorth(b); };
    check(back.bag.size() == dressed.bag.size() && std::equal(back.bag.begin(), back.bag.end(), dressed.bag.begin(), same) && std::equal(back.worn.begin(), back.worn.end(), dressed.worn.begin(), [&](const GearItem& a, const GearItem& b) { return (!a && !b) || same(a, b); }), "Spielstand vollständig");
    Json old = jsonObject(), worn = jsonObject();
    worn.obj["slot"] = json(int(ArmourGear));
    worn.obj["rarity"] = json(int(Unique));
    worn.obj["stat1"] = json(22.0);
    old.obj["worn1"] = worn;
    for (int i = 0; i < 5; ++i) old.obj["bag" + std::to_string(i)] = worn;
    Growth elder;
    readKept(old, elder);
    check(elder.worn[ArmourGear] && elder.worn[ArmourGear].stats[HealthStat] == 22.f && !gearName(elder.worn[ArmourGear]).empty() && elder.bag.size() == 5 && tidy(elder), "alter Spielstand");
    // Wie stark macht Ausrüstung? Ausgerüstet mit dem Besten aus vielen Funden, gegenüber ohne alles.
    for (const auto& [level, finds] : {std::pair{3, 8}, {8, 30}, {14, 80}, {20, 200}}) {
        double sum = 0., damage = 0., tough = 0.;
        for (int run = 0; run < 20; ++run) {
            Growth grown;
            grown.xp = levelXp[std::size_t(level - 2)];
            for (int i = 0; i < finds; ++i) {
                const auto piece = findGear(seed, wish(i % 4, Common, missingSlot(grown), std::max(1, level * i / finds)));
                if (!grown.worn[std::size_t(piece.slot)] || compareGear(base, grown, piece, piece.slot).better > 0.f) grown.worn[std::size_t(piece.slot)] = piece;
            }
            const auto worn = heroStats(base, grown);
            damage += worn.damage / worn.interval / (base.damage / base.interval);
            tough += worn.health / (1.f - worn.armour) / base.health;
            sum += 1.;
        }
        std::cout << "Stufe " << level << ", " << finds << " Funde: Schaden x" << damage / sum << ", Zähigkeit x" << tough / sum << '\n';
        check(damage / sum < 3.2 && tough / sum < 4.5, "Ausrüstung hilft, gewinnt aber nicht allein");
    }
    // Auch mit allem zusammen bleibt er verwundbar.
    for (int i = 0; i < heroBranches; ++i) hero.learned[std::size_t(i)] = heroSkillLevels;
    for (int slot = 0; slot < gearSlots; ++slot) hero.worn[std::size_t(slot)] = GearItem{slot, Unique, {.5f, 25.f, .4f, .2f, .5f, .3f, .3f, .5f, .5f, .3f}};
    hero.active[Cry] = hero.active[Dash] = 1.f;
    const auto best = heroStats(base, hero);
    check(best.armour <= mostArmour && best.armour < 1.f && best.interval < base.interval, "Schutz ist begrenzt");
    check(best.wait >= (1.f - mostReady) * (1.f - quicker) - 1e-4f, "Fähigkeiten laden nicht beliebig schnell");
    std::cout << "Bester Held: " << best.health << " Leben, " << best.damage / best.interval << " Schaden je s (Anfang " << base.damage / base.interval << ")\n";
    std::cout << (failures ? "Fehler\n" : "Held: Stufen, Können und Ausrüstung in Ordnung\n");
    // Wut (rage.hpp): Eine Serie bringt mehr als Einzelne, eine Pause bricht sie ab, und eine Nacht 1 reicht für eine Superkraft.
    Rage rage;
    for (int i = 0; i < 5; ++i) rage.defeat();
    check(rage.series == 5 && rage.value == 5.f && !rage.full(), "Wut wächst mit jedem Besiegten");
    rage.rest(seriesSeconds * .5f);
    rage.defeat();
    check(rage.series == 6, "kurze Pause");
    rage.rest(seriesSeconds + .1f);
    check(rage.series == 0 && rage.best == 6 && rage.value == 6.f, "die Serie reißt, die Wut bleibt");
    check(Rage::gain(1) == 1.f && Rage::gain(seriesStep) > 1.f && Rage::gain(10000) == Rage::gain(seriesStep * seriesMost), "Serien lohnen sich, aber begrenzt");
    for (int i = 0; i < waveSize(1); ++i) rage.defeat();
    check(rage.full() && rage.value == rageNeed && rage.share() == 1.f, "Nacht 1 füllt die Leiste");
    rage.value = 0.f;
    rage.power = ArrowHail;
    rage.defeat();
    check(rage.value == 0.f, "eine Superkraft füllt sich nicht selbst");
    rage.doubled = 1.f;
    check(rage.boost() == doubleFactor && Rage{}.boost() == 1.f, "doppelter Schaden");
    rage.value = 12.f;
    rage.chosen = 2;
    Rage loaded;
    readKept(writeKept(rage), loaded);
    check(loaded.value == 12.f && loaded.chosen == 2 && loaded.series == 0, "Wut im Spielstand");
    for (const auto& power : powerValues) check(power.damage > 0.f && power.seconds > 0.f && power.radius > 0.f, "jede Superkraft wirkt");

    return failures;
}
