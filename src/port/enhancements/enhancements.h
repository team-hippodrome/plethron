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
// Combo button (COMBO_BUTTON): gEnhancements.ComboMode (hu_combo_mode: 0 off, 1 Map, 2 Guard; PORT_COMBO_MODE=0/1/2
// or off/map/guard) and the glyphs the menus show while Map's combo is on, gEnhancements.ComboGlyphs (hu_glyph_style:
// 0 C-button, 1 Nintendo, 2 Xbox, 3 PlayStation; PORT_COMBO_GLYPHS). The input side is in os_devices.cpp (FilterPads),
// the menus' side in battle_menus.c.
int Port_Enh_ComboMode(void);
void Port_Enh_SetComboMode(int mode);
int Port_Enh_ComboGlyphs(void);
void Port_Enh_SetComboGlyphs(int style);
int Port_Enh_MoveDescriptionsEnabled(void);
void Port_Enh_SetMoveDescriptionsEnabled(int on);
int Port_Enh_OrderQueueEnabled(void);
void Port_Enh_SetOrderQueueEnabled(int on);
// Better rental navigation (BETTER_RENTAL_NAVIGATION): extra buttons on the rental grid of the entry screen (B takes
// the hovered Pokémon out, Z / LZ move the hovered slot, Start enters, C-Up / C-Down page, C-Right A-Z, C-Left trainer
// memory). gEnhancements.RentalNavigation, PORT_RENTAL_NAVIGATION=0/1. The game side is in free_battle_setup_4.c.
int Port_Enh_RentalNavigationEnabled(void);
void Port_Enh_SetRentalNavigationEnabled(int on);
// Level adjustment (LEVEL_ADJUSTMENT): Game Boy Pokémon outside the L50-55 / L1-30 rules' levels are levelled to fit
// on the entry screen. gEnhancements.LevelAdjustment, PORT_LEVEL_ADJUSTMENT=0/1. The game side is level_adjustment.c.
int Port_Enh_LevelAdjustmentEnabled(void);
void Port_Enh_SetLevelAdjustmentEnabled(int on);
// Trade-back moves legal (TRADEBACK_MOVES_LEGAL): Zero's moveset check also accepts moves from Gold/Silver/Crystal via
// the Time Capsule. gEnhancements.TradebackMovesLegal, PORT_TRADEBACK_MOVES_LEGAL=0/1. Game side: tradeback_legality.c.
int Port_Enh_TradebackMovesLegalEnabled(void);
void Port_Enh_SetTradebackMovesLegalEnabled(int on);

// Seeded Lv. 50 tournament (game_specific/0/SEEDED_LV_50_TOURNAMENT; the game side is lv50_seed.c): gEnhancements.SeededLv50
// (PORT_SEEDED_LV50=0/1) and the seed, gEnhancements.SeededLv50Seed (-1 = none, kept between runs). A seed is a state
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
// Whether the window had room for the cards beside the picture in the last frame the bars were drawn. Without it no
// card shows, and the models are not drawn.
int Port_Enh_SummaryBarsHaveRoom(void);

// Adds the summary bars' font to ImGui (before its first frame builds the atlas: Engine.cpp, after the window's Init).
void Port_Enh_LoadFonts(void);

// What the trainer memory screen shows, published by the tournament menus each frame (memory_screen.c, game thread)
// and drawn by memory_screen.cpp over the game's picture (render thread). Strings are UTF-8.
#define PORT_MEM_ROWS 16
#define PORT_MEM_TEXT 64
typedef struct PortEnhMemoryMon {
    char name[PORT_MEM_TEXT];
    uint8_t level;    // 0: not shown
    uint8_t hasSpeed;
    hu_speed_range speed;
    uint32_t icon;    // the icon's image (Port_Enh_Image), 0 while it is not ready
    char moves[HU_CARD_MOVES][PORT_MEM_TEXT]; // "" for an empty slot; "-" for one not seen yet
    uint8_t moveTypes[HU_CARD_MOVES];         // hu_type (HU_TYPE_UNKNOWN for "-")
} PortEnhMemoryMon;
typedef struct PortEnhMemoryView {
    int32_t open;     // 0: only the hint shows
    int32_t hintCLeft; // the hint names C-Left (the rental grid, where the other C buttons do other things)
    float size, fill; // the window's animation (hu_window_anim_size / _fill)
    int32_t rows, cursor;
    char rowNames[PORT_MEM_ROWS][PORT_MEM_TEXT]; // a trainer's name once reached, else "Not met yet"
    uint8_t reached[PORT_MEM_ROWS];
    uint32_t portrait; // the highlighted trainer's picture (Port_Enh_Image), 0 for none
    int32_t teamCount; // the highlighted trainer's Pokémon shown (0: its team is not known)
    PortEnhMemoryMon team[HU_SIDE_MAX];
} PortEnhMemoryView;
void Port_Enh_PublishMemory(const PortEnhMemoryView* view);
int Port_Enh_LatestMemory(PortEnhMemoryView* out); // 0 when the screen is not showing

// Pictures the overlays draw (RGBA8, w x h), copied from the game by the game thread and uploaded by the render
// thread on first use. A key is set once; later sets of the same key are ignored.
void Port_Enh_SetImage(uint32_t key, const uint8_t* rgba, int w, int h);
int Port_Enh_HasImage(uint32_t key);
// The pixels and size, NULL if there is none (render thread; the bytes stay valid for the run).
const uint8_t* Port_Enh_Image(uint32_t key, int* w, int* h);

// Writes the store if it changed since the last load or save.
void Port_Enh_SaveMemory(void);
// The file's path (<save>.memory).
const char* Port_Enh_MemoryPath(void);

#ifdef __cplusplus
}
#endif
