/* Stadium Zero fragment016_252E10. */

#include "global.h"
#include "lab_pokemon_list.h"
#include "m2c_macros.h"

extern u8 D_80073520[];
M2C_UNK Ui_DrawRoundedFrame(s32, s32, s32, s32, Color_RGBA8);

void LabPCList_InitDeckCategories(unk_func_8830867C_02C_154* decks, void* bag_buffer, void* pc_buffer, void* cart_buffer); // PORT: matches the definition
/**
 * Sets up the three item decks (Game Boy bag, Game Boy PC, 64 cartridge) and reads each one that exists.
 * Seen in play (2026-11-14) in いちらん: ran on entry; the どうぐをつかう window later listed the bag's items (マックスアップ ×5 ...).
 */
void LabPCList_LoadItemDecks(LabPCListScreen* screen) { // PORT: typed (was s8* and N64 offsets)
    s32 i;

    LabPCList_InitDeckCategories(screen->itemDecks, screen->bagItems, screen->pcItems, screen->cartItems);
    for (i = 0; i < 3; i++) {
        if (screen->itemDecks[i].unk_04 != 0) {
            LabPCList_ReadDeckCategory(&screen->itemDecks[i]);
        }
    }
}


/**
 * Writes back every item deck that exists and was changed.
 * Seen in play (2026-11-14) in いちらん: ran from LabPCList_SaveChanges on レポートしてやめる after a TM was used.
 */
void LabPCList_SaveDirtyItemDecks(LabPCListScreen* screen) { // PORT: typed (was s32 and N64 offsets)
    s32 i;

    for (i = 0; i < 3; i++) {
        if ((screen->itemDecks[i].unk_04 != 0) && (screen->itemDecks[i].unk_08 != 0)) {
            LabPCList_WriteDeckCategory(&screen->itemDecks[i]);
        }
    }
}

extern char* D_8910A7F8[3]; // PORT: the source names (was s32)
void func_80027410(ByteMatrix* arg0, void* arg1, s32 arg2, s32 arg3, s32 arg4); // PORT: matches TableView_Initialize

/**
 * Sets up the three sources of the list: てもち (6 slots), the 8 Game Boy boxes and the 4 64 cartridge boxes (30 slots each).
 * Seen in play (2026-11-14) in いちらん: ran on entry; 「どこのポケモンを いちらん するか」 then offered てもち, ゲームボーイのボックス (ボックス1-8) and 64カセットのボックス (ボックス1-4).
 */
void LabPCList_InitSources(LabPCListScreen* screen) {
    s32 i;

    screen->sources[0].unk_04 = 0x20;
    screen->sources[0].unk_08 = GbSave_GetActivePort();
    screen->sources[0].unk_0C = 0;
    screen->sources[0].unk_20 = 6;
    func_80027410(&screen->sources[0].boxes, screen->partyBox, sizeof(LabPCBox), 1, 0);
    LabPCList_InitSourceBoxes(&screen->sources[0], screen->partySlots, screen->partyEntries, 6);
    screen->sources[1].unk_04 = 0x21;
    screen->sources[1].unk_08 = screen->sources[0].unk_08;
    screen->sources[1].unk_0C = 1;
    screen->sources[1].unk_20 = 0x1E;
    func_80027410(&screen->sources[1].boxes, screen->gbBoxes, sizeof(LabPCBox), 8, 0);
    LabPCList_InitSourceBoxes(&screen->sources[1], screen->gbSlots, screen->gbEntries, 0x1E);
    screen->sources[2].unk_04 = 0x11;
    screen->sources[2].unk_08 = 0;
    screen->sources[2].unk_0C = 2;
    screen->sources[2].unk_20 = 0x1E;
    func_80027410(&screen->sources[2].boxes, screen->cartBoxes, sizeof(LabPCBox), 4, 0);
    LabPCList_InitSourceBoxes(&screen->sources[2], screen->cartSlots, screen->cartEntries, 0x1E);
    for (i = 0; i < 3; i++) {
        screen->sources[i].unk_00 = D_8910A7F8[i];
    }
    func_80027410(&screen->sourceMatrix, screen->sources, sizeof(Entry89100140), 3, 3); // PORT: typed (were N64 offsets and row sizes)
}

extern struct Controller* gPlayer1Controller; // PORT: gPlayer1Controller, a pointer
void func_8000B2F4(Controller* arg0); // PORT: matches Input_SetRepeatController
/**
 * Sets the header cursor's range for the current detail page (1/3: six columns, 2/3: the move block, 3/3: six stat columns).
 * Seen in play (2026-11-14) in いちらん: ran on entry and on every C-Left/C-Right page turn (ページおくり1/3 -> 2/3 -> 3/3).
 */
void LabPCList_ResetHeaderCursor(LabPCListScreen* screen) {
    s32 count;

    switch (screen->page) {
        case 0:
            count = screen->pageColumnStart[screen->page + 1] - screen->pageColumnStart[screen->page] - 1;
            break;
        case 1:
            count = 1;
            break;
        case 2:
            count = screen->pageColumnStart[screen->page + 1] - screen->pageColumnStart[screen->page];
            break;
    }
    if (screen->focus == 2) {
        screen->headerCursor.cursor = screen->headerCursor.cursor; // FAKE: self-assignment is required to match (retail reloads and stores the field)
    } else {
        screen->headerCursor.cursor = 2;
    }
    screen->headerCursor.count = count + 2;
    screen->headerCursor.controller = gPlayer1Controller;
    func_8000B2F4(gPlayer1Controller);
}

/**
 * Resets the list filters: level range 1..100, and no type or move filter.
 * Seen in play (2026-11-12) in いちらん: すべてのせんたくをやめる ran this, then LabPCList_ClearFilterFlags, and
 * the full party list came back.
 */
void LabPCList_ResetFilterState(LabPCListScreen* state) {
    /* IDO schedules these byte stores together when they share a source line. */
    state->levelFilterMin = 1; state->levelFilterMax = 100;
    state->unk_982C = 0;
    state->typeFilterCount = 0;
    state->moveFilterCount = 0;
}

void Window_SetRect(s8 *, s32, s32, s32, s32);
void func_80027804(PointerList* arg0, void** arg1, s32 arg2, s32 arg3); // PORT: matches PointerList_Initialize
void func_80027D68(LabMonEntryList* arg0, s32 (*arg1)(s32, s32)); // PORT: matches PointerList_Sort
void ScrollList_Init(s8*, s8*, s8*, s32, void*, s32, s32);
void LabPCList_DrawMonRow(s32 x, s32 y, Entry891012A8 *entry, s32 row, s32 flags, LabPCListScreen *ctx); // PORT: matches the definition
extern s32 (*D_8910D990[])(s32, s32); // PORT: the sort comparators (was s32)
extern Color_RGBA8 D_8910A7F4;
extern u8 D_8910A844[];
extern u8 D_8910A848[];
extern s32 D_8910A804[]; // PORT: s32 tables (was u8), so the lifter swaps them as words
extern s32 D_8910A84C[]; // PORT: s32 tables (was u8), so the lifter swaps them as words

/**
 * Sets up the Pokemon list window (564x382) and its widgets.
 * Seen in play (2026-11-12) in いちらん (party list: フシギダネ, ヒトカゲ, ゼニガメ): ran on entry as the list
 * window appeared.
 */
void LabPCList_InitListWindow(LabPCListScreen* screen, s32 x, s32 y, LabItemResult* msg_box) { // PORT: msg_box typed (was s32)
    UNUSED s32 pad[1]; // FAKE: stack padding

    LabPCList_InitSources(screen);
    Window_SetRect(screen, x, y, 564, 382);
    screen->window.animTimer = 0;
    screen->window.title = 0;
    screen->window.state = 0;
    screen->window.frame.style = 1;
    Window_SetRect((s8*)&screen->headerFrame, x + 6, y + 6, 552, 30);
    screen->headerFrame.style = 6;
    screen->headerFrame.color = *(Color_RGBA8*)D_8910A844;
    screen->headerFrame.color2 = *(Color_RGBA8*)D_8910A848;
    Window_SetRect((s8*)&screen->listFrame, x + 6, y + 58, 552, 302);
    screen->listFrame.style = 1;
    func_80027804(&screen->rows, screen->rowBuffer, 0x1D2, 0);
    func_80027804(&screen->filteredRows, screen->filteredRowBuffer, 0x1D2, 0);
    LabPCList_LoadAllBoxes(&screen->sourceMatrix);
    screen->activeFilters = 0;
    screen->columnWidths = D_8910A804;
    LabPCList_FlattenEntries(&screen->rows, &screen->sourceMatrix);
    screen->sortKey = 0;
    func_80027D68((LabMonEntryList*)&screen->rows, D_8910D990[0]); // PORT: was an s32 address
    screen->focus = 0;
    LabPCList_LoadItemDecks(screen);
    screen->unk_0080 = 0;
    screen->page = 0;
    ScrollList_Init((s8*)&screen->list, (s8*)&screen->rows, (s8*)screen->rowFlags, 14, LabPCList_DrawMonRow, 552, 20);
    screen->list.options &= ~0x100000;
    screen->pageColumnStart = D_8910A84C;
    LabPCList_ResetHeaderCursor(screen);
    screen->hasChanges = 0;
    screen->msg = msg_box;
    LabPCList_ResetFilterState(screen);
    screen->state = 1;
    LabSourceSelect_Init(&screen->sourceSelectWindow, 120, 103, &screen->sourceMatrix, D_8910A7F4);
}

/**
 * Returns the x position of the header cursor for the current detail page.
 * Seen in play (2026-11-14) in いちらん: placed the header frame and the column popups under ニックネーム, ID, おや, ばしょ and the stat columns.
 */
s32 LabPCList_GetColumnCursorX(LabPCListScreen* screen) {
    s32 i;
    s32 x = 0;
    s32 end;

    for (i = screen->pageColumnStart[screen->page], end = screen->pageColumnStart[screen->page] + screen->headerCursor.cursor - 2; i < end; i++) {
        x += screen->columnWidths[i];
    }
    return screen->listFrame.x + x + 120;
}

/**
 * Draws the yellow frame around the selected column header; on page 1 the two type columns share one frame.
 * Seen in play (2026-11-14) in いちらん: framed ニックネーム, ID, おや, ばしょ and タイプ1/タイプ2 while R and D-Right moved the header cursor.
 */
void LabPCList_DrawColumnCursor(LabPCListScreen* screen) {
    s32 end;
    s32* r;
    s32 i;
    s32 w;

    switch (screen->page) {
        case 0:
            end = screen->pageColumnStart[screen->page] + screen->headerCursor.cursor - 2;
            i = end;
            if (i == 4) {
                w = screen->columnWidths[i] + screen->columnWidths[i + 1];
            } else {
                w = screen->columnWidths[i];
            }
            Ui_DrawRoundedFrame(LabPCList_GetColumnCursorX(screen), screen->listFrame.y, w, 20, *(Color_RGBA8*)D_80073520);
            break;
        case 1:
            w = 0;
            r = &screen->pageColumnStart[screen->page];
            i = r[0] + screen->headerCursor.cursor - 2;
            end = r[1] - r[0] + i;
            for (; i < end; i++) {
                w += screen->columnWidths[i];
            }
            Ui_DrawRoundedFrame(LabPCList_GetColumnCursorX(screen), screen->listFrame.y, w, 20, *(Color_RGBA8*)D_80073520);
            break;
        case 2:
            Ui_DrawRoundedFrame(LabPCList_GetColumnCursorX(screen), screen->listFrame.y, screen->columnWidths[screen->pageColumnStart[screen->page] + screen->headerCursor.cursor - 2], 20, *(Color_RGBA8*)D_80073520);
            break;
    }
}

/**
 * Draws the frame of header cursor positions 0 (the 0x26-wide icon that leaves the list) and 1 (the
 * 0x50-wide ポケモン header that opens the sort menu); the column headers use LabPCList_DrawColumnCursor.
 * Seen in play (2026-11-14) in いちらん: D-Up from the first row framed the ポケモン header (cursor 1), whose A opens the sort menu.
 */
void LabPCList_DrawHeaderCursor(LabPCListScreen* screen) {
    switch (screen->headerCursor.cursor) {
        case 0:
            Ui_DrawRoundedFrame(screen->listFrame.x, screen->listFrame.y, 38, 20, *(Color_RGBA8*)D_80073520);
            return;
        case 1:
            Ui_DrawRoundedFrame(screen->listFrame.x + 38, screen->listFrame.y, 80, 20, *(Color_RGBA8*)D_80073520);
            return;
    }
}
