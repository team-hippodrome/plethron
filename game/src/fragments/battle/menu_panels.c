/* Fixed-layout split; original translation-unit boundaries remain unconfirmed. */
#include "text_lookup.h" // PORT: translated battle messages
#include "unicode_font.h"
#include "type_symbols.h" // PORT: move type symbols
#include "battle.h"
#include "battle_enhancements.h" // PORT: combo button glyphs (enhancement)
#include "port_endian.h" // PORT: Port_ReadBE32
// PORT: D_300B870 (segment 3) is a ROM table of big-endian 32-bit segment addresses, one per digit glyph; reading
// it as u8** took two entries as one host pointer.
#define PORT_SEG_TABLE_ENTRY(table, i) ((u8*)(uintptr_t)Port_ReadBE32((const u32*)(table) + (i)))
#include "font.h"
#include "graphics_textures.h"
#include "input.h"
#include "memmap.h"
#include "pokemon_lab_support.h"
#include "ui_graphics.h"
#include "anim_raw.h" // PORT: ANIM_END reads raw (big-endian) animation headers

// Declared here instead of in a header: the callers of these disagree on their types.
M2C_UNK Ui_DrawPrimColorRect(s32, s32, s32, s32, s32, s32, s32, s32);
void Font_Printf(s32 x, s32 y, const char* fmt, ...);
void Gfx_SetEnvColor(s32 r, s32 g, s32 b, s32 a); // PORT: signature from the definition (font.c)
void Font_BeginTranslucentTextRendering(void); // PORT: signature from the definition (font.c)
extern StatusLabel D_80066AA0[7]; // PORT: sized (was open; the lifter needs its end)
s32 LabPC_StatusToIconIndex(s32 arg0); // PORT: signature from the definition (pokemon_lab_support.c)
void Font_SetActive(M2C_UNK, M2C_UNK);
void Font_EndTexturedTextRendering(void);

/**
 * Draws a move's PP as "current/max" text left to right from (arg0, arg1). Returns the x
 * position after it.
 * Not reached in play (2026-11-13): did not run in the 165-move battle sweep (each move used once,
 * from the command menu to the end of its turn) or in a tour of the menus and a COM battle.
 * @unverified Name from Stadium 1.
 */
s32 BattleHud_DrawMovePpTextLTR(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    UNUSED s32 pad[2]; // FAKE: stack padding
    s8 sp70[8]; // PORT: was [7]; "%3d/%3d" writes 8 bytes with its NUL. The N64 stack padding took the overflow,
                // here it zeroed a byte of the caller's saved registers (a max PP drawn as "10/0")
    s32 i;
    u8** temp_s2;
    u8* var_v1;

    temp_s2 = Memmap_GetSegmentVaddr(D_300B870);
    sprintf(sp70, "%3d/%3d", arg2 & 0x3F, arg3);

    gSPDisplayList(gDisplayListHead++, gUiEnvTintTextureDL);

    for (i = 0; i < 7; i++) {
        s32 c = sp70[i];

        switch (c) {
            case ' ':
                var_v1 = NULL;
                break;

            case '/':
                var_v1 = PORT_SEG_TABLE_ENTRY(temp_s2, 10);
                break;

            default:
                if ((c >= 0x30) && (c < 0x3A)) {
                    var_v1 = PORT_SEG_TABLE_ENTRY(temp_s2, c - '0');
                } else {
                    var_v1 = NULL;
                }
                break;
        }

        if (var_v1 != NULL) {
            Gfx_DrawTextureRgba16(arg0, arg1, 8, 6, var_v1, 8, 0);
            arg0 += 8;
        }
    }

    gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);

    return arg0;
}


/**
 * Draws a move's PP as "current/max" text right to left, ending at (arg0, arg1). Returns
 * the x position before it.
 * Not reached in play (2026-11-13): did not run in the 165-move battle sweep (each move used once,
 * from the command menu to the end of its turn) or in a tour of the menus and a COM battle.
 * @unverified Name from Stadium 1.
 */
s32 BattleHud_DrawMovePpTextRTL(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    UNUSED s32 pad[2]; // FAKE: stack padding
    s8 sp70[8]; // PORT: was [7]; "%3d/%3d" writes 8 bytes with its NUL. The N64 stack padding took the overflow,
                // here it zeroed a byte of the caller's saved registers (a max PP drawn as "10/0")
    s32 i;
    u8** temp_s2;
    u8* var_v1;

    temp_s2 = Memmap_GetSegmentVaddr(D_300B870);
    sprintf(sp70, "%3d/%3d", arg2 & 0x3F, arg3);

    gSPDisplayList(gDisplayListHead++, gUiEnvTintTextureDL);

    for (i = 7; i > 0; i--) {
        s32 c = sp70[i];

        switch (c) {
            case ' ':
                var_v1 = NULL;
                break;

            case '/':
                var_v1 = PORT_SEG_TABLE_ENTRY(temp_s2, 10);
                break;

            default:
                if ((c >= 0x30) && (c < 0x3A)) {
                    var_v1 = PORT_SEG_TABLE_ENTRY(temp_s2, c - '0');
                } else {
                    var_v1 = NULL;
                }
                break;
        }

        if (var_v1 != NULL) {
            Gfx_DrawTextureRgba16(arg0, arg1, 8, 6, var_v1, 8, 0);
            arg0 -= 8;
        }
    }

    gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);

    return arg0;
}


typedef struct Entry8006A9D4 {
    /* 0x00 */ u8 unk_00;
    /* 0x01 */ u8 type;
    /* 0x04 */ char* name;
    /* 0x08 */ s32 unk_08;
} Entry8006A9D4; // size = 0xC
// PORT: D_8006A9D4 is declared in global.h (MoveTableEntry)
extern u8* D_8218AF70[];
extern Gfx gUiRestoreTextureDL[4]; // PORT: sized (open, the data after its G_ENDDL was lifted as commands)
extern char D_82195A14[];
extern char D_82195A20[];
extern char D_82195A2C[];
extern char D_82195A38[];
typedef struct MovePpInit {
    s32 pp[4];
} MovePpInit;
/**
 * Draws the move panel with names and PP. Moves not revealed yet show ？？？？？.
 */
void BattleMenu_DrawMovePanel(ActivePokemon* arg0, s16 arg1, s16 arg2, s32 arg3) {
    s32 i;
    MovePpInit move_pp = { 0, 0, 0, 0 };
    u8 max_pp[4];
    BattleMon* party;
    BattleMonRuntime* runtime;

    party = &arg0->side->teamMember[arg0->thumbnail.shownTeamMemberIndex]->pokemonPicked[arg0->thumbnail.shownRosterIndex];
    runtime = &arg0->state.runtime;

    Battle_DrawGradientRectWrapper(arg1 + 1, arg2 + 1, 199, 56, &D_8218B008 + arg3 * 3, &D_8218B014 + arg3 * 3);
    if (arg1) {} // karodo
    gSPDisplayList(gDisplayListHead++, gUiEnvTintTextureDL);
    BattleHud_DrawBorderTile(arg1, arg2 - 1, 8, 8, D_030096C0);
    BattleHud_DrawBorderTile(arg1, arg2 + 5, 8, 8, D_030095C0);
    for (i = 1; i < 7; i++) {
        BattleHud_DrawBorderTile(arg1, arg2 + i * 8, 8, 8, D_030095C0);
    }
    BattleHud_DrawBorderTile(arg1, arg2 + 51, 8, 8, D_03009640);
    BattleHud_DrawBorderTile(arg1 + 192, arg2 - 1, 8, 8, D_03009840);
    BattleHud_DrawBorderTile(arg1 + 192, arg2 + 5, 8, 8, D_03009740);
    for (i = 1; i < 7; i++) {
        BattleHud_DrawBorderTile(arg1 + 192, arg2 + i * 8, 8, 8, D_03009740);
    }
    BattleHud_DrawBorderTile(arg1 + 192, arg2 + 51, 8, 8, D_030097C0);
    for (i = 1; i < 24; i++) {
        BattleHud_DrawBorderTile(arg1 + i * 8, arg2 - 1, 8, 8, D_03009940);
        BattleHud_DrawBorderTile(arg1 + i * 8, arg2 + 51, 8, 8, D_030098C0);
    }
    gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);

    for (i = 0; i < 4; i++) {
        if (runtime->uniqueStatusFlags & 8) {
            max_pp[i] = gMoveData[runtime->moves[i] - 1].pp / 5;
            if (max_pp[i] >= 8) {
                max_pp[i] = 7;
            }
            max_pp[i] = gMoveData[runtime->moves[i] - 1].pp + (((runtime->pp[i] & 0xC0) >> 6) * max_pp[i]);
        } else {
            max_pp[i] = gMoveData[party->moves[i] - 1].pp / 5;
            if (max_pp[i] >= 8) {
                max_pp[i] = 7;
            }
            max_pp[i] = gMoveData[party->moves[i] - 1].pp + (((party->pp[i] & 0xC0) >> 6) * max_pp[i]);
        }
    }

    if (runtime->uniqueStatusFlags & 8) {
        if (runtime->moves[0] && (runtime->moves[0] < 166)) {
            move_pp.pp[0] = BattleHud_DrawMovePpTextRTL(arg1 + 82, arg2 + 15, runtime->pp[0], max_pp[0]);
        }
        if (runtime->moves[1] && (runtime->moves[1] < 166)) {
            move_pp.pp[1] = BattleHud_DrawMovePpTextLTR(arg1 + 124, arg2 + 28, runtime->pp[1], max_pp[1]);
        }
        if (runtime->moves[2] && (runtime->moves[2] < 166)) {
            move_pp.pp[2] = BattleHud_DrawMovePpTextLTR(arg1 + 112, arg2 + 48, runtime->pp[2], max_pp[2]);
        }
        if (runtime->moves[3] && (runtime->moves[3] < 166)) {
            move_pp.pp[3] = BattleHud_DrawMovePpTextRTL(arg1 + 68, arg2 + 35, runtime->pp[3], max_pp[3]);
        }
    } else {
        if (party->moves[0] && (party->moves[0] < 166)) {
            move_pp.pp[0] = BattleHud_DrawMovePpTextRTL(arg1 + 82, arg2 + 15, party->pp[0], max_pp[0]);
        }
        if (party->moves[1] && (party->moves[1] < 166)) {
            move_pp.pp[1] = BattleHud_DrawMovePpTextLTR(arg1 + 124, arg2 + 28, party->pp[1], max_pp[1]);
        }
        if (party->moves[2] && (party->moves[2] < 166)) {
            move_pp.pp[2] = BattleHud_DrawMovePpTextLTR(arg1 + 112, arg2 + 48, party->pp[2], max_pp[2]);
        }
        if (party->moves[3] && (party->moves[3] < 166)) {
            move_pp.pp[3] = BattleHud_DrawMovePpTextRTL(arg1 + 68, arg2 + 35, party->pp[3], max_pp[3]);
        }
    }

    gSPDisplayList(gDisplayListHead++, D_80060308);

    // PORT: combo button (enhancement): while it is on, the C icons show the face buttons that press them
    {
        s32 port = arg0->side->teamMember[arg0->thumbnail.shownTeamMemberIndex]->controllerPort;
        if (!PortEnh_ComboIcon(port, 0x0008, 0, arg1 + 93, arg2 + 6, 16, 14))
            Gfx_DrawTextureRgba16Ia8(arg1 + 93, arg2 + 6, 16, 14, D_030078C0, D_03007A80, 16, 0x100000);
        if (!PortEnh_ComboIcon(port, 0x0001, 0, arg1 + 108, arg2 + 22, 16, 14))
            Gfx_DrawTextureRgba16Ia8(arg1 + 108, arg2 + 22, 16, 14, D_030070E0, D_030072A0, 16, 0x100000);
        if (!PortEnh_ComboIcon(port, 0x0004, 0, arg1 + 93, arg2 + 38, 16, 14))
            Gfx_DrawTextureRgba16Ia8(arg1 + 93, arg2 + 38, 16, 14, D_03007380, D_03007540, 16, 0x100000);
        if (!PortEnh_ComboIcon(port, 0x0002, 0, arg1 + 78, arg2 + 22, 16, 14))
            Gfx_DrawTextureRgba16Ia8(arg1 + 78, arg2 + 22, 16, 14, D_3007620, D_030077E0, 16, 0x100000);
    }

    gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);
    gSPDisplayList(gDisplayListHead++, gUiEnvTintTextureDL);

    if (runtime->uniqueStatusFlags & 8) {
        if (runtime->moves[0] && (runtime->moves[0] < 166)) {
            TypeSymbols_DrawMoveTypeLabel(move_pp.pp[0] - 25, arg2 + 14, gMoveData[runtime->moves[0] - 1].type, D_8218AF70[gMoveData[runtime->moves[0] - 1].type]); // PORT: symbols in the translated languages
        }
        if (runtime->moves[1] && (runtime->moves[1] < 166)) {
            TypeSymbols_DrawMoveTypeLabel(move_pp.pp[1], arg2 + 27, gMoveData[runtime->moves[1] - 1].type, D_8218AF70[gMoveData[runtime->moves[1] - 1].type]); // PORT: symbols in the translated languages
        }
        if (runtime->moves[2] && (runtime->moves[2] < 166)) {
            TypeSymbols_DrawMoveTypeLabel(move_pp.pp[2], arg2 + 47, gMoveData[runtime->moves[2] - 1].type, D_8218AF70[gMoveData[runtime->moves[2] - 1].type]); // PORT: symbols in the translated languages
        }
        if (runtime->moves[3] && (runtime->moves[3] < 166)) {
            TypeSymbols_DrawMoveTypeLabel(move_pp.pp[3] - 24, arg2 + 34, gMoveData[runtime->moves[3] - 1].type, D_8218AF70[gMoveData[runtime->moves[3] - 1].type]); // PORT: symbols in the translated languages
        }
    } else {
        if (runtime->moves[0] && (runtime->moves[0] < 166)) {
            TypeSymbols_DrawMoveTypeLabel(move_pp.pp[0] - 25, arg2 + 14, gMoveData[runtime->moves[0] - 1].type, D_8218AF70[gMoveData[runtime->moves[0] - 1].type]); // PORT: symbols in the translated languages
        }
        if (runtime->moves[1] && (runtime->moves[1] < 166)) {
            TypeSymbols_DrawMoveTypeLabel(move_pp.pp[1], arg2 + 27, gMoveData[runtime->moves[1] - 1].type, D_8218AF70[gMoveData[runtime->moves[1] - 1].type]); // PORT: symbols in the translated languages
        }
        if (runtime->moves[2] && (runtime->moves[2] < 166)) {
            TypeSymbols_DrawMoveTypeLabel(move_pp.pp[2], arg2 + 47, gMoveData[runtime->moves[2] - 1].type, D_8218AF70[gMoveData[runtime->moves[2] - 1].type]); // PORT: symbols in the translated languages
        }
        if (runtime->moves[3] && (runtime->moves[3] < 166)) {
            TypeSymbols_DrawMoveTypeLabel(move_pp.pp[3] - 24, arg2 + 34, gMoveData[runtime->moves[3] - 1].type, D_8218AF70[gMoveData[runtime->moves[3] - 1].type]); // PORT: symbols in the translated languages
        }
    }

    gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);

    Font_BeginTranslucentTextRendering();
    Font_SetActive(1, 0);

    // PORT: the C-Up/C-Left names are right-aligned by byte count (BattleHud_DrawTextCentered), which places
    // translated text by the Japanese width; each Port_Font_FitNext below anchors a name to its C icon by its drawn
    // width and fits it inside the panel's border (8..192). No-op for the original text.
    if (runtime->uniqueStatusFlags & 8) {
        if (runtime->moves[0] && (runtime->moves[0] < 166)) { Port_Font_FitNext(arg1 + 8, arg1 + 90, 2); BattleHud_DrawTextCentered(arg1 + 90, arg2 + 4, D_8006A9D4[runtime->moves[0] - 1].name); }
        if (runtime->moves[1] && (runtime->moves[1] < 166)) {
            Port_Font_FitNext(arg1 + 124, arg1 + 192, 0); Font_Printf(arg1 + 124, arg2 + 17, D_8006A9D4[runtime->moves[1] - 1].name);
        }
        if (runtime->moves[2] && (runtime->moves[2] < 166)) {
            Port_Font_FitNext(arg1 + 110, arg1 + 192, 0); Font_Printf(arg1 + 110, arg2 + 37, D_8006A9D4[runtime->moves[2] - 1].name);
        }
        if (runtime->moves[3] && (runtime->moves[3] < 166)) {
            Port_Font_FitNext(arg1 + 8, arg1 + 76, 2); BattleHud_DrawTextCentered(arg1 + 76, arg2 + 24, D_8006A9D4[runtime->moves[3] - 1].name);
        }
    } else {
        if (runtime->moves[0] && (runtime->moves[0] < 166)) { Port_Font_FitNext(arg1 + 8, arg1 + 90, 2); BattleHud_DrawTextCentered(arg1 + 90, arg2 + 4, D_8006A9D4[runtime->moves[0] - 1].name); }
        if (runtime->moves[1] && (runtime->moves[1] < 166)) {
            Port_Font_FitNext(arg1 + 124, arg1 + 192, 0); Font_Printf(arg1 + 124, arg2 + 17, D_8006A9D4[runtime->moves[1] - 1].name);
        }
        if (runtime->moves[2] && (runtime->moves[2] < 166)) {
            Port_Font_FitNext(arg1 + 110, arg1 + 192, 0); Font_Printf(arg1 + 110, arg2 + 37, D_8006A9D4[runtime->moves[2] - 1].name);
        }
        if (runtime->moves[3] && (runtime->moves[3] < 166)) {
            Port_Font_FitNext(arg1 + 8, arg1 + 76, 2); BattleHud_DrawTextCentered(arg1 + 76, arg2 + 24, D_8006A9D4[runtime->moves[3] - 1].name);
        }
    }

    if (runtime->moves[0] >= 166) {
        Port_Font_FitNext(arg1 + 8, arg1 + 90, 2); BattleHud_DrawTextCentered(arg1 + 90, arg2 + 4, D_82195A14);
    }
    if (runtime->moves[1] >= 166) {
        Port_Font_FitNext(arg1 + 124, arg1 + 192, 0); Font_Printf(arg1 + 124, arg2 + 17, D_82195A20);
    }
    if (runtime->moves[2] >= 166) {
        Port_Font_FitNext(arg1 + 110, arg1 + 192, 0); Font_Printf(arg1 + 110, arg2 + 37, D_82195A2C);
    }
    if (runtime->moves[3] >= 166) {
        Port_Font_FitNext(arg1 + 8, arg1 + 76, 2); BattleHud_DrawTextCentered(arg1 + 76, arg2 + 24, D_82195A38);
    }

    Font_EndTexturedTextRendering();
    BattleHud_DrawTranslucentShadowRect(arg1 - 2, arg2 - 2, 205, 62, 0);
}

extern u8 D_0300A500[];
extern u8 D_0300A7A0[];
extern char D_82195A44[];
extern char D_82195A58[];
extern char D_82195A60[];
/**
 * Draws こうさんしますか? (Surrender?) with いいえ (No) and はい (Yes), tinted for the trainer slot.
 * No caller (2026-11-13): nothing in the built ROM jumps to it or holds its address (no jal,
 * no function-pointer word in any fragment), so play cannot reach it.
 * @unverified Name and comment guessed from the code.
 */
void BattleMenu_DrawSurrenderPrompt(s16 arg0, s16 arg1, s16 arg2, s32 arg3) {
    s32 pad; // FAKE
    s32 idx;
    s32 n;

    if (Trainer_GetSlots()[arg2].isHuman & 2) {
        idx = 4;
    } else {
        idx = arg2;
    }
    Battle_DrawGradientRectWrapper(arg0 + 1, arg1 + 1, 0xC6, 0x28, idx * 3 + &D_8218B008, idx * 3 + &D_8218B014);
    Font_BeginTranslucentTextRendering();
    Font_SetActive(2, 0);
    Font_Printf(arg0 + 46, arg1 + 6, D_82195A44);
    Font_Printf(arg0 + 56, arg1 + 24, D_82195A58);
    Font_Printf(arg0 + 129, arg1 + 24, D_82195A60);
    Font_EndTexturedTextRendering();
    gSPDisplayList(gDisplayListHead++, D_80060308);
    Gfx_DrawTextureRgba16Ia8(arg0 + 33, arg1 + 23, 24, 14, D_0300A500, D_0300A7A0, 24, 0x100000);
    gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);
    gSPDisplayList(gDisplayListHead++, gUiEnvTintTextureDL);
    BattleHud_DrawBorderTile(arg0, arg1, 8, 8, D_030096C0);
    BattleHud_DrawBorderTile(arg0, arg1 + 6, 8, 8, D_030095C0);
    for (n = 8; n < 40; n += 8) {
        BattleHud_DrawBorderTile(arg0, arg1 + n, 8, 8, D_030095C0);
        BattleHud_DrawBorderTile(arg0 + 190, arg1 + n, 8, 8, D_03009740);
    }
    BattleHud_DrawBorderTile(arg0, arg1 + 34, 8, 8, D_03009640);
    BattleHud_DrawBorderTile(arg0 + 190, arg1, 8, 8, D_03009840);
    BattleHud_DrawBorderTile(arg0 + 190, arg1 + 6, 8, 8, D_03009740);
    BattleHud_DrawBorderTile(arg0 + 190, arg1 + 34, 8, 8, D_030097C0);
    for (n = 8; n < 192; n += 8) {
        BattleHud_DrawBorderTile(arg0 + n, arg1, 8, 8, D_03009940);
        BattleHud_DrawBorderTile(arg0 + n, arg1 + 34, 8, 8, D_030098C0);
    }
    gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);
    BattleHud_DrawTranslucentShadowRect(arg0 - 3, arg1 - 2, 204, 45, 0);
}

/**
 * Draws text arg2 at (arg0, arg1) in font 1.
 * Not reached in play (2026-11-13): did not run in the 165-move battle sweep (each move used once,
 * from the command menu to the end of its turn) or in a tour of the menus and a COM battle.
 * @unverified Name from Stadium 1.
 */
void BattleHud_DrawPlainText(s16 arg0, s16 arg1, char* arg2) {
    Font_BeginTranslucentTextRendering();
    Font_SetActive(1, 0);
    Font_Printf(arg0, arg1, arg2);
    Font_EndTexturedTextRendering();
}

/**
 * Draws one row of the switch panel: level, HP bar, HP fraction and the button icon for the slot
 * (C-Up, C-Left, B, C-Right, C-Down, A for slots 0-5). Ran in play while the Pokemon menu was
 * open.
 */
void BattleMenu_DrawSwitchPanelEntry(TeamRoster* arg0, BattleMon* arg1, s32 arg2, s32 arg3, s32 arg4) {
    s32 var_t0;
    s32 icon_slot; // PORT: combo button: the game's icon to draw (-1: the combo's glyph was drawn)

    BattleHud_DrawLevelNumber(arg2 + 3, arg3 + 4, arg1->level);
    Widget_DrawMeterBar(arg2 + 30, arg3 + 14, arg1->hp, arg1->maxHp);
    BattleHud_DrawHpFractionText(arg2 + 0x26, arg3 + 0x14, arg1->hp, arg1->maxHp);

    gSPDisplayList(gDisplayListHead++, D_80060308);

    // PORT: combo button (enhancement): while it is on, the slot's icon shows the button that presses it
    icon_slot = arg4;
    if (PortEnh_ComboIcon(arg0->controllerPort, (arg4 == 0) ? 0x0008 : (arg4 == 1) ? 0x0002 : (arg4 == 2) ? 0x4000
                          : (arg4 == 3) ? 0x0001 : (arg4 == 4) ? 0x0004 : 0x8000,
                          arg0->numberOfPokemonBrought > 3, arg2 + 8, arg3 + 13, 16, (arg4 == 2 || arg4 == 5) ? 12 : 14)) {
        icon_slot = -1; // (none of the game's icons below)
    }
    if (icon_slot == 0) {
        Gfx_DrawTextureRgba16Ia8(arg2 + 8, arg3 + 13, 16, 14, D_030078C0, D_03007A80, 16, 0x100000);
    }
    if (icon_slot == 1) {
        Gfx_DrawTextureRgba16Ia8(arg2 + 8, arg3 + 13, 16, 14, D_3007620, D_030077E0, 16, 0x100000);
    }
    if (icon_slot == 2) {
        Gfx_DrawTextureRgba16Ia8(arg2 + 8, arg3 + 13, 16, 12, D_0300A080, D_0300A200, 16, 0x100000);
    }
    if (icon_slot == 3) {
        Gfx_DrawTextureRgba16Ia8(arg2 + 8, arg3 + 13, 16, 14, D_030070E0, D_030072A0, 16, 0x100000);
    }
    if (icon_slot == 4) {
        Gfx_DrawTextureRgba16Ia8(arg2 + 8, arg3 + 13, 16, 14, D_03007380, D_03007540, 16, 0x100000);
    }
    if (icon_slot == 5) {
        Gfx_DrawTextureRgba16Ia8(arg2 + 8, arg3 + 13, 16, 12, D_03009E40, D_03009FC0, 16, 0x100000);
    }

    gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);

    Font_BeginTranslucentTextRendering();
    Font_SetActive(1, 0);
    Font_Printf(arg2 + 24, arg3 + 2, arg1->nickname);
    Font_EndTexturedTextRendering();

    if (arg0->pokemonPicked[arg4].hp == 0) {
        var_t0 = 1;
    } else {
        var_t0 = LabPC_StatusToIconIndex(arg0->pokemonPicked[arg4].statusCondition);
    }

    if (var_t0 != 0) {
        gSPDisplayList(gDisplayListHead++, gUiEnvTintTextureDL);
        TypeSymbols_DrawStatusLabel(arg2 + 73, arg3 + 2, var_t0, D_8218AFDC[var_t0]); // PORT: symbols in the translated languages
        gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);
    }
}

/**
 * Draws a Pokemon's HUD details at (x, y): level, HP bar and HP fraction, a gender or
 * marker icon chosen by member_index, and a status icon when it has one.
 * @unverified Name guessed from the code.
 */
void BattleMenu_DrawRosterMemberDetails(TeamRoster* roster, BattleMon* mon, s32 x, s32 y, s32 member_index) {
    s32 var_t0;

    BattleHud_DrawLevelNumber(x + 3, y + 4, mon->level);
    Widget_DrawMeterBar(x + 30, y + 14, mon->hp, mon->maxHp);
    BattleHud_DrawHpFractionText(x + 0x26, y + 0x14, mon->hp, mon->maxHp);

    gSPDisplayList(gDisplayListHead++, D_80060308);

    // PORT: combo button (enhancement): while it is on, the slot's C icon shows the face button that presses it
    if (PortEnh_ComboIcon(roster->controllerPort, (member_index == 0) ? 0x0008 : (member_index == 1) ? 0x0001 : 0x0004,
                          0, x + 8, y + 13, 16, 14)) {
    } else if (member_index == 0) {
        Gfx_DrawTextureRgba16Ia8(x + 8, y + 13, 16, 14, D_030078C0, D_03007A80, 16, 0x100000);
    } else if (member_index == 1) {
        Gfx_DrawTextureRgba16Ia8(x + 8, y + 13, 16, 14, D_030070E0, D_030072A0, 16, 0x100000);
    } else if (member_index == 2) {
        Gfx_DrawTextureRgba16Ia8(x + 8, y + 13, 16, 14, D_03007380, D_03007540, 16, 0x100000);
    }

    gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);

    Font_BeginTranslucentTextRendering();
    Font_SetActive(1, 0);
    Font_Printf(x + 24, y + 2, mon->nickname);
    Font_EndTexturedTextRendering();

    if (roster->pokemonPicked[member_index].hp == 0) {
        var_t0 = 1;
    } else {
        var_t0 = LabPC_StatusToIconIndex(roster->pokemonPicked[member_index].statusCondition);
    }

    if (var_t0 != 0) {
        gSPDisplayList(gDisplayListHead++, gUiEnvTintTextureDL);
        TypeSymbols_DrawStatusLabel(x + 73, y + 2, var_t0, D_8218AFDC[var_t0]); // PORT: symbols in the translated languages
        gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);
    }
}

extern u8 D_8218B02C[];
extern u8 D_8218B044[];
extern u8 D_8218B05C[];
extern u8 D_8218B074[];
extern u8 D_8218B038[];
extern u8 D_8218B050[];
extern u8 D_8218B068[];
extern u8 D_8218B080[];
extern u8* D_8218AFF8[];
/**
 * Draws a three-Pokemon roster panel at (x, y) for team roster: each member's details
 * and name, then a drop shadow around the panel.
 * @unverified Name guessed from the code.
 */
void BattleMenu_DrawRosterPanel(TeamRoster* roster, s16 x, s16 y, s32 color_index) {
    UNUSED s32 pad; // FAKE
    s8* sp88[] = {D_8218B02C, D_8218B044, D_8218B05C, D_8218B074};
    s8* sp78[] = {D_8218B038, D_8218B050, D_8218B068, D_8218B080};
    UNUSED s32 pad2[4]; // FAKE
    BattleMon* mon0 = &roster->pokemonPicked[0];
    BattleMon* mon1 = &roster->pokemonPicked[1];
    BattleMon* mon2 = &roster->pokemonPicked[2];
    s32 i;
    s32 icon; // status icon index, computed but never used here

    if (mon0->hp == 0) {
        icon = 1;
    } else {
        icon = LabPC_StatusToIconIndex(mon0->statusCondition);
    }
    if (mon1->hp == 0) {
        icon = 1;
    } else {
        icon = LabPC_StatusToIconIndex(mon1->statusCondition);
    }
    if (mon2->hp == 0) {
        icon = 1;
    } else {
        icon = LabPC_StatusToIconIndex(mon2->statusCondition);
    }
    Battle_DrawGradientRectWrapper(x + 1, y + 1, 0x63, 0xF, sp88[color_index], sp78[color_index]);
    Battle_DrawGradientRectWrapper(x + 1, y + 0x10, 0x63, 0x1D, sp88[color_index] + 3, sp78[color_index] + 3);
    Battle_DrawGradientRectWrapper(x + 1, y + 0x2D, 0x63, 0x1D, sp88[color_index] + 6, sp78[color_index] + 6);
    Battle_DrawGradientRectWrapper(x + 1, y + 0x4A, 0x63, 0x1D, sp88[color_index] + 9, sp78[color_index] + 9);
    BattleHud_DrawPlainText(x + 0x2C, y + 3, roster->trainerName);
    BattleMenu_DrawRosterMemberDetails(roster, mon0, x + 1, y + 0x10, 0);
    BattleMenu_DrawRosterMemberDetails(roster, mon1, x + 1, y + 45, 1);
    BattleMenu_DrawRosterMemberDetails(roster, mon2, x + 1, y + 74, 2);
    gSPDisplayList(gDisplayListHead++, gUiEnvTintTextureDL);
    Gfx_DrawTextureRgba16(x + 1, y, 0x18, 0x10, D_8218AFF8[color_index], 0x18, 0);
    gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);
    gSPDisplayList(gDisplayListHead++, gUiEnvTintTextureDL);
    BattleHud_DrawBorderTile(x, y - 1, 8, 8, D_030096C0);
    for (i = 7; i < 98; i += 7) {
        BattleHud_DrawBorderTile(x, y + i, 8, 8, D_030095C0);
        BattleHud_DrawBorderTile(x + 93, y + i, 8, 8, D_03009740);
    }

    BattleHud_DrawBorderTile(x, y + 96, 8, 8, D_03009640);
    BattleHud_DrawBorderTile(x + 93, y - 1, 8, 8, D_03009840);
    BattleHud_DrawBorderTile(x + 93, y + 96, 8, 8, D_030097C0);
    for (i = 7; i < 98; i += 7) {
        BattleHud_DrawBorderTile(x + i, y - 1, 8, 8, D_03009940);
        BattleHud_DrawBorderTile(x + i, y + 96, 8, 8, D_030098C0);
    }

    gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);
    BattleHud_DrawTranslucentShadowRect(x - 2, y - 2, 105, 106, 0);
}

typedef struct Colors8211B900 {
    s8* p[4];
} Colors8211B900;
Colors8211B900 D_8218B104 = { { (s8*)D_8218B02C, (s8*)D_8218B044, (s8*)D_8218B05C, (s8*)D_8218B074 } };
Colors8211B900 D_8218B114 = { { (s8*)D_8218B038, (s8*)D_8218B050, (s8*)D_8218B068, (s8*)D_8218B080 } };
extern u8* D_8218AFF8[];
extern Gfx gUiRestoreTextureDL[4]; // PORT: sized (open, the data after its G_ENDDL was lifted as commands)

/**
 * Draws the Pokemon (switch) menu panel: the trainer name and one row per Pokemon brought,
 * through BattleMenu_DrawSwitchPanelEntry. Ran in play every frame while 1P's Pokemon menu (B)
 * was open.
 */
void BattleMenu_DrawSwitchPanel(ActivePokemon* arg0, s16 arg1, s16 arg2, s32 arg3) {
    UNUSED s32 pad[3]; // FAKE
    Colors8211B900 a = D_8218B104;
    Colors8211B900 b = D_8218B114;
    TeamRoster* roster = arg0->side->teamMember[arg0->thumbnail.shownTeamMemberIndex];
    BattleMon* m0 = &arg0->teamRoster->pokemonPicked[0];
    BattleMon* m1 = &arg0->teamRoster->pokemonPicked[1];
    BattleMon* m2 = &arg0->teamRoster->pokemonPicked[2];
    BattleMon* m3 = &arg0->teamRoster->pokemonPicked[3];
    BattleMon* m4 = &arg0->teamRoster->pokemonPicked[4];
    BattleMon* m5 = &arg0->teamRoster->pokemonPicked[5];
    UNUSED s32 pad2[5]; // FAKE
    s32 icon; // status icon index, computed but never used here
    s32 n;

    if (m0->hp == 0) {
        icon = 1;
    } else {
        icon = LabPC_StatusToIconIndex(m0->statusCondition);
    }
    if (m1->hp == 0) {
        icon = 1;
    } else {
        icon = LabPC_StatusToIconIndex(m1->statusCondition);
    }
    if (m2->hp == 0) {
        icon = 1;
    } else {
        icon = LabPC_StatusToIconIndex(m2->statusCondition);
    }
    if (m3->hp == 0) {
        icon = 1;
    } else {
        icon = LabPC_StatusToIconIndex(m3->statusCondition);
    }
    if (m4->hp == 0) {
        icon = 1;
    } else {
        icon = LabPC_StatusToIconIndex(m4->statusCondition);
    }
    if (m5->hp == 0) {
        icon = 1;
    } else {
        icon = LabPC_StatusToIconIndex(m5->statusCondition);
    }
    Battle_DrawGradientRectWrapper(arg1 + 1, arg2 + 1, 0xC8, 0xF, a.p[arg3], b.p[arg3]);
    Battle_DrawGradientRectWrapper(arg1 + 1, arg2 + 0x10, 0xC8, 0x1D, a.p[arg3] + 3, b.p[arg3] + 3);
    Battle_DrawGradientRectWrapper(arg1 + 1, arg2 + 0x2D, 0xC8, 0x1D, a.p[arg3] + 6, b.p[arg3] + 6);
    Battle_DrawGradientRectWrapper(arg1 + 1, arg2 + 0x4A, 0xC8, 0x1D, a.p[arg3] + 9, b.p[arg3] + 9);
    BattleHud_DrawPlainText(arg1 + 0x2C, arg2 + 3, roster->trainerName);
    gSPDisplayList(gDisplayListHead++, gUiEnvTintTextureDL);
    Gfx_DrawTextureRgba16(arg1 + 1, arg2, 24, 16, D_8218AFF8[arg3], 24, 0);
    gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);
    if (roster->numberOfPokemonBrought > 0) {
        BattleMenu_DrawSwitchPanelEntry(roster, m0, arg1 + 1, arg2 + 0x10, 0);
    }
    if (roster->numberOfPokemonBrought >= 2) {
        BattleMenu_DrawSwitchPanelEntry(roster, m1, arg1 + 1, arg2 + 45, 1);
    }
    if (roster->numberOfPokemonBrought >= 3) {
        BattleMenu_DrawSwitchPanelEntry(roster, m2, arg1 + 1, arg2 + 74, 2);
    }
    if (roster->numberOfPokemonBrought >= 4) {
        BattleMenu_DrawSwitchPanelEntry(roster, m3, arg1 + 102, arg2 + 16, 3);
    }
    if (roster->numberOfPokemonBrought >= 5) {
        BattleMenu_DrawSwitchPanelEntry(roster, m4, arg1 + 102, arg2 + 45, 4);
    }
    if (roster->numberOfPokemonBrought >= 6) {
        BattleMenu_DrawSwitchPanelEntry(roster, m5, arg1 + 102, arg2 + 74, 5);
    }
    gSPDisplayList(gDisplayListHead++, gUiEnvTintTextureDL);
    BattleHud_DrawBorderTile(arg1, arg2 - 1, 8, 8, D_030096C0);
    for (n = 1; n < 14; n++) {
        BattleHud_DrawBorderTile(arg1, arg2 + n * 7, 8, 8, D_030095C0);
        BattleHud_DrawBorderTile(arg1 + 194, arg2 + n * 7, 8, 8, D_03009740);
    }
    BattleHud_DrawBorderTile(arg1, arg2 + 96, 8, 8, D_03009640);
    BattleHud_DrawBorderTile(arg1 + 194, arg2 - 1, 8, 8, D_03009840);
    BattleHud_DrawBorderTile(arg1 + 194, arg2 + 96, 8, 8, D_030097C0);
    for (n = 1; n < 28; n++) {
        BattleHud_DrawBorderTile(arg1 + n * 7, arg2 - 1, 8, 8, D_03009940);
        BattleHud_DrawBorderTile(arg1 + n * 7, arg2 + 96, 8, 8, D_030098C0);
    }
    gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);
    BattleHud_DrawTranslucentShadowRect(arg1 - 2, arg2 - 2, 206, 106, 0);
}

extern s8 D_8218B020;
/**
 * Draws the compact 70x40 info box of Pokemon arg0 at (arg1, arg2): the picked Pokemon it shows,
 * with its status icon (a fainted Pokemon uses entry 1), on a tint of side color arg3 that blinks
 * between the D_8218B008 and D_8218B020 palettes while infoBoxBlinkTimer counts down, framed by
 * 8x8 border tiles and a translucent shadow.
 * Seen in play (2026-11-13) (tour of menus and a COM battle): ran in a switch in battle and a Pound
 * turn.
 * @unverified Name was previously used only by callers of this address; the definition was still func_.
 */
void BattleHud_DrawCompactMonStatusBox(ActivePokemon* arg0, s16 arg1, s16 arg2, s32 arg3) {
    BattleMon* mon;
    u32 status;
    u8* color;
    s32 n;
    ActivePokemonState* state;
    u16 val;

    state = &arg0->state;
    mon = &arg0->side->teamMember[arg0->thumbnail.shownTeamMemberIndex]->pokemonPicked[arg0->thumbnail.shownRosterIndex];
    if (mon->hp == 0) {
        status = 1;
    } else {
        status = LabPC_StatusToIconIndex(mon->statusCondition);
    }
    if (state->infoBoxBlinkTimer < 0xFF00) {
        state->infoBoxBlinkTimer -= 0x30;
    }
    val = state->infoBoxBlinkTimer;
    if ((val >> 8) & 1) {
        color = (u8*)(&D_8218B008 + arg3 * 3);
    } else {
        color = (u8*)(&D_8218B020 + arg3 * 3);
    }
    BattleHud_DrawMonInfoBox(arg0, mon, &D_80066AA0[status], arg1 + 1, arg2 + 1, 70, 40, color[0], color[1], color[2], 0xB2);
    gSPDisplayList(gDisplayListHead++, gUiEnvTintTextureDL);
    BattleHud_DrawBorderTile(arg1, arg2, 8, 8, D_030096C0);
    BattleHud_DrawBorderTile(arg1, arg2 + 34, 8, 8, D_03009640);
    BattleHud_DrawBorderTile(arg1 + 0x40, arg2, 8, 8, D_03009840);
    BattleHud_DrawBorderTile(arg1 + 64, arg2 + 34, 8, 8, D_030097C0);
    for (n = 8; n < 0x40; n += 8) {
        BattleHud_DrawBorderTile(arg1 + n, arg2, 8, 8, D_03009940);
        BattleHud_DrawBorderTile(arg1 + n, arg2 + 34, 8, 8, D_030098C0);
    }
    for (n = 8; n < 40; n += 8) {
        BattleHud_DrawBorderTile(arg1, arg2 + n, 8, 8, D_030095C0);
        BattleHud_DrawBorderTile(arg1 + 0x40, arg2 + n, 8, 8, D_03009740);
    }
    gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);
    BattleHud_DrawTranslucentShadowRect(arg1 - 2, arg2 - 2, 76, 45, 0);
}

void Font_SetLineHeight(s32 arg0);
void Battle_DrawGradientRectWrapper(s32 arg0, s32 arg1, s32 arg2, s32 arg3, Color_RGB8* arg4, Color_RGB8* arg5); // PORT: signature from the definition (fragments/battle/gradient_rect.c)
void BattleHud_DrawTranslucentShadowRect(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);

/**
 * Draws the battle message box at (x, y) with the revealed part of the text, in the color of the
 * given side.
 * Seen in play (2026-11-13) (tour of menus and a COM battle): ran in the battle opening, a switch
 * in battle and a Pound turn.
 * @unverified Name from its caller.
 */
void BattleMessage_DrawBox(s32 arg0, s16 arg1, s16 arg2, const char* arg3) { // PORT: arg3 was s32
    s32 i;
    s32 n;

    Battle_DrawGradientRectWrapper(arg1 + 1, arg2 + 1, 238, 36, (Color_RGB8*)(&D_8218B008 + arg0 * 3), (Color_RGB8*)(&D_8218B014 + arg0 * 3));
    Font_BeginTranslucentTextRendering();
    Font_SetActive(2, 0);
    Font_SetLineHeight(0x10);
    if (Port_Text_GetLanguage() != PORT_LANG_ORIGINAL) { // PORT: the typewriter passes the translation as UTF-8
        Port_Font_PrintUtf8(arg1 + 10, arg2 + 5, arg3);
    } else {
        Font_Printf(arg1 + 10, arg2 + 5, arg3);
    }
    Font_EndTexturedTextRendering();
    gSPDisplayList(gDisplayListHead++, gUiEnvTintTextureDL);
    BattleHud_DrawBorderTile(arg1, arg2, 8, 8, D_030096C0);
    BattleHud_DrawBorderTile(arg1, arg2 + 30, 8, 8, D_03009640);
    BattleHud_DrawBorderTile(arg1 + 232, arg2, 8, 8, D_03009840);
    BattleHud_DrawBorderTile(arg1 + 232, arg2 + 30, 8, 8, D_030097C0);
    for (n = 8; n < 232; n += 8) {
        BattleHud_DrawBorderTile(arg1 + n, arg2, 8, 8, D_03009940);
        BattleHud_DrawBorderTile(arg1 + n, arg2 + 30, 8, 8, D_030098C0);
    }
    for (n = 8; n < 0x20; n += 8) {
        BattleHud_DrawBorderTile(arg1, arg2 + n, 8, 8, D_030095C0);
        BattleHud_DrawBorderTile(arg1 + 232, arg2 + n, 8, 8, D_03009740);
    }
    gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);
    BattleHud_DrawTranslucentShadowRect(arg1 - 2, arg2 - 1, 244, 41, 0);
}

/**
 * Draws a side's caption box with the revealed part of the caption text.
 * Seen in play (2026-11-13) (unattended Free Battle in which every Pokémon knows only Metronome, 40
 * turns): ran.
 * @unverified Name from its caller.
 */
void BattleHud_DrawCaptionBox(s32 arg0, s16 arg1, s16 arg2, const char* arg3) { // PORT: arg3 was s32
    s32 n;

    Battle_DrawGradientRectWrapper(arg1 + 1, arg2 + 1, 200, 36, (Color_RGB8*)(&D_8218B008 + arg0 * 3), (Color_RGB8*)(&D_8218B014 + arg0 * 3));
    Font_BeginTranslucentTextRendering();
    Font_SetActive(2, 0);
    Font_SetLineHeight(0x10);
    if (Port_Text_GetLanguage() != PORT_LANG_ORIGINAL) { // PORT: the typewriter passes the translation as UTF-8
        Port_Font_PrintUtf8(arg1 + 10, arg2 + 5, arg3);
    } else {
        Font_Printf(arg1 + 10, arg2 + 5, arg3);
    }
    Font_EndTexturedTextRendering();
    gSPDisplayList(gDisplayListHead++, gUiEnvTintTextureDL);
    BattleHud_DrawBorderTile(arg1, arg2, 8, 8, D_030096C0);
    BattleHud_DrawBorderTile(arg1, arg2 + 30, 8, 8, D_03009640);
    BattleHud_DrawBorderTile(arg1 + 194, arg2, 8, 8, D_03009840);
    BattleHud_DrawBorderTile(arg1 + 194, arg2 + 30, 8, 8, D_030097C0);
    for (n = 8; n < 200; n += 8) {
        BattleHud_DrawBorderTile(arg1 + n, arg2, 8, 8, D_03009940);
        BattleHud_DrawBorderTile(arg1 + n, arg2 + 30, 8, 8, D_030098C0);
    }
    for (n = 8; n < 0x20; n += 8) {
        BattleHud_DrawBorderTile(arg1, arg2 + n, 8, 8, D_030095C0);
        BattleHud_DrawBorderTile(arg1 + 194, arg2 + n, 8, 8, D_03009740);
    }
    gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);
    BattleHud_DrawTranslucentShadowRect(arg1 - 2, arg2 - 1, 205, 40, 0);
}

extern u8 D_0300A500[];
extern u8 D_0300A7A0[];
extern char D_82195A68[];
extern char D_82195A7C[];
extern char D_82195A84[];
/**
 * Draws the こうさんしますか? (Surrender?) prompt with the No/Yes cursor at state.unk_2F.
 */
void BattleMenu_DrawSurrenderPromptWithCursor(ActivePokemon* arg0, s16 arg1, s16 arg2, s32 arg3) {
    s32 pad[2]; // FAKE
    s32 n;

    Battle_DrawGradientRectWrapper(arg1 + 1, arg2 + 1, 200, 36, (Color_RGB8*)(&D_8218B008 + arg3 * 3), (Color_RGB8*)(&D_8218B014 + arg3 * 3));
    Font_BeginTranslucentTextRendering();
    Font_SetActive(2, 0);
    Font_Printf(arg1 + 40, arg2 + 5, D_82195A68);
    Font_Printf(arg1 + 50, arg2 + 20, D_82195A7C);
    Font_Printf(arg1 + 122, arg2 + 20, D_82195A84);
    Font_EndTexturedTextRendering();
    gSPDisplayList(gDisplayListHead++, D_80060308);
    Gfx_DrawTextureRgba16Ia8(arg1 + arg0->state.surrenderCursor * 73 + 27, arg2 + 20, 24, 14, D_0300A500, D_0300A7A0, 24, 0x100000);
    gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);
    gSPDisplayList(gDisplayListHead++, gUiEnvTintTextureDL);
    BattleHud_DrawBorderTile(arg1, arg2, 8, 8, D_030096C0);
    BattleHud_DrawBorderTile(arg1, arg2 + 30, 8, 8, D_03009640);
    BattleHud_DrawBorderTile(arg1 + 194, arg2, 8, 8, D_03009840);
    BattleHud_DrawBorderTile(arg1 + 194, arg2 + 30, 8, 8, D_030097C0);
    for (n = 8; n < 200; n += 8) {
        BattleHud_DrawBorderTile(arg1 + n, arg2, 8, 8, D_03009940);
        BattleHud_DrawBorderTile(arg1 + n, arg2 + 30, 8, 8, D_030098C0);
    }
    for (n = 8; n < 0x20; n += 8) {
        BattleHud_DrawBorderTile(arg1, arg2 + n, 8, 8, D_030095C0);
        BattleHud_DrawBorderTile(arg1 + 194, arg2 + n, 8, 8, D_03009740);
    }
    gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);
    BattleHud_DrawTranslucentShadowRect(arg1 - 2, arg2 - 1, 205, 40, 0);
}

extern u8 D_8219A4F1;
s32 Math_StepToS32(s32 current, s32 target, s32 increase, s32 decrease); // PORT: signature from the definition (matrix.c)
/**
 * Draws the acting Pokemon's nickname centered near the bottom of the screen, fading it in
 * by 5 a frame.
 * @unverified Name guessed from the code.
 */
void BattleHud_DrawActingPokemonNickname(void) {
    u32 len;
    s8* name;
    ActivePokemonState* state = &sActivePokemon[sBattleScene.scene->actingSide]->state;
    BattleMon* bm = &sActivePokemon[sBattleScene.scene->actingSide]->side->teamMember[0]->pokemonPicked[state->rosterIndex];

    D_8219A4F1 = Math_StepToS32(D_8219A4F1, 0xFF, 5, 5);
    Font_BeginTranslucentTextRendering();
    Font_EnableTwoCycleTexturing();
    Gfx_SetEnvColor(0xFF, 0xFF, 0xFF, D_8219A4F1); // #FFFFFF
    Gfx_SetPrimColor(0xFF, 0xFF, 0xF, D_8219A4F1);
    name = (s8*)bm + 0x30;
    len = strlen(name) >> 1;
    Font_SetActive(4, 0);
    Font_Printf(154 - len * 6, 190, name);
    Font_DisableTwoCycleTexturing();
    Font_EndTexturedTextRendering();
}

extern Gfx gUiRestoreTextureDL[4]; // PORT: sized (open, the data after its G_ENDDL was lifted as commands)
extern u8 D_03003EC0[];
extern u8 D_03006C40[];

/**
 * Draws a 104-pixel wide RGBA32 image line by line from y = 23, starting at D_03003EC0.
 * @unverified Name guessed from the code.
 */
void Battle_DrawSpectatorModeBackgroundPanel(void) {
    s32 i;
    u8* tex;

    gSPDisplayList(gDisplayListHead++, gUiEnvTintTextureDL);
    // Keep on one line: IDO schedules the setup differently otherwise.
    tex = D_03003EC0; i = 0x17; do {
        Gfx_DrawTextureRgba32(0x1E, i, 0x68, 1, tex, 0x68, 0);
        tex += 0x1A0;
        i++;
    } while (tex != D_03006C40);
    gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);
}

extern s8 D_8219A4A0[];
extern s8 D_8219A4C8[];
/**
 * Splits str at its first space: the first word goes to D_8219A4A0 and the rest to
 * D_8219A4C8. Returns 1 if there was a space, 0 otherwise.
 * @unverified Name guessed from the code.
 */
s32 BattleText_SplitAtFirstSpace(s8* str) {
    s8 i = 0;
    s8 j = 0;

    do {
        D_8219A4A0[i] = str[i];
        i++;
        D_8219A4A0[i] = 0;
        if (str[i] == ' ') {
            goto found; // FAKE
        }
    } while (str[i] != 0);
    return 0;
found:
    i++;
    do {
        D_8219A4C8[j] = str[i];
        i++;
        j++;
        D_8219A4C8[j] = 0;
    } while (str[i] != 0);
    return 1;
}

// RGB text colors, one per TextLine8211CC8C.color: #FFFFFF #006EFF #FFFFFF #64FF00 #00FF00 #006400 #0064FF #0000FF
u8 D_8218B124[] = { 0xFF, 0xFF, 0xFF, 0x00, 0x6E, 0xFF, 0xFF, 0xFF, 0xFF, 0x64, 0xFF, 0x00, 0x00, 0xFF, 0x00, 0x00, 0x64, 0x00, 0x00, 0x64, 0xFF, 0x00, 0x00, 0xFF };

typedef struct TextLine8211CC8C {
    /* 0x00 */ s8* str;
    /* 0x04 */ u8 color;
    /* 0x05 */ char unk05[3];
} TextLine8211CC8C; // size = 0x8
typedef struct Rgb8211CC8C {
    u8 r, g, b;
} Rgb8211CC8C;
extern TextLine8211CC8C D_82189D8C[];
extern u8 D_8219A4F0[];
extern char D_82195A8C[];
extern char D_82195A94[];
extern char D_82195A9C[];
size_t HAL_Strcmp(char* dest, char* src); // PORT: signature from the definition (hal_libc.c)

// PORT: the staff roll splits each name at its space (family | given) and prints the halves on either side of a gap
// at x - 12 .. x - 6, so neither half is a row of the tables and the kana stayed. In a translated language a name
// line's whole row is looked up instead (CREDITS_*: given name first in the Latin languages, family name first in
// Korean; tools/text/credits_names.py) and split at its first space the same way: the first part ends at the gap,
// the rest starts after it. Returns 0 to let the original code draw the line (headings, the original language,
// Japanese with kanji, which keeps the kana names).
static s32 Port_BattleText_DrawTranslatedName(s8* str, u8 color, s16 x, s32 ty) {
    char head[0x80];
    const char* utf8;
    const char* sp;
    size_t n;

    if (color == 1 || Port_Text_GetLanguage() == PORT_LANG_ORIGINAL || strchr((const char*)str, ' ') == NULL) {
        return 0;
    }
    utf8 = Port_Text_Lookup((const char*)str);
    if (utf8 == NULL || (sp = strchr(utf8, ' ')) == NULL || (n = (size_t)(sp - utf8)) >= sizeof(head)) {
        return 0;
    }
    memcpy(head, utf8, n);
    head[n] = 0;
    Font_SetActive(2, -1);
    Port_Font_PrintUtf8(x - 12 - Port_Font_MeasureUtf8(head), ty, head);
    Font_SetActive(2, -1);
    Port_Font_PrintUtf8(x - 6, ty, sp + 1);
    return 1;
}

/**
 * Draws the battle text box at its stored position, fading it in (or out) by 10 a frame and
 * drawing its lines.
 * @unverified Name guessed from the code.
 */
void BattleText_DrawTextBox(void) {
    UNUSED s32 pad[4]; // FAKE
    s16 x = *(s16*)&D_8219A4F0[0x16]; // FAKE: the text box is read as raw bytes; a struct pointer gets folded
    s16 y = *(s16*)&D_8219A4F0[0x18]; // FAKE
    s32 n = 0;
    s32 i = 0;
    Rgb8211CC8C* c;
    s32 ty;
    s32 len;

    if (D_8219A4F0[3] == 0xFF) {
        return;
    }
    if (D_8219A4F0[0] & 8) {
        D_8219A4F0[2] = Math_StepToS32(D_8219A4F0[2], 0xFF, 0xA, 0xA);
    } else {
        D_8219A4F0[2] = Math_StepToS32(D_8219A4F0[2], 0, 0xA, 0xA);
    }
    for (;;) {
        if (D_8219A4F0[3] == 0) {
            break;
        }
        if (HAL_Strcmp(D_82189D8C[i].str, D_82195A8C) == 0) {
            n++;
            i++;
            if (n == D_8219A4F0[3]) {
                break;
            }
        }
        i++;
    }
    n = 0;
    for (;;) {
        if (HAL_Strcmp(D_82189D8C[i + n].str, D_82195A94) == 0) {
            break;
        }
        n++;
    }
    if (y == 0xB4) {
        if (n >= 7) {
            y = y - n * 0xB - (n / 2) * 0xF + 0x43;
        } else {
            y = y - (n / 2) * 0xF - 0xA;
        }
    } else if (n >= 7) {
        y = y + n * 0xB - (n / 2) * 0xF - 0x43;
    } else {
        y = y - (n / 2) * 0xF + 0xA;
    }
    n = 0;
    for (;;) {
        if (HAL_Strcmp(D_82189D8C[i].str, D_82195A9C) == 0) {
            break;
        }
        ty = y + n * 0xF;
        Font_BeginTranslucentTextRendering();
        Font_EnableTwoCycleTexturing();
        // FAKE: base first, then += index, so D_8218B124 is allocated before the 3 multiplier
        c = (Rgb8211CC8C*)D_8218B124;
        c += D_82189D8C[i].color << 1;
        Gfx_SetEnvColor(c->r, c->g, c->b, D_8219A4F0[2]);
        c = (Rgb8211CC8C*)D_8218B124;
        c += (D_82189D8C[i].color << 1) + 1;
        Gfx_SetPrimColor(c->r, c->g, c->b, D_8219A4F0[2]);
        if (Port_BattleText_DrawTranslatedName(D_82189D8C[i].str, D_82189D8C[i].color, x, ty)) {
            // PORT: drawn translated (a staff name in the translated languages)
        } else if ((BattleText_SplitAtFirstSpace(D_82189D8C[i].str) == 0) || (D_82189D8C[i].color == 1)) {
            len = strlen(D_82189D8C[i].str) >> 1;
            Font_SetActive(2, -1);
            Font_Printf(x - len * 6 - 6, ty, D_82189D8C[i].str);
        } else {
            len = strlen(D_8219A4A0) >> 1;
            Font_SetActive(2, -1);
            Font_Printf(x - len * 12 - 12, ty, D_8219A4A0);
            Font_SetActive(2, -1);
            Font_Printf(x - 6, ty, D_8219A4C8);
        }
        Font_DisableTwoCycleTexturing();
        Font_EndTexturedTextRendering();
        i++;
        n++;
    }
}

extern u8 D_8219A4F0[];
extern u8 D_03003540[];
extern u8 D_03001DA0[];
/**
 * Fades the text box frame in or out by 5 a frame (flag 0x80), and when flag 0x40 is set
 * draws it with the env color as a translucent textured box.
 * @unverified Name guessed from the code.
 */
void BattleText_DrawTextBoxFrame(void) {
    s32 i;
    u8* tex;

    if (D_8219A4F0[0] & 0x80) {
        D_8219A4F0[1] = Math_StepToS32(D_8219A4F0[1], 0xFF, 5, 5);
    } else {
        D_8219A4F0[1] = Math_StepToS32(D_8219A4F0[1], 0, 5, 5);
    }
    if (D_8219A4F0[0] & 0x40) {
        gDPPipeSync(gDisplayListHead++);
        gDPSetCycleType(gDisplayListHead++, G_CYC_1CYCLE);
        gDPSetCombineLERP(gDisplayListHead++, 0, 0, 0, TEXEL0, TEXEL0, 0, ENVIRONMENT, 0, 0, 0, 0, TEXEL0, TEXEL0, 0, ENVIRONMENT, 0);
        gDPSetRenderMode(gDisplayListHead++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
        gDPSetTexturePersp(gDisplayListHead++, G_TP_NONE);
        gDPSetEnvColor(gDisplayListHead++, 0xFF, 0xFF, 0xFF, D_8219A4F0[1]); // #FFFFFF
        for (i = 0, tex = D_03003540; i != 0x10; i++, tex += 0x98) {
            Gfx_DrawTextureIa8(0x54, i + 0x70, 0x98, 1, tex, 0x98, 0);
        }
        gDPPipeSync(gDisplayListHead++);
        gDPSetTexturePersp(gDisplayListHead++, G_TP_PERSP);
        gDPSetAlphaCompare(gDisplayListHead++, G_AC_NONE);
    } else {
        gDPPipeSync(gDisplayListHead++);
        gDPSetCycleType(gDisplayListHead++, G_CYC_1CYCLE);
        gDPSetCombineLERP(gDisplayListHead++, 0, 0, 0, TEXEL0, TEXEL0, 0, ENVIRONMENT, 0, 0, 0, 0, TEXEL0, TEXEL0, 0, ENVIRONMENT, 0);
        gDPSetRenderMode(gDisplayListHead++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
        gDPSetTexturePersp(gDisplayListHead++, G_TP_NONE);
        gDPSetEnvColor(gDisplayListHead++, 0xFF, 0xFF, 0xFF, D_8219A4F0[1]); // #FFFFFF
        for (i = 0, tex = D_03001DA0; i != 42; i++, tex += 0x90) {
            Gfx_DrawTextureIa8(0x58, i + 0x63, 0x90, 1, tex, 0x90, 0);
        }
        gDPPipeSync(gDisplayListHead++);
        gDPSetTexturePersp(gDisplayListHead++, G_TP_PERSP);
        gDPSetAlphaCompare(gDisplayListHead++, G_AC_NONE);
    }
}

/**
 * Draws the strip wipe if it is on.
 * Seen in play (2026-11-13): ran in the 165-move battle sweep (165 of the moves).
 * @unverified Name from Stadium 1.
 */
void BattleScene_DrawStripWipeIfActive(void) {
    if (BattleScene_GetStripWipeState() != 0) {
        BattleScene_DrawStripWipe();
    }
}

extern char D_82195AA4[];
extern char D_82195AB0[];
extern char D_82195AC0[];
extern char D_82195AC8[];
extern char D_82195AD4[];
extern char D_82195AE0[];
extern char D_82195AEC[];
extern char D_82195AF4[];
char* D_8218B13C[] = { D_82195AA4, D_82195AB0, D_82195AC0, D_82195AC8, D_82195AD4, D_82195AE0, D_82195AEC, D_82195AF4 }; // PORT64: string pointers (were s32)
extern u8 D_8219A730;
extern u8 D_8219A731;
extern s8 D_8219A732;
extern u8 D_0300A500[];
extern u8 D_0300A7A0[];
extern Gfx gUiRestoreTextureDL[4]; // PORT: sized (open, the data after its G_ENDDL was lifted as commands)
/**
 * Draws a list panel at (x, y): a translucent black box, the entries from D_8218B13C
 * (dimmed when D_8219A730 is set) and the cursor next to entry D_8219A732.
 * @unverified Name guessed from the code.
 */
void BattleMenu_DrawListPanelUnused(s16 x, s16 y) {
    Ui_DrawPrimColorRect(x, y, 100, 125, 0, 0, 0, 0x3C); // #000000
    Font_BeginTranslucentTextRendering();
    if (D_8219A730 == 0) {
        Gfx_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF); // #FFFFFF
    } else {
        Gfx_SetEnvColor(0xFF, 0xFF, 0xFF, 0x78); // #FFFFFF
    }
    Font_SetActive(1, 0);
    Font_Printf(x + 24, y + 4, D_8218B13C[0]);
    Font_Printf(x + 24, y + 16, D_8218B13C[1]);
    Font_Printf(x + 24, y + 28, D_8218B13C[2]);
    Font_Printf(x + 24, y + 40, D_8218B13C[3]);
    Font_Printf(x + 24, y + 52, D_8218B13C[4]);
    Font_Printf(x + 24, y + 64, D_8218B13C[5]);
    Font_Printf(x + 24, y + 76, D_8218B13C[6]);
    Font_Printf(x + 24, y + 88, D_8218B13C[7]);
    Gfx_SetEnvColor(0xFF, 0xFF, 0, 0xFF); // #FFFF00
    Font_Printf(x + 24, y + 105, D_8218B13C[D_8219A731]);
    Font_EndTexturedTextRendering();
    gSPDisplayList(gDisplayListHead++, D_80060308);
    Gfx_DrawTextureRgba16Ia8(x + 2, y + D_8219A732 * 12 + 3, 24, 14, D_0300A500, D_0300A7A0, 24, 0x100000);
    gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);
}

// PORT: D_82199DE0 is sActivePokemon (battle.h); its uses below go through the typed array
extern char D_82195B00[];
extern char D_82195B0C[];
extern char D_82195B18[];
extern char D_82195B24[];
extern char D_82195B30[];
extern char D_82195B3C[];
extern char D_82195B4C[];
extern char D_82195B50[];
extern char D_82195B58[];
extern char D_82195B60[];
extern char D_82195B64[];
extern char D_82195B68[];
/**
 * Debug overlay: camera distance, X/Y offset, X/Y angle and animation frame.
 * No caller (2026-11-13): nothing in the built ROM jumps to it or holds its address (no jal,
 * no function-pointer word in any fragment), so play cannot reach it.
 * @unverified Name and comment guessed from the code.
 */
void BattleDebug_DrawCameraParams(s16 arg0, s16 arg1) {
    char buf[16];

    Ui_DrawPrimColorRect(arg0, arg1, 130, 80, 0, 0, 0, 0x3C); // #000000
    Font_BeginTranslucentTextRendering();
    Font_SetActive(1, 0);
    Font_Printf(arg0 + 3, arg1 + 4, D_82195B00);
    Font_Printf(arg0 + 3, arg1 + 0x10, D_82195B0C);
    Font_Printf(arg0 + 3, arg1 + 28, D_82195B18);
    Font_Printf(arg0 + 3, arg1 + 40, D_82195B24);
    Font_Printf(arg0 + 3, arg1 + 52, D_82195B30);
    Font_Printf(arg0 + 3, arg1 + 0x40, D_82195B3C);
    Font_EndTexturedTextRendering();
    sprintf(buf, D_82195B4C, sActivePokemon[0]->thumbnail.x);
    BattleHud_DrawSmallDigits(buf, arg0 + 70, arg1 + 6);
    sprintf(buf, D_82195B50, sActivePokemon[0]->thumbnail.y);
    BattleHud_DrawSmallDigits(buf, arg0 + 70, arg1 + 18);
    sprintf(buf, D_82195B58, sActivePokemon[0]->thumbnail.z);
    BattleHud_DrawSmallDigits(buf, arg0 + 70, arg1 + 30);
    sprintf(buf, D_82195B60, sActivePokemon[0]->thumbnail.rotationX);
    BattleHud_DrawSmallDigits(buf, arg0 + 70, arg1 + 42);
    sprintf(buf, D_82195B64, sActivePokemon[0]->thumbnail.rotationY);
    BattleHud_DrawSmallDigits(buf, arg0 + 70, arg1 + 54);
    sprintf(buf, D_82195B68, sActivePokemon[0]->thumbnail.idleTimer);
    BattleHud_DrawSmallDigits(buf, arg0 + 75, arg1 + 66);
}

extern char D_82195B6C[];
extern char D_82195B74[];
extern char D_82195B80[];
extern char D_82195B8C[];
extern char D_82195B98[];
extern char D_82195BA4[];
extern char D_82195BB4[];
extern char D_82195BC4[];
extern char D_82195BD4[];
char* D_8218B15C[] = { D_82195B6C, D_82195B74, D_82195B80, D_82195B8C, D_82195B98, D_82195BA4, D_82195BB4, D_82195BC4, D_82195BD4 }; // PORT64: string pointers (were s32)

/**
 * Debug overlay: カメラ (Camera) label.
 * No caller (2026-11-13): nothing in the built ROM jumps to it or holds its address (no jal,
 * no function-pointer word in any fragment), so play cannot reach it.
 * @unverified Name and comment guessed from the code.
 */
void BattleDebug_DrawCameraLabel(s16 arg0, s16 arg1) {
    Ui_DrawPrimColorRect(arg0, arg1, 110, 30, 0, 0, 0, 0x3C); // #000000
    Font_BeginTranslucentTextRendering();
    Font_SetActive(1, 0);
    Font_Printf(arg0 + 3, arg1 + 4, &D_82195BE4);
    Font_Printf(arg0 + 35, arg1 + 16, D_8218B15C[D_8219A5A4]);
    Font_EndTexturedTextRendering();
}

typedef struct Entry8006A9CC {
    /* 0x0 */ char* name;
    /* 0x4 */ char unk04[0x8];
} Entry8006A9CC; // size = 0xC
// PORT: D_8006A9CC (the move table seen 8 bytes early) is read as D_8006A9D4[id - 1]

extern s32 D_8219A764;
extern s32 D_8219A760;
extern s32 D_8219A740;
extern s32 D_8219A744;
extern u8 D_8219A748;
extern u8 D_8219A749;
extern u8 D_8219A74A;
extern u8 D_8219A74B;
extern char D_82195D40[];
extern char D_82195D48[];
extern char D_82195D50[];
extern char D_82195D5C[];
extern char D_82195D68[];
extern char D_82195D70[];
extern char D_82195D7C[];
extern char D_82195D88[];
extern char D_82195D90[];
extern char D_82195D9C[];
extern char D_82195DA8[];
extern char D_82195DAC[];
extern char D_82195BEC[], D_82195BF8[], D_82195C04[], D_82195C10[];
extern char D_82195C1C[], D_82195C24[], D_82195C30[], D_82195C38[], D_82195C40[], D_82195C4C[];
extern char D_82195C58[], D_82195C60[], D_82195C68[], D_82195C70[], D_82195C78[], D_82195C84[], D_82195C90[], D_82195C9C[];
extern char D_82195CA8[], D_82195CB0[], D_82195CB8[], D_82195CC0[], D_82195CC8[], D_82195CD8[], D_82195CE4[], D_82195CF0[];
extern char D_82195CFC[], D_82195D04[], D_82195D0C[], D_82195D14[], D_82195D1C[], D_82195D28[], D_82195D34[];

/**
 * Debug overlay: ステップ1 (Step 1) option lists, MODE, and しぬ/しなない (faint / don't faint).
 * No caller (2026-11-13): nothing in the built ROM jumps to it or holds its address (no jal,
 * no function-pointer word in any fragment), so play cannot reach it.
 * @unverified Name and comment guessed from the code.
 */
void BattleDebug_DrawStepMenu(s16 arg0, s16 arg1) {
    char buf[16];
    char* labels[] = { D_82195BEC, D_82195BF8, D_82195C04, D_82195C10 };
    char* names0[] = { D_82195C1C, D_82195C24, D_82195C30, D_82195C38, D_82195C40, D_82195C4C };
    char* names1[] = { D_82195C58, D_82195C60, D_82195C68, D_82195C70, D_82195C78, D_82195C84, D_82195C90, D_82195C9C };
    char* names2[] = { D_82195CA8, D_82195CB0, D_82195CB8, D_82195CC0, D_82195CC8, D_82195CD8, D_82195CE4, D_82195CF0 };
    char* names3[] = { D_82195CFC, D_82195D04, D_82195D0C, D_82195D14, D_82195D1C, D_82195D28, D_82195D34 };

    Ui_DrawPrimColorRect(arg0, arg1, 120, 130, 0, 0, 0, 0x3C); // #000000
    Font_BeginTranslucentTextRendering();
    Font_SetActive(1, 0);
    Font_Printf(arg0 + 3, arg1 + 2, D_82195D40);
    if (D_8219A764 == 0) {
        Font_Printf(arg0 + 60, arg1 + 2, D_82195D48);
    } else {
        Font_Printf(arg0 + 60, arg1 + 2, D_82195D50);
    }
    Font_Printf(arg0 + 60, arg1 + 16, sActivePokemon[D_8219A760]->teamRoster->trainerName);
    Font_Printf(arg0 + 3, arg1 + 0x10, D_82195D5C);
    Font_Printf(arg0 + 3, arg1 + 28, D_82195D68);
    if (D_8219A740 == 0xA6) {
        Font_Printf(arg0 + 35, arg1 + 28, D_82195D70);
    } else {
        Font_Printf(arg0 + 35, arg1 + 28, D_8006A9D4[(D_8219A740) - 1].name);
    }
    Font_Printf(arg0 + 3, arg1 + 40, D_82195D7C);
    Font_Printf(arg0 + 3, arg1 + 52, D_82195D88);
    if (D_8219A744 == 0xA6) {
        Font_Printf(arg0 + 35, arg1 + 52, D_82195D90);
    } else {
        Font_Printf(arg0 + 35, arg1 + 52, D_8006A9D4[(D_8219A744) - 1].name);
    }
    Font_Printf(arg0 + 3, arg1 + 0x40, D_82195D9C);
    Font_Printf(arg0 + 3, arg1 + 76, labels[0]);
    Font_Printf(arg0 + 60, arg1 + 76, names0[D_8219A748]);
    Font_Printf(arg0 + 3, arg1 + 88, labels[1]);
    Font_Printf(arg0 + 60, arg1 + 88, names1[D_8219A749]);
    Font_Printf(arg0 + 3, arg1 + 100, labels[2]);
    Font_Printf(arg0 + 60, arg1 + 100, names2[D_8219A74A]);
    Font_Printf(arg0 + 3, arg1 + 112, labels[3]);
    Font_Printf(arg0 + 60, arg1 + 112, names3[D_8219A74B]);
    Font_EndTexturedTextRendering();
    sprintf(buf, D_82195DA8, D_8219A740);
    BattleHud_DrawSmallDigits(buf, arg0 + 60, arg1 + 40);
    sprintf(buf, D_82195DAC, D_8219A744);
    BattleHud_DrawSmallDigits(buf, arg0 + 60, arg1 + 64);
}

extern s32 D_8219A740;
extern s32 D_8219A74C;
extern s32 D_8219A750;
extern char* D_8218B218[]; // PORT: was s32[], holds string pointers
extern char* D_8218B204[]; // PORT: was s32[], holds string pointers
extern char D_82195E04[];
extern char D_82195E10[];
extern char D_82195E20[];
extern char D_82195E28[];
extern char D_82195E3C[];
extern char D_82195E50[];
extern char D_82195E54[];
extern char D_82195E6C[];
extern char D_82195E7C[];
extern char D_82195E84[];
extern char D_82195E90[];
extern char D_82195E94[];
extern char D_82195E98[];
extern char D_82195E9C[];
extern char D_82195EA0[];
extern char D_82195EA4[];
extern s32 D_8219A75C;
extern s32 D_8219A768;
/**
 * Debug overlay for move effects: move name and number, turn, effect 1/2 start, end frame and current frame.
 * No caller (2026-11-13): nothing in the built ROM jumps to it or holds its address (no jal,
 * no function-pointer word in any fragment), so play cannot reach it.
 * @unverified Name and comment guessed from the code.
 */
void BattleDebug_DrawMoveEffectViewer(s16 arg0, s16 arg1) {
    char buf[16];
    s32 val;
    UNUSED s32 pad[1]; // FAKE: stack padding

    val = sActivePokemon[0]->animationTimer;
    Ui_DrawPrimColorRect(arg0, arg1, 170, 112, 0, 0, 0, 0x3C); // #000000
    Font_BeginTranslucentTextRendering();
    Font_SetActive(1, 0);
    Font_Printf(arg0 + 3, arg1 + 4, D_82195E04);
    Font_Printf(arg0 + 100, arg1 + 4, D_8006A9D4[(D_8219A740) - 1].name);
    Font_Printf(arg0 + 3, arg1 + 0x10, D_82195E10);
    Font_Printf(arg0 + 3, arg1 + 28, D_82195E20);
    if (D_8219A75C == 3) {
        Gfx_SetEnvColor(0xFF, 0xFF, 0xFF, 0x3C); // #FFFFFF
        Font_Printf(arg0 + 100, arg1 + 28, D_8218B218[D_8219A75C]);
        Gfx_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF); // #FFFFFF
    } else {
        Font_Printf(arg0 + 100, arg1 + 28, D_8218B218[D_8219A75C]);
    }
    Font_Printf(arg0 + 3, arg1 + 40, D_82195E28);
    Font_Printf(arg0 + 3, arg1 + 52, D_82195E3C);
    if (D_8219A750 == 0) {
        Font_Printf(arg0 + 105, arg1 + 52, D_82195E50);
    }
    Font_Printf(arg0 + 3, arg1 + 0x40, D_82195E54);
    Gfx_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF); // #FFFFFF
    Font_Printf(arg0 + 3, arg1 + 76, D_82195E6C);
    Font_Printf(arg0 + 3, arg1 + 88, D_82195E7C);
    Font_Printf(arg0 + 100, arg1 + 88, D_8218B204[D_8219A5A4]);
    Font_Printf(arg0 + 3, arg1 + 100, D_82195E84);
    Font_EndTexturedTextRendering();
    sprintf(buf, D_82195E90, D_8219A740);
    BattleHud_DrawSmallDigits(buf, arg0 + 100, arg1 + 18);
    sprintf(buf, D_82195E94, val);
    BattleHud_DrawSmallDigits(buf, arg0 + 100, arg1 + 78);
    sprintf(buf, D_82195E98, D_8219A74C);
    BattleHud_DrawSmallDigits(buf, arg0 + 110, arg1 + 42);
    if (D_8219A750 != 0) {
        sprintf(buf, D_82195E9C, D_8219A750);
        BattleHud_DrawSmallDigits(buf, arg0 + 110, arg1 + 54);
    }
    sprintf(buf, D_82195EA0, D_8219A768);
    BattleHud_DrawSmallDigits(buf, arg0 + 110, arg1 + 66);
    sprintf(buf, D_82195EA4, ANIM_END(sActivePokemon[0]->displayObject.transformAnim.data)); // PORT: anim_raw.h
    BattleHud_DrawSmallDigits(buf, arg0 + 100, arg1 + 102);
}

extern char* D_8218B228[]; // PORT: was s32[], holds string pointers
extern char D_82195EF0[];
extern char D_82195EFC[];
extern char D_82195F0C[];
extern char D_82195F20[];
extern char D_82195F34[];
extern char D_82195F38[];
extern char D_82195F48[];
extern char D_82195F50[];
extern char D_82195F5C[];
extern char D_82195F60[];
extern char D_82195F64[];
extern char D_82195F68[];
extern char D_82195F6C[];
/**
 * Debug overlay for move effects with the camera: move name and number, effect 1/2 start, current frame, camera and frame.
 * No caller (2026-11-13): nothing in the built ROM jumps to it or holds its address (no jal,
 * no function-pointer word in any fragment), so play cannot reach it.
 * @unverified Name and comment guessed from the code.
 */
void BattleDebug_DrawMoveCameraViewer(s16 arg0, s16 arg1) {
    char buf[16];
    s32 val;
    UNUSED s32 pad[1]; // FAKE: stack padding

    val = sActivePokemon[0]->animationTimer;
    Ui_DrawPrimColorRect(arg0, arg1, 170, 90, 0, 0, 0, 0x3C); // #000000
    Font_BeginTranslucentTextRendering();
    Font_SetActive(1, 0);
    Font_Printf(arg0 + 3, arg1 + 4, D_82195EF0);
    Font_Printf(arg0 + 105, arg1 + 4, D_8006A9D4[(D_8219A740) - 1].name);
    Font_Printf(arg0 + 3, arg1 + 0x10, D_82195EFC);
    Font_Printf(arg0 + 3, arg1 + 28, D_82195F0C);
    Font_Printf(arg0 + 3, arg1 + 40, D_82195F20);
    if (D_8219A750 == 0) {
        Font_Printf(arg0 + 105, arg1 + 40, D_82195F34);
    }
    Font_Printf(arg0 + 3, arg1 + 52, D_82195F38);
    Font_Printf(arg0 + 3, arg1 + 0x40, D_82195F48);
    Font_Printf(arg0 + 105, arg1 + 64, D_8218B228[D_8219A5A4]);
    Font_Printf(arg0 + 3, arg1 + 76, D_82195F50);
    Font_EndTexturedTextRendering();
    sprintf(buf, D_82195F5C, D_8219A740);
    BattleHud_DrawSmallDigits(buf, arg0 + 105, arg1 + 18);
    sprintf(buf, D_82195F60, val);
    BattleHud_DrawSmallDigits(buf, arg0 + 105, arg1 + 54);
    if (D_8219A750 != 0) {
        sprintf(buf, D_82195F64, D_8219A750);
        BattleHud_DrawSmallDigits(buf, arg0 + 105, arg1 + 42);
    }
    sprintf(buf, D_82195F68, D_8219A74C);
    BattleHud_DrawSmallDigits(buf, arg0 + 105, arg1 + 30);
    sprintf(buf, D_82195F6C, ANIM_END(sActivePokemon[0]->displayObject.transformAnim.data)); // PORT: anim_raw.h
    BattleHud_DrawSmallDigits(buf, arg0 + 100, arg1 + 78);
}

extern s32 D_8219A74C;
extern s32 D_8219A754;
extern char D_82195F70[];
extern char D_82195F84[];
extern char D_82195F98[];
extern char D_82195FA8[];
extern char D_82195FB4[];
extern char D_82195FB8[];
extern char D_82195FBC[];
extern char D_82195FC0[];
/**
 * Debug overlay: effect start, sound start, current frame and frame.
 * No caller (2026-11-13): nothing in the built ROM jumps to it or holds its address (no jal,
 * no function-pointer word in any fragment), so play cannot reach it.
 * @unverified Name and comment guessed from the code.
 */
void BattleDebug_DrawEffectSoundTiming(s16 arg0, s16 arg1) {
    char buf[16];
    UNUSED s32 pad[1]; // FAKE: stack padding
    s32 val = sActivePokemon[0]->animationTimer;

    Ui_DrawPrimColorRect(arg0, arg1, 170, 54, 0, 0, 0, 0x3C); // #000000
    Font_BeginTranslucentTextRendering();
    Font_SetActive(1, 0);
    Font_Printf(arg0 + 3, arg1 + 4, D_82195F70);
    Font_Printf(arg0 + 3, arg1 + 0x10, D_82195F84);
    Gfx_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF); // #FFFFFF
    Font_Printf(arg0 + 3, arg1 + 28, D_82195F98);
    Font_Printf(arg0 + 3, arg1 + 40, D_82195FA8);
    Font_EndTexturedTextRendering();
    sprintf(buf, D_82195FB4, val);
    BattleHud_DrawSmallDigits(buf, arg0 + 100, arg1 + 30);
    sprintf(buf, D_82195FB8, D_8219A74C);
    BattleHud_DrawSmallDigits(buf, arg0 + 100, arg1 + 6);
    sprintf(buf, D_82195FBC, D_8219A754);
    BattleHud_DrawSmallDigits(buf, arg0 + 100, arg1 + 18);
    sprintf(buf, D_82195FC0, ANIM_END(sActivePokemon[0]->displayObject.transformAnim.data)); // PORT: anim_raw.h
    BattleHud_DrawSmallDigits(buf, arg0 + 100, arg1 + 42);
}

extern char D_82195FC4[];
extern char D_82195FD0[];
extern char D_82195FD8[];
extern char D_82195FE4[];
extern char D_82195FF0[];
extern s32 D_8219A760;
/**
 * Debug overlay: Pokemon, Poke Ball, number and player.
 * No caller (2026-11-13): nothing in the built ROM jumps to it or holds its address (no jal,
 * no function-pointer word in any fragment), so play cannot reach it.
 * @unverified Name and comment guessed from the code.
 */
void BattleDebug_DrawPokeBallViewer(s16 arg0, s16 arg1) {
    char buf[16];
    BattleMonRuntime* mon = &sActivePokemon[D_8219A760]->state.runtime; // PORT: typed (was the N64 offset 0x7C6 on an s32)

    Ui_DrawPrimColorRect(arg0, arg1, 120, 60, 0, 0, 0, 0x3C); // #000000
    Font_BeginTranslucentTextRendering();
    Font_SetActive(1, 0);
    Font_Printf(arg0 + 3, arg1 + 4, D_82195FC4);
    if (mon->species >= 0x98) {
        Font_Printf(arg0 + 60, arg1 + 4, D_82195FD0);
    } else {
        Font_Printf(arg0 + 60, arg1 + 4, D_80064C5C[mon->species - 1].name);
    }
    Font_Printf(arg0 + 3, arg1 + 0x10, D_82195FD8);
    Font_Printf(arg0 + 3, arg1 + 28, D_82195FE4);
    Font_Printf(arg0 + 60, arg1 + 28, sActivePokemon[D_8219A760]->teamRoster->trainerName);
    Font_EndTexturedTextRendering();
    sprintf(buf, D_82195FF0, mon->species);
    BattleHud_DrawSmallDigits(buf, arg0 + 60, arg1 + 18);
}

extern char D_82195FF4[];
extern char D_82195FF8[];
/**
 * Draws a small translucent panel at (x, y) with two formatted values from the
 * scene's +0xCC object (its fields 0x34 and 0x38).
 * @unverified Name guessed from the code.
 */
void BattleDebug_DrawCameraClipPlanes(s16 x, s16 y) {
    char buf[16];

    Ui_DrawPrimColorRect(x, y, 80, 30, 0, 0, 0, 0x3C); // #000000
    sprintf(buf, D_82195FF4, sBattleScene.scene->camera->perspective.nearPlane);
    BattleHud_DrawSmallDigits(buf, x + 3, y + 2);
    sprintf(buf, D_82195FF8, sBattleScene.scene->camera->perspective.farPlane);
    BattleHud_DrawSmallDigits(buf, x + 3, y + 0x10);
}
