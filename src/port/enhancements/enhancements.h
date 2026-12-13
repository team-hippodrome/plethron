// The port's enhancements from hippodrome-utils (the team's shared library, the hippodrome-utils submodule; specs in
// hippodrome-utils/docs/specs): side summary bars, speed stat estimates, trainer memory, hue choice, mid-battle move
// descriptions and order queueing. All of them are options,
// off by default (except the analog stick as D-pad), so the game plays and looks as on the N64 unless they are turned on (launcher > Enhancements).
//
// enhancements.cpp keeps the settings and the trainer memory file; battle_enhancements.c and memory_screen.c are
// compiled with the game code (they read the battle and session structs) and call into it.
#pragma once
#include <stdint.h>

#include <hippodrome/summary_card.h>
#include <hippodrome/statexp_difficulty.h>

// A group's bounds as one clamp: lo = its Minimum (0 while Vanilla), hi = its Maximum (65535 while Vanilla); the
// value a Pokémon ends up with is max(v, lo) then min(that, hi), as hu_se_bounds_apply does.
static inline void PortEnh_SeLoHi(const hu_se_bounds* b, hu_se_side side, uint16_t* lo, uint16_t* hi) {
    if (!hu_se_bound_value(&b->min, side, lo)) *lo = 0;
    if (!hu_se_bound_value(&b->max, side, hi)) *hi = 65535;
}

#ifdef __cplusplus
extern "C" {
#endif

struct hu_tm;
struct hu_hue_store;

// Settings (port settings gEnhancements.*, kept by the port, not in the N64 save). PORT_SUMMARY_BARS=0/1 and
// PORT_TRAINER_MEMORY=0/1 override them (test aids).
int Port_Enh_SummaryBarsEnabled(void);
void Port_Enh_SetSummaryBarsEnabled(int on);
int Port_Enh_TrainerMemoryEnabled(void);
void Port_Enh_SetTrainerMemoryEnabled(int on);
// PORT_HUE_CHOICE, PORT_MOVE_DESCRIPTIONS and PORT_ORDER_QUEUE likewise.
// Hue choice has three settings (gEnhancements.HueChoice; PORT_HUE_CHOICE=0/1/2 or off/unrestricted/restricted):
// off, unrestricted (the whole colour wheel; 1 is the old "on") and restricted (only hues the game itself can give the
// species: its range in the species table).
enum { PORT_HUE_OFF = 0, PORT_HUE_UNRESTRICTED = 1, PORT_HUE_RESTRICTED = 2 };
int Port_Enh_HueChoiceMode(void);
void Port_Enh_SetHueChoiceMode(int mode);
int Port_Enh_HueChoiceEnabled(void); // mode != PORT_HUE_OFF
// Analog stick as D-pad (ANALOG_TO_DIGITAL): ON by default, unlike the others (Julius 2026-12-13: the stick doing
// nothing on Zero's screens is not worth preserving). gEnhancements.AnalogToDigital, PORT_ANALOG_TO_DIGITAL=0/1. The
// input side is in os_devices.cpp (Port_FilterPads); the screens that use the stick themselves call
// Port_Input_StickIsAnalog (controller.h) each frame.
int Port_Enh_AnalogToDigitalEnabled(void);
void Port_Enh_SetAnalogToDigitalEnabled(int on);
int Port_Enh_MoveDescriptionsEnabled(void);
void Port_Enh_SetMoveDescriptionsEnabled(int on);
int Port_Enh_OrderQueueEnabled(void);
void Port_Enh_SetOrderQueueEnabled(int on);

// Seeded Lv. 50 tournament (game_specific/0/SEEDED_LV_50_TOURNAMENT; the game side is lv50_seed.c): gEnhancements.SeededLv50
// (PORT_SEEDED_LV50=0/1) and the seed, gEnhancements.SeededLv50.Seed (-1 = none, kept between runs). A seed is a state
// of the game's guRandom, 0 to PORT_LV50_SEED_MAX. PORT_LV50_SEED=<hex> sets the seed for a run, PORT_LV50_SEED=none
// clears it (test aids; not saved).
#define PORT_LV50_SEED_MAX 0x3FFFFFFFu
int Port_Enh_SeededLv50Enabled(void);
void Port_Enh_SetSeededLv50Enabled(int on);
int Port_Enh_Lv50Seed(uint32_t* seed); // 1 and *seed when a seed is set
void Port_Enh_SetLv50Seed(int set, uint32_t seed);
// The seed of a suspended seeded tournament, in <save>.lv50seed (the N64 save's continue record has no room for it).
// Write with seeded == 0 removes the file; Read returns 0 when there is none or it cannot be read.
void Port_Enh_WriteSuspendedLv50Seed(int seeded, uint32_t seed);
int Port_Enh_ReadSuspendedLv50Seed(uint32_t* seed);

// Stat Exp difficulty (STATEXP_DIFFICULTY): a Min and a Max for the rental Pokémon and for the opponent (COM)
// Pokémon, each Vanilla (the default), Casual / Easy / Medium / Hard / Kaizo or Custom. Tournaments only: Free Battle
// is never changed. CVars gEnhancements.StatExpDifficulty.<Rental|Opponent>.<Min|Max><Preset|Custom> (Preset is
// hu_se_mode). PORT_STATEXP_RENTAL / PORT_STATEXP_OPPONENT override them for tests: "<min>:<max>" or one value for
// both, each a preset name (vanilla, casual, ..., kaizo) or a number for Custom (e.g. "kaizo", "vanilla:4096").
// The game side is statexp_difficulty.c.
#define PORT_SE_RENTAL 0 // (also in battle_enhancements.h, for the game code)
#define PORT_SE_OPPONENT 1
// (pointers, not structs by value: the game side is C built with the game's flags)
void Port_Enh_StatExpDifficulty(int group, hu_se_bounds* out);
void Port_Enh_SetStatExpDifficulty(int group, const hu_se_bounds* setting);

// The hue choices (HUE_CHANGE), loaded from <save>.hue beside the N64 save on first use (empty if there is none yet
// or it is damaged; a damaged file is kept as <save>.hue.bad). Never NULL.
struct hu_hue_store* Port_Enh_Hues(void);
// Writes the hue choices if they changed since the last load or save.
void Port_Enh_SaveHues(void);

// The trainer memory store, loaded from <save>.memory beside the N64 save on first use (an empty store if there is
// none yet or it is damaged; a damaged file is kept as <save>.memory.bad). Never NULL.
struct hu_tm* Port_Enh_Memory(void);
// What the summary bars show, published by the battle each frame it draws its HUD (battle_enhancements.c) and drawn
// by summary_bars.cpp outside the game's picture. The strings are UTF-8 and stay valid for the whole run.
typedef struct PortEnhBattleView {
    hu_side sides[2]; // 0 = 1P (left), 1 = the opponent (right)
    const char* names[2][HU_SIDE_MAX];
    const char* moves[2][HU_SIDE_MAX][HU_CARD_MOVES];
    uint8_t moveTypes[2][HU_SIDE_MAX][HU_CARD_MOVES]; // hu_type, for the move names' colours
    uint8_t modelReady[2][HU_SIDE_MAX];               // the card's model is drawn in its cell of the card picture
    uint8_t modelSpecies[2][HU_SIDE_MAX];             // whose model that is
    hu_speed_range speed[2][HU_SIDE_MAX]; // as shown: the active one's with its stage and paralysis
    int32_t viewer;                       // the side whose own Pokémon are known (0 against the COM), -1 if none
} PortEnhBattleView;
void Port_Enh_PublishBattle(const PortEnhBattleView* view);
// The last view if one was published in the last few frames (a battle is on screen); 0 otherwise.
int Port_Enh_LatestBattle(PortEnhBattleView* out);

// The cards' 3D models are drawn by the game into an off-screen picture per side (card_models.c), a cell of
// PORT_ENH_CARD_CELL x PORT_ENH_CARD_CELL per card. summary_bars.cpp creates it (on the
// render thread, when the bars are first shown) and draws its cells on the cards.
#define PORT_ENH_CARD_CELL 160
#define PORT_ENH_CARD_ATLAS_W (PORT_ENH_CARD_CELL * HU_SIDE_MAX)
#define PORT_ENH_FAINT_FRAMES 40
// Side `side`'s picture's framebuffer id, 0 while there is none yet.
int Port_Enh_CardModelFramebuffer(int side);

// Adds the summary bars' font to ImGui (before its first frame builds the atlas: Engine.cpp, after the window's Init).
void Port_Enh_LoadFonts(void);

// Writes the store if it changed since the last load or save.
void Port_Enh_SaveMemory(void);
// The file's path (<save>.memory).
const char* Port_Enh_MemoryPath(void);

#ifdef __cplusplus
}
#endif
