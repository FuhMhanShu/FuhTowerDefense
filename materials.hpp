// Relief statt Dreiecke: Jede Farbe der Modelle steht für ein Material. Die Engine legt darüber im Bild „high“
// Texturen mit Parallax und Normal Map (ModelMesh::materials). Neue Modelle nehmen am besten diese Farben;
// Maserung, Fugen, Halme und Dellen gehören nicht ins Mesh.
#pragma once

#include <fuhgame/project/model_mesh.hpp>

#include <string>
#include <vector>

namespace towerdefense {

inline std::vector<fuhgame::project::ModelMaterial> materials(const std::string& model) {
    // Was leuchtet, fliegt oder zerplatzt, bleibt glatt.
    for (const char* part : {"-shot", "-hit", "-blast", "oil-fire", "hail-arrow", "valkyrie", "frost-wave", "bonus-", "roller-", "hail-piece"})
        if (model.find(part) != std::string::npos && model != "catapult-shot") return {};
    const auto is = [&](std::initializer_list<const char*> names) {
        for (const char* name : names)
            if (model.compare(0, std::string(name).size(), name) == 0) return true;
        return false;
    };
    const fuhgame::project::ModelMaterial flame{{1.f, .78f, .15f}, "glow"}, gem{{.95f, .06f, .04f}, "glow"}, lime{{.96f, .91f, .78f}, "plain"};
    // NPC-Paletten entsprechen den tatsächlichen Farben der Ruhepose. Die Engine wählt
    // das Relief nach Farbe, deshalb brauchen verwandte, aber unterschiedliche Stoffe,
    // Haut, Metall und Augen eigene Anker. Keine zusätzliche Geometrie oder Material-Draw-Calls.
    if (is({"archer", "sniper"}))
        return {{{.18f, .30f, .16f}, "cloth"}, {{.55f, .10f, .08f}, "cloth"}, {{.10f, .16f, .34f}, "cloth"},
                {{.14f, .20f, .32f}, "cloth"}, {{.72f, .52f, .38f}, "skin"}, {{.16f, .10f, .06f}, "leather"},
                {{.30f, .18f, .09f}, "timber"}, {{.22f, .23f, .26f}, "iron"}, {{.80f, .60f, .18f}, "brass"},
                {{.30f, .29f, .30f}, "iron"}, {{.05f, .04f, .04f}, "plain"}};
    if (is({"villager"}))
        return {{{.78f, .58f, .44f}, "skin"}, {{.40f, .27f, .17f}, "cloth"}, {{.24f, .38f, .58f}, "cloth"},
                {{.90f, .87f, .78f}, "cloth"}, {{.50f, .40f, .24f}, "cloth"}, {{.86f, .70f, .34f}, "thatch"},
                {{.45f, .30f, .16f}, "fur"}, {{.30f, .17f, .10f}, "leather"}, {{.12f, .09f, .08f}, "plain"},
                {{.95f, .90f, .80f}, "plain"}, {{.03f, .025f, .02f}, "plain"}, {{.46f, .24f, .18f}, "plain"}, {{.80f, .74f, .56f}, "cloth"}, {{.13f, .24f, .38f}, "cloth"}, {{.24f, .14f, .08f}, "leather"}, {{.80f, .60f, .18f}, "brass"}};
    if (is({"zombie", "thrower", "runner", "tank", "king", "crawler", "plague", "knight", "crypt-lord", "digger", "hound", "ram", "hunter", "prince", "giant", "torchbearer"}))
    {
        std::vector<fuhgame::project::ModelMaterial> all{{{.43f, .55f, .32f}, "skin"}, {{.26f, .33f, .18f}, "skin"}, {{.78f, .58f, .44f}, "skin"}, {{.36f, .21f, .12f}, "cloth"}, {{.13f, .16f, .23f}, "cloth"},
                {{.50f, .40f, .24f}, "cloth"}, {{.27f, .06f, .12f}, "cloth"}, {{.36f, .10f, .13f}, "iron"}, {{.72f, .74f, .78f}, "iron"}, {{.24f, .25f, .28f}, "iron"}, {{.62f, .65f, .70f}, "iron"}, {{.86f, .70f, .34f}, "thatch"},
                {{.40f, .27f, .17f}, "cloth"}, {{.80f, .74f, .56f}, "cloth"}, {{.24f, .38f, .58f}, "cloth"}, {{.90f, .87f, .78f}, "cloth"}, {{.72f, .16f, .12f}, "cloth"},
                {{.88f, .68f, .20f}, "cloth"}, {{.18f, .40f, .72f}, "cloth"}, {{.30f, .17f, .10f}, "timber"}, {{.66f, .68f, .34f}, "skin"}, {{.56f, .62f, .52f}, "skin"}, {{1.f, .62f, .08f}, "glow"}, {{.50f, 1.f, .20f}, "glow"}, gem, {{.52f, .60f, .55f}, "skin"}, {{.44f, .36f, .24f}, "cloth"},
                {{.24f, .22f, .26f}, "cloth"}, {{.10f, .09f, .09f}, "cloth"}, {{.27f, .33f, .16f}, "leaves"}, {{.36f, .27f, .19f}, "skin"}, {{.27f, .22f, .18f}, "skin"}, {{.80f, .73f, .55f}, "plain"}, {{.36f, .04f, .04f}, "plain"},
                {{.11f, .11f, .15f}, "skin"}, {{.17f, .17f, .23f}, "skin"}, {{.45f, .95f, 1.f}, "glow"}, {{.13f, .22f, .16f}, "cloth"}, {{.52f, .50f, .46f}, "rock"}, {{.40f, .39f, .37f}, "rock"}, {{.93f, .87f, .70f}, "plain"}};
        // Zusätzliche Farben aus zombie.hpp, horde.hpp, undead.hpp, nachtvolk.hpp und sagen.hpp.
        // Besonders die Augen, Zähne, Knochen und die Ausrüstung dürfen nicht wie Stoff aussehen.
        const std::vector<fuhgame::project::ModelMaterial> details{
            {{.36f, .46f, .27f}, "skin"}, {{.48f, .53f, .44f}, "skin"}, {{.56f, .57f, .28f}, "skin"},
            {{.44f, .50f, .46f}, "skin"}, {{.44f, .52f, .56f}, "skin"}, {{.22f, .17f, .13f}, "skin"},
            {{.20f, .24f, .30f}, "cloth"}, {{.30f, .30f, .20f}, "cloth"}, {{.22f, .15f, .10f}, "cloth"},
            {{.34f, .40f, .36f}, "cloth"}, {{.26f, .10f, .14f}, "cloth"}, {{.30f, .24f, .20f}, "cloth"},
            {{.17f, .12f, .09f}, "cloth"}, {{.192f, .176f, .208f}, "cloth"}, {{.13f, .09f, .13f}, "cloth"},
            {{.10f, .07f, .05f}, "plain"}, {{.08f, .06f, .04f}, "plain"}, {{.20f, .03f, 0.f}, "plain"},
            {{.78f, .70f, .45f}, "plain"}, {{.55f, .47f, .25f}, "iron"}, {{.80f, .60f, .18f}, "iron"},
            {{.45f, .43f, .40f}, "rock"}, {{.36f, .21f, .09f}, "timber"}, {{.42f, .26f, .13f}, "timber"},
            {{.30f, .26f, .20f}, "soil"}};
        all.insert(all.end(), details.begin(), details.end());
        for (auto& part : all) part.material = part.material == "skin" ? "decay" : part.material == "cloth" ? "rags" : part.material;
        // Fell, Stein und Holz behalten ihre eigene Oberfläche, statt wie Menschenhaut zu wirken.
        for (auto& part : all) {
            if (is({"hound"}) && part.color[0] == .27f && part.color[1] == .22f && part.color[2] == .18f) part.material = "fur";
            if (is({"giant"}) && part.material == "decay") part.material = "rock";
            if (part.color[0] == .80f && part.color[1] == .60f && part.color[2] == .18f) part.material = "brass";
            if (is({"hunter", "prince"}) && part.color[0] == .27f && part.color[1] == .22f && part.color[2] == .18f) part.material = "fur";
        }
        return all;
    }
    if (is({"fiddler", "drummer", "tubist", "maestro"})) { // Totenkapelle (band.hpp): Stoff und Haut wie Zombies, Lack und Messing glatt, Noten leuchten
        auto all = materials("zombie");
        for (const auto& [colour, name] : {std::pair<std::initializer_list<float>, const char*>{{.72f, .30f, .08f}, "plain"}, {{.504f, .21f, .056f}, "plain"}, {{.07f, .05f, .05f}, "plain"}, {{.88f, .84f, .74f}, "plain"},
                                           {{.95f, .70f, .20f}, "plain"}, {{.55f, .34f, .08f}, "plain"}, {{.92f, .90f, .84f}, "plain"}, {{.12f, .20f, .48f}, "rags"}, {{.16f, .36f, .20f}, "rags"},
                                           {{.78f, .13f, .10f}, "rags"}, {{.09f, .09f, .12f}, "rags"}, {{.45f, .95f, 1.f}, "glow"}, {{1.f, .45f, .25f}, "glow"}, {{1.f, .84f, .30f}, "glow"}})
            all.push_back({{colour.begin()[0], colour.begin()[1], colour.begin()[2]}, name});
        return all;
    }
    if (is({"riesengeige", "musikpavillon"}))
        return {{{.50f, .47f, .43f}, "masonry"}, {{.60f, .57f, .52f}, "rock"}, {{.42f, .26f, .13f}, "planks"}, {{.72f, .30f, .08f}, "timber"}, {{.504f, .21f, .056f}, "timber"}, {{.07f, .05f, .05f}, "plain"},
                {{.88f, .84f, .74f}, "plain"}, {{.95f, .70f, .20f}, "plain"}, {{.80f, .16f, .12f}, "cloth"}, {{.93f, .87f, .70f}, "cloth"}};
    if (is({"dorflinde", "brunnenhaus", "berghuette"}))
        return {{{.52f, .50f, .46f}, "rock"}, {{.40f, .39f, .37f}, "rock"}, {{.36f, .62f, .16f}, "leaves"}, {{.42f, .26f, .13f}, "timber"}, {{.336f, .208f, .104f}, "planks"}, {{.86f, .70f, .34f}, "timber"}, {{.45f, .95f, 1.f}, "glow"}, flame};
    if (is({"water-mill", "mill-wheel"})) // Bretter, behauene Balken, Wackersteine, Stroh; Gischt und Mehlsäcke
        return {{{.52f, .36f, .22f}, "planks"}, {{.33f, .19f, .10f}, "timber"}, {{.50f, .48f, .44f}, "rock"}, {{.36f, .46f, .20f}, "leaves"}, {{.66f, .54f, .33f}, "thatch"}, {{.48f, .37f, .21f}, "thatch"},
                {{.97f, .96f, .92f}, "cloth"}, {{.90f, .96f, 1.f}, "plain"}, {{.22f, .23f, .26f}, "iron"}, {{.06f, .045f, .035f}, "plain"}, {{.20f, .30f, .40f}, "plain"}, {{.22f, .52f, .26f}, "planks"}, {{.88f, .72f, .34f}, "cloth"}, flame};
    if (is({"blumenwiese"})) return {};
    if (is({"drei-kreuze", "topasfelsen", "hoher-stein"}))
        return {{{.52f, .50f, .46f}, "rock"}, {{.40f, .39f, .37f}, "rock"}, {{.27f, .33f, .16f}, "leaves"}, {{.42f, .26f, .13f}, "timber"}, {{.336f, .208f, .104f}, "planks"}, {{1.f, .62f, .08f}, "glow"}, flame};
    if (is({"siege"})) { // Holz und Seile wie das Katapult, die Mannschaft wie Zombies
        auto all = materials("zombie");
        for (auto& more : materials("catapult")) all.push_back(more);
        return all;
    }
    if (is({"hero", "gear-"})) // Wilma (wilma.hpp): Falten und Nähte sind modelliert, grobes Gewebe würde sie verdecken. Runen und Uhr leuchten
        return {{{.47f, .52f, .56f}, "cloth"}, {{.30f, .14f, .42f}, "plain"}, {{.80f, .10f, .10f}, "plain"}, {{.20f, .56f, .16f}, "plain"}, {{.35f, .95f, .85f}, "glow"}, {{1.f, .62f, .08f}, "glow"}, {{.13f, .33f, .66f}, "plain"}, {{.08f, .21f, .46f}, "plain"}, {{.66f, .10f, .10f}, "plain"}, {{.40f, .05f, .07f}, "plain"},
                {{.42f, .23f, .11f}, "plain"}, {{.24f, .13f, .07f}, "plain"}, {{.60f, .37f, .19f}, "plain"}, {{.23f, .19f, .20f}, "plain"}, {{.93f, .70f, .57f}, "plain"}, {{.80f, .30f, .29f}, "plain"},
                {{1.f, .66f, .30f}, "plain"}, {{.88f, .44f, .15f}, "plain"}, {{.58f, .23f, .07f}, "plain"}, {{.92f, .70f, .22f}, "plain"}, {{.95f, .96f, .98f}, "plain"}, {{.60f, .67f, .78f}, "plain"},
                {{.80f, .76f, .69f}, "plain"}, {{.60f, .54f, .47f}, "plain"}, {{.72f, .75f, .80f}, "plain"}, {{.96f, .93f, .84f}, "plain"}};
    // Farbregeln gelten pro Tierfamilie: weisse Wolle ist kein weisses Federkleid.
    if (is({"cow", "sheep", "deer", "stag", "dog", "chickens"})) {
        const std::string coat = is({"sheep"}) ? "wool" : is({"chickens"}) ? "feathers" : "fur";
        std::vector<fuhgame::project::ModelMaterial> parts{
            {{.96f, .93f, .84f}, coat}, {{.97f, .96f, .92f}, coat}, {{.50f, .30f, .18f}, coat},
            {{.62f, .42f, .27f}, coat}, {{.13f, .10f, .09f}, coat}, {{.20f, .15f, .12f}, is({"sheep"}) ? "skin" : coat},
            {{.58f, .36f, .19f}, coat}, {{.86f, .76f, .60f}, coat}, {{.46f, .30f, .17f}, coat},
            {{.88f, .80f, .66f}, coat}, {{.72f, .24f, .08f}, coat}, {{.62f, .38f, .18f}, coat},
            {{.30f, .20f, .15f}, coat}, {{.08f, .28f, .20f}, coat}, {{.90f, .84f, .68f}, "horn"},
            {{.62f, .50f, .34f}, "horn"}, {{.95f, .66f, .60f}, "skin"}, {{.93f, .68f, .62f}, "skin"},
            {{.82f, .16f, .10f}, "skin"}, {{.98f, .70f, .14f}, "horn"}, {{.03f, .025f, .02f}, "plain"},
            {{.95f, .90f, .80f}, "plain"}, {{.13f, .10f, .08f}, "horn"}, {{.20f, .18f, .16f}, "horn"},
            {{.2852f, .186f, .1054f}, coat}};
        return parts;
    }
    if (is({"siedlung-"})) // Kleinteile an den Häusern; Putz und Ziegel sind eigene Texturen
        return {{{.44f, .15f, .09f}, "masonry"}, {{.46f, .44f, .41f}, "rock"}, {{.66f, .45f, .27f}, "planks"}, {{.36f, .21f, .09f}, "planks"}, {{.36f, .62f, .16f}, "leaves"}, {{1.f, .78f, .15f}, "glow"},
                {{.30f, .30f, .30f}, "plain"}, {{.40f, .40f, .40f}, "plain"}, {{.50f, .50f, .50f}, "plain"}, {{.20f, .21f, .24f}, "plain"}, {{.95f, .95f, .93f}, "plain"}, {{.62f, .65f, .70f}, "plain"}};
    if (is({"cave-light"})) return {{{1.f, .45f, .10f}, "glow"}, {{1.f, .84f, .30f}, "glow"}};
    if (is({"dragon"})) // Schuppen, Horn und ledrige Flügelhaut; Augen und Feuer leuchten
        return {{{.52f, .17f, .09f}, "scales"}, {{.30f, .09f, .07f}, "scales"}, {{.80f, .60f, .30f}, "scales"}, {{.62f, .26f, .12f}, "leather"}, {{.533f, .224f, .103f}, "leather"}, {{.23f, .42f, .33f}, "horn"}, {{.86f, .80f, .64f}, "horn"},
                {{.36f, .05f, .05f}, "plain"}, {{1.f, .62f, .08f}, "glow"}, {{1.f, .45f, .10f}, "glow"}, {{1.f, .84f, .30f}, "glow"}, {{.50f, .27f, .14f}, "rock"}, {{.40f, .216f, .112f}, "rock"}, {{.30f, .56f, .46f}, "rock"},
                {{.66f, .69f, .72f}, "iron"}, {{.88f, .68f, .20f}, "brass"}, {{.80f, .76f, .62f}, "plain"}, {{.36f, .21f, .09f}, "planks"}, {{.24f, .25f, .28f}, "iron"}, {{.02f, .02f, .025f}, "plain"}};
    if (is({"riss", "crypt-light"})) return {{{.72f, 1.f, .45f}, "glow"}, {{.35f, .95f, .22f}, "glow"}, {{.50f, 1.f, .20f}, "glow"}, {{.80f, 1.f, .62f}, "glow"}, {{.55f, .20f, .72f}, "glow"}, {{.34f, .10f, .48f}, "glow"}, {{.16f, .04f, .26f}, "glow"}, {{.17f, .16f, .18f}, "rock"}};
    if (is({"plopp", "sternchen", "erdpuff"})) return {{{1.f, .97f, .86f}, "glow"}, {{1.f, .78f, .15f}, "glow"}, {{.42f, .32f, .22f}, "plain"}};
    if (is({"zeiger"})) return {{{.50f, 1.f, .20f}, "glow"}, {{1.f, .78f, .15f}, "glow"}, {{.34f, .10f, .48f}, "glow"}};
    if (is({"auto-", "wohnmobil", "pool", "trampolin", "tonnen", "briefkasten", "waescheleine", "strassenlaterne"})) // Lack und Kunststoff bleiben glatt
        return {{{1.f, .78f, .15f}, "glow"}, {{.66f, .45f, .27f}, "planks"}, {{.62f, .52f, .10f}, "plain"}, {{.95f, .93f, .86f}, "plain"}, {{.95f, .95f, .93f}, "plain"}, {{.62f, .65f, .70f}, "plain"}};
    if (is({"hecke", "fichte", "laubbaum"}))
        return {{{.36f, .62f, .16f}, "leaves"}, {{.22f, .40f, .12f}, "leaves"}, {{.13f, .27f, .13f}, "leaves"}, {{.33f, .21f, .11f}, "bark"}};
    if (is({"planwagen", "kobelwagen"})) // Leinen, Bretter, Lack und Gold; Laternen leuchten
        return {{{.86f, .80f, .66f}, "cloth"}, {{.55f, .36f, .24f}, "cloth"}, {{.40f, .46f, .52f}, "cloth"}, {{.66f, .45f, .27f}, "planks"}, {{.33f, .19f, .10f}, "timber"}, {{.30f, .16f, .08f}, "timber"}, {{.36f, .21f, .12f}, "timber"},
                {{.22f, .23f, .26f}, "iron"}, {{.62f, .13f, .10f}, "planks"}, {{.20f, .30f, .52f}, "planks"}, {{.86f, .64f, .20f}, "iron"}, {{.62f, .52f, .33f}, "cloth"}, {{.06f, .045f, .035f}, "plain"}, flame};
    if (is({"horse"})) return {{{.46f, .27f, .15f}, "fur"}, {{.253f, .149f, .083f}, "fur"}, {{.70f, .69f, .66f}, "fur"}, {{.385f, .38f, .363f}, "fur"}, {{.24f, .16f, .11f}, "fur"}, {{.12f, .09f, .07f}, "fur"}, {{.70f, .62f, .46f}, "fur"},
                               {{.36f, .35f, .34f}, "fur"}, {{.36f, .21f, .12f}, "leather"}, {{.86f, .64f, .20f}, "brass"}, {{.13f, .10f, .08f}, "horn"}, {{.03f, .025f, .02f}, "plain"}, {{.95f, .90f, .80f}, "plain"}};
    if (is({"garden"})) // Flechtwerk, Erde, Stroh; Früchte und Blüten bleiben glatt
        return {{{.33f, .21f, .11f}, "bark"}, {{.45f, .30f, .16f}, "bark"}, {{.33f, .19f, .10f}, "timber"}, {{.66f, .45f, .27f}, "planks"}, {{.27f, .16f, .09f}, "soil"}, {{.64f, .61f, .56f}, "rock"}, {{.66f, .54f, .33f}, "thatch"},
                {{.22f, .23f, .26f}, "iron"}, {{.36f, .62f, .16f}, "leaves"}, {{.40f, .60f, .34f}, "leaves"}, {{.46f, .24f, .44f}, "leaves"}, {{.92f, .46f, .10f}, "plain"}, {{.98f, .74f, .16f}, "plain"}, {{.82f, .16f, .10f}, "plain"},
                {{.50f, .32f, .70f}, "plain"}, {{.92f, .52f, .60f}, "plain"}, {{.20f, .30f, .40f}, "plain"}, {{.06f, .045f, .035f}, "plain"}};
    if (is({"hedge", "apple-tree", "blossom-tree"}))
        return {{{.66f, .45f, .27f}, "timber"}, {{.64f, .61f, .56f}, "rock"}, {{.92f, .70f, .16f}, "plain"}, {{.36f, .62f, .16f}, "leaves"}, {{.22f, .40f, .12f}, "leaves"}, {{.96f, .78f, .84f}, "leaves"}, {{.98f, .94f, .92f}, "leaves"}, {{.33f, .21f, .11f}, "bark"}, {{.45f, .42f, .38f}, "rock"}, {{.82f, .16f, .10f}, "plain"}};
    std::vector<fuhgame::project::ModelMaterial> result{
        {{.33f, .21f, .11f}, "bark"}, {{.36f, .21f, .09f}, "planks"}, {{.45f, .30f, .16f}, "planks"}, {{.66f, .45f, .27f}, "planks"}, {{.30f, .17f, .10f}, "timber"},
        {{.72f, .54f, .32f}, "timber"}, {{.66f, .54f, .33f}, "thatch"}, {{.48f, .37f, .21f}, "thatch"}, {{.88f, .72f, .34f}, "hay"}, {{.62f, .52f, .33f}, "cloth"},
        {{.24f, .25f, .28f}, "iron"}, {{.46f, .44f, .41f}, "rock"}, {{.64f, .61f, .56f}, "rock"}, {{.24f, .30f, .16f}, "leaves"}, {{.36f, .62f, .16f}, "leaves"},
        {{.25f, .17f, .10f}, "soil"}, {{.44f, .15f, .09f}, "masonry"}, {{.18f, .40f, .72f}, "planks"}, {{.22f, .52f, .26f}, "planks"}, {{.62f, .07f, .06f}, "thatch"}, {{.75f, .58f, .18f}, "iron"}, {{.50f, 1.f, .20f}, "glow"}, {{.95f, .62f, .12f}, "glow"}, {{.95f, .30f, .03f}, "glow"}, {{.80f, .12f, .02f}, "glow"}, flame, gem, lime};
    if (is({"build-site", "tower-footing", "boulder", "stone-wall", "catapult-shot", "wall-site"})) result[11].material = "masonry";
    if (is({"boulder-stone", "catapult-shot"})) result[11].material = "rock";
    if (is({"barrel", "chest", "gate", "iron-gate"})) result[4].material = "planks";
    if (is({"palisade", "beam", "fence"})) result[2].material = result[1].material = "bark";
    return result;
}

} // namespace towerdefense
