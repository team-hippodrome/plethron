// Settings and the trainer memory file of the hippodrome-utils enhancements (enhancements.h).
#include "enhancements.h"

#include <hippodrome/hue_choice.h>
#include <hippodrome/trainer_memory.h>
#include <libultraship/libultraship.h>
#include <imgui.h>

#include "port/app_file.h"

#include <chrono>
#include <cstdio>
#include <cstring>
#include <cctype>
#include <mutex>
#include <filesystem>
#include <fstream>
#include <cstdlib>
#include <algorithm>
#include <map>
#include <vector>
#include <string>

extern "C" const char* Port_SramFilePath(void); // os_devices.cpp

namespace {

int EnvOverride(const char* name) {
    const char* v = getenv(name);
    if (v == nullptr || *v == '\0') return -1;
    return atoi(v) != 0 ? 1 : 0;
}

hu_tm* gMemory = nullptr;
std::string gMemoryPath;
hu_hue_store* gHues = nullptr;
std::string gHuePath;

// keeps a damaged side file for inspection; the next save starts a fresh one (paths are UTF-8:
// std::filesystem::u8path keeps a non-ASCII folder working on Windows)
void KeepDamaged(const char* path, int code) {
    std::error_code ec;
    const auto from = std::filesystem::u8path(path);
    const auto to = std::filesystem::u8path(std::string(path) + ".bad");
    std::filesystem::remove(to, ec);
    std::filesystem::rename(from, to, ec);
    fprintf(stderr, "[enhancements] %s could not be read (%d), kept as %s.bad\n", path, code, path);
}

int Setting(const char* env_name, const char* cvar) {
    const int env = EnvOverride(env_name);
    return env >= 0 ? env : CVarGetInteger(cvar, 0) != 0;
}

void SetSetting(const char* cvar, int on) {
    CVarSetInteger(cvar, on ? 1 : 0);
    CVarSave();
}

} // namespace

extern "C" int Port_Enh_SummaryBarsEnabled(void) {
    static const int env = EnvOverride("PORT_SUMMARY_BARS");
    return env >= 0 ? env : CVarGetInteger("gEnhancements.SummaryBars", 0) != 0;
}

extern "C" void Port_Enh_SetSummaryBarsEnabled(int on) {
    CVarSetInteger("gEnhancements.SummaryBars", on ? 1 : 0);
    CVarSave();
}

extern "C" int Port_Enh_TrainerMemoryEnabled(void) {
    static const int env = EnvOverride("PORT_TRAINER_MEMORY");
    return env >= 0 ? env : CVarGetInteger("gEnhancements.TrainerMemory", 0) != 0;
}

extern "C" void Port_Enh_SetTrainerMemoryEnabled(int on) {
    CVarSetInteger("gEnhancements.TrainerMemory", on ? 1 : 0);
    CVarSave();
}

extern "C" int Port_Enh_HueChoiceMode(void) {
    const char* v = getenv("PORT_HUE_CHOICE");
    int mode;
    if (v != nullptr && *v != '\0') {
        if (strcmp(v, "restricted") == 0) return PORT_HUE_RESTRICTED;
        if (strcmp(v, "unrestricted") == 0) return PORT_HUE_UNRESTRICTED;
        if (strcmp(v, "off") == 0) return PORT_HUE_OFF;
        mode = atoi(v);
    } else {
        mode = CVarGetInteger("gEnhancements.HueChoice", PORT_HUE_OFF);
    }
    return (mode == PORT_HUE_UNRESTRICTED || mode == PORT_HUE_RESTRICTED) ? mode : PORT_HUE_OFF;
}

extern "C" void Port_Enh_SetHueChoiceMode(int mode) {
    CVarSetInteger("gEnhancements.HueChoice", mode);
    CVarSave();
}

extern "C" int Port_Enh_HueChoiceEnabled(void) {
    return Port_Enh_HueChoiceMode() != PORT_HUE_OFF;
}

extern "C" int Port_Enh_AnalogToDigitalEnabled(void) {
    const int env = EnvOverride("PORT_ANALOG_TO_DIGITAL");
    return env >= 0 ? env : CVarGetInteger("gEnhancements.AnalogToDigital", 1) != 0;
}

extern "C" void Port_Enh_SetAnalogToDigitalEnabled(int on) {
    SetSetting("gEnhancements.AnalogToDigital", on);
}

extern "C" int Port_Enh_ComboMode(void) {
    const char* v = getenv("PORT_COMBO_MODE");
    int mode;
    if (v != nullptr && *v != '\0') {
        if (strcmp(v, "off") == 0) return 0;
        if (strcmp(v, "map") == 0) return 1;
        if (strcmp(v, "guard") == 0) return 2;
        mode = atoi(v);
    } else {
        mode = CVarGetInteger("gEnhancements.ComboMode", 0);
    }
    return (mode == 1 || mode == 2) ? mode : 0;
}

extern "C" void Port_Enh_SetComboMode(int mode) {
    CVarSetInteger("gEnhancements.ComboMode", mode);
    CVarSave();
}

extern "C" int Port_Enh_ComboGlyphs(void) {
    const char* v = getenv("PORT_COMBO_GLYPHS");
    int style;
    if (v != nullptr && *v != '\0') {
        if (strcmp(v, "c") == 0) return 0;
        if (strcmp(v, "nintendo") == 0) return 1;
        if (strcmp(v, "xbox") == 0) return 2;
        if (strcmp(v, "playstation") == 0) return 3;
        style = atoi(v);
    } else {
        style = CVarGetInteger("gEnhancements.ComboGlyphs", 2);
    }
    return (style >= 0 && style <= 3) ? style : 2;
}

extern "C" void Port_Enh_SetComboGlyphs(int style) {
    CVarSetInteger("gEnhancements.ComboGlyphs", style);
    CVarSave();
}

extern "C" int Port_Enh_MoveDescriptionsEnabled(void) {
    return Setting("PORT_MOVE_DESCRIPTIONS", "gEnhancements.MoveDescriptions");
}

extern "C" void Port_Enh_SetMoveDescriptionsEnabled(int on) {
    SetSetting("gEnhancements.MoveDescriptions", on);
}

extern "C" int Port_Enh_OrderQueueEnabled(void) {
    return Setting("PORT_ORDER_QUEUE", "gEnhancements.OrderQueue");
}

extern "C" void Port_Enh_SetOrderQueueEnabled(int on) {
    SetSetting("gEnhancements.OrderQueue", on);
}

extern "C" int Port_Enh_RentalNavigationEnabled(void) {
    return Setting("PORT_RENTAL_NAVIGATION", "gEnhancements.RentalNavigation");
}

extern "C" void Port_Enh_SetRentalNavigationEnabled(int on) {
    SetSetting("gEnhancements.RentalNavigation", on);
}

extern "C" int Port_Enh_LevelAdjustmentEnabled(void) {
    return Setting("PORT_LEVEL_ADJUSTMENT", "gEnhancements.LevelAdjustment");
}

extern "C" void Port_Enh_SetLevelAdjustmentEnabled(int on) {
    SetSetting("gEnhancements.LevelAdjustment", on);
}

extern "C" int Port_Enh_TradebackMovesLegalEnabled(void) {
    return Setting("PORT_TRADEBACK_MOVES_LEGAL", "gEnhancements.TradebackMovesLegal");
}

extern "C" void Port_Enh_SetTradebackMovesLegalEnabled(int on) {
    SetSetting("gEnhancements.TradebackMovesLegal", on);
}

extern "C" int Port_Enh_SeededLv50Enabled(void) {
    return Setting("PORT_SEEDED_LV50", "gEnhancements.SeededLv50");
}

namespace {
void MigrateLv50SeedCvar();
}

extern "C" void Port_Enh_SetSeededLv50Enabled(int on) {
    MigrateLv50SeedCvar();
    SetSetting("gEnhancements.SeededLv50", on);
}

namespace {
// PORT_LV50_SEED for this run: -2 not given, -1 "none", else the seed (set from the game: it then wins over the env)
int64_t gLv50EnvSeed = -3;

int64_t Lv50EnvSeed() {
    if (gLv50EnvSeed == -3) {
        const char* v = getenv("PORT_LV50_SEED");
        gLv50EnvSeed = -2;
        if (v != nullptr && *v != '\0') {
            char* end = nullptr;
            unsigned long n = strtoul(v, &end, 16);
            if (strcmp(v, "none") == 0) {
                gLv50EnvSeed = -1;
            } else if (end != v && *end == '\0' && n <= PORT_LV50_SEED_MAX) {
                gLv50EnvSeed = (int64_t)n;
            } else {
                fprintf(stderr, "[enhancements] PORT_LV50_SEED=%s ignored (0 to 3FFFFFFF in hex, or none)\n", v);
            }
        }
    }
    return gLv50EnvSeed;
}

// The seed's setting. It must not sit under gEnhancements.SeededLv50: that key is the on/off integer, and libultraship
// saves its config by unflattening "/CVars/gEnhancements/SeededLv50" = 1 next to ".../SeededLv50/Seed", which
// nlohmann::json refuses with a type_error. The exception went up through CVarSave into the game thread and crashed the
// port the first time A or Z was pressed in the seed window (PORT_LV50_SEED test runs never save, so they missed it).
constexpr const char* kLv50SeedCvar = "gEnhancements.SeededLv50Seed";
constexpr const char* kLv50SeedOldCvar = "gEnhancements.SeededLv50.Seed";

// A config that has the old key (seed saved while the on/off setting had never been set, e.g. PORT_SEEDED_LV50=1)
// would crash the next save once the toggle is used: move its value to the new key.
void MigrateLv50SeedCvar() {
    static bool done = false;
    if (done) return;
    done = true;
    if (CVarGet(kLv50SeedOldCvar) == nullptr) return;
    const int32_t old = CVarGetInteger(kLv50SeedOldCvar, -1);
    CVarClear(kLv50SeedOldCvar);
    if (CVarGet(kLv50SeedCvar) == nullptr) {
        CVarSetInteger(kLv50SeedCvar, old);
    }
    CVarSave();
}

std::filesystem::path Lv50SeedFile() {
    return std::filesystem::u8path(std::string(Port_SramFilePath()) + ".lv50seed");
}
} // namespace

extern "C" int Port_Enh_Lv50Seed(uint32_t* seed) {
    int64_t v = Lv50EnvSeed();
    if (v == -2) {
        MigrateLv50SeedCvar();
        v = CVarGetInteger(kLv50SeedCvar, -1);
    }
    if (v < 0 || v > (int64_t)PORT_LV50_SEED_MAX) {
        return 0;
    }
    *seed = (uint32_t)v;
    return 1;
}

extern "C" void Port_Enh_SetLv50Seed(int set, uint32_t seed) {
    if (set && seed > PORT_LV50_SEED_MAX) {
        set = 0;
    }
    if (Lv50EnvSeed() != -2) {
        gLv50EnvSeed = set ? (int64_t)seed : -1; // a test run: the env's value is replaced, the setting left alone
        return;
    }
    MigrateLv50SeedCvar();
    CVarSetInteger(kLv50SeedCvar, set ? (int32_t)seed : -1);
    CVarSave();
}

extern "C" void Port_Enh_WriteSuspendedLv50Seed(int seeded, uint32_t seed) {
    std::error_code ec;
    const auto path = Lv50SeedFile();
    if (!seeded) {
        std::filesystem::remove(path, ec);
        return;
    }
    char text[32];
    snprintf(text, sizeof text, "LV50SEED %08X\n", (unsigned)seed);
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out << text;
    if (!out) {
        fprintf(stderr, "[enhancements] could not write %s\n", path.u8string().c_str());
    }
}

extern "C" int Port_Enh_ReadSuspendedLv50Seed(uint32_t* seed) {
    std::ifstream in(Lv50SeedFile(), std::ios::binary);
    std::string text;
    unsigned n = 0;
    if (in) {
        std::getline(in, text);
    }
    if (!in || sscanf(text.c_str(), "LV50SEED %8X", &n) != 1 ||
        n > PORT_LV50_SEED_MAX) {
        return 0;
    }
    *seed = n;
    return 1;
}

namespace {

const char* const kSeGroup[2] = { "Rental", "Opponent" };

std::string SeCvar(int group, const char* field) {
    return std::string("gEnhancements.StatExpDifficulty.") + kSeGroup[group] + "." + field;
}

bool SameAscii(const char* a, const char* b, size_t n) { // the first n chars of a equal b, ignoring case
    for (size_t i = 0; i < n; i++, b++) {
        if (*b == '\0' || tolower((unsigned char)a[i]) != tolower((unsigned char)*b)) return false;
    }
    return *b == '\0';
}

// one bound of PORT_STATEXP_*: a preset name or a number (Custom)
bool SeEnvBound(const char* v, size_t n, hu_se_bound* out) {
    for (int p = 0; p < HU_SE_MODE_COUNT; p++) {
        if (p != HU_SE_CUSTOM && SameAscii(v, hu_se_mode_name(p), n)) {
            out->mode = (uint8_t)p;
            return true;
        }
    }
    char* end = nullptr;
    const std::string s(v, n);
    const unsigned long x = strtoul(s.c_str(), &end, 10);
    if (s.empty() || end == nullptr || *end != '\0') return false;
    out->mode = HU_SE_CUSTOM;
    out->custom = (uint16_t)std::min(x, 65535ul);
    return true;
}

// PORT_STATEXP_*: "<min>:<max>" or one value for both; false when unset or unreadable
bool SeEnv(int group, hu_se_bounds* out) {
    const char* v = getenv(group == PORT_SE_RENTAL ? "PORT_STATEXP_RENTAL" : "PORT_STATEXP_OPPONENT");
    if (v == nullptr || *v == '\0') return false;
    hu_se_bounds s = hu_se_bounds_vanilla();
    const char* colon = strchr(v, ':');
    bool ok;
    if (colon == nullptr) {
        ok = SeEnvBound(v, strlen(v), &s.min);
        s.max = s.min;
    } else {
        ok = SeEnvBound(v, (size_t)(colon - v), &s.min) && SeEnvBound(colon + 1, strlen(colon + 1), &s.max);
    }
    if (!ok) {
        fprintf(stderr, "[enhancements] could not read %s (use <min>:<max>, each vanilla, casual ... kaizo or 0-65535)\n", v);
        return false;
    }
    *out = s;
    return true;
}

hu_se_bound SeReadBound(int group, const char* which, uint16_t fallback) {
    hu_se_bound b;
    const int p = CVarGetInteger(SeCvar(group, (std::string(which) + "Preset").c_str()).c_str(), HU_SE_VANILLA);
    b.mode = (uint8_t)((p >= 0 && p < HU_SE_MODE_COUNT) ? p : HU_SE_VANILLA);
    b.custom = (uint16_t)std::clamp(CVarGetInteger(SeCvar(group, (std::string(which) + "Custom").c_str()).c_str(), fallback),
                                    0, 65535);
    return b;
}

void SeWriteBound(int group, const char* which, const hu_se_bound& b) {
    CVarSetInteger(SeCvar(group, (std::string(which) + "Preset").c_str()).c_str(), b.mode);
    CVarSetInteger(SeCvar(group, (std::string(which) + "Custom").c_str()).c_str(), b.custom);
}

} // namespace

extern "C" void Port_Enh_StatExpDifficulty(int group, hu_se_bounds* out) {
    *out = hu_se_bounds_vanilla();
    if (group != PORT_SE_RENTAL && group != PORT_SE_OPPONENT) return;
    if (SeEnv(group, out)) return;
    out->min = SeReadBound(group, "Min", 0);
    out->max = SeReadBound(group, "Max", 65535);
}

extern "C" void Port_Enh_SetStatExpDifficulty(int group, const hu_se_bounds* setting) {
    if (group != PORT_SE_RENTAL && group != PORT_SE_OPPONENT) return;
    SeWriteBound(group, "Min", setting->min);
    SeWriteBound(group, "Max", setting->max);
    CVarSave();
}

extern "C" hu_hue_store* Port_Enh_Hues(void) {
    if (gHues != nullptr) {
        return gHues;
    }
    gHues = hu_hue_store_new();
    if (gHuePath.empty()) {
        gHuePath = std::string(Port_SramFilePath()) + ".hue";
    }
    hu_hue_io r = hu_hue_load(gHues, gHuePath.c_str());
    if (r == HU_HUE_CORRUPT || r == HU_HUE_IO_ERROR) {
        KeepDamaged(gHuePath.c_str(), (int)r);
    }
    return gHues;
}

extern "C" void Port_Enh_SaveHues(void) {
    if (gHues == nullptr || !hu_hue_dirty(gHues)) {
        return;
    }
    if (hu_hue_save(gHues, gHuePath.c_str()) != HU_HUE_OK) {
        fprintf(stderr, "[enhancements] could not write %s\n", gHuePath.c_str());
    }
}

extern "C" const char* Port_Enh_MemoryPath(void) {
    if (gMemoryPath.empty()) {
        gMemoryPath = std::string(Port_SramFilePath()) + ".memory";
    }
    return gMemoryPath.c_str();
}

extern "C" hu_tm* Port_Enh_Memory(void) {
    if (gMemory != nullptr) {
        return gMemory;
    }
    gMemory = hu_tm_new();
    const char* path = Port_Enh_MemoryPath();
    hu_tm_io r = hu_tm_load(gMemory, path);
    if (r == HU_TM_CORRUPT || r == HU_TM_IO_ERROR) {
        KeepDamaged(path, (int)r);
    }
    return gMemory;
}

extern "C" void Port_Enh_SaveMemory(void) {
    if (gMemory == nullptr || !hu_tm_dirty(gMemory)) {
        return;
    }
    if (hu_tm_save(gMemory, Port_Enh_MemoryPath()) != HU_TM_OK) {
        fprintf(stderr, "[enhancements] could not write %s\n", Port_Enh_MemoryPath());
    }
}

// ---- the summary bars' view: written by the game code each battle frame, read by the overlay when ImGui draws ----

namespace {
std::mutex gViewLock;
PortEnhBattleView gView;
std::chrono::steady_clock::time_point gViewTime;
bool gHasView = false;
} // namespace

extern "C" void Port_Enh_PublishBattle(const PortEnhBattleView* view) {
    std::lock_guard<std::mutex> lock(gViewLock);
    gView = *view;
    gViewTime = std::chrono::steady_clock::now();
    gHasView = true;
}

extern "C" int Port_Enh_LatestBattle(PortEnhBattleView* out) {
    std::lock_guard<std::mutex> lock(gViewLock);
    // the battle publishes every frame it draws its HUD; a quarter second without one means it is over (or paused
    // outside the battle scene), so the bars go away with it
    if (!gHasView || std::chrono::steady_clock::now() - gViewTime > std::chrono::milliseconds(250)) {
        return 0;
    }
    *out = gView;
    return 1;
}

// ---- the trainer memory screen's view and the overlays' pictures ----

namespace {
PortEnhMemoryView gMemoryView;
std::chrono::steady_clock::time_point gMemoryViewTime;
bool gHasMemoryView = false;
struct OverlayImage {
    int w, h;
    std::vector<uint8_t> rgba;
};
std::map<uint32_t, OverlayImage> gImages;
} // namespace

extern "C" void Port_Enh_PublishMemory(const PortEnhMemoryView* view) {
    std::lock_guard<std::mutex> lock(gViewLock);
    gMemoryView = *view;
    gMemoryViewTime = std::chrono::steady_clock::now();
    gHasMemoryView = true;
}

extern "C" int Port_Enh_LatestMemory(PortEnhMemoryView* out) {
    std::lock_guard<std::mutex> lock(gViewLock);
    // the menus publish every frame they draw: an older view is a screen that has gone
    if (!gHasMemoryView || std::chrono::steady_clock::now() - gMemoryViewTime > std::chrono::milliseconds(250)) {
        return 0;
    }
    *out = gMemoryView;
    return 1;
}

extern "C" void Port_Enh_SetImage(uint32_t key, const uint8_t* rgba, int w, int h) {
    std::lock_guard<std::mutex> lock(gViewLock);
    if (key == 0 || rgba == nullptr || w <= 0 || h <= 0 || gImages.count(key) != 0) return;
    gImages[key] = OverlayImage{ w, h, std::vector<uint8_t>(rgba, rgba + (size_t)w * h * 4) };
}

extern "C" int Port_Enh_HasImage(uint32_t key) {
    std::lock_guard<std::mutex> lock(gViewLock);
    return gImages.count(key) != 0;
}

extern "C" const uint8_t* Port_Enh_Image(uint32_t key, int* w, int* h) {
    std::lock_guard<std::mutex> lock(gViewLock);
    auto it = gImages.find(key);
    if (it == gImages.end()) return nullptr;
    *w = it->second.w;
    *h = it->second.h;
    return it->second.rgba.data(); // (a map's elements never move)
}

// ---- the overlay font ----

namespace {
ImFont* gCardFont = nullptr;
std::string gCardFontData; // ImGui reads the TTF when it builds the atlas, so the bytes stay alive
} // namespace

extern "C" void Port_Enh_LoadFonts(void) {
    if (gCardFont != nullptr || ImGui::GetCurrentContext() == nullptr) {
        return;
    }
    // the port's own rounded font (assets/font/pop_subset.ttf: Latin, kana, the game's kanji, Hangul; OFL). Only the
    // glyphs the subset has are rasterized, so the wide ranges cost nothing for the ones it lacks.
    if (!Port::ReadAppFile("assets/font/pop_subset.ttf", gCardFontData) || gCardFontData.empty()) {
        fprintf(stderr, "[enhancements] assets/font/pop_subset.ttf missing: the summary bars use ImGui's font\n");
        return;
    }
    ImGuiIO& io = ImGui::GetIO();
    static ImVector<ImWchar> ranges;
    ImFontGlyphRangesBuilder b;
    b.AddRanges(io.Fonts->GetGlyphRangesDefault());
    b.AddRanges(io.Fonts->GetGlyphRangesJapanese());
    b.AddRanges(io.Fonts->GetGlyphRangesKorean());
    b.AddRanges(io.Fonts->GetGlyphRangesCyrillic());
    static const ImWchar extra[] = { 0x2010, 0x2027, 0x3000, 0x30FF, 0xFF00, 0xFFEF, 0 };
    b.AddRanges(extra);
    b.BuildRanges(&ranges);
    ImFontConfig cfg;
    cfg.FontDataOwnedByAtlas = false;
    cfg.OversampleH = 1;
    cfg.OversampleV = 1;
    snprintf(cfg.Name, sizeof cfg.Name, "plethron-pop");
    // rasterized large once and drawn smaller (the atlas is built once; window sizes vary)
    gCardFont = io.Fonts->AddFontFromMemoryTTF(gCardFontData.data(), (int)gCardFontData.size(), 40.0f, &cfg,
                                               ranges.Data);
}

ImFont* Port_Enh_CardFont() {
    return gCardFont != nullptr ? gCardFont : ImGui::GetFont();
}
