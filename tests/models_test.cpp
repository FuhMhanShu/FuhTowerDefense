#include <fuhglgraphics/procedural/detail_materials.hpp>
// Modelle: vorhanden, animiert und innerhalb des Dreiecksbudgets.
#include "../balance.hpp"
#include "../models.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>
#include <string>
#include <tuple>
#include <utility>

namespace {
bool check(const char* name, const std::vector<fuhgl::render::MeshData>& frames, std::size_t budget, std::size_t least = 100) {
    const auto triangles = frames[0].indices.size() / 3;
    std::cout << name << ": " << triangles << " Dreiecke, " << frames.size() << " Bilder\n";
    const bool moving = frames.size() == 1 || frames[0].vertices != frames[1].vertices;
    const bool fine = triangles > least && triangles <= budget && moving;
    if (!fine) std::cerr << name << ": außerhalb von " << least << " bis " << budget << " Dreiecken oder ohne Bewegung\n";
    return fine;
}
} // namespace

int main() {
    std::string error;
    if (!towerdefense::loadBalance("balance.json", error)) { std::cerr << error << '\n'; return 1; }
    bool ok = check("zombie", towerdefense::zombie::walkFrames(4, towerdefense::zombie::voxel), 4500);
    // Details der NPCs: Farbe und Oberflächenart sind in allen Clips gleich; keine Wirkung auf Treffer-Effekte.
    const auto hasMaterial = [](const std::string& model, float r, float g, float b, const std::string& material) {
        const auto palette = towerdefense::materials(model);
        return std::any_of(palette.begin(), palette.end(), [&](const auto& entry) {
            return entry.color[0] == r && entry.color[1] == g && entry.color[2] == b && entry.material == material;
        });
    };
    for (const char* name : {"zombie", "zombie-farmer", "zombie-monk", "zombie-maid", "zombie-guard", "thrower",
                             "runner", "tank", "king", "crawler", "plague", "knight", "crypt-lord", "digger", "torchbearer",
                             "fiddler", "drummer", "tubist", "maestro", "hunter", "prince", "ram", "siege"}) {
        for (const char* clip : {"", "-death", "-attack"}) {
            const std::string model = std::string(name) + clip;
            ok &= hasMaterial(model, .36f, .46f, .27f, "decay");
            ok &= hasMaterial(model, .20f, .03f, 0.f, "plain");
            ok &= hasMaterial(model, .55f, .47f, .25f, "iron");
        }
    }
    ok &= hasMaterial("giant-attack", .52f, .50f, .46f, "rock");
    ok &= hasMaterial("archer", .18f, .30f, .16f, "cloth") && hasMaterial("sniper", .10f, .16f, .34f, "cloth");
    ok &= hasMaterial("villager-woman-walk", .78f, .58f, .44f, "skin");
    ok &= hasMaterial("villager-woman-walk", .13f, .24f, .38f, "cloth");
    ok &= hasMaterial("villager-walk", .80f, .60f, .18f, "brass");
    ok &= hasMaterial("cow-brown-walk", .20f, .18f, .16f, "horn");
    for (const char* model : {"cow", "cow-brown-walk", "sheep", "sheep-one-walk", "deer", "stag-walk", "dog-walk", "chickens", "horse-team"}) {
        ok &= hasMaterial(model, .03f, .025f, .02f, "plain") && hasMaterial(model, .95f, .90f, .80f, "plain");
    }
    // Jede Familie erhält ihre eigenen Oberflächen; die Animation nutzt dieselben Materialanker.
    for (const char* clip : {"", "-walk"}) {
        ok &= hasMaterial(std::string("sheep-one") + clip, .96f, .93f, .84f, "wool");
        ok &= hasMaterial(std::string("dog") + clip, .46f, .30f, .17f, "fur");
        ok &= hasMaterial(std::string("horse") + clip, .46f, .27f, .15f, "fur");
    }
    ok &= hasMaterial("chickens", .72f, .24f, .08f, "feathers");
    ok &= hasMaterial("archer", .16f, .10f, .06f, "leather");
    ok &= hasMaterial("dragon-attack", .52f, .17f, .09f, "scales");
    ok &= hasMaterial("dragon-death", .86f, .80f, .64f, "horn");
    ok &= towerdefense::materials("plague-hit").empty() && towerdefense::materials("archer-shot").empty();
    { // Das Auge bleibt auch auf der Gegen-/Seitenfläche richtig herum und benötigt exakt vier Dreiecke.
        for (const float side : {-1.f, 1.f}) {
            towerdefense::npcdetail::MeshBuilder detail;
            towerdefense::npcdetail::eye(detail, {side, 2.f, 3.f}, {0, 0, .02f}, {0, .01f, 0}, {side, 0, 0});
            const auto& mesh = detail.data;
            ok &= mesh.indices.size() == 12 && mesh.vertexCount() == 8;
            for (const auto index : mesh.indices) ok &= index < mesh.vertexCount();
            for (std::size_t v = 0; v < mesh.vertices.size(); v += fuhgl::render::MeshData::kFloatsPerVertex) {
                ok &= side * mesh.vertices[v + 3] > .99f;
                for (std::size_t k = 0; k < fuhgl::render::MeshData::kFloatsPerVertex; ++k) ok &= std::isfinite(mesh.vertices[v + k]);
            }
        }
    }
    // Maßstab: Die Turmtür (Oberkante 1,65 im Modell) muss einen Zombie durchlassen, die Palisade ihn überragen.
    const auto height = [](const fuhgl::render::MeshData& mesh) {
        float top = 0.f;
        for (std::size_t i = 1; i < mesh.vertices.size(); i += fuhgl::render::MeshData::kFloatsPerVertex) top = std::max(top, mesh.vertices[i]);
        return top;
    };
    const float person = height(towerdefense::zombie::walkFrames(1, .03f).front());
    if (1.65f * towerdefense::tower::scale < person || height(towerdefense::barriers::palisade()) < 1.4f * person) {
        std::cerr << "Maßstab passt nicht zum Zombie\n";
        ok = false;
    }
    // Hof: Haus, Scheune und Stall überragen einen Menschen deutlich, bleiben aber kleiner als ein Stadthaus; die Kuh ist kleiner als er.
    for (const auto& [name, low, high] : {std::tuple{"farmhouse", 3.5f, 5.f}, std::tuple{"barn", 4.f, 6.f}, std::tuple{"stable", 2.5f, 4.f},
                                          std::tuple{"cow", .6f, .95f}, std::tuple{"villager", .85f, 1.15f}, std::tuple{"villager-woman", .85f, 1.1f},
                                          std::tuple{"sheep-one", .4f, .7f}, std::tuple{"deer", .5f, .9f}, std::tuple{"dog", .3f, .6f}, std::tuple{"torch", .9f, 1.4f}, std::tuple{"lantern", 1.f, 1.4f}})
        for (const auto& model : towerdefense::gameModels())
            if (model.name == name && (height(model.frames[0]) < low * person || height(model.frames[0]) > high * person)) {
                std::cerr << "Maßstab passt nicht: " << name << '\n';
                ok = false;
            }
    ok &= check("turm", {towerdefense::tower::mesh().rest}, 1500);
    ok &= check("turm 2", {towerdefense::tower::mesh(1).rest}, 1500);
    ok &= check("turm 3", {towerdefense::tower::mesh(2).rest}, 1500);
    ok &= check("katapult", towerdefense::weapons::catapultFrames(3), 1200);
    ok &= check("magie", towerdefense::weapons::magicFrames(3), 2000);
    ok &= check("frost", towerdefense::weapons::frostFrames(3), 1500);
    for (const auto& small : {towerdefense::weapons::bolt(), towerdefense::weapons::boulder(), towerdefense::weapons::iceShard(),
                              towerdefense::weapons::boltHit(), towerdefense::weapons::magicOrb(), towerdefense::weapons::magicHit(), towerdefense::weapons::rockHit(2.6f), towerdefense::weapons::iceHit(1.8f),
                              std::vector{towerdefense::trapmodels::boulderStone(1.1f)}, towerdefense::trapmodels::blast(4.5f)}) {
        std::size_t most = 0;
        for (const auto& frame : small) most = std::max(most, frame.indices.size() / 3);
        std::cout << "geschoss/einschlag: " << most << " Dreiecke, " << small.size() << " Bilder\n";
        ok &= most > 50 && most < 6000;
    }
    ok &= check("schuetze", towerdefense::tower::shootFrames(4), 3000);
    ok &= check("kiste", towerdefense::props::chestFrames(), 900);
    ok &= check("basis", towerdefense::props::baseFrames(towerdefense::props::baseParts().rest, 3), 1200);
    ok &= check("sterben", towerdefense::zombie::dieFrames(3, .016f), 3000);
    ok &= check("angriff", towerdefense::zombie::attackFrames(3, .016f), 3000);
    ok &= check("werfer", towerdefense::horde_models::throwerWalk(3), 4500);
    ok &= check("wurf", towerdefense::horde_models::throwerThrow(6), 4500);
    ok &= check("koenig", towerdefense::horde_models::kingWalk(3), 7000);
    {   // Zombie-Katapult: fährt, wirft, bricht zusammen; der Zombie im Flug dreht sich um seine Mitte
        const auto crew = towerdefense::siege::crewBody();
        ok &= check("katapult faehrt", towerdefense::siege::walkFrames(crew, 3), 6500);
        ok &= check("katapult wirft", towerdefense::siege::throwFrames(crew, 6), 6500);
        ok &= check("katapult bricht", towerdefense::siege::dieFrames(crew, 3), 6500);
        for (const auto& mesh : towerdefense::siege::flyFrames(crew, 4))
            for (std::size_t v = 0; v + 10 < mesh.vertices.size(); v += 11) ok &= std::abs(mesh.vertices[v + 1]) < 1.6f && std::abs(mesh.vertices[v + 2]) < 1.6f;
    }
    {   // Ausrüstung: jeder Grundtyp hat ein Modell, passt an die Haltepunkte jeder Figur und bleibt sparsam
        const auto all = towerdefense::gameModels();
        const auto known = [&](const std::string& name) { return std::any_of(all.begin(), all.end(), [&](const auto& model) { return model.name == name; }); };
        for (const auto& figure : all) {
            const bool wearer = figure.name == "hero" || figure.name == "hero-idle" || figure.name == "hero-attack" || figure.name == "hero-death" || figure.name == "zombie" || figure.name == "zombie-monk-attack" || figure.name == "knight";
            if (figure.name.rfind("gear-", 0) == 0) {
                const auto triangles = figure.frames[0].indices.size() / 3;
                if (triangles < 20 || triangles > 5000 || figure.fit[0] <= 0.f) { std::cerr << "Ausrüstung: " << figure.name << ", " << triangles << " Dreiecke\n"; ok = false; }
            }
            if (!wearer) continue;
            bool whole = figure.sockets.size() == (figure.name.rfind("hero", 0) == 0 ? 12u : 11u); // Wilma hat dazu die Spitze der Waffe
            for (const auto& socket : figure.sockets) whole &= socket.frames.size() == figure.frames.size() && socket.size[1] > .05f;
            for (const auto& kind : towerdefense::gearKinds) whole &= !fuhgame::runtime::wornPieces({{std::string("gear-") + kind.id}}, figure.sockets, known).empty();
            if (!whole) { std::cerr << "Haltepunkte fehlen: " << figure.name << ", " << figure.sockets.size() << " Haltepunkte, Bilder " << figure.frames.size() << '\n';ok = false; }
        }
    }
    for (const auto& figure : towerdefense::held::models()) if (figure.name.rfind("gear-", 0) != 0) ok &= check(figure.name.c_str(), figure.frames, 32000, 50); // Wilma darf mehr: Es gibt sie nur einmal; Funken sind klein
    for (const float end : {-1.f, 1.f}) { // Schläuche (Haar, Ärmel, Riemen) zeigen nach außen, egal wie herum die Linie läuft
        towerdefense::wilma::Weaver w;
        w.tube(12, 4, [&](float t) { return fuhgl::math::Vec3{0, end * t, 0}; }, [](float) { return std::pair{.1f, .1f}; }, towerdefense::wilma::one({1, 1, 1}), towerdefense::wilma::rigid(0));
        const auto& v = w.model.mesh.vertices;
        for (std::size_t i = 0; i < v.size(); i += 11) ok &= v[i] * v[i + 3] + v[i + 2] * v[i + 5] >= -1e-4f;
    }
    // Kleider des Zombies und die drei Gegner aus undead.hpp: Gang, Sterben und Angriff, leicht und unterscheidbar.
    {
        const auto figures = towerdefense::undead::models();
        std::set<std::string> names;
        std::set<std::vector<float>> shapes; // die Eckpunkte, denn zwei Figuren dürfen zufällig gleich viele Dreiecke haben
        for (const auto& figure : figures) {
            names.insert(figure.name);
            if (figure.name.find("-hit") != std::string::npos) continue;
            ok &= check(figure.name.c_str(), figure.frames, 4000);
            if (figure.name.find("-death") == std::string::npos && figure.name.find("-attack") == std::string::npos)
            {
                std::vector<float> corners;
                const auto& all = figure.frames[0].vertices;
                for (std::size_t v = 0; v < all.size(); v += fuhgl::render::MeshData::kFloatsPerVertex) corners.insert(corners.end(), all.begin() + long(v), all.begin() + long(v) + 3);
                shapes.insert(std::move(corners));
            }
        }
        ok &= shapes.size() >= 7 && names.count("plague-hit") == 1;
        for (const auto& figure : towerdefense::nachtvolk::models()) {
            names.insert(figure.name);
            ok &= check(figure.name.c_str(), figure.frames, figure.name.rfind("ram", 0) == 0 ? 8000 : 4000);
        }
        for (const auto& figure : towerdefense::sagen::models()) { // jede nur einmal im Bild, darum darf sie feiner sein
            names.insert(figure.name);
            ok &= check(figure.name.c_str(), figure.frames, 9000);
        }
        for (const auto* type : {&towerdefense::hunterType, &towerdefense::giantType, &towerdefense::princeType, &towerdefense::houndType, &towerdefense::torchType, &towerdefense::diggerType, &towerdefense::ramType, &towerdefense::runnerType, &towerdefense::tankType})
            for (const char* part : {"", "-death", "-attack"})
                if (!names.count(std::string(type->id) + part)) std::cerr << "Modell fehlt: " << type->id << part << '\n', ok = false;
        for (const char* look : towerdefense::zombieLooks)
            for (const char* part : {"", "-death", "-attack"})
                if (std::string(look) != "zombie" && !names.count(std::string(look) + part)) {
                    std::cerr << "Modell fehlt: " << look << part << '\n';
                    ok = false;
                }
        std::set<std::string> worn; // schon in der ersten Nacht kommt jedes Kleid vor
        for (int i = 1; i <= towerdefense::waveSize(1); ++i) worn.insert(towerdefense::modelOf(towerdefense::zombieType, i));
        ok &= worn.size() == towerdefense::zombieLooks.size();
        ok &= towerdefense::plagueType.burstRadius > 0.f && towerdefense::plagueType.burstDamage > 0.f;
    }
    ok &= check("laterne", towerdefense::props::lanternFrames(3), 600);
    ok &= check("fackel", towerdefense::props::torchFrames(3), 400);
    ok &= check("bauplatz", {towerdefense::props::buildSite()}, 500);
    ok &= check("graeber", {towerdefense::props::graves()}, 2000);
    ok &= check("abschnitt", {towerdefense::barriers::site()}, 500);
    ok &= check("zaun", {towerdefense::barriers::fence()}, 500);
    ok &= check("palisade", {towerdefense::barriers::palisade()}, 2500);
    ok &= check("zaun kaputt", {towerdefense::barriers::fence(true)}, 500);
    ok &= check("palisade kaputt", {towerdefense::barriers::palisade(true)}, 2500);
    for (const bool iron : {false, true}) {
        ok &= check("tor", {towerdefense::barriers::gate(iron, false)}, 3000);
        ok &= check("tor offen", {towerdefense::barriers::gate(iron, true)}, 3000);
        ok &= check("tor kaputt", {towerdefense::barriers::gate(iron, false, true)}, 3000);
    }
    ok &= check("graben abgesteckt", {towerdefense::barriers::ditchSite()}, 800);
    ok &= check("rampe", {towerdefense::trapmodels::boulderSite()}, 800);
    ok &= check("rollstein", {towerdefense::trapmodels::boulderArmed(1.1f)}, 2000);
    ok &= check("balkenfalle", {towerdefense::trapmodels::beamArmed(towerdefense::trapKinds[2].radius)}, 2000);
    ok &= check("balken", {towerdefense::trapmodels::beamLog(towerdefense::trapKinds[2].radius)}, 1500);
    ok &= check("pfosten", {towerdefense::trapmodels::beamPost()}, 900);
    ok &= check("balken-baustelle", {towerdefense::trapmodels::beamSite(towerdefense::trapKinds[2].radius)}, 1200);
    ok &= check("fass", {towerdefense::trapmodels::barrelArmed()}, 800);
    ok &= check("fassplatz", {towerdefense::trapmodels::barrelSite()}, 1500);
    ok &= check("graben", {towerdefense::barriers::ditch()}, 2500);
    // Ferne Fassungen der Untoten: gleich viele Bilder, wenige Dreiecke, Füße am selben Boden, ungefähr gleich groß.
    {
        std::set<std::string> sparse;
        for (const auto& model : towerdefense::gameModels()) {
            if (model.distant.empty()) continue;
            sparse.insert(model.name);
            const auto count = [](const auto& mesh) { return mesh.indices.size() / 3; };
            const auto reach = [](const auto& mesh, std::size_t axis, float sign) {
                float most = -1e9f;
                for (std::size_t v = 0; v < mesh.vertexCount(); ++v) most = std::max(most, sign * mesh.vertices[v * fuhgl::render::MeshData::kFloatsPerVertex + axis]);
                return most;
            };
            bool fine = model.distant.size() == model.frames.size() && count(model.distant[0]) >= 80 && count(model.distant[0]) <= 620;
            for (std::size_t i = 0; fine && i < model.frames.size(); ++i)
                for (std::size_t axis = 0; axis < 3; ++axis)
                    for (const float sign : {1.f, -1.f}) fine = fine && std::abs(reach(model.distant[i], axis, sign) - reach(model.frames[i], axis, sign)) < .16f;
            if (model.name.find("transition") == std::string::npos) std::cout << "fern " << model.name << ": " << count(model.frames[0]) << " -> " << count(model.distant[0]) << " Dreiecke\n";
            if (!fine) std::cerr << model.name << ": ferne Fassung passt nicht\n";
            ok &= fine;
        }
        for (const char* name : {"zombie", "zombie-farmer", "zombie-monk", "zombie-maid", "zombie-guard", "thrower", "runner", "tank", "crawler", "plague", "knight", "digger", "torchbearer", "hound"})
            for (const char* clip : {"", "-death", "-attack"}) ok &= sparse.count(std::string(name) + clip) == 1;
    }
    // Mauerwerk: eigene Teile mit Texturkoordinaten, deutlich leichter als Fugen aus Dreiecken.
    for (const auto& wall : {towerdefense::tower::mesh().surface, towerdefense::props::baseParts().surface, towerdefense::barriers::stoneWall().surface,
                             towerdefense::barriers::stoneWall(true).surface}) {
        const auto triangles = wall.indices.size() / 3;
        float u = 0.f;
        for (std::size_t v = 0; v < wall.vertexCount(); ++v)
            u = std::max(u, std::abs(wall.vertices[v * fuhgl::render::MeshData::kFloatsPerVertex + 9]));
        std::cout << "mauer: " << triangles << " Dreiecke, u bis " << u << " m\n";
        ok &= triangles > 50 && triangles < 4000 && u > 1.f;
    }
    // Osterburg: Der Bergfried ist 54 m hoch, die Bauteile bleiben leicht, denn sie stehen oft im Bild.
    using towerdefense::Masonry;
    const std::pair<const char*, Masonry> castle[] = {{"bergfried", towerdefense::osterburg::bergfried()}, {"ringmauer", towerdefense::osterburg::ringWall()},
                                                      {"mauerturm", towerdefense::osterburg::wallTower()}, {"altes schloss", towerdefense::osterburg::oldPalace()},
                                                      {"neues schloss", towerdefense::osterburg::newPalace()},
                                                      {"ruinenmauer", towerdefense::elsterberg::ruinWall(false)}, {"bresche", towerdefense::elsterberg::ruinWall(true)},
                                                      {"ruinenturm", towerdefense::elsterberg::ruinTower(9.5f, 3.f, 1)}, {"turm im bau", towerdefense::elsterberg::ruinTower(7.f, 1.4f, 2, true)},
                                                      {"hungerturm", towerdefense::elsterberg::hungerTower()}, {"palas", towerdefense::elsterberg::palas()},
                                                      {"kapelle", towerdefense::elsterberg::chapel()}, {"brunnen", towerdefense::elsterberg::well()}};
    for (const auto& [name, part] : castle) {
        const auto triangles = (part.rest.indices.size() + part.surface.indices.size()) / 3;
        std::cout << name << ": " << triangles << " Dreiecke, " << height(part.rest) << " m hoch\n";
        ok &= triangles > 100 && triangles < 5000 && !part.surface.indices.empty();
    }
    ok &= std::abs(height(castle[0].second.rest) - towerdefense::osterburg::bergfriedHeight) < .3f;
    // Höfe und Felder: Jedes Kulissenteil der Level ist ein Modell des Spiels, nichts ist zu schwer für hunderte Stück.
    std::set<std::string> known;
    for (const auto& model : towerdefense::gameModels()) known.insert(model.name);
    for (const char* name : {"adorf", "osterburg", "elsterberg"}) {
        std::ifstream file(std::string("levels/") + name + ".json", std::ios::binary);
        fuhglgraphics::io::Json level;
        ok &= fuhglgraphics::io::parseJson({std::istreambuf_iterator<char>(file), {}}, level);
        const auto& landscape = level.at("world").at("landscape");
        std::size_t houses = 0, strolling = 0;
        for (const auto& item : landscape.at("scenery").arr) {
            const auto model = item.at("model").asString();
            houses += model.rfind("farmhouse", 0) == 0;
            const auto walk = item.contains("walk") ? item.at("walk").asString() : model;
            strolling += item.contains("roam");
            if (!known.count(model) || !known.count(walk)) { std::cerr << name << ": unbekanntes Modell " << model << '\n'; ok = false; }
        }
        std::cout << name << ": " << landscape.at("fields").size() << " Felder, " << houses << " Höfe\n";
        ok &= landscape.at("fields").size() >= 8 && houses >= 3 && strolling >= 30 && strolling <= 90;
    }
    { // Drachenringe müssen von außen sichtbar sein und zur Normal Map passen.
        using namespace fuhgl::math;
        using fuhgl::render::MeshData;
        MeshData tube;
        towerdefense::dragon::tube(tube, {{{0.f, 1.f, -1.f}, .4f, .3f}, {{0.f, 1.f, 0.f}, .4f, .3f},
                                         {{.1f, 1.1f, 1.f}, .35f, .25f}},
                                    12, true, towerdefense::dragon::scale, towerdefense::dragon::scaleDark);
        for (std::size_t i = 0; i < tube.indices.size(); i += 3) {
            const auto v = [&](int corner, std::size_t offset) {
                const auto* p = &tube.vertices[tube.indices[i + corner] * MeshData::kFloatsPerVertex + offset];
                return Vec3{p[0], p[1], p[2]};
            };
            ok &= dot(cross(v(1, 0) - v(0, 0), v(2, 0) - v(0, 0)), v(0, 3) + v(1, 3) + v(2, 3)) > 0.f;
        }
    }
    { // Die Reliefpipeline muss auch neu gerasterte Tierbilder abdecken.
        namespace detail = fuhglgraphics::procedural;
        auto frames = towerdefense::farm::cow(false, true);
        std::vector<std::size_t> counts;
        for (const auto& frame : frames) counts.push_back(frame.indices.size());
        std::vector<detail::DetailRule> rules;
        for (const auto& entry : towerdefense::materials("cow-walk"))
            for (int kind = 0; kind < static_cast<int>(detail::DetailMaterial::Count); ++kind)
                if (entry.material == detail::detailMaterialName(static_cast<detail::DetailMaterial>(kind)))
                    rules.push_back({{entry.color[0], entry.color[1], entry.color[2]}, static_cast<detail::DetailMaterial>(kind)});
        detail::projectDetail(frames, rules);
        for (std::size_t frame = 0; frame < frames.size(); ++frame) {
            bool fur = false;
            for (std::size_t v = 0; v < frames[frame].vertices.size(); v += fuhgl::render::MeshData::kFloatsPerVertex)
                fur |= std::lround(frames[frame].vertices[v + 9] / detail::kDetailStride) == static_cast<int>(detail::DetailMaterial::Fur);
            ok &= fur && frames[frame].indices.size() == counts[frame];
        }
    }
    ok &= check("kuh", towerdefense::farm::cow(false), 2500);
    ok &= check("schafe", towerdefense::farm::sheep(), 3200);
    std::set<std::string> registeredSiege;
    for (const auto& model : towerdefense::gameModels()) {
        if (model.name.rfind("belagerung-", 0) == 0) {
            ok &= registeredSiege.insert(model.name).second && !model.materials.empty() &&
                  model.solid == fuhgame::project::ModelSolid::No;
        }
        for (const char* name : {"villager", "villager-woman", "cow", "cow-brown", "sheep-one", "deer", "stag", "dog"})
            if (model.name == std::string(name) + "-walk") ok &= check(model.name.c_str(), model.frames, 2800) && model.stride > 0.f;
        // Auch die einzelnen Animationsbilder müssen gültig und klein bleiben, nicht nur das erste.
        std::size_t budget = 0;
        for (const char* name : {"villager", "cow", "sheep-one", "deer", "stag", "dog"})
            if (model.name.rfind(name, 0) == 0) budget = 2800;
        if (model.name == "cow" || model.name == "cow-brown") budget = 2500;
        if (model.name == "sheep") budget = 3200;
        if (model.name.rfind("horse", 0) == 0 || model.name == "chickens") budget = 3500;
        if (model.name == "archer" || model.name == "sniper") budget = 3000;
        if (model.name == "dragon" || model.name == "dragon-attack" || model.name == "dragon-death") budget = 9000;
        if (budget == 0) continue;
        for (const auto& frame : model.frames) {
            const bool valid = !frame.vertices.empty() && frame.vertices.size() % fuhgl::render::MeshData::kFloatsPerVertex == 0 &&
                frame.indices.size() % 3 == 0 && frame.indices.size() / 3 <= budget &&
                std::all_of(frame.indices.begin(), frame.indices.end(), [&](unsigned i) { return i < frame.vertexCount(); }) &&
                std::all_of(frame.vertices.begin(), frame.vertices.end(), [](float v) { return std::isfinite(v); });
            if (model.name.rfind("villager", 0) == 0) {
                bool hasClasp = false;
                for (std::size_t v = 0; v < frame.vertices.size(); v += fuhgl::render::MeshData::kFloatsPerVertex)
                    if (frame.vertices[v + 6] == .80f && frame.vertices[v + 7] == .60f && frame.vertices[v + 8] == .18f)
                        hasClasp = true;
                ok &= hasClasp;
            }
            if (!valid) { std::cerr << "NPC-Animationsbild ungültig: " << model.name << '\n'; ok = false; }
        }
    }
    for (const auto& model : towerdefense::siegemodels::models())
        ok &= registeredSiege.count(model.name) == 1;
    ok &= registeredSiege.size() == 24;
    ok &= check("apfelbaum", {towerdefense::farm::fruitTree(false)}, 3000);
    // reduceMesh behält Gelenke: Der Zombie bewegt sich und ist leichter als der Rohling.
    const auto raw = towerdefense::zombie::sculpt().build(.016f, towerdefense::zombie::paint);
    const auto light = towerdefense::lighten(raw, .001f);
    ok &= light.mesh.indices.size() * 3 < raw.mesh.indices.size() && light.joints.size() == light.mesh.vertexCount() * 4;
    // Mischung je Nacht: erst Zombies, ab Nacht 2 Runner, Werfer, Kriecher und Seuchenträger, dazu das Zombie-Katapult, ab Nacht 3 Tanks und Ritter, zuletzt der König; der Name verrät den Typ.
    for (int day = 1; day <= towerdefense::lastDay(); ++day) {
        int runners = 0, tanks = 0, throwers = 0, crawlers = 0, plagues = 0, knights = 0, sieges = 0, kings = 0;
        for (int i = 0; i < towerdefense::waveSize(day); ++i) {
            const auto& type = towerdefense::enemyAt(day, i);
            runners += &type == &towerdefense::runnerType;
            tanks += &type == &towerdefense::tankType;
            throwers += &type == &towerdefense::throwerType;
            crawlers += &type == &towerdefense::crawlerType;
            plagues += &type == &towerdefense::plagueType;
            knights += &type == &towerdefense::knightType;
            sieges += &type == &towerdefense::siegeType;
            kings += towerdefense::isLeader(type);
            ok &= &towerdefense::enemyByName(towerdefense::enemyName(type, i + 1)) == &type;
        }
        std::cout << "nacht " << day << ": " << runners << " Runner, " << tanks << " Tanks, " << throwers << " Werfer, " << crawlers << " Kriecher, "
                  << plagues << " Seuchenträger, " << knights << " Ritter, " << sieges << " Katapulte, " << kings << " König\n";
        ok &= (runners > 0) == (day >= 2) && (tanks > 0) == (day >= 3) && (throwers > 0) == (day >= 2) &&
              (crawlers > 0) == (day >= 2) && (plagues > 0) == (day >= 2) && (knights > 0) == (day >= 3) && (sieges > 0) == (day >= 2) && kings == (day == towerdefense::lastDay());
    }
    // Der König wird nach und nach gefährlicher, seine Phasen kommen in Reihenfolge.
    const float full = towerdefense::kingType.health;
    ok &= towerdefense::leaderPhase(towerdefense::kingType, full) == 0 && towerdefense::leaderPhase(towerdefense::kingType, .6f * full) == 1 && towerdefense::leaderPhase(towerdefense::kingType, .3f * full) == 2;
    ok &= towerdefense::kingType.ragePace > 1.f && towerdefense::kingType.rageStrength > towerdefense::kingType.strength;
    // Durch Burgen, Ruinen und Häuser läuft niemand.
    int solid = 0;
    for (const auto& model : towerdefense::gameModels())
        for (const char* wall : {"castle-", "ruin-", "hunger-tower", "farmhouse", "barn", "stable", "siedlung-", "windmill", "wohnmobil"})
            if (model.name.rfind(wall, 0) == 0) {
                ++solid;
                if (model.solid == fuhgame::project::ModelSolid::No) std::cerr << model.name << " ist nicht fest\n", ok = false;
            }
    ok &= solid > 20;
    return ok ? 0 : 1;
}
