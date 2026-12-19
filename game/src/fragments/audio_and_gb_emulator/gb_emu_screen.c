/* Stadium Zero fragment000_80C00. */

#include "global.h"
#include "audio_and_gb_emulator.h"
#include "gb_player_launch.h"
#include "StadionPort.h" // PORT: Port_GbPlayerPresent

extern GbEmuState D_81156540;

void GbAudio_SetMenuSoundMode(s32 arg0); // PORT: matches GbAudio_SetMenuSoundMode
void GbEmu_PauseEmulation(void);
void GbEmu_Delay(OSTime arg0); // PORT: matches GbEmu_Delay
void func_80008014(u16* frame_buf_ptr, u16 width, u16 height); // PORT: matches CrashScreen_SetDrawInfo
extern GfxImage* D_81154C30[]; // PORT: the two frame buffer images (was s8*, read as *(s32*)(p + 8))
extern s32 D_81154C3C;
/**
 * Stops the menu sounds, pauses emulation, blanks the display, waits 20 ms, resets the X scale,
 * shows the current framebuffer and clears it to black.
 * Seen in play (2026-11-14) ran when the GB Player started (main menu GB, はい "Yes") with JP Green in the
 * Transfer Pak; called from GbEmu_Init.
 */
void GbEmu_PauseAndBlankScreen(void) {
    GbAudio_SetMenuSoundMode(0);
    GbEmu_PauseEmulation();
    osViBlack(1);
    GbEmu_Delay(20);
    osViSetXScale(1.0f);
    osViSwapBuffer(D_81154C30[D_81154C3C]->img_p);
    func_80008014(D_81154C30[D_81154C3C]->img_p, 0x140, 0x10);
    bzero(D_81154C30[D_81154C3C]->img_p, 0x25800);
}

extern u8 D_8111E318[];
extern s32 D_8111C4F0;
extern u8 D_8111E324[];
extern u8 D_8111E334[];
extern u8 D_8111E364[];
extern u8 D_8111E374[];
extern u8 D_8111E3A8[];
extern u8 D_8111E3CC[];
extern u8 D_8111E3E0[];
void GbEmu_DrawTextCommands(s8* arg0, u8* arg1);
void GbEmu_BlitWithPixelOp(uintptr_t, const void*, s32, s32, s32); // PORT: GbEmu_BlitWithPixelOp (u16* dst, u16* src); callers pass dst as a buffer address
extern s32 D_8111C568;
/**
 * Draws the GB Player menu (メニュー, "Menu") over the GB screen: ゲームをつづける ("Continue game"),
 * ゲームをやめる ("Quit game") and せつめい・コンフィグ ("Help/Config") with the pointer on item `cursor`
 * and that item's help text; `cursor` 5 draws the menu behind the ゲームをやめる prompt.
 * Seen in play (2026-11-14) ran when C-Up opened the GB Player menu; called from GbEmu_RunFrame.
 */
void GbEmu_DrawPauseMenu(s8* fb, u8 cursor) {
    s32 i;
    u8* last;

    fb += 0x787C;
    GbEmu_DrawTextCommands(fb, D_8111E318);
    for (i = 0; i != 0x140; i += 0x20) {
        GbEmu_BlitWithPixelOp((uintptr_t)(fb + 0xC806 + i), &D_8111C4F0, 0, 0xC, 5);
    }
    GbEmu_BlitWithPixelOp((uintptr_t)(fb + (cursor & 3) * 0x2D00 + 0x4618), &D_8111C568, 0, 0x10, 0xA);
    D_8111E324[4] = 0xA;
    D_8111E364[4] = 0xA;
    D_8111E3CC[4] = 0xA;
    if (cursor == 0) {
        D_8111E324[4] = 8;
        last = D_8111E334;
    } else if (cursor == 1) {
        D_8111E364[4] = 8;
        last = D_8111E374;
    } else if (cursor == 2) {
        D_8111E3CC[4] = 8;
        last = D_8111E3E0;
    } else if (cursor == 5) {
        D_8111E364[4] = 8;
        last = D_8111E3A8;
    }
    GbEmu_DrawTextCommands(fb, D_8111E324);
    GbEmu_DrawTextCommands(fb, D_8111E364);
    GbEmu_DrawTextCommands(fb, D_8111E3CC);
    GbEmu_DrawTextCommands(fb, last);
}

extern s32 D_8111D0A8[];
extern s32 D_8111D228[];
extern s32 D_8111D528[];
extern s32 D_8111D6A8[];
extern s32 D_8111D828[];

/**
 * Returns the icon of N64 button choice `index` for the START/SELECT bindings: 0 START, 1 L, 2 R,
 * 3 C-Left, 4 C-Down.
 * Seen in play (2026-11-14) ran on the せつめい・コンフィグ ("Help/Config") screen while the START binding was changed;
 * called from GbEmu_DrawButtonConfig.
 */
s32* GbEmu_GetButtonIcon(s32 index) {
    index &= 7;
    return (index == 1) ? D_8111D528 : (index == 2) ? D_8111D6A8 : (index == 3) ? D_8111D228 : (index == 4) ? D_8111D0A8 : D_8111D828;
}

s32* GbEmu_GetButtonIcon(s32);
void GbEmu_BlitWithPixelOp(uintptr_t, const void*, s32, s32, s32); // PORT: GbEmu_BlitWithPixelOp (u16* dst, u16* src); callers pass dst as a buffer address
extern s32 D_8111DFA8;

/*
 * Draws the row of five N64 button icons on the せつめい・コンフィグ ("Help/Config") screen with the frame on choice `cursor
 * & 7`.
 * GbEmu_DrawButtonChoices
 *
 * arg0 is treated as a plain address and offsets are added to it in bytes.
 * Calls GbEmu_BlitWithPixelOp once with (arg0 + (arg1 & 7) * 0x24, &D_8111DFA8, 0,
 * 0x18, 0x12), then five more times with (arg0 + 0x786 + n * 0x24,
 * GbEmu_GetButtonIcon(n), 0, 0x10, 0xC) for n = 0..4. What GbEmu_BlitWithPixelOp and
 * GbEmu_GetButtonIcon do, and what arg0 points to, is not established from this
 * function.
 *
 * The empty `if (i) {}` is a matching-only construct (found with
 * decomp-permuter): the extra use of `i` makes IDO keep `arg1 & 7` in s0 and
 * reuse s0 as the loop counter, as the retail code does. Without it the mask is
 * computed in a temporary and the output differs.
 * Seen in play (2026-11-14) ran on the せつめい・コンフィグ ("Help/Config") screen while the START binding was changed;
 * called from GbEmu_DrawButtonConfig.
 */
void GbEmu_DrawButtonChoices(uintptr_t fb, s32 cursor) { // PORT: fb is a buffer address
    s32 i;
    uintptr_t p;

    i = cursor & 7;
    GbEmu_BlitWithPixelOp(fb + i * 0x24, &D_8111DFA8, 0, 0x18, 0x12);
    if (i) {  // karodo
    }
    p = fb + 0x786;
    for (i = 0; i != 5; i++) {
        GbEmu_BlitWithPixelOp(p, GbEmu_GetButtonIcon(i), 0, 0x10, 0xC);
        p += 0x24;
    }
}

extern u8 D_8111E308;
extern u8 D_8111E314[2];
extern s32 D_8111D3A8;
extern s32 D_8111CDA8;
extern s32 D_8111C6A8;
extern s32 D_8111C728;
extern s32 D_8111C7A8;
extern s32 D_8111C828;
extern s32 D_8111C8A8;
extern s32 D_8111C928;
extern s32 D_8111CA28;
extern s32 D_8111C9A8;
extern s32 D_8111DBE8;
extern s32 D_8111DE28;
extern s32 D_8111D9A8;
extern u8 D_8111E40C[];
extern u8 D_8111E454[];
extern u8 D_8111E47C[];
extern u8 D_8111E4A0[];
extern u8 D_8111E4AC[];
/*
 * Draws the せつめい・コンフィグ ("Help/Config") screen into `screen`: the START and SELECT bindings, the B ボタンでもどる ("B Button: Back") hint and, while
 * `slide` animates the row open, the button choices for the binding picked by bit 3 of `cursor`.
 * GB Player option screen. Draws the panel frame tiles into the framebuffer
 * (three loops), then the two cursors and the selected options.
 * Register allocation depends on reusing the same few locals: one IDO live
 * range per local, so i, j, q and r each carry several roles on purpose.
 * Seen in play (2026-11-14) ran on the せつめい・コンフィグ ("Help/Config") screen while the START binding was changed;
 * called from GbEmu_RunFrame.
 */
void GbEmu_DrawButtonConfig(uintptr_t screen, s32 cursor, s32 slide) { // PORT: screen is a buffer address
    // PORT: these hold buffer addresses (and counters), were s32
    uintptr_t fb;
    intptr_t q;
    intptr_t r;
    intptr_t i;
    intptr_t j;

    screen += 0x787C;
    fb = screen;
    if (D_8111E308 == 0) {
        fb = screen - 0x4B00;
    } else {
        GbEmu_BlitWithPixelOp(screen + 0xF22, &D_8111D3A8, 0, 0x10, 0xC);
        GbEmu_DrawTextCommands((s8*)screen, D_8111E40C);
        if (D_8111E308 == 1) {
            GbEmu_DrawTextCommands((s8*)screen, D_8111E454);
        } else {
            GbEmu_DrawTextCommands((s8*)screen, D_8111E47C);
        }
    }
    GbEmu_DrawTextCommands((s8*)fb, D_8111E4A0);
    GbEmu_DrawTextCommands((s8*)fb, D_8111E4AC);
    GbEmu_BlitWithPixelOp(fb + 0x138AE, &D_8111CDA8, 0, 0x10, 0xC);
    fb += 0xBB80;
    GbEmu_BlitWithPixelOp(fb, &D_8111C6A8, 0, 8, 8);
    for (i = 0; i < 18; i++) {
        r = fb; // FAKE
        if (i == 1) {
            i = 8;
        }
        j = i * 0x10 + r + 0x10;
        r = 0; // FAKE
        GbEmu_BlitWithPixelOp(j, &D_8111C728, 0, 8, 8);
        j += 0x10;
    }
    GbEmu_BlitWithPixelOp(j, &D_8111C7A8, 0, 8, 8);
    for (j = 0, q = fb + 0x1400, r = fb + 0x1530; j < 0x7800; j += 0x1400, q += 0x1400, r += 0x1400) {
        GbEmu_BlitWithPixelOp(q, &D_8111C828, 0, 8, 8);
        GbEmu_BlitWithPixelOp(r, &D_8111C8A8, 0, 8, 8);
    }
    GbEmu_BlitWithPixelOp(q, &D_8111C928, 0, 8, 8);
    GbEmu_BlitWithPixelOp(r, &D_8111CA28, 0, 8, 8);
    for (j = 0, q = fb + 0x8C10; j != 0x120; j += 0x10, q += 0x10) {
        if (j && j && j) {} // FAKE
        GbEmu_BlitWithPixelOp(q, &D_8111C9A8, 0, 8, 8);
    }
    fb -= 0xBB80;
    q = 0x2D;
    r = 0x2B;
    if (cursor & 8) {
        if (slide != 0) {
            r = slide * 6 + 0x2B;
            j = 1;
            if (slide == -6) {
                GbEmu_DrawButtonChoices(fb + 0xFF76, cursor);
            }
        } else {
            GbEmu_BlitWithPixelOp(fb + 0x10BA8, &D_8111C568, 0, 0x10, 0xA);
            j = 3;
        }
    } else if (slide != 0) {
        q = slide * 6 + 0x2D;
        j = 2;
        if (slide == -6) {
            GbEmu_DrawButtonChoices(fb + 0xCAF6, cursor);
        }
    } else {
        GbEmu_BlitWithPixelOp(fb + 0xD728, &D_8111C568, 0, 0x10, 0xA);
        j = 3;
    }
    i = fb + q * 2;
    q = 0; // FAKE
    GbEmu_BlitWithPixelOp(i + 0xD200, &D_8111DBE8, 0, 0x18, 0xC);
    GbEmu_BlitWithPixelOp(i + 0xD236, &D_8111DE28, 0, 0x10, 0xC);
    i = fb + r * 2;
    GbEmu_BlitWithPixelOp(i + 0x10680, &D_8111D9A8, 0, 0x18, 0xC);
    GbEmu_BlitWithPixelOp(i + 0x106BA, &D_8111DE28, 0, 0x10, 0xC);
    if (j & 1) {
        GbEmu_BlitWithPixelOp(fb + 0xD2C4, GbEmu_GetButtonIcon(D_8111E314[0]), 0, 0x10, 0xC);
    }
    if (j & 2) {
        GbEmu_BlitWithPixelOp(fb + 0x10744, GbEmu_GetButtonIcon(D_8111E314[1]), 0, 0x10, 0xC);
    }
}

void GbEmu_DrawPauseMenu(s8* arg0, u8 arg1);
void GbEmu_DrawTextCommands(s8* arg0, u8* arg1);
void GbEmu_BlitWithPixelOp(uintptr_t, const void*, s32, s32, s32); // PORT: GbEmu_BlitWithPixelOp (u16* dst, u16* src); callers pass dst as a buffer address
extern u8 D_8111E4BC[];
extern s32 D_8111C568;

/**
 * Draws the ゲームをやめる prompt (「レポート」した? ホントに おわってもいい?, "Did you save? Really quit?") with the pointer on はい
 * ("Yes", `no` = 0) or いいえ ("No").
 * Seen in play (2026-11-14) ran when ゲームをやめる ("Quit game") showed its 「レポート」した? ("Did you save?") prompt; called from
 * GbEmu_RunFrame.
 */
void GbEmu_DrawQuitConfirm(s8* fb, s32 no) {
    GbEmu_DrawPauseMenu(fb, 5);
    fb += 0x787C;
    D_8111E4BC[no ? 4 : 0xC] = 8;
    D_8111E4BC[no ? 0xC : 4] = 0xA;
    GbEmu_DrawTextCommands(fb, D_8111E4BC);
    GbEmu_BlitWithPixelOp((uintptr_t)&((u16*)(fb + 0x13B00))[no ? 0xE : 0x45], &D_8111C568, 0, 0x10, 0xA);
}

typedef struct GbPlayerTask {
    /* 0x00 */ OSMesg mesg[1];
    /* 0x04 */ OSMesgQueue queue;
    /* 0x1C */ u8 unk_1C[4];
    /* 0x20 */ GbEmuTask task; // PORT: was u8 task[0x14] .. u8 unk_4C[]; unk_34 = task.unk_14, unk_3C = task.unk_1C,
                               // unk_48 = task.outputBuff (pointer-sized fields on the host)
    /* 0x60 */ u8 unk_60[8];
} GbPlayerTask; // size = 0x68

extern u8 D_000DA9B0[];
extern u8 D_0015A9B0[];
extern u8 D_80077F40[];
extern u8 D_800AAFE0[];
extern u8 D_8111E308;
extern s16 D_8111E30C;
extern s16 D_8111E310;
extern u8 D_8111E314[2];
extern u8 D_8112A960[];
extern GbPlayerTask D_81154B20[2];
extern u8* D_81154C38; // PORT: the emulator heap address
extern s32 D_81154C40;
extern s32 D_81154C44;
extern s32 D_81154C48;
extern u8 D_81154C4C;
extern u8 D_81154C4D;
extern u8 D_81154C4E;
extern s8 D_81154C4F;
extern u8 D_811565F0[];
GfxImage* func_800051F0(s32 fmt, s32 size, s32 width, s32 height, s32 side); // PORT: matches GfxImage_Allocate
void* func_800023C4(u32 size, s32 side); // PORT: matches MainPool_Alloc
void func_80003824(uintptr_t write_start, uintptr_t buffer_start, uintptr_t buffer_end, s32 arg3); // PORT: matches Dma_WriteChunks
void func_800093E0(u8*, u8*);
s32 func_80025BD8(void);
void GbPak_StartIoThread(s32, s32, u8*);
s32 GbEmu_LoadCartridge(uintptr_t, uintptr_t, s32, s32, GbPlayerEmuBlock*); // PORT: frame buffer and heap addresses
void AudioLoad_Init(void);
void GbApu_Reset(u8* arg0); // PORT: matches GbApu_Reset
/**
 * GB Player entry: allocates both framebuffers and the emulator heap, decompresses the emulator
 * data, inits the sound driver, the GB APU and the video mode, starts the Transfer Pak I/O thread
 * and loads the cartridge, then reads the speed-up level and the START/SELECT bindings from the
 * Stadium save.
 * Seen in play (2026-11-14) ran when the GB Player started (main menu GB, はい "Yes") with JP Green in the
 * Transfer Pak; called from GbPlayer_EmulatorThreadEntry.
 */
void GbEmu_Init(GbPlayerEmuBlock* params) { // PORT: the emulator thread block (was s8*, read by N64 offsets)

    D_81154C30[0] = func_800051F0(0, 2, 0x140, 0xF0, 1);
    D_81154C30[1] = func_800051F0(0, 2, 0x140, 0xF0, 1);
    D_81154C38 = (u8*)(func_800023C4((u32)((uintptr_t) D_0015A9B0 - (uintptr_t) D_000DA9B0 + 0x158000), 0)); // PORT: m2c passed a stale a2
    if (D_81154C38 == 0) {
        D_81154C4E = 1;
        D_81154C48 = 3;
        return;
    }
    D_81154C3C = 0;
    AudioLoad_Init();
    func_80003824((uintptr_t)(D_81154C38), (uintptr_t)D_000DA9B0, (uintptr_t)D_0015A9B0, 0);
    GbApu_Reset((u8*)D_81154C38);
    D_81154C38 = (D_81154C38 + (uintptr_t) D_0015A9B0) - (uintptr_t) D_000DA9B0;
    GbApu_ResetChannels();
    // PORT: D_81154B24/D_81154B88/D_81154B8C were the queues and message buffers of D_81154B20[0] and [1]
    osCreateMesgQueue(&D_81154B20[0].queue, D_81154B20[0].mesg, 1);
    osCreateMesgQueue(&D_81154B20[1].queue, D_81154B20[1].mesg, 1);
    osViSetMode(D_80077F40);
    osViSetSpecialFeatures(0x2A);
    osViSetSpecialFeatures(0x80);
    GbEmu_PauseAndBlankScreen();
    func_800093E0(D_8112A960, D_811565F0);
    GbPak_StartIoThread(0xC, 0x12, D_800AAFE0);
    D_8111E308 = params->params.framesUnlocked;
    if (D_8111E308 >= 3) {
        D_8111E308 = 0;
    }
    D_81154C4F = D_8111E308;
    switch (GbEmu_LoadCartridge((uintptr_t)D_81154C30[D_81154C3C]->img_p, (uintptr_t)(D_81154C38), 0x158000, func_80025BD8(), params)) {
        case 1:
        default:
            D_81154C4E = 1;
            D_81154C48 = 1;
            break;
        case 2:
            D_81154C4E = 1;
            D_81154C48 = 2;
            break;
        case 0:
            D_81154C4E = 0;
            D_81154C48 = 0;
            break;
    }
    D_81154C4C = 0;
    D_81154C4D = 0;
    D_81154C40 = 0;
    D_81154C44 = 0;
    D_8111E314[0] = ((params->params.buttonConfig) & 0xFF00) >> 8;
    D_8111E314[1] = ((params->params.buttonConfig) & 0xFF) + 1;
    if ((D_8111E314[0] >= 5) || (D_8111E314[1] >= 5) || (D_8111E314[0] == D_8111E314[1])) {
        D_8111E314[0] = 0;
        D_8111E314[1] = 1;
    }
    D_8111E30C = (D_8111E314[0] == 1) ? 0x20 : (D_8111E314[0] == 2) ? 0x10 : (D_8111E314[0] == 3) ? 2 : (D_8111E314[0] == 4) ? 4 : 0x1000;
    D_8111E310 = (D_8111E314[1] == 0) ? 0x1000 : (D_8111E314[1] == 2) ? 0x10 : (D_8111E314[1] == 3) ? 2 : (D_8111E314[1] == 4) ? 4 : 0x20;
}

extern s16 D_800AA148;
extern struct Controller* gPlayer1Controller; // PORT: gPlayer1Controller, a pointer
extern GbEmuTask D_81154BF0;
extern u8 D_811565A0;
extern u8 D_811565A1;
extern u8 D_8111E4D0[];
extern u8 D_8111E4E4[];
extern u8 D_8111E540[];
s32 GbEmu_UpdateFrame(void);
void GbAudio_FrameStub(void);
void GbAudio_RampToSilence(void);
s32 GbPak_HasUnsavedSramBlocks(void);
void GbEmu_BlackScreenAndFail(s32);
void func_80004F34(SchedTask* arg0, s32 arg1); // PORT: matches Sched_SubmitTask
void GbEmu_ClearStatusBar(void);
void GbAudio_PlayMenuSound(s32 arg0); // PORT: matches GbAudio_PlayMenuSound
void Cont_StartReadInputs(void);
void Cont_ReadInputs(void);
s32 GbPak_CheckConnectionBlocking(void);
void GbEmu_DrawStatusBar(void);
void GbEmu_ClearPalettes(void);
void GbPak_PowerOff(void);
s32 GbPak_IsCartridgeInserted(void);
s32 GbPak_ReidentifyCartridge(void);
s32 GbPak_VerifyRamBlocks(u8);
void GbPak_StopIoThread(s32);

/**
 * GB Player per-frame state machine: runs the emulator, fades in, and drives the menu (4), the
 * button config (7-10), the quit prompt (11), the 「レポートできませんでした」 ("Couldn't save") cartridge recovery (20-26) and
 * the shutdown, which writes the bindings back to the save.
 * Seen in play (2026-11-14) ran when the GB Player started (main menu GB, はい "Yes") with JP Green in the
 * Transfer Pak; called from GbPlayer_EmulatorThreadEntry.
 */
void GbEmu_RunFrame(GbPlayerEmuBlock* params) { // PORT: the emulator thread block (was s8*, read by N64 offsets)
    s32 sel;
    u8* fade;
    s32 keep;
    GbPlayerTask* task;
    static u8 D_81154C50;
    static u8 D_81154C51;
    static u8 D_81154C52;
    static u8 D_81154C53;
    static s32 D_81154C54;

    if (D_800AA148 != 0) {
        if (D_81154C4D != 6) {
            D_81154C4D = 6;
            D_81154C50 = 20;
        }
        goto fade_out;
    }
    if (D_81154C4E != 0) {
        goto shutdown;
    }
    if (D_81154C40 == 0) {
        D_81154C40 = GbEmu_UpdateFrame();
    }
    GbAudio_FrameStub();
    bcopy(&D_81154BF0, &D_81154B20[D_81154C3C].task, sizeof(GbEmuTask)); // PORT: host size (0x40 on the N64)
    D_81154B20[D_81154C3C].task.outputBuff = (u8*)((uintptr_t)D_81154C30[D_81154C3C ^ 1]->img_p);
    if (D_81154C4C != 0) {
        osRecvMesg(&D_81154B20[D_81154C3C ^ 1].queue, NULL, 1);
    }
    if ((D_81154C40 == -1) || (D_81154C40 == -2)) {
        if ((D_81154C4D < 20) && (GbPak_HasUnsavedSramBlocks() != 0)) {
            D_81154C40 = 1;
            D_81154C4D = 20;
        } else {
        error:
            GbEmu_BlackScreenAndFail(1);
            goto shutdown;
        }
    } else if (D_81154C40 == -3) {
        GbEmu_BlackScreenAndFail(2);
        goto shutdown;
    } else if (D_81154C40 == -100) {
        GbEmu_BlackScreenAndFail(3);
        goto shutdown;
    }

    fade = D_81154B20[D_81154C3C].task.unk_1C.bytes;
    switch (D_81154C4D) {
        case 0:
            fade[3] = 0xFF;
            D_81154C50 = 30;
            D_81154C4D = 1;
            break;

        case 1:
            if (--D_81154C50 != 0) {
                fade[3] = (s32)((D_81154C50 / 30.0f) * 63.0f) + 0xC0;
            } else {
                fade[3] = 0;
                D_81154C4D = 2;
            }
            break;

        case 2:
            if (D_81154C40 == 1) {
                GbEmu_ClearStatusBar();
                D_81154C4D = 3;
                D_81154C50 = 15;
                GbAudio_SetMenuSoundMode(1);
                GbAudio_PlayMenuSound(1);
            }
            break;

        case 3:
            Cont_StartReadInputs();
            Cont_ReadInputs();
            if (--D_81154C50 != 0) {
                if (GbPak_CheckConnectionBlocking() != 0) {
                    goto error;
                }
                fade[3] = 0xBF - (s32)((D_81154C50 / 15.0f) * 63.0f);
            } else {
                fade[3] = 0xBF;
                if (GbPak_CheckConnectionBlocking() != 0) {
                    goto error;
                }
                D_81154C4D = 4;
                D_81154C51 = 0;
            }
            break;

        case 4:
            fade[3] = 0xBF;
            Cont_StartReadInputs();
            Cont_ReadInputs();
            if (GbPak_CheckConnectionBlocking() != 0) {
                goto error;
            }
            keep = 1;
            if (D_81154C51 & 4) {
                sel = D_81154C51 & 3;
                if (gPlayer1Controller->buttonDown == 0) {
                    if (sel == 0) {
                        D_8111E30C = (D_8111E314[0] == 1)   ? 0x20
                                     : (D_8111E314[0] == 2) ? 0x10
                                     : (D_8111E314[0] == 3) ? 2
                                     : (D_8111E314[0] == 4) ? 4
                                                            : 0x1000;
                        D_8111E310 = (D_8111E314[1] == 0)   ? 0x1000
                                     : (D_8111E314[1] == 2) ? 0x10
                                     : (D_8111E314[1] == 3) ? 2
                                     : (D_8111E314[1] == 4) ? 4
                                                            : 0x20;
                        D_81154C40 = 0;
                        D_81154C4D = 2;
                        GbAudio_PlayMenuSound(1);
                        GbAudio_SetMenuSoundMode(0);
                        GbEmu_DrawStatusBar();
                        keep = 0;
                    } else if (sel == 1) {
                        D_81154C51 = 1;
                        D_81154C4D = 11;
                    } else {
                        D_81154C51 = 2;
                        D_81154C4D = 7;
                        D_81154C52 = 0;
                    }
                }
            } else {
                sel = gPlayer1Controller->buttonPressed;
                if (sel & 0xC00) {
                    GbAudio_PlayMenuSound(7);
                    if (gPlayer1Controller->buttonPressed & 0x400) {
                        if ((D_81154C51 & 3) >= 2) {
                            D_81154C51 &= 0xFC;
                        } else {
                            D_81154C51++;
                        }
                    } else {
                        if (D_81154C51 & 3) {
                            D_81154C51--;
                        } else {
                            D_81154C51 = (D_81154C51 & 0xFC) + 2;
                        }
                    }
                } else if (!(gPlayer1Controller->buttonDown & 8) && (sel & 0xD000)) {
                    if (sel & 0x4000) {
                        D_81154C51 = 4;
                    } else {
                        D_81154C51 |= 4;
                        if (D_81154C51 != 4) {
                            if (D_81154C51 == 5) {
                                GbAudio_PlayMenuSound(2);
                            } else {
                                GbAudio_PlayMenuSound(6);
                            }
                        }
                    }
                }
            }
            if (keep) {
                GbEmu_DrawPauseMenu((s8*)D_81154C30[D_81154C3C]->img_p, D_81154C51 & 3);
            }
            break;

        case 5:
            if (--D_81154C50 != 0) {
                fade[3] = 0xFF - (s32)((D_81154C50 / 30.0f) * 63.0f);
                break;
            }
        shutdown:
        GbPak_StopIoThread(1 << D_811565A0);
        osViBlack(1);
        GbAudio_RampToSilence();
        GbEmu_Delay(20);
        GbEmu_ClearStatusBar();
        osWritebackDCacheAll();
        task = &D_81154B20[D_81154C3C ^ 1];
        if (task->queue.validCount != 0) {
            osRecvMesg(&task->queue, NULL, 1);
        }
        task = &D_81154B20[D_81154C3C];
        if (task->queue.validCount != 0) {
            osRecvMesg(&task->queue, NULL, 1);
        }
        params->params.buttonConfig = (D_8111E314[0] << 8) | ((D_8111E314[1] - 1) & 0xFF);
        osSendMesg(&params->exitQueue, (OSMesg)(intptr_t)D_81154C48, 1); // PORT: OSMesg value
        while (1) {
        }

        case 6:
        fade_out:
            osViBlack(1);
            if (D_81154C50 != 0) {
                u8 a;

                D_81154C50--;
                fade = D_81154B20[D_81154C3C].task.unk_1C.bytes;
                a = 0xFF - (s32)((D_81154C50 / 20.0f) * 63.0f);
                if ((a & 0x3F) >= (fade[3] & 0x3F)) {
                    fade[3] = a;
                }
                fade = &D_81154B20[D_81154C3C].task.unk_14;
                fade[0] = 0;
                break;
            }
            goto shutdown;

        case 7:
            fade[3] = 0xBF;
            Cont_StartReadInputs();
            Cont_ReadInputs();
            if (GbPak_CheckConnectionBlocking() != 0) {
                goto error;
            }
            sel = gPlayer1Controller->buttonPressed;
            if (sel & 0xC00) {
                GbAudio_PlayMenuSound(7);
                D_81154C52 ^= 8;
            } else if (sel & 0x8000) {
                GbAudio_PlayMenuSound(6);
                D_81154C4D = 8;
                D_81154C54 = 0;
                D_81154C52 = (D_8111E314[(D_81154C52 & 8) ? 1 : 0] & 7) | (D_81154C52 & 0xF8);
            } else if (sel & 0x4000) {
                GbAudio_PlayMenuSound(8);
                D_81154C4D = 4;
            } else {
                switch (sel) {
                    case 0x1000:
                        sel = 0;
                        goto set7;
                    case 0x20:
                        sel = 1;
                        goto set7;
                    case 0x10:
                        sel = 2;
                        goto set7;
                    case 2:
                        sel = 3;
                        goto set7;
                    case 4:
                        sel = 4;
                    set7:
                        if (sel == D_8111E314[(D_81154C52 & 8) ? 0 : 1]) {
                            GbAudio_PlayMenuSound(3);
                        } else {
                            D_8111E314[(D_81154C52 & 8) ? 1 : 0] = sel;
                            GbAudio_PlayMenuSound(6);
                        }
                        break;
                }
            }
            GbEmu_DrawButtonConfig((uintptr_t)D_81154C30[D_81154C3C]->img_p, D_81154C52, 0);
            break;

        case 8:
            fade[3] = 0xBF;
            if (GbPak_CheckConnectionBlocking() != 0) {
                goto error;
            }
            if (--D_81154C54 < -6) {
                D_81154C54 = -6;
                D_81154C4D = 9;
            }
            GbEmu_DrawButtonConfig((uintptr_t)D_81154C30[D_81154C3C]->img_p, D_81154C52, D_81154C54);
            break;

        case 9:
            fade[3] = 0xBF;
            Cont_StartReadInputs();
            Cont_ReadInputs();
            if (GbPak_CheckConnectionBlocking() != 0) {
                goto error;
            }
            sel = gPlayer1Controller->buttonPressed;
            if (sel & 0x4000) {
                D_81154C4D = 10;
                GbAudio_PlayMenuSound(8);
            } else if (sel & 0x300) {
                GbAudio_PlayMenuSound(5);
                if (gPlayer1Controller->buttonPressed & 0x200) {
                    if (D_81154C52 & 7) {
                        D_81154C52--;
                        goto call9;
                    }
                } else if ((D_81154C52 & 7) < 4) {
                    D_81154C52++;
                }
            } else if (sel & 0x8000) {
                if ((D_81154C52 & 7) == D_8111E314[(D_81154C52 & 8) ? 0 : 1]) {
                    GbAudio_PlayMenuSound(3);
                } else {
                    GbAudio_PlayMenuSound(6);
                    D_8111E314[(D_81154C52 & 8) ? 1 : 0] = D_81154C52 & 7;
                    D_81154C4D = 10;
                }
            } else {
                switch (sel) {
                    case 0x1000:
                        sel = 0;
                        goto set9;
                    case 0x20:
                        sel = 1;
                        goto set9;
                    case 0x10:
                        sel = 2;
                        goto set9;
                    case 2:
                        sel = 3;
                        goto set9;
                    case 4:
                        sel = 4;
                    set9:
                        if (sel == D_8111E314[(D_81154C52 & 8) ? 0 : 1]) {
                            GbAudio_PlayMenuSound(3);
                        } else {
                            D_8111E314[(D_81154C52 & 8) ? 1 : 0] = sel;
                            D_81154C4D = 10;
                            GbAudio_PlayMenuSound(6);
                        }
                        break;
                }
            }
        call9:
            GbEmu_DrawButtonConfig((uintptr_t)D_81154C30[D_81154C3C]->img_p, D_81154C52, D_81154C54);
            break;

        case 10:
            fade[3] = 0xBF;
            if (GbPak_CheckConnectionBlocking() != 0) {
                goto error;
            }
            if (++D_81154C54 == 0) {
                D_81154C4D = 7;
            }
            GbEmu_DrawButtonConfig((uintptr_t)D_81154C30[D_81154C3C]->img_p, D_81154C52, D_81154C54);
            break;

        case 11:
            fade[3] = 0xBF;
            Cont_StartReadInputs();
            Cont_ReadInputs();
            if (GbPak_CheckConnectionBlocking() != 0) {
                goto error;
            }
            GbEmu_DrawQuitConfirm((s8*)D_81154C30[D_81154C3C]->img_p, D_81154C51 & 1);
            if (!(D_81154C51 & 2)) {
                sel = gPlayer1Controller->buttonPressed;
                if (sel & 0x4000) {
                    GbAudio_PlayMenuSound(8);
                back4:
                    D_81154C4D = 4;
                    D_81154C51 = 0;
                } else if (sel & 0x300) {
                    GbAudio_PlayMenuSound(5);
                    D_81154C51 ^= 1;
                } else if (sel & 0x9000) {
                    GbAudio_PlayMenuSound(6);
                    D_81154C51 |= 2;
                }
            } else if (D_81154C51 == 3) {
                GbEmu_ClearPalettes();
                D_81154C50 = 30;
                D_81154C4D = 5;
            } else {
                goto back4;
            }
            break;

        case 20:
            fade[3] = 0xFF;
            GbAudio_SetMenuSoundMode(1);
            GbPak_PowerOff();
            D_81154C4D = 21;
            break;

        case 21:
            fade[3] = 0xFF;
            GbEmu_DrawTextCommands((s8*)D_81154C30[D_81154C3C]->img_p, D_8111E4D0);
            GbEmu_DrawTextCommands((s8*)D_81154C30[D_81154C3C]->img_p, D_8111E4E4);
            if (GbPak_IsCartridgeInserted() == 0) {
                D_81154C53 = 30;
                D_81154C4D = 22;
            }
            break;

        case 22:
            GbEmu_DrawTextCommands((s8*)D_81154C30[D_81154C3C]->img_p, D_8111E4D0);
        case 26:
            fade[3] = 0xFF;
            GbEmu_DrawTextCommands((s8*)D_81154C30[D_81154C3C]->img_p, D_8111E4E4);
            if (GbPak_IsCartridgeInserted() != 0) {
                if (D_81154C53 == 0) {
                    if (GbPak_ReidentifyCartridge() == 0) {
                        D_81154C4D = 23;
                    } else {
                        D_81154C4D = 25;
                    }
                }
                D_81154C53 = 30;
            } else if (D_81154C53 != 0) {
                D_81154C53--;
            }
            break;

        case 23:
            fade[3] = 0xFF;
            GbEmu_DrawTextCommands((s8*)D_81154C30[D_81154C3C]->img_p, D_8111E4E4);
            D_81154C4D = 24;
            break;

        case 24:
            fade[3] = 0xFF;
            GbEmu_DrawTextCommands((s8*)D_81154C30[D_81154C3C]->img_p, D_8111E4E4);
            if (GbPak_VerifyRamBlocks(D_811565A0) == 0) {
                GbAudio_SetMenuSoundMode(0);
                D_81154C40 = 0;
                D_81154C4D = 2;
                D_811565A1 = 10;
                D_81154C48 = 0;
            } else {
                GbPak_PowerOff();
                D_81154C4D = 25;
            }
            break;

        case 25:
            fade[3] = 0xFF;
            GbEmu_DrawTextCommands((s8*)D_81154C30[D_81154C3C]->img_p, D_8111E540);
            GbEmu_DrawTextCommands((s8*)D_81154C30[D_81154C3C]->img_p, D_8111E4E4);
            if (GbPak_IsCartridgeInserted() == 0) {
                D_81154C53 = 30;
                D_81154C4D = 26;
            }
            break;
    }

    osWritebackDCacheAll();
    osViSwapBuffer(D_81154C30[D_81154C3C]->img_p);
    func_80008014(D_81154C30[D_81154C3C]->img_p, 0x140, 0x10);
    if (D_800AA148 == 0) {
        // PORT: the RSP task drew the Game Boy picture, the frame around it and the status strip into the next frame
        // buffer with the GB Player's own microcode. The host composes it here (src/port/gb_core.c) and posts the
        // task's completion message, which the next frame waits for.
        {
            GbEmuTask* t = &D_81154B20[D_81154C3C].task;

            Port_GbPlayerPresent(t->outputBuff, t->unk_20 + 0x800, D_81156540.mem + 0x14800, t->unk_10, t->unk_15,
                                 t->unk_1C.bytes[3]);
            osSendMesg(&D_81154B20[D_81154C3C].queue, NULL, OS_MESG_NOBLOCK);
        }
        D_81154C4C = 1;
        D_81154C3C ^= 1;
    }
}
