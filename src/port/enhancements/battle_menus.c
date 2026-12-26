// Three enhancements on the battle's command menus (hippodrome-utils docs/specs), all off by default. Compiled with the
// game code (they read the battle structs and draw with the battle HUD's own panels).
//
// Mid-battle move description (MIDBATTLE_MOVE_DESCRIPTION): in the fight menu, holding a D-pad direction shows the
// move on the C button of that direction (Up = C-Up, ...): its type, power, accuracy and description, as the てもち
// summary's moves page has them. The window sits under the side's menu bar (or under the move list while R is held).
//
// Order queueing (ORDER_QUEUEING): while the turn plays out, Z opens a copy of the command menu: A the moves, B the
// party, then the game's own pick buttons (moves: the C buttons; party: C-Up / C-Right / C-Down with three brought,
// C-Up C-Left B C-Right C-Down A with six) queue the order, L goes back a step and Z closes it and drops the order.
// When the side's next command menu comes up the order is entered for it by pressing the same buttons the player
// would, so the game checks it as usual: the menu opens on the first frame and the order is picked on frame
// kQueuePickTimer of the command timer. The COM locks its own order in at frame 90, or at frame 10 once the player
// has picked (BattleScene_ApplyCpuChoice), so a pick by frame 9 starts the turn exactly as early as mashing the
// buttons does, and the frames before it are the time Z has to take the order back. An order that can no longer be given (the Pokémon fainted, is asleep, frozen
// or locked into a move, the move has no PP left or is disabled, the party member fainted) is dropped when the command
// menu comes up, never while the turn plays out: the battle works the whole turn out before showing it, so closing the
// window then would tell the player what the screen has not shown yet. The party panels show the HP the HUD shows.
//
// The queue takes input whenever the side is not being asked for its action: while the moves play out, while the
// replacement for a fainted Pokémon is sent out (the order is for the newcomer: the battle loads its moves and HP at the
// pick, only faintState waits for its model), while the COM picks its own replacement, and while the camera brings the
// command menu in (so Z can still take an order back then). The window sits where the side's command menu comes up and
// is gone the moment that menu appears. With no PP left the C buttons queue Struggle, as A on the game's "no moves"
// caption picks it.
//
// Combo button (COMBO_BUTTON): the input side is os_devices.cpp (FilterPads, hu_combo_update); here the menus say where
// each controller is (Port_Input_ComboContext, every frame) and draw the glyphs. The move menu and a switch menu for
// three are HU_COMBO_CTX_PICK, a switch menu for six HU_COMBO_CTX_PICK_WIDE (A and B pick party members: B on L, A on
// R; Start is L and Z is R in both), the order queue's copies of them HU_COMBO_CTX_QUEUE_PICK(_WIDE) (Z keeps
// cancelling the order there); anywhere else in a battle HUD frame is HU_COMBO_CTX_BATTLE (Guard
// keeps the C buttons for LZ there). While Map's combo is on, the move panel's C icons and the switch panel's button
// icons show the buttons that press them now (PortEnh_ComboIcon, from menu_panels.c).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "global.h"
#include "fragments/battle/battle.h"
#include "game_state.h"
#include "variables.h"
#include "gfx_buffer.h"
#include "gfx_rect.h"
#include "graphics_textures.h"

#include "StadionPort.h"
#include "text_lookup.h"
#include "enhancements.h"
#include "battle_enhancements.h"
#include "enh_draw.h"

#include <hippodrome/combo_button.h>
#include <hippodrome/move_description.h>
#include <hippodrome/order_queue.h>
#include <hippodrome/window_anim.h>

extern f32 D_FLT_82199EB0; // the command phase's frame timer (BattleMenu_TickCommandTimer)
// D_8218B008 / D_8218B014 (battle.h, s8): the menus' gradient colours, 3 bytes per controller port
#define MENU_TOP(port) ((Color_RGB8*)(&D_8218B008 + (port) * 3))
#define MENU_BOTTOM(port) ((Color_RGB8*)(&D_8218B014 + (port) * 3))
void BattleMenu_DrawCommandMenu(ActivePokemon* arg0, s16 arg1, s16 arg2, s32 arg3);
void BattleMenu_DrawCommandMenuNoRun(ActivePokemon* arg0, s16 arg1, s16 arg2, s32 arg3); // hud_status_boxes.c
void BattleMenu_DrawMovePanel(ActivePokemon* arg0, s16 arg1, s16 arg2, s32 arg3);
void BattleMenu_DrawSwitchPanel(ActivePokemon* arg0, s16 arg1, s16 arg2, s32 arg3);
void BattleMenu_DrawRosterPanel(TeamRoster* roster, s16 x, s16 y, s32 color_index);
s32 BattleMenu_MustStruggle(ActivePokemon* arg0); // command_menu.c: no non-disabled move has PP left
void BattleAnim_PlaySoundEffect1(void); // the battle menus' cursor sound
void BattleAnim_PlaySoundEffect2(void); // their confirm sound
void BattleAnim_PlaySoundEffect3(void); // their back sound
s32 Type_ToTableIndex(s32 type);

typedef struct TypeName { // D_80066AD8: the 16 type names and their colours (as the てもち summary draws them)
    const char* str;
    u8 r, g, b, a;
} TypeName;
extern TypeName D_80066AD8[16];

#define BM_BTN_A 0x8000
#define BM_BTN_B 0x4000
#define BM_BTN_Z 0x2000
#define BM_BTN_DUP 0x0800
#define BM_BTN_DDOWN 0x0400
#define BM_BTN_DLEFT 0x0200
#define BM_BTN_DRIGHT 0x0100
#define BM_BTN_L 0x0020
#define BM_BTN_R 0x0010
#define BM_BTN_CUP 0x0008
#define BM_BTN_CDOWN 0x0004
#define BM_BTN_CLEFT 0x0002
#define BM_BTN_CRIGHT 0x0001

static const u16 kMoveButton[4] = { BM_BTN_CUP, BM_BTN_CRIGHT, BM_BTN_CDOWN, BM_BTN_CLEFT }; // slot -> C button
static const u16 kSwitch3[3] = { BM_BTN_CUP, BM_BTN_CRIGHT, BM_BTN_CDOWN };                  // party slot -> button
static const u16 kSwitch6[6] = { BM_BTN_CUP, BM_BTN_CLEFT, BM_BTN_B, BM_BTN_CRIGHT, BM_BTN_CDOWN, BM_BTN_A };

static u32 sFrame; // counts the battle's HUD frames
static void ComboContextForSide(struct ActivePokemon* a, s32 context); // (combo button, below)

// A port string: its translation, else (in the original language) its kana from translations/port_kana.csv, else English.
static const char* Str(const char* id, const char* en) {
    const char* t = Port_Text_LookupId(id);
    if (t != NULL && *t != '\0') return t;
    return (Port_Text_GetLanguage() == PORT_LANG_ORIGINAL) ? Port_Text_KanaOr(id, en) : en;
}

static s32 SideOf(ActivePokemon* a) {
    return BattleScene_GetParticipantSideIndex(a) != 0;
}

static s32 BattleIsDemo(void) { // the attract demos and the showcase modes (as battle_enhancements.c)
    u8 m = gSessionContext.mode;
    return m == 3 || m == 5 || m == 6 || m >= 16;
}

static s32 IsHumanSide(ActivePokemon* a) {
    return !BattleIsDemo() && a != NULL && a->teamRoster != NULL && !(a->teamRoster->isHuman & 2) && a->side->tagTeamSize == 1U; // bit 1: a COM (2 Free Battle, 3 tournament)
}

// Order queueing is for battles against the COM only: with a human on both sides the queue window would show your next
// order on the shared screen while the turn plays out.
static s32 QueueAllowed(ActivePokemon* a, ActivePokemon* foe) {
    return IsHumanSide(a) && foe != NULL && foe->teamRoster != NULL && (foe->teamRoster->isHuman & 2);
}

static s32 ColorIndex(ActivePokemon* a) { // the side's menu colour (its controller port), as the HUD picks it
    return a->side->teamMember[a->thumbnail.shownTeamMemberIndex]->controllerPort;
}

static s32 MoveUsable(ActivePokemon* a, s32 slot) { // a move the C button can pick (BattleMenu_HandleMoveButtons)
    u8 m = a->state.runtime.moves[slot];
    return m != 0 && m < 0xA6;
}

#define STRUGGLE_SLOT 4 // the order "Struggle" (state.moveIndex 4, what A on BattleMenu_HandleNoUsableMoves' caption picks)
#define MOVE_STRUGGLE 0xA5

static s32 MoveLegal(ActivePokemon* a, s32 slot) { // and that BattleMenu_TryConfirmMove takes
    u8 flags = a->state.runtime.disabledMoveState;
    if (slot == STRUGGLE_SLOT) {
        return BattleMenu_MustStruggle(a) != 0;
    }
    if (slot < 0 || slot > 3 || !MoveUsable(a, slot) || !(a->state.runtime.pp[slot] & 0x3F)) {
        return 0;
    }
    return !((flags & 0xF) && ((flags >> 4) == slot));
}

static s32 SwitchLegal(ActivePokemon* a, s32 slot) { // a party member BattleMenu_HandleSwitchButtons would send in
    TeamRoster* team = a->side->teamMember[0];
    return slot >= 0 && slot < team->numberOfPokemonBrought && team->pokemonPicked[slot].hp != 0 &&
           (u32)slot != (u32)a->state.rosterIndex;
}

// =============================================================================================================
// Mid-battle move description
// =============================================================================================================

static hu_move_desc sDesc[2];
static u32 sDescFrame[2]; // sFrame + 1 of the last frame the side's fight menu read its buttons
static s32 sDescInit;

void PortEnh_MoveMenuInput(ActivePokemon* a) {
    static const int8_t slot_of[4] = { 0, 1, 2, 3 }; // up, right, down, left: the C buttons' slots
    s32 s;
    u16 held;
    u8 dirs = 0;
    u8 usable = 0;
    s32 i;

    if (!Port_Enh_MoveDescriptionsEnabled() || !IsHumanSide(a) || a->state.controller == NULL) {
        return;
    }
    s = SideOf(a);
    if (!sDescInit) {
        hu_move_desc_init(&sDesc[0], 5, 3);
        hu_move_desc_init(&sDesc[1], 5, 3);
        sDescInit = 1;
    }
    held = a->state.controller->buttonDown;
    if (held & BM_BTN_DUP) dirs |= HU_DPAD_UP;
    if (held & BM_BTN_DRIGHT) dirs |= HU_DPAD_RIGHT;
    if (held & BM_BTN_DDOWN) dirs |= HU_DPAD_DOWN;
    if (held & BM_BTN_DLEFT) dirs |= HU_DPAD_LEFT;
    for (i = 0; i < 4; i++) {
        if (MoveUsable(a, i)) usable |= 1 << i;
    }
    if (hu_move_desc_update(&sDesc[s], dirs, slot_of, usable)) {
        BattleAnim_PlaySoundEffect1();
    }
    sDescFrame[s] = sFrame + 1;
}

// Draws the description window of side `s` (its frame scaled by `size` about its middle, contents at `fill`).
static void DrawMoveDescription(ActivePokemon* a, s32 s, s32 slot, f32 size, f32 fill) {
    const f32 W = 200.0f, H = 58.0f;
    s32 move = a->state.runtime.moves[slot];
    s32 port = ColorIndex(a);
    f32 x = 96.0f, y;
    f32 w = W * size, h = H * size;
    MoveData* data;
    TypeName* type;
    char buf[64];
    const char* desc;
    u8 alpha = (u8)(0xFF * fill);

    if (s == 0) {
        y = (a->state.showingCommandOptions == 1) ? 15.0f + 56.0f + 4.0f : 15.0f + 18.0f + 3.0f;
    } else {
        x = (a->state.showingCommandOptions == 1) ? 25.0f : 98.0f;
        y = (a->state.showingCommandOptions == 1) ? 166.0f - 4.0f - H : 206.0f - 3.0f - H;
    }
    if (w < 2.0f || h < 2.0f || move <= 0 || move > 165) {
        return;
    }
    // the battle menus' own gradient in the side's colour, then a thin light border
    Battle_DrawGradientRectWrapper((s32)(x + (W - w) * 0.5f), (s32)(y + (H - h) * 0.5f), (s32)w, (s32)h,
                                   MENU_TOP(port), MENU_BOTTOM(port));
    Enh_Begin();
    {
        f32 fx = x + (W - w) * 0.5f, fy = y + (H - h) * 0.5f;
        Enh_Rect(fx - 1.0f, fy - 1.0f, w + 2.0f, 1.0f, 0xE8, 0xE8, 0xF8, 0xFF);
        Enh_Rect(fx - 1.0f, fy + h, w + 2.0f, 1.0f, 0xE8, 0xE8, 0xF8, 0xFF);
        Enh_Rect(fx - 1.0f, fy, 1.0f, h, 0xE8, 0xE8, 0xF8, 0xFF);
        Enh_Rect(fx + w, fy, 1.0f, h, 0xE8, 0xE8, 0xF8, 0xFF);
    }
    if (alpha == 0) {
        Enh_End();
        return;
    }
    data = &gMoveData[move - 1];
    type = &D_80066AD8[Type_ToTableIndex(data->type) & 15];
    {
        // タイプ／ <type>   いりょく／ <power>   めいちゅう／ <accuracy>%: the summary's labels and values, in three
        // columns (squeezed to fit, as translated labels are on the summary)
        const f32 th = 8.5f, ty = y + 4.0f;
        const f32 col[4] = { x + 6.0f, x + 78.0f, x + 136.0f, x + W - 5.0f };
        f32 tx;
        tx = col[0] + Enh_Text(col[0], ty, th, 40.0f, Str("SUMMARY_TYPE", "Type/"), 0xFF, 0xC8, 0xC8,
                               alpha);
        Enh_Text(tx, ty, th, col[1] - 3.0f - tx, Port_Text_Display(type->str), type->r, type->g, type->b, alpha);
        tx = col[1] + Enh_Text(col[1], ty, th, 40.0f, Str("SUMMARY_POWER", "Power/"), 0xFF, 0xC8,
                               0xC8, alpha);
        if (data->power >= 2) {
            snprintf(buf, sizeof buf, "%d", data->power);
        } else {
            snprintf(buf, sizeof buf, "---");
        }
        Enh_Text(tx, ty, th, col[2] - 3.0f - tx, buf, 0xFF, 0xFF, 0xFF, alpha);
        tx = col[2] + Enh_Text(col[2], ty, th, 40.0f, Str("SUMMARY_ACCURACY", "Accuracy/"), 0xFF,
                               0xC8, 0xC8, alpha);
        snprintf(buf, sizeof buf, "%d%%", (((data->accuracy * 100) / 255) + 2) / 5 * 5);
        Enh_Text(tx, ty, th, col[3] - tx, buf, 0xFF, 0xFF, 0xFF, alpha);
    }
    // the description: its own line breaks (the translations are reflowed for the summary's box, which is as wide)
    desc = Port_Text_Display(D_8006A9D4[move - 1].description);
    {
        f32 ly = y + 17.0f;
        char line[256];
        while (desc != NULL && *desc != '\0' && ly < y + H - 9.0f) {
            const char* nl = strchr(desc, '\n');
            size_t n = (nl != NULL) ? (size_t)(nl - desc) : strlen(desc);
            if (n >= sizeof line) n = sizeof line - 1;
            memcpy(line, desc, n);
            line[n] = '\0';
            Enh_Text(x + 6.0f, ly, 10.0f, W - 12.0f, line, 0xFF, 0xFF, 0xFF, alpha);
            ly += 12.5f;
            desc = (nl != NULL) ? nl + 1 : NULL;
        }
    }
    Enh_End();
}

static void MoveDescriptionFrame(void) {
    s32 s;
    if (!sDescInit) {
        return;
    }
    for (s = 0; s < 2; s++) {
        ActivePokemon* a = sActivePokemon[s];
        s32 slot;
        if (a == NULL) continue;
        if (sDescFrame[s] != sFrame + 1 && sDescFrame[s] != sFrame) {
            // the fight menu did not read its buttons this frame: it is gone, the window closes
            hu_move_desc_close(&sDesc[s]);
        }
        slot = hu_move_desc_shown(&sDesc[s]);
        if (slot < 0 || sBattleScene.scene->mode != 1 || a->state.selectedCommandOption == 3) {
            if (slot >= 0 && a->state.selectedCommandOption == 3) hu_move_desc_reset(&sDesc[s]); // picked: gone
            continue;
        }
        if (s == 0) gDPPortAnchorLeft(gDisplayListHead++);
        else gDPPortAnchorRight(gDisplayListHead++);
        DrawMoveDescription(a, s, slot, hu_window_anim_size(&sDesc[s].anim), hu_window_anim_fill(&sDesc[s].anim));
        gDPPortAnchorEnd(gDisplayListHead++);
    }
}

// =============================================================================================================
// Order queueing
// =============================================================================================================

static hu_order_queue sQueue[2];
static hu_window_anim sQueueWin[2];
static u8 sQueueShown[2];   // the hu_oq_state the window shows (it keeps showing the last one while it closes)
static s8 sQueueShownSlot[2]; // and the order's slot (the queue resets its slot when the order is cancelled)
static u8 sLive[2];          // the side's command menu is up (the order is being entered or the player picks)
static u32 sCommandFrame[2]; // sFrame + 1 of the last frame Battle_ChooseActions asked this side for its action
static s32 sQueuedRoster[2]; // the Pokémon (rosterIndex) the order was given for
static u16 sInjected[2];     // buttons pressed for the player this frame (taken back after the command input)
static s32 sQueueInit;
static s32 sCommandSeen;     // a command phase has come up in this battle (no queueing during the opening)

// The command timer frame (D_FLT_82199EB0) on which a queued order is picked: the COM picks at frame 10 once the
// player has (BattleScene_ApplyCpuChoice: timer >= 10 and the player's selectedCommandOption == 3, checked in side
// order), so a pick on frame 9 lets the turn start on frame 10 whichever side the player is on, as when mashing.
#define kQueuePickTimer 9.0f

static void QueueInit(void) {
    s32 s;
    for (s = 0; s < 2; s++) {
        // the menu opens on the first frame of the command selection; the pick waits for the command timer
        // (PortEnh_PlayerCommandBegin)
        hu_oq_init(&sQueue[s], 1, 0xFFFF);
        hu_window_anim_init(&sQueueWin[s], 6, 4);
        sLive[s] = 0;
        sCommandFrame[s] = 0;
        sQueuedRoster[s] = -1;
        sQueueShown[s] = HU_OQ_HIDDEN;
        sQueueShownSlot[s] = -1;
    }
    sCommandSeen = 0;
    sQueueInit = 1;
}

void PortEnh_BattleMenusBegin(void) {
    QueueInit();
    if (sDescInit) {
        hu_move_desc_reset(&sDesc[0]);
        hu_move_desc_reset(&sDesc[1]);
    }
}

static void Log(s32 s, const char* what) {
    if (getenv("PORT_ENH_LOG") != NULL) {
        fprintf(stderr, "[order-queue] side %d: %s (state %d slot %d, frame %u, command timer %d)\n", (int)s, what,
                (int)sQueue[s].state, (int)sQueue[s].slot, (unsigned)sFrame, (int)D_FLT_82199EB0);
    }
}

static void Drop(s32 s, const char* why) {
    if (sQueue[s].state != HU_OQ_HIDDEN || sQueue[s].entering) {
        Log(s, why);
    }
    hu_oq_cancel(&sQueue[s]);
    sQueuedRoster[s] = -1;
}

// Whether the queued order can still be given (the game's own rules for its command menu: BattleScene_CollectPlayerAction).
// `at_menu`: the side's command menu is coming up now (the lock checks only mean something then: during the turn the
// battle sets and clears those flags while it plays the moves out).
static s32 OrderLegal(ActivePokemon* a, ActivePokemon* foe, s32 s, s32 at_menu) {
    hu_order_queue* q = &sQueue[s];
    if (!at_menu) {
        // While the turn plays out, check only what the screen already shows. The battle works the whole turn out
        // before it presents it (the runtime HP, faintState 0x11, Disable, PP are set as each action is resolved, long
        // before its animation), so dropping the order on those would give the outcome away: a queued switch goes when
        // the party member's shown HP (pokemonPicked, the HUD's drained value) reaches 0. Everything else waits for
        // the command menu (a fainted Pokémon's forced replacement menu drops the order).
        return (q->state == HU_OQ_SWITCH_QUEUED) ? SwitchLegal(a, q->slot) : 1;
    }
    // Fainted: the next menu is the forced replacement (PortEnh_PlayerCommandBegin drops the order for it). After the
    // replacement is picked faintState stays 0x10 until its model loads, but rosterIndex, the runtime HP and the moves
    // are already the newcomer's: an order given during the send-out is for it.
    if (a->state.faintState == 0x10 || a->state.faintState == 0x11 || a->state.runtime.hp == 0) {
        return 0;
    }
    if (sQueuedRoster[s] >= 0 && (s32)a->state.rosterIndex != sQueuedRoster[s]) {
        return 0; // a different Pokémon is out now
    }
    if ((a->state.runtime.volatileStatusFlags & 0x60) || (a->state.runtime.immobilizedReason & 0x12)) {
        return 0; // the second turn of Fly, Dig, Solar Beam..., a rampage or recharging: no menu at all this turn
    }
    if (q->state == HU_OQ_SWITCH_QUEUED) {
        return SwitchLegal(a, q->slot);
    }
    if (q->state == HU_OQ_MOVE_QUEUED) {
        if ((a->state.runtime.statusCondition & 0x27) || (a->state.runtime.immobilizedReason & 0x21) ||
            (foe->state.runtime.immobilizedReason & 0x20)) {
            return 0; // asleep, frozen, locked into a move or held by a trapping move: Fight picks no move
        }
        return MoveLegal(a, q->slot);
    }
    return 1;
}

void PortEnh_PlayerCommandBegin(ActivePokemon* a, ActivePokemon* foe) {
    s32 s;
    hu_order_queue* q;
    Controller* c;
    hu_oq_action act;

    if (!Port_Enh_OrderQueueEnabled() || !QueueAllowed(a, foe) || a->state.controller == NULL) {
        return;
    }
    if (!sQueueInit) QueueInit();
    s = SideOf(a);
    q = &sQueue[s];
    c = a->state.controller;
    sCommandFrame[s] = sFrame + 1;
    sCommandSeen = 1;
    sInjected[s] = 0;
    if (a->state.faintState == 0x10) {
        Drop(s, "fainted: dropped");
        sLive[s] = 1;
        hu_window_anim_reset(&sQueueWin[s]);
        return;
    }
    if (foe->state.faintState == 0x10) {
        return; // the other side sends in a replacement: this side's menu is not up, the turn is not over yet
    }
    if (!sLive[s]) {
        // the moves have played out and this side's command menu comes up where the window is: the window goes at once
        sLive[s] = 1;
        hu_window_anim_reset(&sQueueWin[s]);
        if (hu_oq_queued(q) && !OrderLegal(a, foe, s, 1)) {
            Drop(s, "illegal at the command menu: dropped");
        } else {
            if (!hu_oq_queued(q) && q->state != HU_OQ_HIDDEN) Log(s, "not queued at the command menu: dropped");
            hu_oq_resolution_end(q);
            if (q->entering) Log(s, "entering");
        }
    }
    if (!q->entering) {
        return;
    }
    if (c->buttonPressed & BM_BTN_Z) {
        hu_oq_z(q); // taken back: the player picks as usual
        BattleAnim_PlaySoundEffect3();
        Log(s, "Z: taken back");
        return;
    }
    // not the COM's 30/90 frames (hippodrome-utils' default): the COM picks early once the player has, so that
    // timing made a queued order slower than mashing the buttons (by 80 frames of the command timer)
    q->pick_frame = (D_FLT_82199EB0 >= kQueuePickTimer) ? (u16)(q->frame + 1) : 0xFFFF;
    act = hu_oq_command_frame(q);
    switch (act) {
        case HU_OQ_OPEN_FIGHT:
        case HU_OQ_OPEN_SWITCH:
            if (a->state.selectedCommandOption == 0) {
                sInjected[s] = (act == HU_OQ_OPEN_FIGHT) ? BM_BTN_A : BM_BTN_B;
            } else if (a->state.selectedCommand != (u32)((act == HU_OQ_OPEN_FIGHT) ? 1 : 2)) {
                Drop(s, "the player opened another menu: dropped");
            }
            break;
        case HU_OQ_PICK: {
            s32 slot = q->slot;
            s32 is_switch = a->state.selectedCommand == 2;
            if (a->state.selectedCommandOption == 3) {
                break; // the player picked by themselves
            }
            if (is_switch && a->state.selectedCommandOption == 2 && SwitchLegal(a, slot)) {
                sInjected[s] = (a->side->teamMember[0]->numberOfPokemonBrought == 3) ? kSwitch3[slot % 3] : kSwitch6[slot % 6];
                Log(s, "picked the party member");
            } else if (!is_switch && a->state.selectedCommand == 1 && a->state.selectedCommandOption == 1 &&
                       MoveLegal(a, slot)) {
                // Struggle: A on the "no moves it can use" caption the fight menu shows (BattleMenu_HandleNoUsableMoves)
                sInjected[s] = (slot == STRUGGLE_SLOT) ? BM_BTN_A : kMoveButton[slot & 3];
                Log(s, "picked the move");
            } else {
                Log(s, "the menu could not take it: dropped");
            }
            sQueuedRoster[s] = -1;
            break;
        }
        default:
            break;
    }
    if (sInjected[s] != 0) {
        c->buttonPressed |= sInjected[s];
        c->buttonDown |= sInjected[s];
    }
}

void PortEnh_PlayerCommandEnd(ActivePokemon* a) {
    s32 s;
    if (!sQueueInit || a == NULL || a->state.controller == NULL) {
        return;
    }
    s = SideOf(a);
    if (sInjected[s] != 0) {
        a->state.controller->buttonPressed &= ~sInjected[s];
        a->state.controller->buttonDown &= ~sInjected[s];
        sInjected[s] = 0;
    }
}

// The queue's buttons while the turn plays out (the side's command menu is not up).
static void QueueInput(ActivePokemon* a, ActivePokemon* foe, s32 s) {
    hu_order_queue* q = &sQueue[s];
    u16 p = a->state.controller->buttonPressed;
    s32 changed = 0, back = 0;
    s32 i;

    if (q->entering) {
        return;
    }
    if (p & BM_BTN_Z) {
        back = q->state != HU_OQ_HIDDEN;
        changed = hu_oq_z(q);
        if (q->state == HU_OQ_HIDDEN) sQueuedRoster[s] = -1;
    } else if (q->state == HU_OQ_SWITCH_SELECT) {
        // the switch menu's own buttons: with six brought B and A pick party members too
        s32 brought = a->side->teamMember[0]->numberOfPokemonBrought;
        ComboContextForSide(a, brought > 3 ? HU_COMBO_CTX_QUEUE_PICK_WIDE : HU_COMBO_CTX_QUEUE_PICK); // (next reads)
        for (i = 0; i < ((brought == 3) ? 3 : 6); i++) {
            u16 b = (brought == 3) ? kSwitch3[i] : kSwitch6[i];
            if ((p & b) && SwitchLegal(a, i)) {
                changed = hu_oq_pick(q, i);
                break;
            }
        }
        if (!changed && (p & BM_BTN_L)) {
            back = changed = hu_oq_l(q);
        }
    } else if (q->state == HU_OQ_MOVE_SELECT) {
        ComboContextForSide(a, HU_COMBO_CTX_QUEUE_PICK);
        for (i = 0; i < 4; i++) {
            if ((p & kMoveButton[i]) && MoveLegal(a, STRUGGLE_SLOT)) {
                changed = hu_oq_pick(q, STRUGGLE_SLOT); // no PP left anywhere: any C button queues Struggle
                break;
            }
            if ((p & kMoveButton[i]) && MoveLegal(a, i)) {
                changed = hu_oq_pick(q, i);
                break;
            }
        }
        if (!changed && (p & BM_BTN_L)) {
            back = changed = hu_oq_l(q);
        }
    } else if (p & BM_BTN_A) {
        changed = hu_oq_a(q);
    } else if (p & BM_BTN_B) {
        changed = hu_oq_b(q);
    } else if (p & BM_BTN_L) {
        back = changed = hu_oq_l(q);
    }
    if (hu_oq_queued(q)) {
        sQueuedRoster[s] = (s32)a->state.rosterIndex;
    }
    if (changed) {
        if (back) BattleAnim_PlaySoundEffect3();
        else BattleAnim_PlaySoundEffect2();
        Log(s, "menu");
    }
    if (hu_oq_queued(q) && !OrderLegal(a, foe, s, 0)) {
        if (getenv("PORT_ENH_LOG") != NULL) {
            fprintf(stderr, "[order-queue] faint %d hp %d roster %d/%d move %d pp %02x disabled %02x\n",
                    a->state.faintState, a->state.runtime.hp, (int)a->state.rosterIndex, (int)sQueuedRoster[s],
                    q->slot >= 0 ? a->state.runtime.moves[q->slot & 3] : -1,
                    q->slot >= 0 ? a->state.runtime.pp[q->slot & 3] : -1, a->state.runtime.disabledMoveState);
        }
        Drop(s, "became illegal: dropped");
    }
}

// The order on a bar: "Next: <move>" or "Next: <Pokémon>", with the buttons that take it back.
static void DrawQueuedBar(ActivePokemon* a, s32 s, f32 x, f32 y, f32 fill) {
    const f32 W = 200.0f;
    u8 alpha = (u8)(0xFF * fill);
    char line[128];
    const char* what = "";
    s32 port = ColorIndex(a);

    Battle_DrawGradientRectWrapper((s32)x, (s32)y, (s32)W, 18, MENU_TOP(port), MENU_BOTTOM(port));
    if (alpha == 0) return;
    // the order the window shows: it keeps showing it while it closes, after the queue dropped it
    s32 slot = sQueueShownSlot[s];
    if (sQueueShown[s] == HU_OQ_MOVE_QUEUED) {
        s32 m = (slot == STRUGGLE_SLOT) ? MOVE_STRUGGLE : (slot >= 0) ? a->state.runtime.moves[slot & 3] : 0;
        what = (m > 0 && m <= 165) ? Port_Text_Display(D_8006A9D4[m - 1].name) : "";
    } else {
        TeamRoster* team = a->side->teamMember[0];
        if (slot >= 0 && slot < 6) what = Port_Text_Display((const char*)team->pokemonPicked[slot].nickname);
    }
    snprintf(line, sizeof line, "%s %s", Str("PORT_QUEUE_NEXT", "Next:"), what);
    Enh_Begin();
    Enh_Text(x + 6.0f, y + 4.0f, 10.0f, 120.0f, line, 0xFF, 0xFF, 0xFF, alpha);
    {
        const char* hint = Str("PORT_QUEUE_HINT", "L: Back  Z: Cancel");
        f32 tw = Enh_TextWidth(8.0f, hint);
        if (tw > 70.0f) tw = 70.0f;
        Enh_Text(x + W - 6.0f - tw, y + 5.0f, 8.0f, 70.0f, hint, 0xE0, 0xE0, 0xF0, alpha);
    }
    Enh_End();
}

// The battle menus' gradient (Ui_DrawGradientRectangle, gradient_rect.c) drawn translucent: laid over a panel's
// inside, it hides the panel's text and icons by `alpha` while the frame stays, so the contents fade in and out.
static void DrawGradientVeil(s32 x, s32 y, s32 w, s32 h, Color_RGB8* top, Color_RGB8* bottom, u8 alpha) {
    GfxImage* img;
    Vtx* v;
    Mtx* proj;
    Vp* vp;

    if (alpha == 0 || w <= 0 || h <= 0) return;
    img = GfxImage_GetCurrent();
    v = Gfx_AllocDisplayList(sizeof(Vtx) * 4);
    proj = Gfx_AllocDisplayList(sizeof(Mtx));
    vp = Gfx_AllocDisplayList(sizeof(Vp));
    Gfx_SetViewportDimensions(vp, img->width, img->height);
    gSPViewport(gDisplayListHead++, (uintptr_t)vp);
    guOrtho(proj, 0.5f, img->width - 0.5f, img->height - 0.5f, 0.5f, -2.0f, 2.0f, 1.0f);
    Gfx_SetVertexAttributes(&v[0], x, y, -1, 0, 0, top->r, top->g, top->b, alpha);
    Gfx_SetVertexAttributes(&v[1], x + w, y, -1, 0, 0, top->r, top->g, top->b, alpha);
    Gfx_SetVertexAttributes(&v[2], x, y + h, -1, 0, 0, bottom->r, bottom->g, bottom->b, alpha);
    Gfx_SetVertexAttributes(&v[3], x + w, y + h, -1, 0, 0, bottom->r, bottom->g, bottom->b, alpha);
    gDPPipeSync(gDisplayListHead++);
    gDPSetCycleType(gDisplayListHead++, G_CYC_1CYCLE);
    gSPClearGeometryMode(gDisplayListHead++, G_ZBUFFER | G_LIGHTING);
    gDPSetCombineMode(gDisplayListHead++, G_CC_SHADE, G_CC_SHADE);
    gDPSetRenderMode(gDisplayListHead++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
    gSPPerspNormalize(gDisplayListHead++, 0xFFFF);
    gSPMatrix(gDisplayListHead++, (uintptr_t)proj, G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_PROJECTION);
    gSPMatrix(gDisplayListHead++, (uintptr_t)&gIdentityMtx, G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    gSPVertex(gDisplayListHead++, (uintptr_t)v, 4, 0);
    gSP2Triangles(gDisplayListHead++, 0, 2, 3, 0, 0, 3, 1, 0);
    gDPPipeSync(gDisplayListHead++);
}

static void DrawQueue(ActivePokemon* a, s32 s) {
    hu_window_anim* w = &sQueueWin[s];
    f32 size = hu_window_anim_size(w), fill = hu_window_anim_fill(w);
    // Side 0's window sits where its command menu comes up (96, 15; the fight and Pokémon menus open there too), so
    // the real menu takes over in place. During the turn at 4:3 that spot covers the foe's compact status box, so
    // the window goes under the side's own box then (in widescreen the boxes sit at the screen's edges and leave the
    // gap; while the camera brings the command menus in, or the COM picks a replacement, the compact boxes are not
    // drawn). Side 1 (a human 2P against a COM 1P) keeps the gap at the top in widescreen, else under its box.
    s32 wide = Port_WideMarginN64() >= 40;
    s32 menuSpot = (s == 0) && (wide || sBattleScene.scene->mode == 1);
    f32 x = (s == 0) ? 96.0f : 25.0f, y;
    f32 H, W;
    s32 port = ColorIndex(a);
    u8 shown = sQueueShown[s];
    s32 savedShown = a->thumbnail.shownRosterIndex;

    switch (shown) {
        case HU_OQ_SHOWING: H = 18.0f; break;
        case HU_OQ_MOVE_SELECT: H = 56.0f; break;
        case HU_OQ_SWITCH_SELECT: H = (a->side->teamMember[0]->numberOfPokemonBrought == 3) ? 50.0f : 104.0f; break;
        default: H = 18.0f; break;
    }
    W = (shown == HU_OQ_SHOWING) ? (f32)BattleMenu_CommandMenuNoRunWidth() - 2.0f : 200.0f; // no S にげる: narrower
    if (s == 0) {
        y = menuSpot ? 15.0f : 56.0f;
    } else {
        y = wide ? 16.0f : 200.0f - H;
    }
    if (fill <= 0.0f) {
        // the window grows from its middle (then its contents fill in; closing the other way round)
        f32 w2 = W * size, h2 = H * size;
        if (w2 >= 2.0f && h2 >= 2.0f) {
            Battle_DrawGradientRectWrapper((s32)(x + (W - w2) * 0.5f), (s32)(y + (H - h2) * 0.5f), (s32)w2,
                                           (s32)h2, MENU_TOP(port), MENU_BOTTOM(port));
        }
        return;
    }
    // While a replacement is sent out the HUD still shows the fainted Pokémon (shownRosterIndex), but the order is for
    // the newcomer, whose moves the battle already holds: the panels read their max PP and the party's current
    // member from shownRosterIndex, so they are drawn for the newcomer.
    a->thumbnail.shownRosterIndex = a->state.rosterIndex;
    switch (shown) {
        case HU_OQ_SHOWING:
            BattleMenu_DrawCommandMenuNoRun(a, (s16)x, (s16)y, port); // no S にげる: the queue takes no Start
            break;
        case HU_OQ_MOVE_SELECT:
            BattleMenu_DrawMovePanel(a, (s16)x, (s16)y, port);
            break;
        case HU_OQ_SWITCH_SELECT:
            if (a->side->teamMember[0]->numberOfPokemonBrought == 3) {
                BattleMenu_DrawRosterPanel(a->side->teamMember[0], (s16)x, (s16)y, port);
            } else {
                BattleMenu_DrawSwitchPanel(a, (s16)x, (s16)y, port);
            }
            break;
        default:
            DrawQueuedBar(a, s, x, y, 1.0f); // its name comes and goes at once
            break;
    }
    a->thumbnail.shownRosterIndex = savedShown;
    if (fill < 1.0f && shown != HU_OQ_MOVE_QUEUED && shown != HU_OQ_SWITCH_QUEUED) {
        // filling: the text and icons fade in on the panel (and out when closing); the frame's edge stays
        DrawGradientVeil((s32)x + 2, (s32)y + 2, (s32)W - 3, (s32)H - 3, MENU_TOP(port), MENU_BOTTOM(port),
                         (u8)(0xFF * (1.0f - fill)));
    }
    // a tab above the window says what it is for
    {
        const char* title = Str("PORT_QUEUE_TITLE", "Next order");
        f32 tw = Enh_TextWidth(8.0f, title);
        Enh_Begin();
        Enh_Rect(x + 4.0f, y - 11.0f, tw + 8.0f, 11.0f, 0x00, 0x00, 0x00, (u8)(0xA0 * fill));
        Enh_Text(x + 8.0f, y - 10.0f, 8.0f, 0.0f, title, 0xFF, 0xFF, 0xFF, (u8)(0xFF * fill));
        Enh_End();
    }
}

static void OrderQueueFrame(void) {
    s32 s;
    if (!sQueueInit) {
        QueueInit();
    }
    for (s = 0; s < 2; s++) {
        ActivePokemon* a = sActivePokemon[s];
        ActivePokemon* foe = sActivePokemon[!s];
        hu_order_queue* q = &sQueue[s];
        s32 resolving;
        if (a == NULL || foe == NULL || !QueueAllowed(a, foe) || a->state.controller == NULL) {
            continue;
        }
        if (sCommandFrame[s] != sFrame + 1 && sCommandFrame[s] != sFrame) {
            if (sLive[s] && q->entering) {
                Drop(s, "the command menu went before the order was entered: dropped");
            }
            sLive[s] = 0; // the side is not being asked for its action: the turn plays out
        }
        // not asked for its action: the moves play out, a replacement is sent out, the COM picks its replacement, or
        // the camera brings the command menu in
        resolving = sCommandSeen && !sLive[s] && sBattleScene.scene->winner == 0;
        if (resolving) {
            QueueInput(a, foe, s);
        } else if (!sLive[s] && q->state != HU_OQ_HIDDEN && !q->entering && sBattleScene.scene->winner != 0) {
            Drop(s, "the battle is over: dropped");
        }
        if (hu_oq_visible(q) && resolving) {
            sQueueShown[s] = q->state;
            sQueueShownSlot[s] = q->slot;
            hu_window_anim_set(&sQueueWin[s], 1);
        } else {
            hu_window_anim_set(&sQueueWin[s], 0);
        }
        hu_window_anim_tick(&sQueueWin[s]);
        if (hu_window_anim_visible(&sQueueWin[s])) {
            if (s == 0) gDPPortAnchorLeft(gDisplayListHead++);
            else gDPPortAnchorRight(gDisplayListHead++);
            DrawQueue(a, s);
            gDPPortAnchorEnd(gDisplayListHead++);
        }
    }
}

// =============================================================================================================
// Combo button
// =============================================================================================================

extern Gfx D_80060308[7]; // the battle menus' button icon render state (menu_panels.c draws its icons in it)

// The controller ports that pick for `a` (both trainers of a tag team).
static void ComboContextForSide(ActivePokemon* a, s32 context) {
    u32 i;
    if (Port_Enh_ComboMode() == HU_COMBO_OFF || !IsHumanSide(a)) {
        return;
    }
    for (i = 0; i < a->side->tagTeamSize && i < 2; i++) {
        Port_Input_ComboContext(a->side->teamMember[i]->controllerPort, context);
    }
}

void PortEnh_ComboPickMenu(ActivePokemon* a, s32 switching) {
    s32 wide = switching && a->side->teamMember[a->state.menuTeamMemberIndex]->numberOfPokemonBrought > 3;
    ComboContextForSide(a, wide ? HU_COMBO_CTX_PICK_WIDE : HU_COMBO_CTX_PICK);
}

static void ComboBattleFrame(void) {
    s32 p;
    if (BattleIsDemo()) {
        return;
    }
    for (p = 0; p < 4; p++) {
        Port_Input_ComboContext(p, HU_COMBO_CTX_BATTLE); // (a pick menu's context set this frame wins)
    }
}

#define COMBO_TEX_W 32 // the glyphs' textures: twice the icons' 16 x 14, drawn scaled down (RGBA32 fits TMEM)
#define COMBO_TEX_H 28
static u8 sComboTex[HU_GLYPH_COUNT][COMBO_TEX_W * COMBO_TEX_H * 4];
static u8 sComboTexReady[HU_GLYPH_COUNT];

s32 PortEnh_ComboIcon(s32 port, u16 button, s32 wide, s32 x, s32 y, s32 w, s32 h) {
    hu_glyph g;
    u8* tex;
    f32 gx = (f32)x, gy = (f32)y, gw = (f32)w, gh = (f32)h;
    if (port < 0 || port > 3 || !Port_Input_ComboActive(port)) {
        return 0;
    }
    g = hu_combo_glyph_for((hu_glyph_style)Port_Enh_ComboGlyphs(), button, wide != 0);
    if (g == HU_GLYPH_NONE) {
        return 0;
    }
    tex = sComboTex[g];
    if (!sComboTexReady[g]) {
        hu_combo_glyph_render(g, COMBO_TEX_W, COMBO_TEX_H, tex);
        sComboTexReady[g] = 1;
    }
    if (h < 14) { // the A / B icons are 16 x 12: keep the glyph's shape, centred on theirs
        gy -= (14 - h) * 0.5f;
        gh = 14.0f;
    }
    Enh_Begin();
    gDPPipeSync(gDisplayListHead++);
    gDPSetCombineMode(gDisplayListHead++, G_CC_DECALRGBA, G_CC_DECALRGBA);
    gDPLoadTextureBlock(gDisplayListHead++, tex, G_IM_FMT_RGBA, G_IM_SIZ_32b, COMBO_TEX_W, COMBO_TEX_H, 0,
                        G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD,
                        G_TX_NOLOD);
    gSPTextureRectangle(gDisplayListHead++, (s32)(gx * 4.0f), (s32)(gy * 4.0f), (s32)((gx + gw) * 4.0f),
                        (s32)((gy + gh) * 4.0f), G_TX_RENDERTILE, 0, 0, (s32)(COMBO_TEX_W / gw * 1024.0f),
                        (s32)(COMBO_TEX_H / gh * 1024.0f));
    Enh_End();
    gSPDisplayList(gDisplayListHead++, D_80060308); // back to the game's icon state for the icons after this one
    return 1;
}

// =============================================================================================================

void PortEnh_BattleMenusFrame(void) {
    sFrame++;
    if (Port_Enh_ComboMode() != HU_COMBO_OFF) {
        ComboBattleFrame();
    }
    if (Port_Enh_MoveDescriptionsEnabled()) {
        MoveDescriptionFrame();
    }
    if (Port_Enh_OrderQueueEnabled()) {
        OrderQueueFrame();
    }
}
