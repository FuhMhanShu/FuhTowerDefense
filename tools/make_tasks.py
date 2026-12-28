#!/usr/bin/env python3
"""Schreibt die kleinen Aufträge der offenen Welt nach assets/auftraege.json.

    python3 tools/make_tasks.py

Für die großen Orte stehen sie unten von Hand (PLACES), Dörfer und Mühlen bekommen einen aus VILLAGES und MILLS. Ziele sucht das
Werkzeug in assets/land.json: das nächste passende Rudel, Versteck oder Nachbardorf. Nach make_land.py noch einmal aufrufen.

Arten: jagd = ein Rudel vertreiben, suche = etwas zurückholen (dort lauert ein Rudel), gang = etwas in ein Nachbardorf bringen.
{ort} = eigener Ort, {ziel} = Dorf am Ziel. Alles frei erfunden, nur die Orte gibt es wirklich.
"""
import json
import math
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
W, M = True, False  # Frau, Mann
PLACES = {
    "adorf": [("Marktfrau Rosine", W, "Die leeren Stände", "gang", "Seit Wochen traut sich kein Händler mehr her. Bring diese Einladung nach {ziel}: Der Markt findet wieder statt!", "Eine Einladung aus Adorf? Dann ist der Weg also wieder frei. Sag Rosine, wir kommen!", "die Einladung"),
              ("Torwächter Veit", M, "Schatten vor dem Tor", "jagd", "Bei {ziel} rottet sich etwas zusammen. Ich darf mein Tor nicht verlassen. Du schon.", "Kein Stöhnen mehr vom Hang. Heute Nacht schlafe ich im Stehen, wie es sich gehört.", ""),
              ("Glöckner Hannes", M, "Das Glockenseil", "suche", "Sie haben mir das Seil der Kirchenglocke gestohlen! Ein Köhler sah es bei {ziel} im Dreck liegen.", "Mein Seil! Ein wenig angenagt, aber es hält. Hör zu, wie sie klingt!", "das Glockenseil")],
    "elsterberg": [("Steinmetz Kunz", M, "Meißel im Moos", "suche", "Als sie kamen, ließ ich alles fallen. Mein guter Meißel liegt noch bei {ziel}.", "Da ist er ja. Mit dem habe ich die halbe Burg gebaut. Die andere Hälfte war schon krumm.", "der Meißel"),
                   ("Fährmann Ott", M, "Nasse Füße", "jagd", "Bei {ziel} stehen sie am Wasser und starren. Kein Fisch beißt mehr. Tu etwas!", "Die Forellen springen wieder. Eine davon ist für dich, sobald ich sie habe.", ""),
                   ("Burgmagd Else", W, "Brot für den Bruder", "gang", "Mein Bruder in {ziel} hat seit Tagen nichts Warmes gegessen. Bringst du ihm den Laib?", "Von Else? Dann ist Kümmel drin. Ich hasse Kümmel. Ich habe noch nie so gern gegessen.", "der Brotlaib")],
    "osterburg": [("Türmer Anselmus", M, "Der blinde Turm", "suche", "Ohne mein Sehrohr sehe ich von oben nur Nebel. Es fiel mir bei {ziel} vom Pferd.", "Jetzt sehe ich wieder jeden Zombie bis Gera. Ob das besser ist, weiß ich noch nicht.", "das Sehrohr"),
                  ("Köchin Mechthild", W, "Kein Koch, kein Krieg", "gang", "In {ziel} haben sie Salz. Gib ihnen mein Rezept dafür, das ist ein fairer Tausch.", "Mechthilds Bratenrezept! Dafür bekommt sie Salz bis ans Lebensende.", "das Rezept"),
                  ("Wachhauptmann Lutz", M, "Die lange Nacht", "jagd", "Meine Leute sind müde. Das Rudel bei {ziel} schaffen sie heute nicht mehr.", "Du allein? Ich werde ihnen das beim Frühstück erzählen. Mehrfach.", "")],
    "syrau": [("Höhlenführer Jobst", M, "Wer hat Angst im Dunkeln", "suche", "Meine Laterne ist weg, und ohne sie gehe ich keinen Schritt mehr hinunter. Sie liegt bei {ziel}.", "Sie brennt noch! Das ist entweder ein Wunder oder sehr gutes Öl.", "die Laterne"),
              ("Müllerstochter Gesine", W, "Ungebetene Mahlgäste", "jagd", "Bei {ziel} schlurfen sie im Kreis, als wollten sie Korn mahlen. Unser Weizen fürchtet sich.", "Der Weizen steht wieder gerade. Danke auch von ihm.", ""),
              ("Schäfer Matz", M, "Ein Gruß über den Berg", "gang", "Meine Liebste wohnt in {ziel}. Gib ihr dieses Band, dann weiß sie, dass ich noch lebe.", "Von Matz? Er hat mir zuletzt eine Rübe geschenkt. Das Band ist ein Fortschritt.", "das rote Band")],
    "plauen": [("Weberin Apollonia", W, "Der gestohlene Faden", "suche", "Mein feinstes Garn! Sie haben es einfach mitgeschleift. Die Spur führt nach {ziel}.", "Ganz verfilzt. Aber wer weiß: Vielleicht wird aus lauter Löchern einmal etwas Schönes.", "das Garn"),
               ("Ratsherr Tröger", M, "Ein Siegel für den Frieden", "gang", "Der Rat bittet {ziel} um Wachen. Das Siegel darf nicht brechen, sonst müssen wir neu abstimmen.", "Heiles Siegel, klare Bitte. Wir schicken, wen wir haben. Es sind zwei.", "der versiegelte Brief"),
               ("Schmied Ruppert", M, "Zu laut zum Schmieden", "jagd", "Jeder Hammerschlag lockt sie an. Räum das Rudel bei {ziel} weg, dann mache ich wieder Schwerter.", "Hörst du? Nichts. Und jetzt halt dir die Ohren zu.", "")],
    "markneukirchen": [("Geigenbauerin Sabine", W, "Klangholz", "suche", "Hundert Jahre alte Fichte, und sie liegt bei {ziel} im Regen. Bitte rette das Holz!", "Klopf einmal dagegen. Hörst du? Das wird eine Geige, die Tote aufweckt. Oh. Lieber nicht.", "das Klangholz"),
                       ("Stadtpfeifer Lorenz", M, "Falsche Töne", "jagd", "Bei {ziel} spielt jemand jede Nacht dasselbe Lied. Schief. Ich halte das nicht mehr aus.", "Stille. Die schönste Pause, die ich je gehört habe.", ""),
                       ("Notenschreiber Till", M, "Ein Lied geht um", "gang", "Dieses Lied vertreibt die Angst. Sing es in {ziel} vor. Gut, gib ihnen einfach das Blatt.", "Wir singen es heute Abend. Laut, damit man es bis zu euch hört.", "das Notenblatt")],
    "greiz": [("Schlossgärtnerin Ida", W, "Rosen statt Knochen", "suche", "Meine Rosenschere liegt noch bei {ziel}. Der Garten sieht aus wie die Untoten.", "Endlich. Zuerst die Hecke, dann die Gräber.", "die Rosenschere"),
              ("Bote Friedel", M, "Eilig, aber feige", "gang", "Ich bin der schnellste Bote am Fluss. Nur nach {ziel} laufe ich gerade nicht so gern.", "Friedel schickt eine Vertretung? Die Vertretung gefällt uns besser.", "die Botentasche"),
              ("Kammerdiener Egidius", M, "Unerwünschter Besuch", "jagd", "Bei {ziel} wartet Gesellschaft ohne Einladung. Der Graf wünscht sie nicht zu empfangen.", "Der Graf ist erleichtert. Er sagt es nur nicht, er hat hinter dem Vorhang gestanden.", "")],
    "voigtsberg": [("Burgvogtin Kunigunde", W, "Der Schlüsselbund", "suche", "Zwölf Türen, kein Schlüssel. Der Bund ging auf der Flucht bei {ziel} verloren.", "Elf Schlüssel passen. Zum zwölften suche ich seit Jahren die Tür.", "der Schlüsselbund"),
                   ("Falkner Bero", M, "Kein Platz am Himmel", "jagd", "Meine Falken kreisen nur noch über {ziel}. Dort unten muss es schlimm stinken.", "Sie sind zurück und haben sogar etwas mitgebracht. Lass uns nicht hinsehen.", ""),
                   ("Schreiber Wenzel", M, "Alles doppelt", "gang", "Diese Abschrift gehört nach {ziel}. Falls wir hier fallen, weiß dort jemand, wem die Kuh gehört.", "Gut, dass das jetzt schriftlich ist. Es ging um die Kuh.", "die Abschrift")],
    "mylau": [("Tuchmacher Gregor", M, "Rotes Tuch", "suche", "Ein ganzer Ballen Rot liegt bei {ziel}. Der sollte für das Fest sein.", "Etwas erdig, doch das nennen wir jetzt Kupferrot.", "der Tuchballen"),
              ("Hebamme Walburga", W, "Es ist so weit", "gang", "In {ziel} kommt ein Kind zur Welt, und ich komme hier nicht weg. Bring ihnen die Kräuter, schnell!", "Gerade rechtzeitig. Ein Mädchen! Sie schreit lauter als jeder Zombie.", "die Kräuter"),
              ("Zimmermann Asmus", M, "Holz vor der Hütte", "jagd", "Mein Holzplatz bei {ziel} ist besetzt. Von Leuten, die nicht bezahlen.", "Alle weg? Dann kann ich endlich Särge bauen. Also, normale.", "")],
    "poehl": [("Fischerin Marthe", W, "Reusen im Nebel", "suche", "Meine Reuse treibt sicher noch bei {ziel}. Ohne sie gibt es heute wieder nur Rüben.", "Und sogar etwas drin! Nein, das ist ein Stiefel.", "die Reuse"),
              ("Dorfältester Christoph", M, "Das Tal soll bleiben", "jagd", "Bei {ziel} sammeln sie sich über unserem Tal. Noch steht das Dorf. Hilf, dass es so bleibt.", "Ruhig liegt es da, unser Tal. Behalte es so im Kopf.", ""),
              ("Wirtin Adelheid", W, "Das letzte Fass", "gang", "In {ziel} wird getauft. Sag ihnen, das Fass kommt nach, sobald der Wagen heil ist.", "Adelheids Fass! Dann warten wir mit der Taufe. Das Kind schläft ohnehin.", "die Nachricht")],
    "schoeneck": [("Förster Balthasar", M, "Die falsche Fährte", "jagd", "Das sind keine Rehe bei {ziel}. Rehe grüßen freundlicher.", "Der Wald atmet auf. Ich auch, aber leiser.", ""),
                  ("Kerzenzieherin Barbara", W, "Licht auf dem Balkon", "suche", "Von hier oben sieht man das ganze Vogtland, nur nachts nicht. Mein Wachs liegt noch bei {ziel}.", "Heute Abend brennt auf jeder Zinne ein Licht. Sie sollen sehen, dass wir da sind.", "das Bienenwachs"),
                  ("Jägerin Swanhild", W, "Hornruf", "gang", "Wenn der Wilde Jäger reitet, blasen wir dreimal. Erklär das in {ziel}. Bring ihnen das Horn.", "Dreimal, wenn er kommt. Und wie oft, wenn er wieder geht? Egal. Danke.", "das Jagdhorn")],
    "schneckenstein": [("Bergmann Traugott", M, "Glück auf", "suche", "Mein Geleucht liegt bei {ziel}. Ohne Licht ist ein Bergmann nur ein Mann mit Husten.", "Es leuchtet! Und schau, was in der Asche steckte: ein kleiner Topas. Behalt ihn.", "das Geleucht"),
                       ("Steinsucherin Klara", W, "Funkeln verboten", "jagd", "Sie sammeln sich bei {ziel}, als könnten sie Topas riechen. Vertreib sie, ehe sie graben.", "Alles noch da. Topas ist übrigens geruchlos. Ich habe nachgesehen.", ""),
                       ("Hutmann Emmerich", M, "Lohn der Woche", "gang", "Der Lohn für die Knappen in {ziel} ist überfällig. Zähl unterwegs nicht nach.", "Alles da! Beim Hutmann fehlt sonst immer eine Münze.", "der Lohnbeutel")],
    "erlbach": [("Kräuterfrau Sieglinde", W, "Gegen den Gestank", "suche", "Bei {ziel} steht mein Korb mit Minze. Du riechst selbst, warum ich ihn brauche.", "Atme ein. Besser? Jetzt riechst du wie ein Tee, aber besser.", "der Kräuterkorb"),
                ("Holzfäller Ignaz", M, "Morsche Gesellen", "jagd", "Bei {ziel} stehen welche und rühren sich nicht. Ich hätte fast einen gefällt.", "Gut. Ab jetzt frage ich jeden Baum erst nach seinem Namen.", ""),
                ("Pfarrer Benedikt", M, "Trost auf Papier", "gang", "Die Leute in {ziel} haben keinen Pfarrer mehr. Lies ihnen das vor, oder lass es sie selbst lesen.", "Drei Seiten? Benedikt kann sich nie kurz fassen. Es hat geholfen.", "die Predigt")],
    "landwuest": [("Bäuerin Rosalie", W, "Butter in Not", "suche", "Mein Butterfass ist den Hang hinuntergerollt, bis nach {ziel}. Es war voll!", "Durch das Rollen ist sie fertig geworden. So buttern wir jetzt immer.", "das Butterfass"),
                  ("Altbauer Gotthold", M, "Schöne Aussicht", "gang", "Von hier oben sah ich Rauch über {ziel}. Frag bitte, ob alle wohlauf sind.", "Rauch? Das war das Festessen. Sag Gotthold, es war nur der Braten.", "Gottholds Sorge"),
                  ("Magd Notburga", W, "Vogelscheuchen, die laufen", "jagd", "Bei {ziel} stehen neue Vogelscheuchen. Gestern standen sie weiter links.", "Keine mehr? Doch, die eine. Ach, die ist von uns.", "")],
    "badelster": [("Quellwärterin Ottilie", W, "Der silberne Becher", "suche", "Aus dem Becher der Quelle trank noch jeder Gast. Nun liegt er bei {ziel}.", "Spülen wir ihn lieber zweimal. So. Zum Wohl!", "der Becher"),
                  ("Bader Eustachius", M, "Heilende Wasser", "gang", "Dieser Krug hilft gegen alles, außer gegen Zombies. In {ziel} wartet ein lahmes Knie.", "Es zwickt schon weniger. Oder ich habe es vergessen, das hilft auch.", "der Wasserkrug"),
                  ("Badegast Leonhard", M, "Störung der Kur", "jagd", "Ich suche hier Ruhe! Und bei {ziel} wird gestöhnt. Nicht vor Wohlbehagen.", "Endlich nur noch das Plätschern. Ich bleibe noch eine Woche.", "")],
    "aschberg": [("Hüttenwirtin Resl", W, "Der Käse muss mit", "suche", "Ein Laib Bergkäse, so groß wie ein Schild! Er liegt noch bei {ziel}.", "Unversehrt. Nicht einmal die Untoten wollten ihn. Mehr für uns!", "der Käselaib"),
                 ("Senn Alois", M, "Spuren im Gras", "jagd", "Meine Kühe geben keine Milch mehr. Sie starren nur nach {ziel}.", "Zwei Eimer voll! Du bekommst den ersten Schluck.", ""),
                 ("Wetterfrau Irmel", W, "Es zieht etwas auf", "gang", "Mein Knie sagt: Sturm. Warne {ziel}, sie sollen das Heu hereinholen.", "Irmels Knie irrt sich nie. Alle Mann ans Heu!", "die Warnung")],
}
VILLAGES = [
    ("suche", W, "Der verlorene Kochtopf", "Ohne Topf keine Suppe, ohne Suppe kein Frieden im Haus. Er liegt noch bei {ziel}.", "Eine Beule mehr, aber dicht. Heute gibt es Klöße!", "der Kochtopf"),
    ("jagd", M, "Ruhe auf dem Feld", "Bei {ziel} treiben sie sich herum. So kann hier keiner pflügen.", "Dann spanne ich gleich an. Hab Dank!", ""),
    ("gang", W, "Post für die Schwester", "Meine Schwester lebt in {ziel}. Bringst du ihr diesen Brief?", "Von zu Hause! Alle gesund? Alle gesund. Danke, danke.", "der Brief"),
    ("suche", M, "Die gute Axt", "Ich habe meine Axt nach ihnen geworfen. Und getroffen. Leider steckt sie jetzt bei {ziel}.", "Da ist sie ja. Nächstes Mal werfe ich etwas Billigeres.", "die Axt"),
    ("jagd", W, "Die Kinder dürfen nicht hinaus", "Solange das Rudel bei {ziel} steht, bleiben die Kinder im Haus. Alle neun. Bitte beeil dich.", "Raus mit euch! Oh, diese Ruhe.", ""),
    ("gang", M, "Saatgut", "Wir haben zu viel Saat, in {ziel} haben sie keine. Nimm den Beutel mit.", "Das reicht für zwei Äcker. {ort} hat etwas gut bei uns!", "das Saatgut"),
    ("suche", W, "Großmutters Kette", "Nur Glasperlen, aber von Großmutter. Ich verlor sie auf der Flucht bei {ziel}.", "Jede Perle ist noch da. Ich weiß gar nicht, was ich sagen soll.", "die Perlenkette"),
    ("jagd", M, "Wegelagerer ohne Puls", "Räuber sind schlimm genug. Aber die bei {ziel} nehmen nicht einmal Geld.", "Freie Straße! Ich lade gleich den Wagen.", ""),
    ("gang", W, "Medizin", "In {ziel} liegt jemand im Fieber. Dieser Sud hilft, wenn er bald ankommt.", "Er trinkt schon. Du kamst keine Stunde zu früh.", "der Kräutersud"),
    ("suche", M, "Das Hufeisen", "Seit mein Hufeisen fehlt, geht alles schief. Es muss bei {ziel} liegen.", "Über die Tür damit. Autsch! Gut, das war das letzte Pech.", "das Hufeisen"),
    ("jagd", W, "Sie zertreten den Kohl", "Drei Reihen Kohl haben sie platt getreten und sind weiter nach {ziel}. Das bekommen sie zurück!", "Gerechtigkeit für den Kohl.", ""),
    ("gang", M, "Ein Fass Bier", "Der Wirt in {ziel} schuldet mir ein Fass. Gib ihm den Zettel, er weiß dann schon.", "Ach je, der Zettel. Gut, er bekommt sein Fass.", "der Schuldschein"),
    ("suche", W, "Die Puppe", "Meine Kleine weint um ihre Puppe. Bei {ziel} haben wir sie zuletzt gesehen.", "Schau, wer wieder da ist! Jetzt lacht sie.", "die Puppe"),
    ("jagd", M, "Nächtlicher Lärm", "Jede Nacht dieses Schlurfen von {ziel} her. Der Hund schläft schon unterm Bett.", "Hörst du? Der Hund schnarcht. Herrlich.", ""),
]
MILLS = [
    ("suche", M, "Der Mühlstein steht still", "Ohne den eisernen Keil dreht sich nur das Rad. Er fiel bei {ziel} vom Karren.", "Passt! Hörst du, wie es rumpelt? So klingt Brot.", "der Eisenkeil"),
    ("gang", M, "Mehl für die Nachbarn", "In {ziel} ist die Kammer leer. Nimm einen Sack mit, er ist nicht schwer. Nun ja, für dich.", "Mehl! Heute Abend riecht das ganze Dorf nach Brot.", "der Mehlsack"),
    ("jagd", M, "Etwas im Mühlgraben", "Von {ziel} her waten sie durchs Wasser. Wenn einer ins Rad gerät, steht die Mühle.", "Das Wasser ist klar, das Rad läuft. Setz dich einen Moment, das Rauschen tut gut.", ""),
]
WOMEN = "Agnes Anna Berta Brigitta Dorothea Elsbeth Eva Gertrud Grete Hedwig Helene Hilda Johanna Katharina Kreszenz Lene Liesl Luise Margarete Martha Mathilda Ottilia Paula Regina Rosa Sophie Thekla Ursula Veronika Wilhelmine".split()
MEN = "Adam Albrecht Andres Arnold Bartel Burkhard Clemens Dietrich Eberhard Endres Erhard Ewald Franz Georg Gottfried Heiner Hinz Jakob Jörg Kaspar Konrad Kurt Lenz Ludolf Martin Melchior Michel Nickel Paul Peter Seifert Simon Stoffel Urban Valentin Wilhelm Wolf".split()
WORK = {W: ["Bäuerin", "Magd", "Witwe", "Spinnerin", "Wirtin", "Näherin"], M: ["Bauer", "Knecht", "Hirte", "Köhler", "Schmied", "Imker", "Wagner"]}


def main():
    land = json.loads((ROOT / "assets/land.json").read_text(encoding="utf-8"))
    size = land["size"]
    section = lambda p: (p["x"] // size, p["z"] // size)
    stops, spots = [s for s in land["stops"] if "way" not in s], land["spots"]
    villages = [s for s in stops if "mill" not in s]
    away = lambda a, b: math.dist((a["x"], a["z"]), (b["x"], b["z"]))
    used, tasks = set(), []

    def add(stop, number, kind, who, woman, title, ask, thanks, thing, better):
        """Sucht das nächste freie Ziel, die besseren Aufträge führen etwas weiter."""
        if kind == "gang":
            options = sorted((s for s in villages if s is not stop and 150 < away(s, stop)), key=lambda s: away(s, stop))
            free = [s for s in options if s["id"] not in used] or options
            target = free[0]
            used.add(target["id"])
            near = target["name"]
        else:
            options = sorted((s for s in spots if s["id"].startswith("rudel") and s["id"] not in used), key=lambda s: away(s, stop))
            target = options[min(better, len(options) - 1)]
            used.add(target["id"])
            near = min((v for v in villages if v is not stop), key=lambda v: away(v, target))["name"]
        way = away(target, stop)
        fill = lambda text: text.replace("{ziel}", near).replace("{ort}", stop["name"])
        tasks.append({"id": f"{stop['id']}-{number}", "stop": stop["id"], "who": who, "woman": woman, "title": title, "kind": kind, "target": target["id"], "near": near, "thing": thing,
                      "ask": fill(ask), "thanks": fill(thanks), "gold": int(round((18 + way / 14) * (1.5 if better else 1) / 5) * 5), "xp": int(20 + way / 12) * (2 if better else 1), "gear": better})

    for place, own in PLACES.items():
        stop = next(s for s in stops if s.get("place") == place)
        for n, (who, woman, title, kind, ask, thanks, thing) in enumerate(own):
            add(stop, n + 1, kind, who, woman, title, ask, thanks, thing, int(n == 2))
    count = {W: 0, M: 0}
    rest = [s for s in stops if "place" not in s]
    last = -1
    for n, stop in enumerate(rest):
        pool = MILLS if "mill" in stop else VILLAGES
        pick = (n * 5 + 3) % len(pool)
        pick = (pick + 1) % len(pool) if pick == last else pick
        last = pick
        kind, woman, title, ask, thanks, thing = pool[pick]
        names, works = (WOMEN if woman else MEN), WORK[woman]
        i = count[woman]
        count[woman] += 1
        who = ("Müller" if "mill" in stop else works[i % len(works)]) + " " + names[(i * 7) % len(names)]
        add(stop, 1, kind, who, woman, title, ask, thanks, thing, 0)
    for t in tasks:
        assert len(t["ask"]) <= 170 and len(t["thanks"]) <= 170, t
    text = json.dumps({"formatVersion": 1, "tasks": tasks}, ensure_ascii=False, separators=(",", ":")).replace('{"id"', '\n{"id"')
    (ROOT / "assets/auftraege.json").write_text(text + "\n", encoding="utf-8")
    print(len(tasks), "Aufträge:", {k: sum(t["kind"] == k for t in tasks) for k in ("jagd", "suche", "gang")}, len(PLACES), "große Orte,", sum("mill" in s for s in rest), "Mühlen")


if __name__ == "__main__":
    main()
