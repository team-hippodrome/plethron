// The trainer memory screen (hippodrome-utils docs/specs/TRAINER_MEMORY.md): on the screen right before the player
// picks their Game Boy or rental Pokémon (Lv. 1-30: the cup select; Lv. 50-55: its トーナメントにでる menu), a C
// button opens a list of the cup's trainers with what the player has learned about each: its name once reached, its
// team, the moves seen and the speed estimates. Compiled with the game code (battle setup screen, 640x480 stage).
//
// This file keeps the screen's state on the game thread and publishes what it shows each frame; memory_screen.cpp
// draws it with ImGui over the game's picture (as Stadion's and Diaulos's), so nothing it covers stays behind when it
// closes. The trainer pictures and the team's icons are copied from the game into RGBA pictures for it.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "global.h"
#include "controller.h"
#include "game_state.h"
#include "gb_data.h"
#include "variables.h"

#include "text_lookup.h"
#include "enhancements.h"
#include "battle_enhancements.h"
#include "zero_trainer_memory.h"
#include "asset_archive.h"
#include "input.h"
#include "memory_main.h"
#include "poke_icon.h"

#include <hippodrome/summary_card.h>
#include <hippodrome/trainer_memory.h>
#include <hippodrome/window_anim.h>

extern SpeciesInfo D_80064C5C[];
extern struct Controller* gPlayer1Controller;
extern PokeIconRenderer* sMonIconRenderer; // the setup screen's icon renderer (40 slots of 40x40, free_battle_setup)
void PokeIcon_ResetSlots(PokeIconRenderer* renderer); // poke_icon.c
extern u8 D_002F5940[]; // the trainer picture archive the VS screen opens (VsScene_LoadGeoLayout)
extern u8 D_003139C0[];

#define SETUP_STATE_L50_MENU 7
#define SETUP_STATE_L30_CUPS 9

#define MS_BTN_A 0x8000
#define MS_BTN_B 0x4000
#define MS_BTN_DUP 0x0800
#define MS_BTN_DDOWN 0x0400
#define MS_BTN_CUP 0x0008
#define MS_BTN_CDOWN 0x0004
#define MS_BTN_CANY 0x000F

static hu_window_anim sAnim; // expands from its middle, then fills (and empties, then contracts): AGENTS.md principle 2
static s32 sCursor;

// A port string: its translation, else (in the original language) its kana from translations/port_kana.csv, else English.
static const char* Str(const char* id, const char* en) {
    const char* t = Port_Text_LookupId(id);
    if (t != NULL && *t != '\0') return t;
    return (Port_Text_GetLanguage() == PORT_LANG_ORIGINAL) ? Port_Text_KanaOr(id, en) : en;
}

// ---- the highlighted trainer's picture and its team's icons ----

// The VS screen's trainer picture (VsScene_PrepareTeams: file trainerIndex of archive D_002F5940): 64x64 RGBA16,
// loaded once per trainer into a copy of its own. TournamentOpponent_SetUpLv50Round gives a finalist its own
// picture (its index); TournamentOpponent_SetUpLv1To30Round the round's trainer class picture (round + 15).
#define MS_PORTRAIT_SIZE 64
#define MS_PORTRAITS 24
static u8* sPortrait[MS_PORTRAITS];
static u8 sPortraitTried[MS_PORTRAITS];

// The overlays' picture keys (Port_Enh_SetImage): a trainer picture, a species' icon.
#define MS_KEY_PORTRAIT(index) (0x10000u | (u32)(index))
#define MS_KEY_ICON(species) (0x20000u | (u32)(species))

// An RGBA16 picture (N64 byte order: big-endian 5-5-5-1) as RGBA8 for the overlay.
static void PublishRgba16(u32 key, const u8* src, s32 w, s32 h) {
    static u8 sRgba[MS_PORTRAIT_SIZE * MS_PORTRAIT_SIZE * 4];
    s32 i;
    if (src == NULL || w * h > MS_PORTRAIT_SIZE * MS_PORTRAIT_SIZE || Port_Enh_HasImage(key)) return;
    for (i = 0; i < w * h; i++) {
        u16 p = (u16)((src[i * 2] << 8) | src[i * 2 + 1]);
        u8 r = (p >> 11) & 0x1F, g = (p >> 6) & 0x1F, b = (p >> 1) & 0x1F;
        sRgba[i * 4 + 0] = (u8)((r << 3) | (r >> 2));
        sRgba[i * 4 + 1] = (u8)((g << 3) | (g >> 2));
        sRgba[i * 4 + 2] = (u8)((b << 3) | (b >> 2));
        sRgba[i * 4 + 3] = (p & 1) ? 0xFF : 0x00;
    }
    Port_Enh_SetImage(key, sRgba, w, h);
}

static s32 PortraitIndex(s32 cup, s32 trainer) {
    return (cup == ZERO_TM_CUP_L50) ? trainer : trainer + 15;
}

static const u8* Portrait(s32 index) {
    if (index < 0 || index >= MS_PORTRAITS) return NULL;
    if (!sPortraitTried[index]) {
        BinArchive* archive;
        void* file = NULL;
        sPortraitTried[index] = 1;
        // the archive and the file only for the copy: the pool goes back to where the setup screen left it
        MainPool_PushState('TMEM');
        archive = BinArchive_Open(D_002F5940, D_003139C0, 1, 1);
        if (archive != NULL) {
            file = BinArchive_GetFile(archive, index); // (NULL past the archive's files)
        }
        if (file != NULL) {
            sPortrait[index] = (u8*)malloc(MS_PORTRAIT_SIZE * MS_PORTRAIT_SIZE * 2);
            if (sPortrait[index] != NULL) {
                memcpy(sPortrait[index], file, MS_PORTRAIT_SIZE * MS_PORTRAIT_SIZE * 2);
            }
        }
        MainPool_PopState('TMEM');
    }
    return sPortrait[index];
}

// The icons: the setup screen's own renderer draws them (slots 0-5), and each is copied out once it is done. The
// entry screen and the usable Pokémon grid reset its slots when they open, so borrowing them here leaves nothing
// behind.
static s32 sIconKey = -1;
static u8 sIconSpecies[6]; // which species each slot is drawing (0: none)
static u8 sIconWait[6];    // frames left before its picture is copied, once its render is queued
#define MS_ICON 40

static void PumpTeamIcons(s32 key, const ZeroTmView* v) {
    s32 i;
    if (sMonIconRenderer == NULL) return;
    if (key != sIconKey) {
        sIconKey = key;
        PokeIcon_ResetSlots(sMonIconRenderer);
        for (i = 0; i < 6; i++) {
            u8 species = (i < v->teamCount) ? v->team->team[i].species : 0;
            sIconSpecies[i] = 0;
            sIconWait[i] = 0;
            if (species != 0 && !Port_Enh_HasImage(MS_KEY_ICON(species))) {
                // the row's colour behind the model (RGBA5551, as FreeBattle_InitUsableMonGrid passes it)
                PokeIcon_SetSpeciesSlot(sMonIconRenderer, i, species,
                                        ((0x20 >> 3) << 11) | ((0x28 >> 3) << 6) | ((0x40 >> 3) << 1) | 1);
                sIconSpecies[i] = species;
            }
        }
    }
    PokeIcon_ProcessAllSlots(sMonIconRenderer, 0); // renders the icons still waiting (the setup screen's call)
    for (i = 0; i < 6; i++) {
        // the render is queued in this frame's display list: the picture is in the image once the frame has been
        // drawn, so it is copied a few frames later (as the setup screen draws its icons from the next frame on)
        if (sIconSpecies[i] == 0 || (sMonIconRenderer->slots[i].flags & 5)) {
            continue;
        }
        if (sIconWait[i] == 0) {
            sIconWait[i] = 4;
        } else if (--sIconWait[i] == 0) {
            PublishRgba16(MS_KEY_ICON(sIconSpecies[i]), PokeIcon_GetImage((s8*)sMonIconRenderer, i), MS_ICON, MS_ICON);
            sIconSpecies[i] = 0;
        }
    }
}

static s32 ScreenCup(s32 state, s32 cup_cursor, s32* division, s32* rows) {
    if (state == SETUP_STATE_L30_CUPS) {
        *division = (cup_cursor >= 0 && cup_cursor < 4) ? cup_cursor : 0;
        *rows = ZERO_TM_L30_ROUNDS;
        return ZERO_TM_CUP_L30;
    }
    if (state == SETUP_STATE_L50_MENU) {
        *division = 0;
        *rows = ZERO_TM_L50_FINALISTS;
        return ZERO_TM_CUP_L50;
    }
    return 0;
}

s32 PortEnh_MemoryScreenOpen(void) {
    return hu_window_anim_visible(&sAnim);
}

s32 PortEnh_MemoryScreenUpdate(s32 state, s32 cup_cursor) {
    return PortEnh_MemoryScreenUpdateEx(state, cup_cursor, MS_BTN_CANY);
}

s32 PortEnh_MemoryScreenUpdateEx(s32 state, s32 cup_cursor, s32 open_buttons) {
    s32 division, rows;
    s32 cup = ScreenCup(state, cup_cursor, &division, &rows);
    u16 pressed;

    if (!Port_Enh_TrainerMemoryEnabled() || cup == 0 || gPlayer1Controller == NULL) {
        hu_window_anim_reset(&sAnim);
        return 0;
    }
    if (sAnim.expand_frames == 0) {
        hu_window_anim_init(&sAnim, 8, 6);
    }
    Port_Enh_SaveMemory(); // what the last battle learned (writes only when something changed)
    pressed = gPlayer1Controller->buttonPressed;
    if (!hu_window_anim_visible(&sAnim)) {
        if (pressed & open_buttons) {
            hu_window_anim_set(&sAnim, true);
            hu_window_anim_tick(&sAnim);
            sCursor = 0;
            sIconKey = -1;
            return 1; // the press opened the screen; the menu does not see it
        }
        return 0;
    }
    if (sAnim.open) {
        if (pressed & (MS_BTN_B | (MS_BTN_CANY & ~(MS_BTN_CUP | MS_BTN_CDOWN)))) { // B, C-Left or C-Right closes it
            hu_window_anim_set(&sAnim, false);
        } else if (pressed & (MS_BTN_DUP | MS_BTN_CUP)) {
            sCursor = (sCursor + rows - 1) % rows;
        } else if (pressed & (MS_BTN_DDOWN | MS_BTN_CDOWN)) {
            sCursor = (sCursor + 1) % rows;
        }
    }
    hu_window_anim_tick(&sAnim);
    return 1; // (also while it closes: the menu waits until it has)
}

static const char* SpeciesName(u8 species) {
    return (species >= 1 && species <= 151) ? Port_Text_Display(D_80064C5C[species - 1].name) : "";
}

static const char* MoveName(u16 move) {
    return (move >= 1 && move <= 165) ? Port_Text_Display(D_8006A9D4[move - 1].name) : "";
}

// A stored trainer name (the VS screen's two lines) on one line.
static void TrainerName(const hu_tm_trainer* t, char* out, size_t cap) {
    const char* s = Port_Text_Display((const char*)t->name);
    size_t n = 0;
    for (; *s != '\0' && n + 1 < cap; s++) {
        out[n++] = (*s == '\n') ? ' ' : *s;
    }
    out[n] = '\0';
}

// The highlighted trainer's team as the window shows it: each Pokémon's name, level (when its own record or a
// known team gives it), speed estimate and the moves seen.
static void PublishTeam(const ZeroTmView* v, PortEnhMemoryView* out) {
    s32 i, k;

    out->teamCount = (v->teamCount < HU_SIDE_MAX) ? v->teamCount : HU_SIDE_MAX;
    for (i = 0; i < out->teamCount; i++) {
        const hu_tm_mon* team_mon = &v->team->team[i];
        const hu_tm_mon* own = (v->own != NULL) ? hu_tm_find_mon(v->own, team_mon->species) : NULL;
        PortEnhMemoryMon* m = &out->team[i];

        snprintf(m->name, sizeof m->name, "%s", SpeciesName(team_mon->species));
        m->level = (own != NULL || v->team == v->own) ? team_mon->level : 0;
        m->icon = Port_Enh_HasImage(MS_KEY_ICON(team_mon->species)) ? MS_KEY_ICON(team_mon->species) : 0;
        if (own != NULL && (own->flags & HU_TM_MON_HAS_SPEED)) {
            // as it stands under the current Stat Exp difficulty (the stored one is kept with its own clamp)
            u16 se_lo, se_hi;
            u8 sp = own->species;
            PortEnh_OpponentStatExpBounds(0, &se_lo, &se_hi);
            m->speed = own->speed;
            hu_tm_mon_speed(own, (sp >= 1 && sp <= 151) ? gSpeciesData[sp - 1].baseSpeed : 0, se_lo, se_hi, &m->speed);
            m->hasSpeed = 1;
        }
        // the moves seen; the others as dashes (moves are per cup, so only this trainer's own record)
        for (k = 0; k < HU_CARD_MOVES; k++) {
            m->moveTypes[k] = HU_TYPE_UNKNOWN;
            if (own != NULL && own->moves[k] != 0 && (own->seen & (1 << k))) {
                snprintf(m->moves[k], sizeof m->moves[k], "%s", MoveName(own->moves[k]));
                m->moveTypes[k] = PortEnh_MoveHuType(own->moves[k]);
            } else if (team_mon->moves[k] == 0 && v->team == v->own) {
                m->moves[k][0] = '\0'; // an empty slot
            } else {
                strcpy(m->moves[k], "-");
            }
        }
    }
}

void PortEnh_MemoryScreenDraw(s32 state, s32 cup_cursor) {
    PortEnh_MemoryScreenDrawEx(state, cup_cursor, 0);
}

void PortEnh_MemoryScreenDrawEx(s32 state, s32 cup_cursor, s32 hint_c_left) {
    static PortEnhMemoryView v;
    s32 division, rows;
    s32 cup = ScreenCup(state, cup_cursor, &division, &rows);
    const hu_tm* tm;
    s32 i;

    if (!Port_Enh_TrainerMemoryEnabled() || cup == 0) {
        return;
    }
    tm = Port_Enh_Memory();
    memset(&v, 0, sizeof v);
    v.open = hu_window_anim_visible(&sAnim);
    v.hintCLeft = hint_c_left;
    v.size = hu_window_anim_size(&sAnim);
    v.fill = hu_window_anim_fill(&sAnim);
    v.rows = (rows < PORT_MEM_ROWS) ? rows : PORT_MEM_ROWS;
    v.cursor = sCursor;
    if (v.open) {
        ZeroTmView cur;
        for (i = 0; i < v.rows; i++) {
            ZeroTmView row = ZeroTm_View(tm, cup, division, i);
            v.reached[i] = row.reached ? 1 : 0;
            if (row.reached) {
                TrainerName(row.own, v.rowNames[i], sizeof v.rowNames[i]);
            }
        }
        cur = ZeroTm_View(tm, cup, division, sCursor);
        if (cur.reached) {
            u32 key = MS_KEY_PORTRAIT(PortraitIndex(cup, sCursor));
            PublishRgba16(key, Portrait(PortraitIndex(cup, sCursor)), MS_PORTRAIT_SIZE, MS_PORTRAIT_SIZE);
            v.portrait = Port_Enh_HasImage(key) ? key : 0;
        }
        PublishTeam(&cur, &v);
        if (hu_window_anim_is_open(&sAnim)) {
            PumpTeamIcons((cup << 8) | (division << 5) | sCursor, &cur);
        }
    }
    Port_Enh_PublishMemory(&v);
}

// ---- prewarm ----

void PortEnh_MemoryScreenPrewarm(void) {
    if (Port_Enh_TrainerMemoryEnabled()) {
        Port_Enh_Memory(); // the file, read now rather than on the first open (the overlay font needs no glyphs built)
    }
}
