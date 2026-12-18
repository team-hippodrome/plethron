/* Fixed-layout split; original translation-unit boundaries remain unconfirmed. */
#include "lab_pc.h"
#include "asset_archive.h"
#include "font.h"
#include "graphics_textures.h"
#include "input.h"
#include "memory_main.h"
extern s32 pad_D_8831A4DC[8];
#include "m2c_macros.h"

// PORT: the decomp called these without a prototype (IDO allows it; clang does not).
s32 Audio_PlaySystemSound(s32 sound_id);
void LabItem_DrawBackground(void);
void Menu_DrawItems(Menu* arg0, s32 arg1, s32 arg2, s32 arg3, intptr_t arg4); // PORT: matches the definition
void Ui_DrawTintedScreenBackground(s32 start, s32 end, s32 r, s32 g, s32 b);

// PORT: the decomp called these without a prototype (IDO allows it; clang does not).
s32 Window_UpdateAndDrawFrame(Window* window); // PORT: returns its frame result
void ScrollList_SetItems(ScrollList* arg0, ByteMatrix* arg1, u16* arg2); // PORT: matches the definition
void LabItem_Unused(void);
s32 LabItem_ComputeRemainingCapacity(s32 arg0, ByteMatrix* arg1);
s32 LabItem_ComputeMaxTransferQuantity(s32 arg0, ByteMatrix* arg1);
s32 LabItem_FindOrAllocateGamePakBoxSlot(LabItemSaveSlot* arg0, s32 arg1, char* arg2);
void LabItem_LoadGamePakBoxSlots(LabItemSaveSlot* arg0);
void LabItem_ReadDeckEntries(s32 arg0, s32 arg1, s32 arg2, ByteMatrix* arg3);
s32 func_800275E4(ByteMatrix* arg0, s32 arg1); // PORT: matches ByteMatrix_RemoveRow
void ScrollList_SetCursorKeepOffset(s32*, s32);
s32 func_800275E4(ByteMatrix* arg0, s32 arg1); // PORT: matches ByteMatrix_RemoveRow
s32 func_800274E0(ByteMatrix* arg0, s8* arg1, s32 arg2); // PORT: matches ByteMatrix_InsertRow
void ScrollList_SetCursorKeepOffset(s32*, s32);
extern M2C_UNK D_8900A5B8;
void Window_SetRect(s8*, s32, s32, s32, s32);
void Window_InitLabeled(s8*, s32, s32, s32, Color_RGBA8, char*);
void func_8000B2F4(Controller* arg0); // PORT: matches Input_SetRepeatController
extern Color_RGBA8 D_8900A5C0;
extern char D_89018460[];
extern char D_89018468[];
extern struct Controller* gPlayer1Controller; // PORT: gPlayer1Controller, a pointer
void Font_Printf(s32 x, s32 y, const char* fmt, ...);
void Ui_DrawTexturedDivider(s32, s32, s32, void*);
void Ui_FillRectPrimEnvColor(s32, s32, s32, s32, Color_RGBA8, Color_RGBA8);
void func_80029028(s32, s32, s32, s32, Color_RGBA8);
void Window_DrawLabeled(s8*, s32);
extern struct FrameTextures D_8007356C; // PORT: typed so the lifter widens its texture pointers (was raw bytes)
extern u8 D_800734A8[];
extern Gfx D_80060270[];
extern Color_RGBA8 D_8900A5C4;
extern Color_RGBA8 D_8900A5C8;
extern Color_RGBA8 D_8900A5CC;
s32 Ui_HandleHorizontalSelectionInput(UiSelection* arg0); // PORT: matches Ui_HandleHorizontalSelectionInput
s32 Ui_GetSelectionDirection(Controller* arg0); // PORT: matches Ui_GetSelectionDirection
extern struct Controller* gPlayer1Controller; // PORT: gPlayer1Controller, a pointer
extern Color_RGBA8 D_8900A5BC;
void Gfx_DrawTextureRgba16(s32 x1, s32 y1, s32 draw_width, s32 height, u8* texture, s32 load_width, s32 texture_spread_x_mode); // PORT: matches Gfx_DrawTextureRgba16
void Font_DrawCharAt(s32 x, s32 y, s32 chr);
void Font_SetColorForFlags(s32);
void Ui_DrawRoundedFrame(s32, s32, s32, s32, Color_RGBA8);
void TextBox_Draw(TextBox*);
extern Gfx D_80073408[];
extern Gfx D_80073438[];
extern Color_RGBA8 D_80073520;
extern u8 D_04002130[];
extern u8 D_04002238[];
extern u8 D_04002340[];
extern u8 D_04002448[];
extern char D_89018470[];
extern struct Controller* gPlayer1Controller; // PORT: gPlayer1Controller, a pointer
extern M2C_UNK D_89018474;
void Ui_FillRectHighlighted(s32, s32, s32, s32, Color_RGBA8);
void Gfx_SetEnvColor(s32 r, s32 g, s32 b, s32 a); // PORT: matches Gfx_SetEnvColor
extern Color_RGBA8 D_8900A5D4[];
extern u8 D_800734A8[];
void Window_SetRect(s8*, s32, s32, s32, s32);
void Menu_Init(Menu* arg0, ByteMatrix* arg1, u16* arg2, MenuDrawItemFunc arg3, s32 arg4, s32 arg5); // PORT: matches the definition
void func_80027804(PointerList* arg0, void** arg1, s32 arg2, s32 arg3); // PORT: matches PointerList_Initialize
s32 Menu_UpdateCursorSkipDisabled(void*);
extern Gfx D_80060270[];
extern Color_RGBA8 D_8900A5E0;
extern Color_RGBA8 D_8900A5E8;
extern Color_RGBA8 D_8900A5EC[];
extern char D_8901848C[];
char* func_8001FDC8(s32 arg0, char* arg1); // PORT: matches Text_GetTmHmName
s32 func_80031C24(s32 arg0); // PORT: matches LabItem_IsQuantitylessItem
s32 LabItem_IsQuantitylessItemForOperation(s32 arg0); // PORT: matches LabItem_IsQuantitylessItemForOperation
void Font_SetColorForFlags(s32);
void ScrollList_Init(ScrollList* arg0, ByteMatrix* arg1, u16* arg2, s32 arg3, MenuDrawItemFunc arg4, s32 arg5, s32 arg6); // PORT: matches the definition
void LabItem_DrawItemCountRow(s32 x, s32 y, u8* row, s32 index, s32 flags); // PORT: matches the definition
void ScrollList_DrawSmoothScroll(ScrollList* menu, s32 x, s32 y, s32 mask, intptr_t arg4); // PORT: matches the definition
void ScrollList_DrawInlineItems(ScrollList* menu, s32 x, s32 y, s32 mask, intptr_t arg4); // PORT: matches the definition
void Ui_DrawNumberZeroPadded(s32, s32, s32, s32);
void func_8001BCB4(s32 x1, s32 y1, s32 draw_width, s32 height, u8* texture, s32 load_width, s32 texture_spread_x_mode); // PORT: matches Gfx_DrawTextureIa8
extern Gfx D_80073450[];
extern u8 D_04011AB8[];
s32 ScrollList_UpdateCursor(void*);
s32 ScrollList_UpdateSmoothScroll(void*);
extern PrimEnvColor D_8900A608;
extern PrimEnvColor D_8900A610;
extern u8* D_89017A80[];
extern u8 D_89017A98[];
extern Gfx D_80073408[];
extern Gfx D_80073438[];
void Font_SetColorForFlags(s32);
s32 func_8002BC44(s32 arg0); // PORT: matches GbSave_GameToCategoryIndex
void Font_Printf(s32 x, s32 y, const char* fmt, ...);
extern u8 D_800734A8[];
void Font_Printf(s32 x, s32 y, const char* fmt, ...);
extern u8 D_800734A8[];
extern char* D_8900A650[]; // PORT: a table of string pointers (was s32)
extern char* D_8900A660[];
extern char* D_8900A66C[];
extern s8* D_8900A678[];
char* func_80031BC0(s32 item_id, char* dest); // PORT: matches func_8002E160_jp
typedef struct LabItemGridZ {
    /* 0x00 */ u8* data;
    /* 0x04 */ s32 pad04[2];
    /* 0x0C */ s32 stride;
} LabItemGridZ;
typedef struct LabItemCursorZ {
    /* 0x00 */ LabItemGridZ* grid;
    /* 0x04 */ s32 pad04;
    /* 0x08 */ s32 selected;
} LabItemCursorZ;
#define CURSOR(p) ((LabItemCursorZ*)((p) + 0x1E4))
s32 func_80027654(ByteMatrix* arg0, s8* a1, s32 arg2); // PORT: matches ByteMatrix_CopyRow
s32 func_80027700(ByteMatrix* arg0, s8* a1, s32 arg2); // PORT: matches ByteMatrix_CopyRowAt
s32 func_80027654(ByteMatrix* arg0, s8* a1, s32 arg2); // PORT: matches ByteMatrix_CopyRow
s32 func_80027700(ByteMatrix* arg0, s8* a1, s32 arg2); // PORT: matches ByteMatrix_CopyRowAt
extern Color_RGBA8 D_8900A698;
extern LabPcImage D_8900A69C; // PORT: an image header (was u8[])
extern char D_89018660[];
extern char D_8901866C[];
void Ui_DrawImageInStrips(void*, s32, s32);
void Font_SetColorForFlags(s32);
extern Color_RGBA8 D_8900A6AC;
extern Color_RGBA8 D_8900A6B0;
extern char D_89018678[];
void LabItem_DrawTrainerInfo(s32 x, s32 y, LabItemSaveSlot* slot, s32 index, s32 flags); // PORT: matches the definition
void Window_SetRect(s8*, s32, s32, s32, s32);
void Menu_Init(Menu* arg0, ByteMatrix* arg1, u16* arg2, MenuDrawItemFunc arg3, s32 arg4, s32 arg5); // PORT: matches the definition
void func_80027410(ByteMatrix* arg0, void* arg1, s32 arg2, s32 arg3, s32 arg4); // PORT: matches TableView_Initialize
void Ui_DrawTexturedDivider(s32, s32, s32, void*);
void Window_DrawFrame(void*);
void Menu_DrawInlineItems(Menu* arg0, s32 arg1, s32 arg2, s32 arg3, intptr_t arg4); // PORT: matches the definition
extern struct FrameTextures D_8007356C; // PORT: typed so the lifter widens its texture pointers (was raw bytes)
extern u8 D_89018688[];
s32 Menu_UpdateCursor(void*);
extern u8 D_8900A580[];
extern u8 D_8900A584[];
extern u8 D_8900A5A0[];
extern u8 D_8900A5A4[];
extern u8 D_8900A5A8[];
extern u8 D_8900A5AC[];
extern Color_RGBA8 D_8900A6B4;
extern Color_RGBA8 D_8900A6B8;
extern u8 D_8900BFC0[];
extern u8 D_89010368[];
extern u8 D_890110F0[];
extern PrimEnvColor D_8900A6BC;
extern PrimEnvColor D_8900A6C4;
extern Gfx D_80073408[];
extern Gfx D_80073438[];
extern u8 D_89017A98[];
extern char D_890186C0[];
extern char D_890186CC[];
void Ui_FillRectPrimEnvColor(s32, s32, s32, s32, Color_RGBA8, Color_RGBA8);
void Font_SetColorForFlags(s32);
extern char* D_8900A6CC[]; // PORT: a table of string pointers (was s32)
extern s8 *D_8900A6D8[];
void Ui_DrawTexturedFrameDecal(s32, s32, s32, s32, u8*);
extern struct FrameTextures D_800735C4; // PORT: typed so the lifter widens its texture pointers (was raw bytes)
void Window_DrawFrame(void*);
s32 func_8002B2B0(void* arg0); // PORT: matches Ui_HandleVerticalSelectionInput (a cursor pointer)
s32 LabItem_UpdateItemList(void *, u32);
void BgStage_DrawFrame(void);


extern s32 D_89019108;
void func_80022118(s32 arg0); // PORT: matches GbSave_ValidateBeforeWrite
void func_80022188(s32 arg0); // PORT: matches GbSave_RequirePakPresent
s32 func_8002207C(s32 arg0); // PORT: matches GbSave_RebuildAndWriteSave
void GbSave_RunReportErrorLoop(s32);
void Save_CommitPokemonRecords(void);
void func_800245E0(s32 arg0, s32 arg1); // PORT: matches Save_ResetAndCommitTypedRecord
void LabItem_DrawScreen(LabItemScreen*);
/**
 * Writes the changed item lists back to the save and flushes it.
 * Seen in play (2026-11-13) ran on レポートしてやめる (ないようが へんこうされています) after moving items in せいとん >
 * どうぐをいどうする.
 */
void LabItem_SaveChanges(LabItemScreen* screen) {
    s32 locked = 0;
    s32 flush = 0;

    if ((screen->dirty[0] != 0) || (screen->dirty[1] != 0)) {
        locked = 1;
    }
    if (locked) {
        func_80022118(D_89019108);
    }
    if (screen->dirty[0] != 0) {
        LabItem_WriteDeckBack(0x23, D_89019108, 0, &screen->itemTables[0], 0, NULL, -1);
    }
    if (screen->dirty[1] != 0) {
        LabItem_WriteDeckBack(0x22, D_89019108, 0, &screen->itemTables[1], 0, NULL, -1);
    }
    if (screen->gamePakSlot != -1) {
        if (screen->saveSlots[screen->gamePakSlot].present != 0) {
            if (screen->dirty[2] != 0) {
                flush = 1;
                if (screen->itemTables[2].count == 0) {
                    func_800245E0(0x12, screen->gamePakSlot);
                } else {
                    LabItem_WriteDeckBack(0x12, 0, screen->gamePakSlot, &screen->itemTables[2], 0, NULL, -1);
                }
            }
        } else if (screen->itemTables[2].count > 0) {
            flush = 1;
            LabItem_WriteDeckBack(0x12, 0, screen->gamePakSlot, &screen->itemTables[2], 0, D_8901911C, D_89019118);
        }
    }
    if (locked) {
        if (func_8002207C(D_89019108) == 0) {
            GbSave_RunReportErrorLoop(D_89019108);
            LabItem_DrawScreen(screen);
        }
        func_80022188(D_89019108);
    }
    if (flush) {
        Save_CommitPokemonRecords();
    }
}

/**
 * Returns 1 when any of the three item lists changed.
 * Seen in play (2026-11-13) ran once when B left the item sort screen after nothing had been moved;
 * the screen closed without asking to save.
 */
s32 LabItem_HasUnsavedChanges(LabItemScreen* screen) {
    s32 i;

    for (i = 0; i < 3; i++) {
        if (screen->dirty[i] != 0) {
            return 1;
        }
    }

    return 0;
}

void SavePrompt_Init(SavePrompt*, s32, s32);
void LabItem_InitConfirmWindow(LabItemConfirmWindow*, s32, s32, s8*, s8*);
s32 SavePrompt_Update(SavePrompt*);
void Save_DrawReportingWindow(SavePrompt*);
s32 LabItem_UpdateConfirmWindow(LabItemConfirmWindow*);
void LabItem_InitDeleteDataWindow(LabItemDeleteDataWindow*, s32, s32, LabItemSaveSlot*);
s32 LabItem_UpdateDeleteDataCursor(LabItemDeleteDataWindow*);
void LabItem_InitSaveDataWindow(LabItemSaveDataWindow*, s32, s32, LabItemSaveSlot*, ByteMatrix*);
s32 LabItem_UpdateSaveDataWindow(LabItemSaveDataWindow*);
void LabItem_OpenTargetList(LabItemOrganizeWindow*);
s32 LabItem_UpdateOrganizeWindow(LabItemOrganizeWindow*);
extern s8 D_8901871C[];
extern s8 D_89018728[];
extern s8 D_89018760[];
extern s8 D_8901876C[];

/**
 * Runs the item organizer's state machine for one frame.
 * Seen in play (2026-11-12): ran どうぐのせいり.
 */
s32 LabItem_UpdateScreen(LabItemScreen* screen) {
    s32 ret = 0;
    s32 res;

    switch (screen->state) {
        case 1:
            res = LabItem_UpdateOrganizeWindow(&screen->organizeWindow);
            if (res == -1) {
                if (LabItem_HasUnsavedChanges(screen) != 0) {
                    screen->state = 2;
                    SavePrompt_Init(&screen->savePrompt, 202, 173);
                } else {
                    ret = 1;
                }
            } else if (res > 0) {
                switch (res) {
                    case 1:
                        screen->state = 3;
                        LabItem_InitConfirmWindow(&screen->confirmWindow, 186, 174, D_8901871C, D_89018728);
                        screen->confirmWindow.choice.cursor = 1;
                        break;
                }
            }
            break;
        case 2:
            res = SavePrompt_Update(&screen->savePrompt);
            if (res == -1) {
                screen->state = 1;
            } else if (res > 0) {
                ret = 1;
                switch (res) {
                    case 2:
                        break;
                    case 1:
                        Save_DrawReportingWindow(&screen->savePrompt);
                        LabItem_SaveChanges(screen);
                        break;
                }
            }
            break;
        case 3:
            res = LabItem_UpdateConfirmWindow(&screen->confirmWindow);
            if (res == -1) {
                screen->state = 1;
            } else if (res == 1) {
                LabItem_InitDeleteDataWindow(&screen->deleteDataWindow, 43, 92, screen->saveSlots);
                screen->state = 4;
            }
            break;
        case 4:
            res = LabItem_UpdateDeleteDataCursor(&screen->deleteDataWindow);
            if (res == -1) {
                screen->state = 1;
                screen->itemTables[2].count = 0;
            } else if (res == 1) {
                LabItem_ReadDeckEntries(0x12, 0, screen->deleteDataWindow.menu.cursor, &screen->itemTables[2]);
                LabItem_InitSaveDataWindow(&screen->saveDataWindow, 214, 69, &screen->saveSlots[screen->deleteDataWindow.menu.cursor], &screen->itemTables[2]);
                screen->state = 5;
            }
            break;
        case 5:
            res = LabItem_UpdateSaveDataWindow(&screen->saveDataWindow);
            if (res == -1) {
                screen->state = 4;
            } else if (res == 1) {
                screen->state = 6;
                LabItem_InitConfirmWindow(&screen->confirmWindow, 186, 174, D_89018760, D_8901876C);
                screen->confirmWindow.choice.cursor = 1;
            }
            break;
        case 6:
            res = LabItem_UpdateConfirmWindow(&screen->confirmWindow);
            if (res == -1) {
                screen->state = 5;
            } else if (res == 1) {
                screen->gamePakSlot = screen->deleteDataWindow.menu.cursor;
                screen->saveSlots[screen->gamePakSlot].present = 0;
                screen->itemTables[2].count = 0;
                LabItem_OpenTargetList(&screen->organizeWindow);
                screen->state = 1;
            }
            break;
    }
    return ret;
}

extern Color_RGBA8 D_8900A6E8;
extern Color_RGBA8 D_80073520;
void Ui_DrawFilledFrame(s32, s32, s32, s32, Color_RGBA8);
void Ui_DrawRoundedFrame(s32, s32, s32, s32, Color_RGBA8);
void Font_SetColorForFlags(s32);
/**
 * Draws one terminal menu row with its highlight or frame.
 * Seen in play (2026-11-12): rows ポケモンを いどうする / どうぐを いどうする / ボックスを いどうする.
 */
void LabTerminal_DrawMenuRow(s32 x, s32 y, char* text, s32 index, s32 flags, s32* width) {
    s32 temp_v0 = *width;

    if (flags & 8) {
        Ui_DrawFilledFrame(x + 3, y + 3, temp_v0 - 6, 26, D_8900A6E8);
    } else if (flags & 2) {
        Ui_DrawRoundedFrame(x + 2, y + 2, temp_v0 - 4, 28, D_80073520);
    }
    Font_BeginTranslucentTextRendering();
    Font_SetColorForFlags(flags);
    Font_SetActive(0x10, 0);
    Font_Printf(x + 8, y + 4, text);
    Font_EndTexturedTextRendering();
}

void func_80027804(PointerList* arg0, void** arg1, s32 arg2, s32 arg3); // PORT: matches PointerList_Initialize
/**
 * Sets up a terminal menu window with its rows and title.
 * Seen in play (2026-11-12) in せいとん: ran on entry as the せいとん menu window appeared.
 */
void LabTerminal_InitMenuWindow(LabTerminalMenuWindow* win, s32 x, s32 y, s32 width, s32 height, char** names, s32 count, char** descriptions, s32 description_lines, char* title) { // PORT: names and descriptions typed (were char*)

    Window_SetRect((s8*)&win->window, x, y, width, height);
    win->window.state = 0;
    win->window.animTimer = 0;
    win->window.frame.style = 0x801;
    win->window.title = title;
    func_80027804(&win->items, (void**)names, count, count);
    Menu_Init((s8*)&win->menu, &win->items, win->itemFlags, (MenuDrawItemFunc)LabTerminal_DrawMenuRow, width - 12, 0x20);
    win->descriptions = descriptions;
    win->descriptionLines = description_lines;
}

extern Color_RGBA8 D_8900A6FC;
extern Color_RGBA8 D_8900A700;
/**
 * Draws a terminal menu window.
 * Seen in play (2026-11-12): the せいとん menu with its description.
 */
void LabTerminal_DrawMenuWindow(LabTerminalMenuWindow* win) {
    UNUSED s32 pad; // FAKE: stack padding
    s32 sp38;
    s32 h;

    if (Window_UpdateAndDrawFrame((Window*)win) /* PORT: was implicit a0 */ == 0) {
        h = (win->menu.items->count << 5) + 8;
        Ui_DrawTexturedDivider(win->window.frame.x, win->window.frame.y + h + 5, win->window.frame.width, &D_8007356C);
        gSPDisplayList(gDisplayListHead++, D_80060270);
        func_80029028(win->window.frame.x + 6, win->window.frame.y + 6, win->window.frame.width - 12, h, *(Color_RGBA8*)&D_8900A5BC);
        Ui_FillRectPrimEnvColor(win->window.frame.x + 6, win->window.frame.y + h + 12, win->window.frame.width - 12, win->descriptionLines * 28, D_8900A6FC, D_8900A700);
        sp38 = win->window.frame.width - 12;
        Menu_DrawItems(&win->menu, win->window.frame.x + 6, win->window.frame.y + 10, 0xFFEF, (uintptr_t)&sp38);
        Font_BeginTranslucentTextRendering();
        Gfx_SetEnvColor(D_800734A8[0], D_800734A8[1], D_800734A8[2], D_800734A8[3]);
        Font_SetActive(8, 0);
        Font_SetLineHeight(28);
        Font_Printf(win->window.frame.x + 14, win->window.frame.y + h + 0x10, win->descriptions[win->menu.cursor]);
        Font_EndTexturedTextRendering();
    }
}

/**
 * Handles input on a terminal menu window while it is open.
 * Seen in play (2026-11-12): moved over the せいとん menu.
 */
s32 LabTerminal_UpdateMenuWindow(LabTerminalMenuWindow* win) {
    s32 ret = 0;
    s32 temp_v0;

    switch (win->window.state) {
        case 1:
        case 2:
            break;
        default:
            return 0;
    }
    if (Menu_UpdateCursor(&win->menu) == 0) {
        temp_v0 = Ui_GetSelectionDirection(gPlayer1Controller);
        if (temp_v0 == -1) {
            ret = -1;
        } else if (temp_v0 == 1) {
            ret = win->menu.cursor + 1;
        }
    }
    return ret;
}

extern char* D_8900A704[]; // PORT: a table of string pointers (was char)
extern char* D_8900A710[]; // PORT: a table of string pointers (was char)
extern char D_890188F4[];
void LabTerminal_InitMenuWindow(LabTerminalMenuWindow*, s32, s32, s32, s32, char**, s32, char**, s32, char*); // PORT: matches the definition

/**
 * Sets up the せいとん menu window at (0x30, 0x5C), 0x170 x 0xCE: ポケモンを いどうする,
 * どうぐを いどうする and ボックスを いどうする, each with a three-line description.
 * Seen in play (2026-11-14) in せいとん.
 */
void LabTerminal_InitMainMenu(LabTerminalMenuWindow* win) {
    LabTerminal_InitMenuWindow(win, 48, 92, 368, 206, D_8900A704, 3, D_8900A710, 3, D_890188F4);
}

void BgStage_DrawFrame(void);                            /* extern */
M2C_UNK GbSave_DrawSummaryBar(M2C_UNK, M2C_UNK *, M2C_UNK *, s32); /* extern */
void LabTerminal_DrawMenuWindow(LabTerminalMenuWindow*);
extern char D_89018900[]; // PORT: text (was M2C_UNK, lifted as swapped words)
extern s32 D_89019108;

/**
 * Draws the GB save summary bar and the background.
 * Seen in play (2026-11-12): the せいとん screen with the 1P サトシ IDNo/12345 bar.
 */
void LabTerminal_DrawMainScreen(LabTerminalMenuWindow* win) {
    M2C_UNK *var_a1;

    BgStage_DrawFrame();
    if (D_89019108 == -1) {
        var_a1 = NULL;
    } else {
        var_a1 = (M2C_UNK*)&D_89019110;
    }
    GbSave_DrawSummaryBar(0, var_a1, D_89018900, D_89019108);
    LabItem_DrawBackground();
    LabTerminal_DrawMenuWindow(win);
}

/**
 * Wrapper around LabTerminal_UpdateMenuWindow(arg0): -1 calls Audio_PlaySystemSound(3) and returns -1;
 * a positive result calls Audio_PlaySystemSound(2) and returns menu.cursor
 * plus 1; any other result returns 0. (Same pattern as FreeBattle_UpdateBattleModeWindow.)
 * Seen in play (2026-11-12): returned the せいとん menu pick.
 */
s32 LabTerminal_UpdateMainMenu(LabTerminalMenuWindow* win) {
    s32 result = 0;
    s32 tmp;

    tmp = LabTerminal_UpdateMenuWindow(win);
    if (tmp == -1) {
        Audio_PlaySystemSound(3);
        result = -1;
    } else if (tmp > 0) {
        Audio_PlaySystemSound(2);
        result = win->menu.cursor + 1;
    }
    return result;
}

extern LabTerminalMenuWindow D_89028950;
extern s32 D_890289D4;
s32 func_80025BD8(void); // PORT: matches GbSave_GetActivePort
void func_80027FF8(GbSavePortSummary* arg0, s32 arg1); // PORT: matches GbSave_BuildPortSummary

/**
 * Picks the Game Boy cartridge (func_80025BD8) into D_89019108, loads its summary bar
 * data when there is one, and sets up the せいとん menu.
 * Seen in play (2026-11-14): ran as せいとん opened.
 */
void LabTerminal_InitScreen(void) {
    D_89019108 = func_80025BD8();
    if (D_89019108 != -1) {
        func_80027FF8(&D_89019110.summary, D_89019108);
    }
    LabTerminal_InitMainMenu(&D_89028950);
    D_890289D4 = 1;
}

typedef struct Col8900429C { u8 r, g, b, a; } Col8900429C;
extern s32 D_8900A71C;
extern s32 D_8900A720;
/*
 * Second name for D_8900A71C. The fade-out store in this function family
 * (also FreeBattle_UpdateFade, LabTerminal_UpdateFade, LabPCList_UpdateFade, Pokedex_DrawFadeFrame) does not
 * share the counter's address with the load before it, which only happens
 * when the two accesses name different symbols.
 */
extern s32 D_8900A71C_2;
extern char D_8901890C[]; // PORT: text (was M2C_UNK, lifted as swapped words)
M2C_UNK GbSave_DrawSummaryBar(M2C_UNK, M2C_UNK *, M2C_UNK *, s32);
Color_RGBA8 func_8002C8D8(Color_RGBA8 arg0, f32 arg1); // PORT: matches Color_InterpolateFromGray
/**
 * BgStage callback for the fade into and out of せいとん: draws the background and summary
 * bar and steps the tint over 8 frames.
 * Seen in play (2026-11-14): ran for the frames before the せいとん menu appeared.
 */
s32 LabTerminal_UpdateFade(u8 unused) { // PORT: u8 to match BgStage_RunUntilCondition's callback type
    Col8900429C sp2C;
    M2C_UNK *var_a1;
    s32 n;

    n = D_8900A71C;
    if (n >= 8) {
        D_8900A720 = 1;
    }
    if (D_8900A720 != 0) {
        n--;
        D_8900A71C_2 = n;
    }
    BgStage_DrawFrame();
    if (D_89019108 == -1) {
        var_a1 = NULL;
    } else {
        var_a1 = (M2C_UNK*)&D_89019110;
    }
    GbSave_DrawSummaryBar(0, var_a1, D_8901890C, D_89019108);
    n = D_8900A71C;
    *(Color_RGBA8*)&sp2C = func_8002C8D8(*(Color_RGBA8*)&D_8900A5B8, n / (f64)8.0f); // PORT: the color is the return value (the N64 ABI passed &sp2C)
    Ui_DrawTintedScreenBackground(56, 480, sp2C.r, sp2C.g, sp2C.b);
    if (D_8900A720 == 0) {
        n = D_8900A71C;
        n++;
        D_8900A71C = n;
    }
    return 0;
}

void Cont_StartReadInputs(void);                            /* extern */
void Cont_ReadInputs(void);                            /* extern */
void LabItem_Init(LabItemScreen*);
void LabItem_DrawScreen(LabItemScreen*);
// PORT: signatures from the definitions (pc_sort.c, pc_box.c)
void PcSort_Init(PcSortScreen* screen, s32 title);
void PcSort_Free(s32 unused);
void PcSort_DrawScreen(PcSortScreen* screen);
s32 PcSort_UpdateScreen(PcSortScreen* screen);
void PcBox_Init(PcBoxScreen* screen);
void PcBox_Free(s32 unused);
void PcBox_DrawScreen(PcBoxScreen* screen);
s32 PcBox_UpdateScreen(PcBoxScreen* screen);
extern char D_89018918[];
extern LabItemScreen D_89019128;
// PORT: typed (were M2C_UNK) so their host storage holds the host structs: at the N64 sizes PcSort_Init ran into
// D_89021428 and PcBox_Init into the Organize menu state D_890289D4, so Move Boxes never opened.
extern PcSortScreen D_89019B98;
extern PcBoxScreen D_89021428;
extern LabTerminalMenuWindow D_89028950;
extern s32 D_890289D4;

/**
 * One frame of the lab terminal.
 * Seen in play (2026-11-12): ran every frame of せいとん.
 */
s32 LabTerminal_RunFrame(u8 unused) { // PORT: u8 to match BgStage_RunUntilCondition's callback type
    s32 sp1C;
    s32 temp_v0;

    sp1C = 0;
    Cont_StartReadInputs();
    Cont_ReadInputs();
    switch (D_890289D4) {                           /* switch 1; irregular */
    case 1:                                         /* switch 1 */
        LabTerminal_DrawMainScreen(&D_89028950);
        temp_v0 = LabTerminal_UpdateMainMenu(&D_89028950);
        if (temp_v0 == -1) {
            sp1C = 1;
        } else if (temp_v0 > 0) {
            D_890289D4 = temp_v0 + 1;
            switch (D_890289D4) {                   /* switch 2; irregular */
            case 2:                                 /* switch 2 */
                PcSort_Init(&D_89019B98, (s32)(uintptr_t)D_89018918); // PORT: the title is never read
                break;
            case 3:                                 /* switch 2 */
                LabItem_Init(&D_89019128);
                break;
            case 4:                                 /* switch 2 */
                PcBox_Init(&D_89021428);
                break;
            }
        }
        break;
    case 3:                                         /* switch 1 */
        LabItem_DrawScreen(&D_89019128);
        if (LabItem_UpdateScreen(&D_89019128) != 0) {
            D_890289D4 = 1;
        }
        break;
    case 2:                                         /* switch 1 */
        PcSort_DrawScreen(&D_89019B98);
        if (PcSort_UpdateScreen(&D_89019B98) != 0) {
            D_890289D4 = 1;
            PcSort_Free(0); // PORT: the argument is unused
        }
        break;
    case 4:                                         /* switch 1 */
        PcBox_DrawScreen(&D_89021428);
        if (PcBox_UpdateScreen(&D_89021428) != 0) {
            D_890289D4 = 1;
            PcBox_Free(0); // PORT: the argument is unused
        }
        break;
    }
    return sp1C;
}

extern FontContext* D_86A06200;
extern u8 D_01000000[];
extern u8 D_002E0BE0[];
extern u8 D_002E2B90[];
extern u8 D_04000000[];
extern u8 D_00400F70[];
extern u8 D_004076E0[];
extern u8 D_88000000[];
extern u8 D_00235D70[];
extern u8 D_00238BD0[];
void LabTerminal_InitScreen(void);
s32 LabTerminal_UpdateFade(u8);

/**
 * LabTerminal_Init
 *
 * Fragment entry point.  It follows the same template as the Pokedex entry
 * function Pokedex_Main, and neither argument is used.  The steps are:
 *
 *   1. MainPool_PushState('TERM') saves the main pool state under that tag;
 *      the matching MainPool_PopState('TERM') is near the end.
 *   2. Font_Init(0x3C, 0) is called (Font_Init in symbol_addrs.txt).
 *   3. Two assets are loaded with Asset_LoadToSegment: the ROM range
 *      D_002E0BE0..D_002E2B90 into segment 1 and D_00400F70..D_004076E0 into
 *      segment 4.  The segment number is bits 24-27 of the address of
 *      D_01000000 / D_04000000.
 *   4. LabTerminal_InitScreen() and StageLoader_UpdateSegments() are called.
 *   5. BgStage_RunUntilCondition is run three times, with timer values 8, 0
 *      and 8: the fade in and out (LabTerminal_UpdateFade) around the menu loop
 *      (LabTerminal_RunFrame), which runs until B leaves the せいとん menu.
 *   6. StageLoader_WaitForRetrace() and MainPool_PopState('TERM').
 *   7. Fragment_QueueCall queues a call to the fragment whose id comes from
 *      the address D_88000000 (bits 20-27, minus 0x10), with the ROM range
 *      D_00235D70..D_00238BD0.
 *
 * Returns 0x8040.
 * Seen in play (2026-11-12) in せいとん: ran when せいとん was entered from the main menu.
 */
s32 LabTerminal_Init(s32 unused0, s32 unused1) {
    MainPool_PushState('TERM');
    Font_Init(0x3C, 0);
    Asset_LoadToSegment(((uintptr_t)D_01000000 & 0x0F000000) >> 0x18, D_002E0BE0, D_002E2B90, 0);
    Asset_LoadToSegment(((uintptr_t)D_04000000 & 0x0F000000) >> 0x18, D_00400F70, D_004076E0, 0);
    LabTerminal_InitScreen();
    StageLoader_UpdateSegments();
    BgStage_RunUntilCondition(8, LabTerminal_UpdateFade);
    BgStage_RunUntilCondition(0, LabTerminal_RunFrame);
    BgStage_RunUntilCondition(8, LabTerminal_UpdateFade);
    StageLoader_WaitForRetrace();
    MainPool_PopState('TERM');
    Fragment_QueueCall(((((uintptr_t)D_88000000) & 0x0FF00000) >> 0x14) - 0x10, D_00235D70, D_00238BD0, 0, 0);
    return 0x8040;
}
