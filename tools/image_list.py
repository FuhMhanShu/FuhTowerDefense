"""Liste aller Spielbilder für make_images.py: Name, Aufnahmen und Anordnung."""
from make_images import SIEGE_ROWS, SIEGE_Z, figure, model, scene, spot, thing

SQUARE, WIDE = 1.0, 16 / 9
CHESTS = "chest-1,chest-2,chest-3,until:wartet_auf_Befehle:3600"


def twice(*names, times=2):
    return ",".join(",".join([n] * times) for n in names)


STURM = ("--mode", "hordensturm")  # dort kennt Wilma alle Klassen
def become(name):
    """Hordensturm beginnen und eine Klasse wählen."""
    return f"wait:20,hud:sturm-grade-0,wait:20,key:h,key:k,hud:class-{name},hud:choose-{name},key:k"


def learn(*aspects):
    """Tafel öffnen und je Eintrag einen Rang dieses Aspekts lernen."""
    return "key:k," + ",".join(f"hud:aspect-{a}-1,hud:learn-{a}" for a in aspects)


def pictures():
    p = {}

    def add(name, *shots, columns=None, crop=None, size=(1280, 1280), trim=None):
        p[name] = {"shots": list(shots), "columns": columns or len(shots), "crop": crop, "size": size, "trim": trim}

    # ---- Belagerungsgeräte: echte Studio-Aufnahmen aller Baustufen ----
    for device, x in SIEGE_ROWS.items():
        add(f"belagerung-{device}", thing(x + (.5 if device == "sturmleiter" else 0), SIEGE_Z, 8.6, 0, tilt=22, away=65, middle=.27),
            crop=WIDE, size=(1280, 720))

    # ---- Handbuch: Gegner ----
    looks = {"zombie": 2.0, "zombie-farmer": 2.0, "zombie-monk": 2.0, "zombie-maid": 2.0, "zombie-guard": 2.3, "crawler": 1.3, "runner": 2.0,
             "thrower": 2.1, "plague": 2.2, "knight": 2.4, "tank": 2.6, "king": 3.5, "fiddler": 2.7, "drummer": 2.7, "tubist": 2.9, "maestro": 3.7,
             "hound": 1.5, "torchbearer": 2.3, "digger": 2.4}
    for name, high in looks.items():
        add(f"handbuch/{name}", figure(name, high, middle=.3 if name in ("crawler", "hound") else .5), crop=.8, size=(400, 500))
    add("handbuch/ram", model("ram", 4.4, 300, middle=.28, away=60), crop=1.0, size=(480, 480))
    add("handbuch/prince", figure("prince", 3.5), crop=.8, size=(400, 500))
    add("handbuch/hunter", model("hunter", 4.6, 40, middle=.42, away=60), crop=.8, size=(400, 500))
    add("handbuch/giant", model("giant", 6.8, 20, middle=.45, away=60), crop=.8, size=(400, 500))
    for name, source, high in (("drei-kreuze", "drei-kreuze", 5.4), ("topasfelsen", "topasfelsen", 16), ("hoher-stein", "hoher-stein", 12),
                               ("brunnenhaus", "brunnenhaus", 8.5), ("berghuette", "berghuette", 9), ("blumenwiese", "blumenwiese", 4)):
        add(f"handbuch/{name}", model(source, high, 200, middle=.40, away=110), crop=1.5, size=(480, 320))
    x, z = spot("dorflinde")
    add("handbuch/dorflinde", thing(x - 9.4, z + 3.4, 6.5, 200, tilt=22, middle=.4, away=110), crop=1.5, size=(480, 320))  # der Platz liegt 10 m neben seinem Ursprung
    add("handbuch/siege", model("siege", 4.6, 300, middle=.36, away=60), crop=1.0, size=(480, 480))
    add("wilma", figure("hero-idle", 2.15, 20), figure("hero-idle", 2.15, 200), model("hero-idle", .95, 12, away=36, middle=1.74), crop=.62, size=(1240, 660))
    # ---- Handbuch: Türme, je Stufe 1 bis 3 ----
    for i, name in enumerate(("armbrust", "katapult", "frost", "magie")):
        build = "key:b," * i + twice("tower-slot-1") + "," + twice("tower-slot-2", times=3) + "," + twice("tower-slot-3", times=4) + ",beam-2,"
        add(f"handbuch/turm-{name}", *[thing(-60 + 8 * n, 110, 10.5, 25, build, away=110) for n in range(3)], crop=.62, size=(1000, 540))
    # ---- Handbuch: Mauern ----
    rows = {"zaun": ("wall-1", 2, 60, 150), "palisade": ("wall-1", 3, 60, 150), "steinmauer": ("wall-1", 4, 60, 150),
            "holztor": ("wall-3", 2, 74, 150), "eisentor": ("wall-3", 3, 74, 150), "graben": ("ditch-1", 2, 60, 153.5), "oelgraben": ("ditch-1", 3, 60, 153.5)}
    for name, (wall, clicks, x, z) in rows.items():
        add(f"handbuch/{name}", thing(x, z, 5.4, 25, twice(wall, times=clicks) + ",beam-2,", tilt=22, middle=.3), crop=1.5, size=(480, 320))
    add("handbuch/tor-offen", thing(74, 150, 5.4, 25, twice("wall-3") + ",key:t,beam-2,", tilt=22, middle=.3), crop=1.5, size=(480, 320))
    # ---- Handbuch: Fallen ----
    for name, place, x, high in (("rollstein", "boulder-1", -120, 4), ("oelfass", "barrel-1", -80, 2.6), ("balkenfalle", "beam-1", -30, 5.5)):
        add(f"handbuch/{name}", thing(x, 150, high, 70 if name == "balkenfalle" else 25, twice(place) + ",wall-10,", tilt=24, middle=.25), crop=1.5, size=(480, 320))
    # ---- Handbuch: Orte und Gebäude ----
    add("handbuch/basis", thing(200, 250, 13, 25, tilt=20, away=110, middle=.33), crop=1.5, size=(480, 320))
    add("handbuch/kiste", thing(40, 110, 1.8, 25, tilt=24, middle=.3), crop=1.5, size=(480, 320))
    add("handbuch/grab", thing(-120, 200, 3.8, 200, tilt=28, middle=.25), crop=1.5, size=(480, 320))
    add("handbuch/hoehle", thing(-40, 202, 6, 200, tilt=20, middle=.35), crop=1.5, size=(480, 320))
    add("handbuch/gruft-eingang", scene("adorf", "wait:300", "look:gruft:17", "view:28/160/45"), crop=1.5, size=(480, 320))
    add("handbuch/sarkophag", scene("gruft", "wait:60", "look:-16.6/-11:9", "view:46/-35/40"), crop=1.5, size=(480, 320))
    add("handbuch/gruftherr", scene("gruft", "lair-3", "until:Gruftherr:_noch:3000", "wait:75", "look:11.1/-16.8:9", "view:38/20/40"), crop=1.5, size=(480, 320))
    add("handbuch/hoehlen-eingang", scene("syrau", "wait:300", "look:gruft:15", "view:24/-4/45"), crop=1.5, size=(480, 320))
    add("handbuch/knochenlager", scene("drachenhoehle", "wait:60", "look:-20.5/.5:9", "view:40/30/40"), crop=1.5, size=(480, 320))
    add("handbuch/drache", scene("drachenhoehle", "lair-3", "until:Drache:_noch:4000", "wait:95", "look:67/-12:15", "view:28/-40/45"), crop=1.5, size=(480, 320))
    add("handbuch/bauplatz", thing(-28, 110, 4.5, 25, tilt=28, middle=.1), crop=1.5, size=(480, 320))
    for name, source, high, turn in (("laterne", "lantern", 3, 25), ("fackel", "torch", 2.8, 25), ("bauernhaus", "farmhouse", 13, 25), ("scheune", "barn", 15, 25),
                                     ("stall", "stable", 12, 25), ("windmuehle", "windmill", 20, 25), ("bergfried", "castle-keep", 88, 25),
                                     ("altes-schloss", "castle-old-palace", 44, 25), ("neues-schloss", "castle-new-palace", 34, 25),
                                     ("mauerturm", "castle-tower", 22, 25), ("ruinenturm", "ruin-tower", 15, 25),
                                     ("turm-im-bau", "ruin-tower-rebuilt", 15, 25), ("hungerturm", "hunger-tower", 27, 25), ("palas", "ruin-palas", 34, 25),
                                     ("kapelle", "ruin-chapel", 19, 25), ("brunnen", "ruin-well", 5, 25), ("riesengeige", "riesengeige", 12, 205), ("musikpavillon", "musikpavillon", 11, 200), ("kuh", "cow", 2.2, 80), ("schafe", "sheep", 3.6, 80),
                                     ("huehner", "chickens", 1.6, 60), ("heuwagen", "hay-cart", 4, 60), ("vogelscheuche", "scarecrow", 2.8, 20),
                                     ("bauer", "villager", 2.2, 15), ("baeuerin", "villager-woman", 2.2, 15), ("hirsch", "stag-walk", 2.0, 70), ("reh", "deer", 1.7, 70),
                                     ("hund", "dog-walk", 1.1, 60)):
        add(f"handbuch/{name}", model(source, high, turn, middle=.45 if high < 8 else .33, away=60 if high < 8 else 110 if high < 30 else 180), crop=1.5, size=(480, 320))

    # ---- Am Milmesgrund (Tutorial) ----
    add("milmesgrund", scene("milmesgrund", "wait:3000", "look:20/40:46", "view:15/25/55"))
    add("milmesgrund-nah", scene("milmesgrund", "wait:3000", "look:70/-30:26", "view:14/140/50"))
    add("milmesgrund-riss", scene("milmesgrund", "key:h", "wait:60", "go:42/16", "wait:240", "chest-1", "until:Kiste:_+:3000", twice("tower-slot-1"), "wait:30", twice("wall-2"), "wait:30",
                                  "key:n", "until:Tag_2:9000", "wait:900", "look:riss:30", "view:12/-20/50", hud=True, extra=("--size", "1280x720")))
    add("riss", scene("milmesgrund", "key:h", "wait:60", "go:42/16", "wait:240", "chest-1", "until:Kiste:_+:3000", twice("tower-slot-1"), "wait:415", "look:riss:15", "view:14/-25/45"), size=(1280, 720))
    add("abgang", *[scene("adorf", twice("beam-1"), "key:n", "wait:3860", "beam-1", f"wait:{t}", "look:-41/1:60", "view:24/60/11", full=True, extra=("--ticks", "1")) for t in (130, 222, 245)], columns=1, size=(1000, 1690))
    add("handbuch/wohnmobil", model("wohnmobil", 6, 230, middle=.4), crop=1.5, size=(480, 320))

    # ---- Markneukirchen ----
    add("markneukirchen", scene("markneukirchen", "wait:2500", "look:-30/-70:48", "view:19/68/50"), scene("markneukirchen", "key:n", "wait:3000", "look:-30/-70:48", "view:19/68/50"), columns=1, size=(1280, 1450))
    add("totenkapelle", scene("markneukirchen", "key:n", "wait:1500", "look:-4/-65:60", "view:22/300/13", hud=False, band=True, extra=("--size", "1280x720")), size=(1280, 720))

    # ---- Leben ----
    add("leben", scene("elsterberg", "wait:2500", "look:-28/-118:75", "view:22/200/45"))
    add("leben-dorf", scene("adorf", "wait:2500", "look:-4/-12:24", "view:32/20/45"))

    # ---- Orte ----
    add("adorf", scene("adorf", "wait:2500"))
    add("osterburg", scene("osterburg", "wait:2500"), scene("osterburg", "key:n", "wait:1800"), columns=1, size=(1000, 1200))
    add("elsterberg", scene("elsterberg", "wait:2500"), scene("elsterberg", "key:n", "wait:1800"), columns=1, size=(1000, 1200))
    add("titel", scene("adorf", "wait:900", hud=True, extra=("--size", "1280x720")))
    add("anzeige", scene("adorf", "wait:900", "tower-slot-2", "wait:5", "look:-14/-5:44", "view:30/70/45", hud=True, extra=("--size", "1280x720")),
        scene("adorf", "wait:900", "key:h", "wait:5", "look:-14/-5:44", "view:30/70/45", hud=True, extra=("--size", "1280x720")), columns=1, size=(1280, 1450))
    big = ("--size", "1280x720")
    first = "chest-1,until:Kiste:_+:3000"
    add("held-koennen", scene("adorf", become("witch"), first, learn(0, 0, 0, 1, 1, 2, 4, 4, 4), "hud:aspect-4-3,wait:3", hud=True, trained=True, extra=(*big, *STURM)))
    add("held-rundumschlag", scene("adorf", first, learn(0), "key:k", "lair-1,until:Grab_1:_noch:4000,wait:110,look:lair-1:15,view:38/20/45,hud:whirl,wait:4", hud=True, trained=True, extra=(*big, "--ticks", "1")))
    add("held-gewitter", scene("adorf", become("witch"), first, learn(0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 4), "key:k,key:h,go:-61/2,key:n,wait:1500,go:foe,wait:200,key:x,key:j,wait:16",
                               hud=True, trained=True, extra=(*big, "--ticks", "1")))
    add("reisekarte", scene("adorf", "wait:60", "key:m", "wait:5", hud=True, extra=("--size", "1280x720")))
    add("dungeons-am-weg", *[scene(name, "wait:10", look, "view:62/20/45", "wait:2", hud=False) for name, look in
                             (("raubritterkeller", "look:-4/-1:30"), ("versunkene-kapelle", "look:-1/-5:24"), ("alter-stollen", "look:-4/0:30"))], crop=1.0, size=(1400, 480))
    add("held-ausruestung", scene("adorf", "key:h,key:n,wait:1900", *["go:foe,wait:300"] * 12, "key:i,tip:bag-3,wait:5", hud=True, gear=True, extra=big))
    add("held-getragen", scene("adorf", "key:h,key:n,wait:1900", *["go:foe,wait:300"] * 12, "key:i,hud:bag-3,hud:bag-0,wait:5", hud=True, gear=True, extra=big))
    add("schadenszahlen", scene("adorf", "tower-slot-2,hud:tower-0,key:h,go:-40/7,key:n,wait:1980,go:foe,wait:60,look:-35/4:20", "view:32/60/40", hud=True, extra=("--size", "1280x720")))
    add("grafikmenue", scene("osterburg", "wait:20", "look:0/0:120", "view:16/200/60", "wait:10", hud=True, extra=("--quality", "standard", "--menu", "graphics", "--size", "1280x720")))
    add("startmenue", scene("milmesgrund", "wait:300", hud=True, extra=("--menu", "title", "--size", "1280x720")))
    add("himmel-wetter", scene("adorf", "wait:200"), scene("adorf", "wait:5000"), scene("adorf", "key:n", "wait:2000"),
        scene("adorf", *["key:v"] * 5, "wait:400"), columns=2, size=(1400, 800))
    add("bodennebel", scene("greiz", *["key:v"] * 6, "key:n", "wait:1900", "look:waypoint-2:34", "view:14/20/50"), size=(1280, 720))
    add("editor-meshes", ("editor", ["--size", "1600", "900", "--click", "Meshes"]))
    # ---- Landschaft ----
    add("felder", scene("elsterberg", "wait:2500", "look:-120/90:70", "view:24/40/50"), scene("elsterberg", "wait:2500", "look:-40/-250:70", "view:22/150/50"),
        columns=1, size=(1000, 1200))
    add("hof", scene("adorf", "wait:2500", "look:-296/283:46", "view:24/20/45"))
    add("nacht-lichter", scene("adorf", "key:n", "wait:2200", "look:-61/2:34", "view:30/20/50"), scene("osterburg", "key:n", "wait:2200", "look:50/0:60", "view:20/300/50"),
        columns=1, size=(1000, 1200))
    add("relief", scene("adorf", "wait:2500", "look:-14/-5:26", "view:20/70/22"), scene("osterburg", "wait:2500", "look:70/0:60", "view:20/300/22"),
        scene("elsterberg", "wait:2500", "look:-65/-18:50", "view:20/60/22"), scene("adorf", "wait:2500", "look:-296/283:60", "view:18/20/14"), columns=2, size=(1400, 800))
    # ---- Spielzüge ----
    walls = twice(*[f"wall-{n}" for n in range(1, 6)], times=3)
    add("bauen", scene("adorf", CHESTS, "tower-slot-2,tower-slot-2", "wait:5", "look:-14/-5:34", "view:28/70/45", hud=True, extra=("--size", "1280x720")))
    add("freies-bauen", scene("adorf", "wait:300", "hud:tower-1,site:-50/12,site:-40/14,hud:group-1,hud:place-barrel,site:-62/2,site:-60/-3,hud:group-0,hud:tower-3,hover:-52/20", "look:-48/12:40", "view:42/20/45", hud=True, full=True, extra=("--size", "1280x720")),
        scene("adorf", "wait:300", "hud:tower-1,site:-50/12,site:-40/14,hud:tower-3,hover:-30/12", "look:-42/9:40", "view:42/20/45", hud=True, full=True, extra=("--size", "1280x720")), columns=1, size=(1000, 1200))
    line = "hud:group-2,hud:place-wall,site:-74/14,site:-50/13,hud:place-stop"
    add("mauern-ziehen", scene("adorf", "wait:300", line + ",wall-12,hud:row,wait:3,hud:row,wait:3,go:-60/20,wait:3,hud:place-ditch,site:-72/8,hover:-51/7", "look:-60/11:42", "view:42/200/45", hud=True, full=True, extra=("--size", "1280x720")), size=(1280, 720))
    add("weg", scene("adorf", "wait:2000", twice("wall-1", "wall-2", "wall-3", "wall-4"), "look:-26/6:42", "view:38/95/45", hud=True, full=True, extra=("--size", "1280x720")))
    add("tor-graben", scene("adorf", "wait:2000", walls, twice("ditch-1", "ditch-2", "ditch-4", "ditch-5"), "look:-28/6:40", "view:34/250/45", full=True),
        scene("adorf", "wait:2000", walls, twice("ditch-1", "ditch-2", "ditch-4", "ditch-5"), "wall-3,key:t", "look:-28/6:40", "view:34/250/45", full=True),
        columns=1, size=(1000, 1200))
    guard = "tower-slot-2,tower-slot-2,tower-slot-2,key:b,tower-slot-4,tower-slot-4"
    stone = twice(*[f"wall-{n}" for n in range(1, 6)], times=4)
    add("angriff", scene("adorf", walls, "key:n", "wait:3300", "look:-28/6:26", "view:32/250/45", full=True))
    add("s64-uebergang", scene("adorf", walls, "key:n", "wait:3300", "look:-28/6:26", "view:32/250/45", full=True, extra=("--size", "1280x720", "--quality", "standard")))
    add("kampf", scene("adorf", guard, stone, "key:n", "wait:3500", "look:-26/3:30", "view:32/262/48", everyone=True))
    add("magie", scene("adorf", "key:b,key:b,key:b", twice("tower-slot-2", times=4), stone, "key:n", "wait:3080", "look:-24/1:27", "view:32/258/45", everyone=True))
    add("koenig", scene("adorf", stone, "key:n", "wait:5600", "look:-30/3:22", "view:35/250/45", everyone=True))
    add("rollstein", scene("adorf", twice("boulder-1", "barrel-1", "barrel-2"), "key:n", "wait:1950", "boulder-1", "wait:55", "look:-65/-10:26", "view:34/5/45", full=True))
    add("explosion", *[scene("adorf", twice("barrel-1", "barrel-2"), "key:n", "wait:1950", "barrel-1", f"wait:{t}", "look:-66/-16:24", "view:34/5/45", full=True, extra=("--ticks", "1")) for t in (7, 24)], size=(1400, 480))
    add("balkenfalle", scene("adorf", twice("beam-1"), "key:n", "wait:2020", "beam-1", "wait:25", "look:-41/1:16", "view:40/60/45", full=True))
    add("gegner", *[thing(-196.1, 60 * row, 5.2, 10, tilt=14, away=60, middle=.4) for row in range(2)], columns=1, trim=.25)
    add("horde", scene("adorf", ",".join(twice(f"wall-{i}", times=3) for i in range(1, 6)), "key:n", "wait:5400", "look:-34/0:34", "view:34/50/45", full=True), size=(1280, 720))
    add("zombie-katapult", scene("elsterberg", twice("wall-1", "wall-2", "wall-4", "wall-5", times=3), twice("wall-3"), twice("tower-slot-1", times=4), "key:n", "wait:3174",
                                 "look:14.5/67.5:25", "view:17/64/48", siege=True, extra=("--ticks", "1")), size=(1280, 720))
    oil = ",".join(twice(f"ditch-{i}", times=3) for i in (1, 2, 4, 5)) + "," + ",".join(twice(f"wall-{i}") for i in range(1, 6)) + ",wall-3"
    add("feuer", scene("adorf", oil, "key:n", "wait:3300", "ditch-2,ditch-4", "wait:75", "key:h", "look:-32/4:60", "view:30/262/15", full=True, extra=("--size", "1280x720")), size=(1280, 720))
    add("druckwelle", scene("adorf", "barrel-3,barrel-3,barrel-4,barrel-4", "key:n", "wait:2690", "barrel-3", "wait:26", "look:barrel-3:22", "view:26/50/45", full=True, extra=("--ticks", "1")), size=(1280, 720))
    look = ("key:n,wait:3140,key:h", "look:-67/3:27", "view:36/20/52")
    for name, kind, path in (("salve", 0, 0), ("scharfschuetze", 0, 1), ("feuerkugeln", 1, 0), ("hagelschlag", 1, 1)):
        steps = [look[0].replace("3140", str({"salve": 2420, "scharfschuetze": 2420, "feuerkugeln": 2420, "hagelschlag": 2420}[name])), *look[1:]]
        add(f"turm-{name}", scene("adorf", *steps, everyone=True, towers={"tower-slot-1": (kind, 4, path)}, extra=("--ticks", "1", "--size", "1280x720")), size=(1280, 720))
    add("bauplan", scene("adorf", "lair-3,until:Baupläne_1/4:6000,key:b", "tower-slot-3,tower-slot-3,tower-slot-3,tower-slot-3", "wait:5", hud=True, full=True, extra=("--size", "1280x720")), size=(1280, 720))
    tower = "tower-slot-2,hud:tower-0,key:n,until:Wut_1/1:5000"
    for name, kind, wait, look, view in (("pfeilhagel", "arrows", 85, "look:-61/-4:20", "view:26/40/60"), ("feuerwalze", "roller", 215, "look:-60/-6:18", "view:30/60/52"),
                                         ("walkuerensturm", "valkyries", 159, "look:-65/-4:16", "view:30/60/50")):
        add(name, scene("adorf", tower, "wait:60,key:h", look, view, f"hud:power-{kind}", f"wait:{wait}", rage=True, extra=("--ticks", "1", "--size", "1280x720")), size=(1280, 720))
    add("wut-boni", scene("adorf", tower, "until:Boni_0/4:4000,wait:120,key:h", "look:-20/-5:25", "view:46/60/45", hud=True, loot=True, extra=("--ticks", "1", "--size", "1280x720")), size=(1280, 720))
    add("held", scene("adorf", "wait:300", "key:h", "go:-40/7", "key:n", "wait:1980", "key:h", "go:foe", "wait:60", "look:-36/4:17", "view:36/60/40"))
    add("s6-kampf", scene("adorf", "wait:300", "key:h", "go:-40/7", "key:n", "wait:1980", "key:h", "go:foe", "wait:60", "look:-36/4:17", "view:36/60/40", extra=("--size", "1280x720", "--quality", "standard")))
    # Ein kurzer Laufbefehl nach der Ruhephase: Bild mitten in der Gangbrücke.
    add("s63-gegner", figure("knight", 2.4), figure("king", 3.5), crop=.8, size=(1000, 650))
    add("s62-anlaufen", scene("adorf", "wait:300", "key:h", "go:-40/7", "wait:1500", "go:-46/7", "wait:3", "look:-40/7:10", "view:35/60/45", extra=("--size", "1280x720", "--quality", "standard", "--ticks", "1")))
    add("graeber", scene("adorf", "wait:300", "key:h", "go:11/-78", "until:Grab_2:_noch:3000", "wait:120", "look:12/-77.5:15", "view:30/15/42", everyone=True),
        scene("osterburg", "wait:300", "key:h", "go:-88/69", "until:Wächter:3000", "wait:125", "look:-88.5/69.5:16", "view:22/140/45", everyone=True), columns=1, size=(1000, 1200))
    add("gruft", scene("gruft", "wait:60", "key:h", "wait:150", "look:-6/-4:58", "view:58/0/45"),
        scene("gruft", "lair-3", "until:Gruftherr:_noch:3000", "wait:75", "look:11/-16.5:17", "view:46/0/45"), columns=1, size=(1000, 1200))
    add("drachenhoehle", scene("drachenhoehle", "lair-3", "until:Drache:_noch:4000", "wait:95", "look:67/-12:20", "view:32/-40/45"),
        scene("drachenhoehle", "wait:60", "look:32/0:58", "view:55/0/45"), columns=1, size=(1000, 1200))
    add("syrau", scene("syrau", "wait:2500", "look:0/-128:62", "view:20/88/50"), scene("syrau", "key:n", "wait:3000", "look:0/-128:62", "view:20/88/50"), columns=1, size=(1280, 1450))
    # Orte aus tools/make_orte.py: Blick auf Basis und Burg
    from make_orte import PLACES, Field
    def ort(name, early=True):
        x, z = Field(PLACES[name]).at(-20, 0)
        return scene(name, "wait:100" if early else "wait:3600", f"look:{x:g}/{z:g}:95", f"view:26/{90 - PLACES[name]['richtung']}/50", "wait:2")
    add("plauen", ort("plauen"), size=(1280, 720))
    add("geschichte-gespraech", scene("adorf", "wait:120", hud=True, extra=big))
    add("geschichte-chronik", scene("adorf", "wait:120", "key:m", "wait:5", "hud:chronicle", "wait:5", hud=True, extra=big))
    add("geschichte-moosmann", scene("syrau", "stumpf", "until:Stümpfe_1:3000", "wait:200", "look:stumpf:32", "view:26/200/11", "wait:2", hud=True, extra=big))
    for name, ticks, along in (("schoeneck", 1000, 82), ("schneckenstein", 2180, 84), ("erlbach", 1600, 80)):  # der Anführer im Fackelschein
        x, z = Field(PLACES[name]).at(along, 0)
        add(f"sage-{name}", scene(name, "key:n", f"wait:{ticks}", f"look:{x:g}/{z:g}:30", f"view:13/{(250 - PLACES[name]['richtung']) % 360}/22", band=True, extra=("--size", "1280x720")), size=(1280, 720))
    add("sagenorte", *[ort(name) for name in ("schoeneck", "schneckenstein", "erlbach")], columns=1, size=(1100, 1900))
    add("oberland", *[ort(name, early=False) for name in ("landwuest", "badelster", "aschberg")], columns=1, size=(1100, 1900))
    add("controller", ("adorf", ["--size", "1280x720", "--pick", "wait:5,pad:0/0/0/0/16384:3,wait:60,pad:0/1/0/0/0:120,wait:60,pad:1/0/0/0/0:120,pad:0/0/0.8/0.2/0:20"]))
    add("steuerung", ("adorf", ["--menu", "controls", "--size", "1280x720"]))
    add("knopfkarten", scene("adorf", "wait:200", "hud:mode-build", "tip:tower-1", hud=True, extra=("--size", "1280x720")),
        scene("adorf", "wait:60", "tower-slot-2", "wait:5", "tip:upgrade", hud=True, towers={"tower-slot-2": (0, 1, -1)}, extra=("--size", "1280x720")),
        scene("adorf", "wait:300", twice("tower-slot-1"), twice("tower-slot-2"), "key:n", "until:Tag_2:9000", "wait:120", hud=True, extra=("--size", "1280x720")), columns=1, size=(1000, 1700))
    add("relief-haeuser", *(scene("adorf", "wait:60", "look:-14/-20:30", "view:30/200/45", extra=("--quality", "standard", "--graphics", f"relief={on}", "--size", "1280x720")) for on in ("off", "on")))
    add("lesen-und-sehen", *(("adorf", ["--comfort", "textsize=130,clearcolours=on", "--size", "1280x720", *more]) for more in (["--pick", "wait:5,key:h,wait:20"], ["--menu", "comfort"])))
    add("s72-kamerareaktionen", ("adorf", ["--quality", "standard", "--menu", "comfort", "--once", "--size", "1280x720"]), size=(1280, 720))
    add("s73-trefferpause", ("adorf", ["--quality", "standard", "--menu", "comfort", "--once", "--size", "1280x720"]), size=(1280, 720))
    add("englisch", *((level, ["--language", "en", "--size", "1280x720", "--pick", steps]) for level, steps in (("adorf", "wait:20,key:m,wait:5"), ("adorf", "wait:20,key:h,key:k,wait:5"))))
    add("hordensturm", ("adorf", ["--mode", "hordensturm", "--size", "1280x720", "--pick", "wait:20"]))
    add("weitere-orte", *[ort(name) for name in ("greiz", "voigtsberg", "mylau", "poehl")], columns=2, size=(1280, 720))
    def land(section, spot, view, *more):
        return (f"land-{section}", ["--quality", "high", "--no-hud", "--size", "1100x640", "--pick", f"wait:60,look:{spot},view:{view},wait:2"])

    add("land", land("0303", "-152/36:44", "19/300/26"), land("0309", "-225/77:22", "34/60/45"), land("0005", "-21/340:24", "24/50/26"), land("0005", "-197/47:24", "24/20/26"), columns=2, size=(1280, 745))
    add("skillbaum", scene("adorf", twice("tower-slot-1", "tower-slot-2"), "key:n", "until:Tag_2:16000", "hud:skills", "wait:20", hud=True, extra=("--size", "1280x720")))
    return p
