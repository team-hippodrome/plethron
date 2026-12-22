#pragma once
// The launcher's own text in the player's language (translations/launcher.csv, built into plethron.o2r like the
// other tables; a copy in translations/ next to the executable wins). The English text is the key: the launcher's
// code is written in English, LT("Load ROM") draws the table's cell for the launcher's language, or the English when
// that cell is empty or the row is missing. tools/text/check_launcher_text.py lists the LT / LTF / N_ strings the tables
// lack (and adds their rows with --write).
//
// The launcher's language: the one picked in the launcher's language list (gLauncher.Language), else the system's:
//  1. the first of the system's ordered preferred languages (SDL_GetPreferredLocales) that is supported, exactly or
//     without its region subtag (es-MX -> es, pt-BR -> pt);
//  2. else the first one Unicode CLDR's language matching sends to a supported language (languageInfo.xml one-way
//     matches: ca, gl, eu -> es; br, oc -> fr; gsw, lb, rm -> de; la, scn -> it ...);
//  3. else English.
// PORT_LOCALE=<tag[,tag...]> stands for the system's list and PORT_LAUNCHER_LANGUAGE=<ja|en|es|de|pt|ko|fr|it> forces
// one (test aids). The game's own text language is separate (gPort.Language, picked in the game).
#include <initializer_list>
#include <string>
#include <vector>

namespace Port {

// The launcher's language as the table's column name (ja, en, es, de, pt, ko, fr, it).
const std::string& LauncherLanguage();
// Whether it is the system's (nothing picked in the launcher), and picking one ("" = the system's again; saved).
bool LauncherLanguageIsSystem();
void SetLauncherLanguage(const std::string& code);
// The supported languages (the table's columns) and each one's name in that language ("Deutsch", "日本語").
const std::vector<std::string>& LauncherLanguages();
const char* LauncherLanguageName(const std::string& code);

// The translation of `en` (a "##id" suffix, ImGui's hidden label id, is kept as it is). The pointer stays valid for
// the whole run.
const char* LauncherText(const char* en);

// LauncherText with {1}, {2} ... replaced by `args` in that order (a translation may move them).
// LauncherText in another of the languages ("ja" for a line shown in Japanese beside the launcher's language)
const char* LauncherTextIn(const std::string& language, const char* en);
std::string LauncherFormat(const char* en, std::initializer_list<std::string> args);

// The non-ASCII characters the table's language columns and the language names hold, as UTF-8 (the launcher adds
// their glyphs to its fonts once, so the language can change while it is open). With English strings, only the
// characters of their translations, in every language.
std::string LauncherTextCharacters();
std::string LauncherTextCharacters(std::initializer_list<const char*> en);

} // namespace Port

#define LT(en) Port::LauncherText(en)
#define LTF(en, ...) Port::LauncherFormat(en, { __VA_ARGS__ })
// Marks a string in a table that is built before the language is known (a static array): it is translated where it is
// drawn, LT(entry.name). The check tool reads N_ like LT.
#define N_(en) en
