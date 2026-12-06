// Seeded Lv. 50 tournament (hippodrome-utils docs/specs/game_specific/0/SEEDED_LV_50_TOURNAMENT.md): on the screen right
// before the player picks their Pokémon for the Lv. 50-55 Tournament (its トーナメントにでる menu), Z opens a window
// where the player types a seed; the tournament's eight opponents then come in the order that seed gives.
//
// What a seed is: the state of the game's random number generator (libultra guRandom, game/lib/ultralib/src/gu/random.c)
// at the moment the game picks round 1's finalist (TournamentOpponent_PickUnfacedFinalist). Each later round picks
// from where the previous pick left the generator, as if nothing else had drawn from it in between (in the game the
// battles do, which is why the order is otherwise random). The picks use the game's own rule: a draw & 0xF, 15 drawn
// again, a finalist already met drawn again.
//
// Only seeds the game can produce are accepted: guRandom's state is (x * (x + 1)) >> 2 of a 32-bit x, so it is always
// below 2^30, and from the power-on seed 174823885 it goes through every value below 2^30 (its period is exactly 2^30,
// checked by running it). So the seeds are exactly 0 to 3FFFFFFF.
//
// A seeded tournament keeps its seed when it is suspended (a file beside the save, enhancements.cpp), and the seed
// round 1 started with is used for all eight rounds even if the setting changes in between. Compiled with the game
// code (battle setup screen, 640x480 stage).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "global.h"
#include "controller.h"
#include "game_state.h"

#include "text_lookup.h"
#include "enhancements.h"
#include "battle_enhancements.h"
#include "enh_draw.h"

extern struct Controller* D_800603C0; // gPlayer1Controller
void Audio_PlaySystemSound(s32 id);
void Port_GuRandomSeed(unsigned int seed);  // game/lib/ultralib/src/gu/random.c (PORT_LV50_SEED_CHECK only)
unsigned int Port_GuRandomPeekSeed(void);
s32 TournamentOpponent_PickUnfacedFinalist(SessionContext* session); // nintendo_cup_teams.c

#define SETUP_STATE_L50_MENU 7

#define LS_BTN_A 0x8000
#define LS_BTN_B 0x4000
#define LS_BTN_Z 0x2000
#define LS_BTN_DUP 0x0800
#define LS_BTN_DDOWN 0x0400
#define LS_BTN_DLEFT 0x0200
#define LS_BTN_DRIGHT 0x0100
#define LS_BTN_CUP 0x0008
#define LS_BTN_CDOWN 0x0004
#define LS_BTN_CLEFT 0x0002
#define LS_BTN_CRIGHT 0x0001

#define LS_ROUNDS 8
#define LS_DIGITS 8

static s32 sLogChecked;
static s32 sLog;

static s32 Log(void) {
    if (!sLogChecked) {
        sLogChecked = 1;
        sLog = getenv("PORT_ENH_LOG") != NULL;
    }
    return sLog;
}

// ---- the order a seed gives ----

static u32 SeedNext(u32* x) { // guRandom
    u32 t = (*x << 2) + 2;
    t *= t + 1;
    *x = t >> 2;
    return *x;
}

// The finalist (0-14) of each round, and the generator's state before each round's pick (`starts`, may be NULL).
static void SeedOrder(u32 seed, s8 order[LS_ROUNDS], u32 starts[LS_ROUNDS]) {
    u32 x = seed;
    s32 r, i, found, pick;

    for (r = 0; r < LS_ROUNDS; r++) {
        if (starts != NULL) {
            starts[r] = x;
        }
        do { // TournamentOpponent_PickUnfacedFinalist
            found = FALSE;
            do {
                pick = (SeedNext(&x) & 0xFFFF) & 0xF; // MathUtil_Random16() & 0xF
            } while (pick == 15);
            for (i = 0; i < r; i++) {
                if (pick == order[i]) {
                    found = TRUE;
                    break;
                }
            }
        } while (found);
        order[r] = (s8)pick;
    }
}

// ---- the tournament under way ----

static s32 sTourSeeded; // the tournament under way was started (or resumed) with a seed
static u32 sTourSeed;

s32 PortEnh_Lv50SeededPick(SessionContext* session) {
    s32 round = session->roundOrDemoId - 1;
    s8 order[LS_ROUNDS];
    u32 starts[LS_ROUNDS];
    s32 i;

    if (round == 0) { // a new tournament takes the seed set now
        u32 seed = 0;
        sTourSeeded = Port_Enh_SeededLv50Enabled() && Port_Enh_Lv50Seed(&seed);
        sTourSeed = seed;
        if (Log()) {
            if (sTourSeeded) {
                SeedOrder(sTourSeed, order, NULL);
                printf("[lv50-seed] tournament seed %08X order %d %d %d %d %d %d %d %d\n", (unsigned)sTourSeed, order[0],
                       order[1], order[2], order[3], order[4], order[5], order[6], order[7]);
            } else {
                printf("[lv50-seed] tournament not seeded\n");
            }
            fflush(stdout);
        }
    }
    if (!sTourSeeded || !Port_Enh_SeededLv50Enabled() || round < 0 || round >= LS_ROUNDS) {
        return -1;
    }
    SeedOrder(sTourSeed, order, starts);
    if (getenv("PORT_LV50_SEED_CHECK") != NULL) {
        // test aid: the game's own pick from the same generator state must agree (it changes guRandom's state, so
        // only for tests)
        u32 saved = Port_GuRandomPeekSeed();
        s32 game;
        Port_GuRandomSeed(starts[round]);
        game = TournamentOpponent_PickUnfacedFinalist(session);
        Port_GuRandomSeed(saved);
        printf("[lv50-seed] check round %d: seeded %d, game's own pick %d %s\n", round + 1, order[round], game,
               game == order[round] ? "OK" : "MISMATCH");
        fflush(stdout);
    }
    for (i = 0; i < round; i++) {
        if (session->opponentHistory[0][i] == order[round]) {
            // (a suspended tournament resumed with another seed's file: never meet a finalist twice)
            if (Log()) {
                printf("[lv50-seed] round %d: finalist %d already met, random pick\n", round + 1, order[round]);
                fflush(stdout);
            }
            return -1;
        }
    }
    if (Log()) {
        printf("[lv50-seed] round %d: finalist %d\n", round + 1, order[round]);
        fflush(stdout);
    }
    return order[round];
}

void PortEnh_Lv50SeedSuspend(SessionContext* session) {
    if (session->mode == 1) {
        Port_Enh_WriteSuspendedLv50Seed(sTourSeeded, sTourSeed);
    }
}

void PortEnh_Lv50SeedResume(SessionContext* session) {
    u32 seed = 0;
    if (session->mode != 1) {
        return;
    }
    sTourSeeded = Port_Enh_ReadSuspendedLv50Seed(&seed);
    sTourSeed = seed;
    if (Log()) {
        printf("[lv50-seed] resumed round %d, %s %08X\n", session->roundOrDemoId, sTourSeeded ? "seed" : "no seed",
               (unsigned)seed);
        fflush(stdout);
    }
}

// ---- the seed window ----

static s32 sOpen;    // shown (also while it opens and closes)
static s32 sClosing; // closing: the window empties, then contracts
static s32 sAnim;    // 0 closed .. LS_EXPAND + LS_FILL fully open
static s32 sCursor;  // the digit being changed, 0 = the leftmost
static u8 sDigits[LS_DIGITS];

// opens as the game's windows do: expands from its middle, then fills (hippodrome-utils AGENTS.md, principle 2)
#define LS_EXPAND 8
#define LS_FILL 6
#define LS_WIN_X 120.0f
#define LS_WIN_W 400.0f
#define LS_WIN_Y 150.0f
#define LS_WIN_H 200.0f
static f32 sFade = 1.0f;

// A port string: its translation, else the original language's kana, else English.
static const char* Str(const char* id, const char* kana, const char* en) {
    const char* t = Port_Text_LookupId(id);
    if (t != NULL && *t != '\0') return t;
    return (Port_Text_GetLanguage() == PORT_LANG_ORIGINAL) ? kana : en;
}

static void SetDigits(u32 seed) {
    s32 i;
    for (i = 0; i < LS_DIGITS; i++) {
        sDigits[i] = (seed >> (4 * (LS_DIGITS - 1 - i))) & 0xF;
    }
}

static u32 DigitsValue(void) {
    u32 v = 0;
    s32 i;
    for (i = 0; i < LS_DIGITS; i++) {
        v = (v << 4) | sDigits[i];
    }
    return v;
}

// the highest value the digit at `i` can take: the first only goes to 3 (seeds stop at 3FFFFFFF)
static u8 DigitMax(s32 i) {
    return (i == 0) ? (u8)(PORT_LV50_SEED_MAX >> 28) : 0xF;
}

s32 PortEnh_Lv50SeedUpdate(s32 state, s32 busy) {
    u16 pressed;

    if (!Port_Enh_SeededLv50Enabled() || state != SETUP_STATE_L50_MENU || D_800603C0 == NULL) {
        sOpen = sClosing = sAnim = 0;
        return 0;
    }
    pressed = D_800603C0->buttonPressed;
    if (!sOpen) {
        if ((pressed & LS_BTN_Z) && !busy && !PortEnh_MemoryScreenOpen()) {
            u32 seed;
            if (!Port_Enh_Lv50Seed(&seed)) {
                seed = 0;
            }
            SetDigits(seed);
            sOpen = 1;
            sClosing = 0;
            sAnim = 0;
            sCursor = 0;
            Audio_PlaySystemSound(2);
            return 1; // the press opened the window; the menu does not see it
        }
        return 0;
    }
    if (sClosing) {
        if (--sAnim <= 0) {
            sOpen = sClosing = sAnim = 0;
        }
        return 1;
    }
    if (sAnim < LS_EXPAND + LS_FILL) {
        sAnim++;
        return 1; // no input while it opens
    }
    if (pressed & LS_BTN_A) { // set the seed shown
        Port_Enh_SetLv50Seed(1, DigitsValue());
        Audio_PlaySystemSound(2);
        sClosing = 1;
    } else if (pressed & LS_BTN_Z) { // no seed: the game's own random order
        Port_Enh_SetLv50Seed(0, 0);
        Audio_PlaySystemSound(3);
        sClosing = 1;
    } else if (pressed & LS_BTN_B) { // leave it as it was
        Audio_PlaySystemSound(3);
        sClosing = 1;
    } else if (pressed & (LS_BTN_DLEFT | LS_BTN_CLEFT)) {
        sCursor = (sCursor + LS_DIGITS - 1) % LS_DIGITS;
        Audio_PlaySystemSound(1);
    } else if (pressed & (LS_BTN_DRIGHT | LS_BTN_CRIGHT)) {
        sCursor = (sCursor + 1) % LS_DIGITS;
        Audio_PlaySystemSound(1);
    } else if (pressed & (LS_BTN_DUP | LS_BTN_CUP)) {
        sDigits[sCursor] = (sDigits[sCursor] >= DigitMax(sCursor)) ? 0 : sDigits[sCursor] + 1;
        Audio_PlaySystemSound(1);
    } else if (pressed & (LS_BTN_DDOWN | LS_BTN_CDOWN)) {
        sDigits[sCursor] = (sDigits[sCursor] == 0) ? DigitMax(sCursor) : sDigits[sCursor] - 1;
        Audio_PlaySystemSound(1);
    }
    return 1;
}

static void LsRect(f32 x, f32 y, f32 w, f32 h, u8 r, u8 g, u8 b, u8 a) {
    Enh_Rect(x, y, w, h, r, g, b, (u8)(a * sFade));
}

static f32 LsText(f32 x, f32 y, f32 height, f32 max_width, const char* utf8, u8 r, u8 g, u8 b, u8 a) {
    return Enh_Text(x, y, height, max_width, utf8, r, g, b, (u8)(a * sFade));
}

// an arrow head 12 wide, 6 tall, centred on cx, pointing up (dir < 0) or down
static void LsArrow(f32 cx, f32 y, s32 dir) {
    s32 row;
    for (row = 0; row < 6; row++) {
        f32 half = (dir < 0) ? row + 1.0f : 6.0f - row;
        LsRect(cx - half, y + row, half * 2, 1.0f, 0xF8, 0xD8, 0x30, 0xFF);
    }
}

static void LsCentered(f32 y, f32 height, const char* utf8, u8 r, u8 g, u8 b) {
    f32 w = Enh_TextWidth(height, utf8);
    f32 max = LS_WIN_W - 24.0f;
    if (w > max) {
        w = max;
    }
    LsText(LS_WIN_X + (LS_WIN_W - w) / 2, y, height, max, utf8, r, g, b, 0xFF);
}

void PortEnh_Lv50SeedDraw(s32 state) {
    static const char kHex[] = "0123456789ABCDEF";
    char buf[48];
    s32 i;

    if (!Port_Enh_SeededLv50Enabled() || state != SETUP_STATE_L50_MENU) {
        return;
    }
    Enh_Begin();
    if (!sOpen) {
        // the hint, above the trainer memory's (bottom right), with the seed in use; not over the memory screen
        u32 seed;
        const char* hint;
        f32 w;
        if (PortEnh_MemoryScreenOpen()) {
            Enh_End();
            return;
        }
        if (Port_Enh_Lv50Seed(&seed)) {
            snprintf(buf, sizeof buf, "%s %08X", Str("PORT_LV50_SEED_HINT_SET", "Ｚ：シード", "Z: Seed"),
                     (unsigned)seed);
            hint = buf;
        } else {
            hint = Str("PORT_LV50_SEED_HINT", "Ｚ：シードを いれる", "Z: Enter a seed");
        }
        w = Enh_TextWidth(14.0f, hint);
        Enh_Rect(620.0f - w - 12.0f, 400.0f, w + 12.0f, 22.0f, 0, 0, 0, 0xA0);
        Enh_Text(620.0f - w - 6.0f, 404.0f, 14.0f, 0, hint, 0xFF, 0xFF, 0xFF, 0xFF);
        Enh_End();
        return;
    }
    {
        f32 e = (sAnim >= LS_EXPAND) ? 1.0f : (f32)sAnim / LS_EXPAND;
        f32 w = LS_WIN_W * e, h = LS_WIN_H * e;
        f32 x = LS_WIN_X + (LS_WIN_W - w) / 2, y = LS_WIN_Y + (LS_WIN_H - h) / 2;
        Enh_Rect(x, y, w, h, 0x08, 0x0C, 0x18, 0xF0);
        Enh_Rect(x, y, w, 2.0f, 0xF8, 0xD8, 0x30, 0xFF);
        sFade = (sAnim <= LS_EXPAND) ? 0.0f : (f32)(sAnim - LS_EXPAND) / LS_FILL;
        if (sFade <= 0.0f) {
            Enh_End();
            return;
        }
    }
    LsCentered(LS_WIN_Y + 12.0f, 18.0f, Str("PORT_LV50_SEED_TITLE", "たいせんじゅんの シード", "Battle order seed"), 0xFF,
               0xFF, 0xFF);
    // the digits, the one being changed boxed, with arrows above and below it
    {
        const f32 cell = 34.0f, gap = 4.0f, dh = 32.0f;
        const f32 total = LS_DIGITS * cell + (LS_DIGITS - 1) * gap;
        const f32 x0 = LS_WIN_X + (LS_WIN_W - total) / 2;
        const f32 dy = LS_WIN_Y + 66.0f;
        for (i = 0; i < LS_DIGITS; i++) {
            f32 cx = x0 + i * (cell + gap);
            char d[2] = { kHex[sDigits[i] & 0xF], '\0' };
            f32 tw = Enh_TextWidth(dh - 6.0f, d);
            if (i == sCursor) {
                LsRect(cx, dy - 3.0f, cell, dh + 6.0f, 0x30, 0x50, 0x90, 0xFF);
                LsArrow(cx + cell / 2, dy - 13.0f, -1);
                LsArrow(cx + cell / 2, dy + dh + 7.0f, 1);
            } else {
                LsRect(cx, dy - 3.0f, cell, dh + 6.0f, 0x20, 0x28, 0x40, 0xC0);
            }
            LsText(cx + (cell - tw) / 2, dy + 2.0f, dh - 6.0f, 0, d, 0xFF, 0xFF, 0xFF, 0xFF);
        }
    }
    {
        u32 seed;
        if (Port_Enh_Lv50Seed(&seed)) {
            snprintf(buf, sizeof buf, "%s %08X", Str("PORT_LV50_SEED_CURRENT", "いまの シード：", "Current seed:"),
                     (unsigned)seed);
            LsCentered(LS_WIN_Y + 128.0f, 14.0f, buf, 0xC0, 0xC0, 0xC0);
        } else {
            LsCentered(LS_WIN_Y + 128.0f, 14.0f,
                       Str("PORT_LV50_SEED_NONE", "いまは シードなし（ランダム）", "No seed now (random order)"), 0xC0,
                       0xC0, 0xC0);
        }
    }
    LsCentered(LS_WIN_Y + 152.0f, 14.0f,
               Str("PORT_LV50_SEED_KEYS1", "ひだり・みぎ：けた　うえ・した：かえる", "Left/Right: Digit  Up/Down: Change"), 0xE0, 0xE0,
               0xE0);
    LsCentered(LS_WIN_Y + 172.0f, 14.0f,
               Str("PORT_LV50_SEED_KEYS2", "Ａ：けってい　Ｚ：シードなし　Ｂ：もどる", "A: Set  Z: No seed  B: Back"),
               0xE0, 0xE0, 0xE0);
    sFade = 1.0f;
    Enh_End();
}
