// The launcher's own text in the player's language: translations/launcher.csv (see launcher_text.h).
#include "launcher_text.h"
#include "app_file.h"

#include <libultraship/bridge/consolevariablebridge.h>
#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <mutex>
#include <set>
#include <unordered_map>
#include <utility>
#include <vector>
#include <cctype>

namespace {

// The table's language columns, in launcher.csv's order (the other tables' order, translations/README.md)
const char* const kColumns[] = { "ja", "en", "es", "de", "pt", "ko", "fr", "it" };

bool Supported(const std::string& code) {
    for (const char* c : kColumns) {
        if (code == c) return true;
    }
    return false;
}

// One-way language matches from Unicode CLDR (common/supplemental/languageInfo.xml, <languageMatch ... oneway>):
// a language the table lacks -> the supported language CLDR's language matching falls back to. Only targets other
// than English are listed (English is the default anyway), and only those CLDR rates closer than English (so not
// Kinyarwanda: CLDR puts English before French).
const std::pair<const char*, const char*> kCldrMatches[] = {
    { "gsw", "de" }, { "lb", "de" },  { "rm", "de" },  // Swiss German, Luxembourgish, Romansh
    { "ca", "es" },  { "gl", "es" },  { "eu", "es" },  // Catalan, Galician, Basque
    { "ay", "es" },  { "gn", "es" },  { "qu", "es" },  // Aymara, Guarani, Quechua
    { "br", "fr" },  { "co", "fr" },  { "oc", "fr" },  // Breton, Corsican, Occitan
    { "ht", "fr" },  { "crs", "fr" }, { "kg", "fr" },  // Haitian Creole, Seselwa Creole, Kongo
    { "ln", "fr" },  { "lua", "fr" }, { "mg", "fr" },  // Lingala, Luba-Lulua, Malagasy
    { "rn", "fr" },  { "wo", "fr" },                   // Rundi, Wolof
    { "la", "it" },  { "scn", "it" },                  // Latin, Sicilian
};

// A BCP 47 tag or POSIX locale ("pt-BR", "de_CH.UTF-8", "zh-Hant-TW") in lower case with '-' separators, without
// the POSIX encoding or modifier.
std::string NormalizeTag(const char* locale) {
    std::string tag;
    for (const char* c = locale; *c != '\0' && *c != '.' && *c != '@'; c++) {
        tag += *c == '_' ? '-' : (char)tolower((unsigned char)*c);
    }
    return tag;
}

// Rule 1 for one entry: the tag itself when it is a column, else its language subtag (es-MX -> es, pt-BR -> pt)
std::string MatchExact(const std::string& tag) {
    if (Supported(tag)) return tag;
    const std::string language = tag.substr(0, tag.find('-'));
    return Supported(language) ? language : "";
}

// Rule 2 for one entry: CLDR's match for its language subtag (ca-ES -> es)
std::string MatchCldr(const std::string& tag) {
    const std::string language = tag.substr(0, tag.find('-'));
    for (const auto& [from, to] : kCldrMatches) {
        if (language == from) return to;
    }
    return "";
}

// The launcher's language from the system's ordered preferred languages: the first entry that is a supported language
// (exactly, then without its region); else the first entry CLDR matches to one; else English.
std::string FromSystem() {
    std::vector<std::string> tags;
    if (const char* forced = getenv("PORT_LOCALE")) { // a test aid, as Stadion's: "ca-ES,fr" stands for the list
        std::string list = forced;
        for (size_t at = 0; at <= list.size();) {
            const size_t comma = std::min(list.find(',', at), list.size());
            if (comma > at) tags.push_back(NormalizeTag(list.substr(at, comma - at).c_str()));
            at = comma + 1;
        }
    } else {
        int count = 0;
        if (SDL_Locale** locales = SDL_GetPreferredLocales(&count)) {
            for (int i = 0; i < count; i++) {
                if (locales[i] == nullptr || locales[i]->language == nullptr) continue;
                std::string tag = locales[i]->language;
                if (locales[i]->country != nullptr) tag += std::string("-") + locales[i]->country;
                tags.push_back(NormalizeTag(tag.c_str()));
            }
            SDL_free(locales);
        }
    }
    for (const auto& tag : tags) {
        if (std::string code = MatchExact(tag); !code.empty()) return code;
    }
    for (const auto& tag : tags) {
        if (std::string code = MatchCldr(tag); !code.empty()) return code;
    }
    return "en";
}

// The player's choice in the launcher (gLauncher.Language: a column, "" = the system's), then the system's.
// PORT_LAUNCHER_LANGUAGE=<column> overrides both (a test aid).
std::string ChooseLanguage() {
    if (const char* forced = getenv("PORT_LAUNCHER_LANGUAGE")) {
        if (Supported(forced)) return forced;
    }
    const char* chosen = CVarGetString("gLauncher.Language", "");
    if (chosen != nullptr && Supported(chosen)) return chosen;
    return FromSystem();
}

// RFC 4180 rows (quoted cells may hold commas, quotes as "" and line breaks)
std::vector<std::vector<std::string>> ParseCsv(const std::string& text) {
    std::vector<std::vector<std::string>> rows;
    std::vector<std::string> row;
    std::string cell;
    bool quoted = false, any = false;
    for (size_t i = 0; i < text.size(); i++) {
        const char c = text[i];
        if (quoted) {
            if (c == '"' && i + 1 < text.size() && text[i + 1] == '"') {
                cell += '"';
                i++;
            } else if (c == '"') {
                quoted = false;
            } else {
                cell += c;
            }
        } else if (c == '"') {
            quoted = any = true;
        } else if (c == ',') {
            row.push_back(std::move(cell));
            cell.clear();
            any = true;
        } else if (c == '\n' || c == '\r') {
            if (c == '\r' && i + 1 < text.size() && text[i + 1] == '\n') i++;
            if (any || !cell.empty()) {
                row.push_back(std::move(cell));
                rows.push_back(std::move(row));
            }
            row.clear();
            cell.clear();
            any = false;
        } else {
            cell += c;
            any = true;
        }
    }
    if (any || !cell.empty()) {
        row.push_back(std::move(cell));
        rows.push_back(std::move(row));
    }
    return rows;
}

struct Table {
    std::string language;  // the launcher's language now
    bool systemChoice = true; // no language chosen in the launcher (the system's is used)
    // English -> the column's cell, per column (non-empty cells only)
    std::unordered_map<std::string, std::unordered_map<std::string, std::string>> cells;
    // LauncherText's answers per language, kept for the whole run (their c_str() is handed out)
    std::unordered_map<std::string, std::unique_ptr<std::string>> answers;
    std::mutex lock;
};

Table& T() {
    static Table* table = [] {
        auto* t = new Table();
        const char* chosen = CVarGetString("gLauncher.Language", "");
        t->systemChoice = chosen == nullptr || !Supported(chosen);
        t->language = ChooseLanguage();
        std::string text, where;
        if (!Port::ReadAppFile("translations/launcher.csv", text, &where)) {
            SDL_Log("[launcher] %s is missing: the launcher stays in English", where.c_str());
            return t;
        }
        const auto rows = ParseCsv(text);
        if (rows.empty()) return t;
        int en = -1;
        for (int i = 0; i < (int)rows[0].size(); i++) {
            if (rows[0][i] == "en") en = i;
        }
        if (en < 0) return t;
        for (int col = 0; col < (int)rows[0].size(); col++) {
            const std::string& name = rows[0][col];
            if (!Supported(name) || name == "en") continue;
            auto& into = t->cells[name];
            for (size_t r = 1; r < rows.size(); r++) {
                const auto& row = rows[r];
                if ((int)row.size() > std::max(en, col) && !row[en].empty() && !row[col].empty()) into[row[en]] = row[col];
            }
        }
        SDL_Log("[launcher] language %s (%s)", t->language.c_str(), where.c_str());
        return t;
    }();
    return *table;
}

} // namespace

namespace Port {

const std::string& LauncherLanguage() {
    return T().language;
}

bool LauncherLanguageIsSystem() {
    return T().systemChoice;
}

void SetLauncherLanguage(const std::string& code) {
    Table& t = T();
    std::lock_guard<std::mutex> guard(t.lock);
    t.systemChoice = !Supported(code);
    CVarSetString("gLauncher.Language", t.systemChoice ? "" : code.c_str());
    CVarSave();
    t.language = t.systemChoice ? FromSystem() : code;
}

const std::vector<std::string>& LauncherLanguages() {
    static const std::vector<std::string> codes(std::begin(kColumns), std::end(kColumns));
    return codes;
}

const char* LauncherLanguageName(const std::string& code) {
    static const std::pair<const char*, const char*> kNames[] = {
        { "ja", "日本語" }, { "en", "English" }, { "es", "Español" }, { "de", "Deutsch" },
        { "pt", "Português" }, { "ko", "한국어" }, { "fr", "Français" }, { "it", "Italiano" },
    };
    for (const auto& [c, name] : kNames) {
        if (code == c) return name;
    }
    return "";
}

const char* LauncherText(const char* en) {
    return LauncherTextIn(LauncherLanguage(), en);
}

const char* LauncherTextIn(const std::string& language, const char* en) {
    if (en == nullptr) return "";
    Table& t = T();
    std::lock_guard<std::mutex> guard(t.lock);
    const std::string cacheKey = language + '\0' + en;
    auto found = t.answers.find(cacheKey);
    if (found != t.answers.end()) return found->second->c_str();
    // "Change##pad": the label is translated, the id after ## stays
    const char* hidden = strstr(en, "##");
    const std::string key = hidden != nullptr ? std::string(en, hidden - en) : std::string(en);
    std::string answer = key;
    auto column = t.cells.find(language);
    if (column != t.cells.end()) {
        auto cell = column->second.find(key);
        if (cell != column->second.end()) answer = cell->second;
    }
    if (hidden != nullptr) answer += hidden;
    return t.answers.emplace(cacheKey, std::make_unique<std::string>(std::move(answer))).first->second->c_str();
}

std::string LauncherFormat(const char* en, std::initializer_list<std::string> args) {
    std::string out = LauncherText(en);
    int n = 1;
    for (const std::string& arg : args) {
        const std::string mark = "{" + std::to_string(n++) + "}";
        for (size_t at = 0; (at = out.find(mark, at)) != std::string::npos; at += arg.size()) {
            out.replace(at, mark.size(), arg);
        }
    }
    return out;
}

namespace {
void AddCharacters(const std::string& text, std::set<std::string>& seen, std::string& out) {
    for (size_t i = 0; i < text.size();) {
        const unsigned char c = (unsigned char)text[i];
        const size_t len = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
        std::string ch = text.substr(i, len);
        if (len > 1 && seen.insert(ch).second) out += ch;
        i += len;
    }
}
} // namespace

std::string LauncherTextCharacters() {
    std::set<std::string> seen;
    std::string out;
    for (const auto& [lang, cells] : T().cells) {
        for (const auto& [en, cell] : cells) AddCharacters(cell, seen, out);
    }
    for (const std::string& code : LauncherLanguages()) AddCharacters(LauncherLanguageName(code), seen, out);
    return out;
}

std::string LauncherTextCharacters(std::initializer_list<const char*> en) {
    std::set<std::string> seen;
    std::string out;
    for (const auto& [lang, cells] : T().cells) {
        for (const char* text : en) {
            auto cell = cells.find(text);
            if (cell != cells.end()) AddCharacters(cell->second, seen, out);
        }
    }
    return out;
}

} // namespace Port
