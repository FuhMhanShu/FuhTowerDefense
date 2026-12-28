// Jeder Text für den Spieler: Schlüssel im Code, Worte in texts/de/*.json und texts/en/*.json (Engine: docs/concepts/texte.md).
// Texte aus Daten (Geschichte, Aufträge, Orte) stehen deutsch bei den Daten; dort ist der deutsche Satz selbst der Schlüssel.
// Geprüft in tests/check_texts.py.
#pragma once

#include <fuhgame/runtime/texts.hpp>

#include <cmath>
#include <cstdlib>
#include <string>

namespace towerdefense {

using Word = fuhgame::runtime::TextKey; ///< für Tabellen: hält den Schlüssel, liest sich als Text
inline std::string tr(const std::string& key, fuhgame::runtime::TextValues values = {}) { return fuhgame::runtime::text(key, values); }
/// Einzahl und Mehrzahl: "key.one" und "key.other" mit {count}.
inline std::string trn(const std::string& key, long count, fuhgame::runtime::TextValues values = {}) { return fuhgame::runtime::textOf(key, count, values); }

/// Satz aus einer Datei; wird erst beim Zeigen übersetzt.
struct Told {
    std::string words;
    Told() = default;
    Told(std::string text) : words(std::move(text)) {}
    std::string str() const { return words.empty() ? words : fuhgame::runtime::text(words); }
    operator std::string() const { return str(); }
    bool empty() const { return words.empty(); }
};

/// Beschriftung der Taste, die der Spieler für diese Aktion gewählt hat ("K" -> vielleicht "P"). In Texten genügt {key:k}.
inline std::string shownKey(const std::string& first) { return tr("{key:" + std::string(1, char(first[0] - 'A' + 'a')) + "}"); }

/// "2,5" oder "2.5"; ohne `always` fällt eine Null weg.
inline std::string decimal(float value, bool always = true) {
    const int tenths = int(std::lround(value * 10.f));
    return (tenths < 0 && tenths > -10 ? "-" : "") + std::to_string(tenths / 10) + (always || tenths % 10 ? tr("format.decimal") + std::to_string(std::abs(tenths % 10)) : "");
}
/// Gehört die Meldung zu diesem Schlüssel? Verglichen wird bis zum ersten Platzhalter.
inline bool says(const std::string& message, const std::string& key) {
    const std::string whole = tr(key), begin = whole.substr(0, whole.find('{'));
    return !message.empty() && message.compare(0, begin.size(), begin) == 0;
}

} // namespace towerdefense
