/* PORT: not part of the decomp. Subtitles for the announcer's voice lines, after pokestadium0's feat/subs branch.
 *
 * Every sound effect starts in func_8003815C (libnumus/player.c), which tells Subtitles_OnSound the effect table and
 * the effect id. The announcer's lines are the effects of JIKKYOU.WBK (effect table D_800B41A8); line `id` is the row
 * SUBTITLE_ANNOUNCER_<id as two hex digits> of translations/ai.csv / human.csv, so the text comes in every translated
 * language and human translations override it like any other string. The original language (にほんご) shows none.
 * The line stays up while its sound plays and HU_SUBTITLE_HOLD_FRAMES after, on a translucent box above the battle
 * message box, wrapped to the box at run time. Options > Subtitles (shown in the translated languages) turns them
 * off; the choice is the port setting gPort.Subtitles, so the N64 save stays as the cartridge writes it.
 *
 * The timing (HU_SUBTITLE_HOLD_FRAMES) and the wrapping (kinsoku included) are hippodrome-utils' subtitles.h, shared
 * with Stadion and Diaulos; this file keeps Zero's hook, the text lookup, the box and the glyphs.
 */
#include "global.h"
#include "font.h"
#include "graphics_textures.h" // font_context
#include "stage_loader.h"
#include "subtitles.h"
#include "text_lookup.h"
#include "unicode_font.h"
#include "audio_commands.h" // D_800B41A8

#include <hippodrome/subtitles.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void Ui_DrawPrimColorRect(s32 x, s32 y, s32 w, s32 h, s32 r, s32 g, s32 b, s32 a);
s32 Audio_QueueSetMonoOutputCommand(s32 handle); // despite the name: nonzero while sound `handle` plays

// The box, in 320x240 coordinates (doubled for the layout in 640x480 units): left edge, width and the y its bottom sits at, just
// above the battle message box (y 179). Text is inset by SUBTITLE_PAD on each side.
#define SUBTITLE_BOX_X 8
#define SUBTITLE_BOX_W 216
#define SUBTITLE_BOX_BOTTOM 176
#define SUBTITLE_PAD 6
// Glyph height in 320x240 pixels (the trainer name boxes use 12).
#define SUBTITLE_GLYPH_HEIGHT 12
#define SUBTITLE_MAX_LINES 6

// Written by Subtitles_OnSound, which runs wherever the sound starts (the audio thread for queued lines).
static volatile s32 sNewId;
static volatile s32 sNewHandle;
static volatile u32 sNewSerial;

// The line on screen, owned by Subtitles_Draw (the game thread).
static hu_subtitle_timer sTimer; // (zeroed: serial 0, no line, as before the first sound)
static s32 sShownHandle;
static s32 sTestId = -2; // PORT_SUBTITLE_TEST, -1 when unset

void Subtitles_OnSound(const void* effects, s32 id, s32 handle) {
    if ((effects == NULL) || (effects != (const void*) D_800B41A8) || (handle == 0) || (handle == -1) || (id < 0) ||
        (id > 0xFF)) {
        return;
    }
    sNewId = id;
    sNewHandle = handle;
    sNewSerial++;
}

// The pen advance of `cp` at glyph height `height` (in `user`), for hu_subtitle_wrap_utf8.
static int Subtitles_Advance(int index, u32 cp, void* user) {
    s32 height = *(const s32*) user;
    int tex_width, draw_width, advance;

    (void) index;
    if ((Port_Font_Glyph(cp, height, &tex_width, &draw_width, &advance) != NULL) ||
        (Port_Font_Glyph('?', height, &tex_width, &draw_width, &advance) != NULL)) {
        return advance;
    }
    return 0;
}

void Subtitles_Draw(void) {
    // Laid out in 640x480 units on every stage. The battle stages are 320x240 (the game's own text is 12 pixels
    // high there), but the port's picture has the window's resolution: there the glyphs are drawn at the 640 size in
    // half pixels (Port_Font_SetHalfPixel), as sharp as on the 640x480 menus, instead of 12-pixel glyphs scaled up.
    // The box keeps its size and place.
    const s32 scale = 2;
    const s32 half = !StageContext_IsHighResolution();
    hu_subtitle_line lines[SUBTITLE_MAX_LINES];
    char key[32];
    char buf[0x200];
    const char* text;
    u8 saved_set;
    s8 saved_spacing;
    u8 saved_line_height;
    u8 saved_flags;
    s32 saved_tex;
    s32 height = SUBTITLE_GLYPH_HEIGHT * scale;
    s32 line_height = height + scale;
    s32 count;
    s32 box_h;
    s32 y;
    s32 i;

    if (sTestId == -2) {
        // PORT_SUBTITLE_TEST=<hex id> (a debug aid, like PORT_LANGUAGE): keeps announcer line <id> on screen, so the
        // box can be checked without the sound driver (PORT_NO_AUDIO)
        const char* env = getenv("PORT_SUBTITLE_TEST");
        sTestId = (env != NULL) ? (s32) strtol(env, NULL, 16) : -1;
    }
    // the timing runs whatever the setting, so turning subtitles off mid-line keeps it in step
    if (sTestId >= 0) {
        hu_subtitle_timer_pin(&sTimer, (u32) sTestId);
    } else {
        u32 serial = sNewSerial;
        s32 id = sNewId;
        s32 handle = sNewHandle;

        hu_subtitle_timer_tick(&sTimer, serial, (u32) id, Audio_QueueSetMonoOutputCommand(sShownHandle) != 0);
        if (sTimer.changed) {
            sShownHandle = handle;
        }
    }
    if (!sTimer.active) {
        return;
    }
    if ((font_context == NULL) || !Port_Subtitles_Enabled()) {
        return;
    }
    snprintf(key, sizeof(key), "SUBTITLE_ANNOUNCER_%02X", (unsigned) sTimer.id);
    text = Port_Text_LookupId(key); // NULL in the original language and for lines left unsubtitled (badge call-outs)
    if ((text == NULL) || (*text == '\0')) {
        return;
    }

    count = hu_subtitle_wrap_utf8(text, (SUBTITLE_BOX_W - 2 * SUBTITLE_PAD) * scale, Subtitles_Advance, &height, lines,
                                  SUBTITLE_MAX_LINES);
    box_h = (count * line_height) + ((SUBTITLE_PAD + 2) * scale); // room under the last line's descenders
    y = (SUBTITLE_BOX_BOTTOM * scale) - box_h;

    // The stage's text state is put back afterwards: screens set their font up once and print with it every frame.
    saved_set = font_context->unk_50;
    saved_spacing = font_context->unk_51;
    saved_line_height = font_context->line_height;
    saved_flags = font_context->line_break_flag;
    saved_tex = font_context->unk_4C;

    Ui_DrawPrimColorRect((SUBTITLE_BOX_X * scale) >> half, y >> half, (SUBTITLE_BOX_W * scale) >> half,
                         (SUBTITLE_BOX_BOTTOM * scale >> half) - (y >> half), 0, 0, 0, 0xA0);
    Font_BeginTranslucentTextRendering();
    font_context->unk_51 = 0; // no extra letter spacing; the active set only matters for its fallback advance
    Port_Font_SetHeight(height);
    Port_Font_SetHalfPixel(half);
    Gfx_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
    for (i = 0; i < count; i++) {
        s32 len = lines[i].end - lines[i].start;

        if (len >= (s32) sizeof(buf)) {
            len = sizeof(buf) - 1;
        }
        memcpy(buf, text + lines[i].start, len);
        buf[len] = '\0';
        Port_Font_PrintUtf8((SUBTITLE_BOX_X + SUBTITLE_PAD) * scale, y + (SUBTITLE_PAD / 2) * scale + i * line_height,
                            buf);
    }
    Port_Font_SetHeight(0);
    Port_Font_SetHalfPixel(0);
    Font_EndTexturedTextRendering();
    font_context->unk_50 = saved_set;
    font_context->unk_51 = saved_spacing;
    font_context->line_height = saved_line_height;
    font_context->line_break_flag = saved_flags;
    font_context->unk_4C = saved_tex;
}
