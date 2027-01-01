/* Stadium Zero fragment012_17ED00. */
/* C ported from the Stadium 1 decomp: src/fragments/battle_engine/battle_engine_309ED0.c, src/fragments/battle_engine/battle_engine_main.c. */

#include "battle.h"
#include "battle_hud.h"
#include "display_object_textures.h"
#include "font.h"
#include "fragments/cartridge_check/cartridge_check.h"
#include "fragments/pikachu_reward/pikachu_reward.h"
#include "gb_save.h"
#include "geo_layout.h"
#include "geo_render.h"
#include "gfx_buffer.h"
#include "input.h"
#include "main_pool.h"
#include "matrix.h"
#include "memory_main.h"
#include "model_renderer.h"

// Declared here instead of in a header: the callers of these disagree on their types.
void MainPool_FinalizeAllocation(struct MemoryBlock* block);
extern CameraNode sStageCamera;
extern GeoFogNode sStageFog;
extern GraphNode sStageLayout0;
extern GraphNode sStageLayout1;
extern GraphNode sStageLayout3;
extern CameraNode sSide1ThumbnailCamera;
extern CameraNode sSide2ThumbnailCamera;
extern void* sStageBackdrop;
extern GraphNode* sStageRoot;
extern GraphNode* sSide1ThumbnailRoot;
extern GraphNode* sSide2ThumbnailRoot;
extern GfxImage* sSide1PokemonThumbnail;
extern GfxImage* sSide2PokemonThumbnail;
extern BattleSide* sBattleSides;
extern s32 sIsPaused;
extern s32 sNextFaintBatch;
extern Color_RGBA8_u32 sTintColor;
extern f32 sStageScale;
extern s32 sCompletionGate;
extern u8 sBattleModeDispatch[];
extern u32 sStageGeoLayout[];
extern u32 sSide1ThumbnailLayout[];
extern u32 sSide2ThumbnailLayout[];

extern s32 pad_D_84390210[4];
extern s32 sMultihitCount;
extern s32 sMultihitCountdown;

s32 Battle_StageGeoDispatchCallback(s32 event, GraphNode* node);
s32 Battle_StageLightAngleCallbackA(s32 event, GeoLightNode* light);
s32 Battle_StageMaterialTintCallback(s32 event, DisplayObject* object);
void Battle_SetStageScale(f32 scale);
void Battle_RenderActivePokemonThumbnail(GraphNode* thumbnail_root, GfxImage* thumbnail);
void Battle_DrawTexturedRectSegment(s32 x1, s32 y1, s32 draw_width, s32 height, u8* texture, s32 load_width);
void Battle_FillActivePokemonThumbnail(GraphNode* thumbnail_root, GfxImage* thumbnail);
void BattleStage_UnusedNopA(void);
void BattleStage_UnusedNopB(void);
s32 BattleScene_UpdateFrame(s32 fade_mode);
s32 BattleScene_UpdatePausedFrame(s32 fade_mode);
void Battle_CompleteRosterOrder(u8* roster_order, s32 number_of_pokemon_picked);
void BattleScene_InitializeParticipantPresentation(BattleSide* side, unk_D_86002F30* model); // PORT: signature from the definition (fragments/battle/stage.c)
void BattleStage_UnusedNopC(void);

void Battle_DrawStageBackdrop(void);
void Battle_DrawClippedTextureRect(s32 x1, s32 y1, s32 x2, s32 y2);
void Battle_UpdateFaintBatches(void);

// called every frame: bug boy in GLC (Stadium 1 note; Zero has no Gym Leader Castle)
// Geo_ProcessNodeChildren invokes render callbacks with event 2.
/**
 * Stage graph node callback: on event 2, runs the stage camera's battle animation
 * presentation step 5.
 * Seen in play (2026-11-13): ran in the 165-move battle sweep (165 of the moves).
 * @unverified Name from Stadium 1.
 */
s32 Battle_StageGeoDispatchCallback(s32 event, GraphNode* node) {
    if (event == 2) {
        BattleAnim_DispatchPresentation(5, &sStageCamera);
    }
    return 0;
}

// called every frame: bug boy in GLC (Stadium 1 note; Zero has no Gym Leader Castle)
// Orient the first stage light relative to the current camera's viewing axis.
/**
 * Stage light callback: on event 2, points the light 45 degrees off the camera's view
 * direction about both axes.
 * Seen in play (2026-11-13): ran in the 165-move battle sweep (165 of the moves).
 * @unverified Name from Stadium 1.
 */
s32 Battle_StageLightAngleCallbackA(s32 event, GeoLightNode* light) {
    UNUSED s32 pad; // FAKE: stack padding
    f32 distance;
    s16 angle_x;
    s16 angle_y;

    if (event == 2) {
        Vec3f_CalculateDistanceAngles(&D_80060488->view.targetPosition, &D_80060488->view.eyePosition, &distance, &angle_x, &angle_y);
        light->rotationX = angle_x + 0x2000;
        light->rotationY = angle_y - 0x2000;
    }
    return 0;
}

// called every frame: bug boy in GLC (Stadium 1 note; Zero has no Gym Leader Castle)
// Apply presentation effects to each of the three stage-layout containers.
/**
 * Stage model callback: on event 2, applies the stage scale and tint color.
 * Seen in play (2026-11-13): ran in the 165-move battle sweep (165 of the moves).
 * @unverified Name from Stadium 1.
 */
s32 Battle_StageMaterialTintCallback(s32 event, DisplayObject* object) {
    if (event == 2) {
        Vec3f_SetComponentsDuplicate(&object->scale, sStageScale, sStageScale, sStageScale);
        object->textureTint.rgba = sTintColor.rgba;
    }
    return 0;
}

extern u8 D_8007838C[4];

/**
 * Stores the RGB tint applied to the battle stage.
 * Seen in play (2026-11-13) (tour of menus and a COM battle): ran in the battle opening, a switch
 * in battle, running from battle and a Pound turn.
 * @unverified Name from the header prototype; comment guessed from the code.
 */
void Battle_SetStageTintColor(u8 r, u8 g, u8 b) {
    // PORT: D_82198D28 is sTintColor; write the named bytes (on the N64 bytes 0-2 of the word are r, g, b)
    sTintColor.r = r;
    sTintColor.g = g;
    sTintColor.b = b;
}

// Called at the start of battles
// Uniform scale consumed by the stage material callbacks, not the Pokemon models.
/**
 * Sets the scale applied to the stage models.
 * Not reached in play (2026-11-13): did not run in the 165-move battle sweep (each move used once,
 * from the command menu to the end of its turn) or in a tour of the menus and a COM battle.
 * @unverified Name from Stadium 1.
 */
void Battle_SetStageScale(f32 scale) {
    sStageScale = scale;
}

extern s32 D_82198D1C;
extern u8 D_8F908980[];
extern u8 D_8FA08900[];
extern u8 D_8FB08900[];
extern Gfx gUiRestoreTextureDL[4]; // PORT: sized (open, the data after its G_ENDDL was lifted as commands)

/**
 * called every frame: bug boy in GLC (Stadium 1 note; Zero has no Gym Leader Castle)
 * Archive entry 2 returns a tagged backdrop value: NULL clears depth, -1 fills
 * black, a value below 0x10000 is RGBA5551, and larger values address a texture.
 * The 4 x 64 RGBA32 texture stretches over the upper half; its last row fills below.
 * Seen in play (2026-11-13) (tour of menus and a COM battle): ran in the battle opening, a switch
 * in battle, running from battle and a Pound turn.
 * @unverified Name was previously used only by callers of this address; the definition was still func_. Comment from Stadium 1.
 */
void Battle_DrawStageBackdrop(void) {
    void* tex;
    s16 left;
    s16 right;
    s16 top;
    s16 middle;
    s16 bottom;
    s16 texture_step_y;

    if ((D_82198D1C > 0) && (sStageScale == 1.0f)) {
        left = sStageCamera.viewport.x;
        right = sStageCamera.viewport.width + left;
        top = sStageCamera.viewport.y;
        middle = (sStageCamera.viewport.height / 2) + top;
        bottom = sStageCamera.viewport.height + top;
        texture_step_y = 0x10000 / (sStageCamera.viewport.height / 2);

        // PORT: the sky comes before the arena: without this mark its two full-screen rectangles make the frame a 2D
        // screen, which widescreen keeps inside the 4:3 area (the Tournament stadiums' arena boxed in 4:3 between
        // stretched sky). Same fix as stadion's Battle_DrawStageBackdrop.
        gDPPort3DScene(gDisplayListHead++);

        switch (D_82198D1C) {
            case 1: tex = (void*)Memmap_GetFragmentVaddr(D_8F908980); break;
            case 2: tex = (void*)Memmap_GetFragmentVaddr(D_8FA08900); break;
            case 3: tex = (void*)Memmap_GetFragmentVaddr(D_8FB08900); break;
        }

        if ((sStageCamera.viewport.width < 0x140) || (sStageCamera.viewport.height < 0xF0)) {
            GfxImage_FillCurrent(&gDisplayListHead, 1);
        } else {
            GfxImage_ClearDepthRectangle(&gDisplayListHead, 0, 0, 0x140, 0xF0);
        }

        gDPSetCycleType(gDisplayListHead++, G_CYC_1CYCLE);
        gDPSetTexturePersp(gDisplayListHead++, G_TP_NONE);
        gDPSetCombineMode(gDisplayListHead++, G_CC_MODULATEI_PRIM, G_CC_MODULATEI_PRIM);
        gDPSetPrimColor(gDisplayListHead++, 0, 0, sTintColor.r, sTintColor.g, sTintColor.b, 255);
        gSPClearGeometryMode(gDisplayListHead++, G_ZBUFFER | G_LIGHTING);
        gDPLoadTextureBlock(gDisplayListHead++, tex, G_IM_FMT_RGBA, G_IM_SIZ_32b, 4, 64, 0, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
        gSPTextureRectangle(gDisplayListHead++, left << 2, top << 2, right << 2, middle << 2, G_TX_RENDERTILE, 0, 0, 0, texture_step_y);
        gSPTextureRectangle(gDisplayListHead++, left << 2, middle << 2, right << 2, bottom << 2, G_TX_RENDERTILE, 0, 0x07E0, 0, 0);
        gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);
        return;
    }
    GfxImage_FillCurrent(&gDisplayListHead, 1);
}

/*
    Makes and Freezes the thumbnail of active pokemon
*/
// Capture only when camera flag 0x10 requests a refresh. Restoring the viewport
// keeps the camera's on-screen placement separate from its off-screen render size.
/**
 * If the thumbnail camera is enabled, renders its scene into the 76x76 thumbnail image,
 * then restores the camera's viewport.
 * Seen in play (2026-11-13): ran in the 165-move battle sweep (165 of the moves).
 * @unverified Name from Stadium 1.
 */
void Battle_RenderActivePokemonThumbnail(GraphNode* thumbnail_root, GfxImage* thumbnail) {
    CameraNode* camera_node = thumbnail_root->children;
    CameraViewport viewport;

    if (camera_node->node.flags & 0x10) {
        viewport = camera_node->viewport;

        camera_node->viewport.x = 0;
        camera_node->viewport.y = 0;
        camera_node->viewport.width = 76;
        camera_node->viewport.height = 76;

        GfxImage_SetRenderTarget(&gDisplayListHead, thumbnail);
        GfxImage_FillCurrent(&gDisplayListHead, 0x10D);
        Geo_RenderRootNode(thumbnail_root);

        camera_node->node.flags &= ~0x10;

        camera_node->viewport = viewport;
    }
}

s32 Stage_ClipRectToClearArea(s32 *, s32 *, s32 *, s32 *);
/**
 * called every frame: bug boy in GLC (Stadium 1 note; Zero has no Gym Leader Castle)
 * Use clipped destination offsets as 10.5 texture coordinates with a half-texel bias.
 * @src/gfx_rect.c
 * Seen in play (2026-11-13) in the 165-move sweep: for (0x17, 0x48, 0x3B, 0x51) it emitted
 * G_TEXRECT E40F0148 0005C120 (corners 0x17,0x48 to 0x3C,0x52 in 10.2 fixed point), then
 * G_RDPHALF_1 and G_RDPHALF_2 with s,t 0x10 and steps 0x800.
 */
void Battle_DrawClippedTextureRect(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    s32 x0 = arg0;
    s32 y0 = arg1;

    if (Stage_ClipRectToClearArea(&arg0, &arg1, &arg2, &arg3) != 0) {
        x0 = ((arg0 - x0) << 5) + 16;
        y0 = ((arg1 - y0) << 5) + 16;
        gSPTextureRectangle(gDisplayListHead++, arg0 << 2, arg1 << 2, (arg2 + 1) << 2, (arg3 + 1) << 2,
                            G_TX_RENDERTILE, x0, y0, 0x800, 0x800);
    }
}

// called every frame: bug boy in GLC (Stadium 1 note; Zero has no Gym Leader Castle)
// Load full-width source rows and draw at half size using the clipped rectangle helper.
/**
 * Loads a band of an RGBA16 texture and draws it as a clipped rectangle at (x1, y1).
 * Seen in play (2026-11-13): ran in the 165-move battle sweep (165 of the moves).
 * @unverified Name from Stadium 1.
 */
void Battle_DrawTexturedRectSegment(s32 x1, s32 y1, s32 draw_width, s32 height, u8* texture, s32 load_width) {
    gDPLoadTextureBlock(gDisplayListHead++, texture, G_IM_FMT_RGBA, G_IM_SIZ_16b, load_width, (height * 2) + 2, 0,
                        G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD,
                        G_TX_NOLOD);

    Battle_DrawClippedTextureRect(x1, y1, (x1 + draw_width) - 1, (y1 + height) - 1);
}

/*
    Fills in the texture of the pokemon thumbnail
*/
// Blit the captured side image as four strips, producing a 37 x 37 thumbnail.
/**
 * Draws the Pokémon thumbnail image to the screen at its camera's viewport.
 * Seen in play (2026-11-13): ran in the 165-move battle sweep (165 of the moves).
 * @unverified Name from Stadium 1.
 */
void Battle_FillActivePokemonThumbnail(GraphNode* thumbnail_root, GfxImage* thumbnail) {
    s32 x;
    s32 y;
    CameraNode* camera_node = thumbnail_root->children;
    CameraViewport* viewport = &thumbnail_root->children->viewport;
    u8* image_address; // PORT: was s32

    x = viewport->x;
    y = viewport->y;

    camera_node++;

    gDPPipeSync(gDisplayListHead++);
    // PORT: in a widescreen picture the portrait sits at its screen edge, with its side's HUD (Battle_RenderHud)
    {
        const int anchor = Port_HudAnchorSide(thumbnail_root->children);
        if (anchor < 0) {
            gDPPortAnchorLeft(gDisplayListHead++);
        } else if (anchor > 0) {
            gDPPortAnchorRight(gDisplayListHead++);
        }
    }

    gDPSetCycleType(gDisplayListHead++, G_CYC_1CYCLE);
    gDPSetRenderMode(gDisplayListHead++, G_RM_OPA_SURF, G_RM_OPA_SURF2);
    gDPSetCombineMode(gDisplayListHead++, G_CC_DECALRGBA, G_CC_DECALRGBA);
    gDPSetTexturePersp(gDisplayListHead++, G_TP_NONE);
    gDPSetTextureFilter(gDisplayListHead++, G_TF_AVERAGE);

    image_address = thumbnail->img_p;
    Battle_DrawTexturedRectSegment(x, y, 37, 10, image_address, 76);
    image_address = thumbnail->img_p + 0xBE0;
    Battle_DrawTexturedRectSegment(x, y + 10, 37, 10, image_address, 76);
    image_address = thumbnail->img_p + 0x17C0;
    Battle_DrawTexturedRectSegment(x, y + 20, 37, 10, image_address, 76);
    image_address = thumbnail->img_p + 0x23A0;
    Battle_DrawTexturedRectSegment(x, y + 30, 37, 7, image_address, 76);

    gDPPipeSync(gDisplayListHead++);
    gDPPortAnchorEnd(gDisplayListHead++);

    gDPSetTexturePersp(gDisplayListHead++, G_TP_PERSP);
    gDPSetTextureFilter(gDisplayListHead++, G_TF_BILERP);
}

/**
 * Clear the faint-batch stamps for every picked Pokemon, including teammate rosters.
 * BattleMon.unk_25 is written by Battle_UpdateFaintBatches when its current HP reaches zero.
 * Seen in play (2026-11-13) (title-screen demo battle, left idle after boot): ran once as each of
 * the two demo battles started (frames 9674 and 16663), called from BattleScene_Init. The Free
 * Battle sweeps start from savestates taken mid-battle, so they never see BattleScene_Init.
 * @unverified Name matches Stadium 1. Comment from Stadium 1.
 */
void Battle_ResetFaintBatches(void) {
    s32 side_index;
    s32 trainer_index;
    s32 pokemon_index;
    TeamRoster* roster;
    BattleSide* side = &sBattleSides[0];

    for (side_index = 0; side_index < 2; side_index++, side++) {
        for (trainer_index = 0; trainer_index < side->tagTeamSize; trainer_index++) {
            roster = side->teamMember[trainer_index];
            for (pokemon_index = 0; pokemon_index < roster->numberOfPokemonBrought; pokemon_index++) {
                roster->pokemonPicked[pokemon_index].faintBatch = 0;
            }
        }
    }
}

/**
 * called every frame: bug boy in GLC (Stadium 1 note; Zero has no Gym Leader Castle)
 * Stamp newly observed zero-HP Pokemon with the same batch number this frame.
 * Increment once per nonempty batch, so simultaneous faints share a stamp.
 * Seen in play (2026-11-13) (tour of menus and a COM battle): ran in the battle opening, a switch
 * in battle, running from battle and a Pound turn.
 * @unverified Name matches Stadium 1. Comment from Stadium 1.
 */
void Battle_UpdateFaintBatches(void) {
    s32 side_index;
    s32 trainer_index;
    s32 pokemon_index;
    s32 found_faint = 0;
    TeamRoster* roster;
    BattleSide* side = &sBattleSides[0];

    for (side_index = 0; side_index < 2; side_index++, side++) {
        for (trainer_index = 0; trainer_index < side->tagTeamSize; trainer_index++) {
            roster = side->teamMember[trainer_index];
            for (pokemon_index = 0; pokemon_index < roster->numberOfPokemonBrought; pokemon_index++) {
                if ((roster->pokemonPicked[pokemon_index].faintBatch == 0) && (roster->pokemonPicked[pokemon_index].hp == 0)) {
                    found_faint = 1;
                    roster->pokemonPicked[pokemon_index].faintBatch = sNextFaintBatch;
                }
            }
        }
    }

    if (found_faint != 0) {
        sNextFaintBatch += 1;
    }
}

// Empty retail hook; its intended purpose is not established.
/**
 * Empty.
 * @unverified Name guessed from the code.
 */
void BattleStage_UnusedNopA(void) {
}

// Empty retail hook; no purpose is established by callers in this fragment.
/**
 * Empty.
 * @unverified Name guessed from the code.
 */
void BattleStage_UnusedNopB(void) {
}

// called every frame: bug boy in GLC (Stadium 1 note; Zero has no Gym Leader Castle)
// Advance simulation/presentation, capture dirty thumbnails, then draw the scene and UI.
/**
 * Runs one battle frame: advances animations, updates both sides, the thumbnails and the
 * battle scene, then draws the stage, models, HUD and fade. Returns the battle result.
 * Seen in play (2026-11-13): ran in the 165-move battle sweep (165 of the moves).
 * @unverified Name from Stadium 1.
 */
void Port_GuRandomLogFrame(void); // PORT: PORT_GURANDOM_LOG (src/port/xcheck.cpp)

s32 BattleScene_UpdateFrame(s32 fade_mode) {
    s32 battle_result;

    Port_GuRandomLogFrame(); // PORT

    GeoRender_AdvanceFrameCounter();
    ModelAnim_UpdateFrameChangeState();
    BattleScene_DispatchLifecycle(2, sBattleSides);
    BattleThumbnail_DispatchOwnerCameraLifecycle(2, &sSide1ThumbnailCamera, &sSide2ThumbnailCamera);
    battle_result = BattleScene_Dispatch(2, &sStageCamera);
    BattleAnim_DispatchPresentation(2, &sStageCamera);
    Battle_RenderActivePokemonThumbnail(sSide1ThumbnailRoot, sSide1PokemonThumbnail);
    Battle_RenderActivePokemonThumbnail(sSide2ThumbnailRoot, sSide2PokemonThumbnail);
    BgStage_DrawFrame();
    Battle_DrawStageBackdrop();
    Geo_RenderRootNode(sStageRoot);
    BattleScene_DispatchLifecycle(5, sBattleSides);
    Battle_FillActivePokemonThumbnail(sSide1ThumbnailRoot, sSide1PokemonThumbnail);
    Battle_FillActivePokemonThumbnail(sSide2ThumbnailRoot, sSide2PokemonThumbnail);
    Battle_UpdateFaintBatches();

    if (battle_result == 1) {
        sBattleSides[0].unk_1C = 1;
    }

    if (battle_result == 2) {
        sBattleSides[1].unk_1C = 1;
    }

    return battle_result;
}

/*
    No idea what the hell this is, it's not drawing the Run selection cursor and nothing else in battle would use START
    Stadium doesn't have pausing so it's not that either
    preliminary guess: unused pausing debug option, sIsPaused can never be 1 through the current code
*/
// Dormant frame-step path: this translation unit initializes the selector to zero
// and never sets it to one. A steps and Start resumes only while fade_mode is zero.
/**
 * Frame while the battle is paused: redraws without advancing, runs one frame each time A
 * is pressed (frame step), and unpauses when Start is pressed.
 * Not reached in play (2026-11-13): did not run in the 165-move battle sweep (each move used once,
 * from the command menu to the end of its turn) or in a tour of the menus and a COM battle.
 * @unverified Name from Stadium 1.
 */
s32 BattleScene_UpdatePausedFrame(s32 fade_mode) {
    s32 battle_result = 0;

    if ((fade_mode == 0) && BTN_IS_PRESSED(gPlayer1Controller, BTN_A)) {
        battle_result = BattleScene_UpdateFrame(fade_mode);
    } else {
        ModelAnim_UpdateFrameChangeState();
        BgStage_DrawFrame();
        Battle_DrawStageBackdrop();
        Geo_RenderRootNode(sStageRoot);
        BattleScene_DispatchLifecycle(5, sBattleSides);
        Battle_FillActivePokemonThumbnail(sSide1ThumbnailRoot, sSide1PokemonThumbnail);
        Battle_FillActivePokemonThumbnail(sSide2ThumbnailRoot, sSide2PokemonThumbnail);
    }

    if ((fade_mode == 0) && BTN_IS_PRESSED(gPlayer1Controller, BTN_START)) {
        sIsPaused = 0;
    }
    return battle_result;
}

extern SessionContext* D_82198D10;
extern s32 sCompletionGate;
extern u8 D_82198D24;
extern Controller* gPlayer1Controller;
s32 Storage_GetDiskStatus(void);
s32 Audio_GetDiskReadyStatus(u8*);
void Leo_ResetBootStateIfReady(void);
/**
 * triggers every frame: bug boy in GLC (Stadium 1 note; Zero has no Gym Leader Castle)
 * Count the initial two callbacks toward zero; once the gate is zero, the attract
 * demo battle (mode 16) can request exit on a button press. The normal path waits for the scene result.
 * Seen in play (2026-11-13) (tour of menus and a COM battle): ran in the battle opening, a switch
 * in battle, running from battle and a Pound turn.
 * @unverified Name was previously used only by callers of this address; the definition was still func_. Comment from Stadium 1.
 */
void Battle_UpdateCompletionGate(void) {
    u8 sp1F;
    if (sCompletionGate < 0) {
        sCompletionGate++;
    } else if (sCompletionGate == 0) {
        if (D_82198D10->mode == 5) {
            if (gPlayer1Controller->buttonPressed != 0) {
                sCompletionGate = 1;
            }
        } else if (D_82198D10->mode == 3) {
            if (gPlayer1Controller->buttonPressed != 0) {
                sCompletionGate = 1;
            } else if (Storage_GetDiskStatus() != 0) {
                if (Audio_GetDiskReadyStatus(&sp1F) != 8) {
                    sp1F &= 1;
                    if ((sp1F ^ D_82198D24) & D_82198D24) {
                        Leo_ResetBootStateIfReady();
                        sCompletionGate = 1;
                    }
                    D_82198D24 = sp1F;
                }
            }
        }
    }
}

extern SessionContext* D_82198D10;
void Audio_StopMusic(s32);

/**
 * triggers every frame: bug boy in GLC (Stadium 1 note; Zero has no Gym Leader Castle)
 * BgStage_WaitForCondition passes the current fade mode and starts the exit fade
 * after a nonzero return. Latch 2 prevents repeating the audio shutdown request.
 * @src/stage_loader.c
 * Seen in play (2026-11-13) (tour of menus and a COM battle): ran in the battle opening, a switch
 * in battle, running from battle and a Pound turn.
 * @unverified Name matches Stadium 1. Comment from Stadium 1.
 */
s32 Battle_FrameCallback(s32 fade_mode) {
    s32 battle_result = 0;

    Cont_StartReadInputs();
    BattleSide_RequestModelLoad(&sBattleSides[0]);
    PokeIcon_WaitFrameLoadForObject(&sBattleSides[0]);
    BattleSide_RequestModelLoad(&sBattleSides[1]);
    PokeIcon_WaitFrameLoadForObject(&sBattleSides[1]);
    Cont_ReadInputs();
    Input_ResetRepeatState();

    switch (sIsPaused) {
        case 0:
            battle_result = BattleScene_UpdateFrame(fade_mode);
            break;

        case 1:
            battle_result = BattleScene_UpdatePausedFrame(fade_mode);
            break;
    }

    if ((battle_result != 0) && (sCompletionGate <= 0)) {
        sCompletionGate = 1;
    }

    Battle_UpdateCompletionGate();
    PokeIcon_RequestBackgroundForObject(&sBattleSides[0]);
    PokeIcon_RequestBackgroundForObject(&sBattleSides[1]);

    if ((fade_mode != 2) && (sCompletionGate == 1)) {
        sCompletionGate = 2;
        AudioFrameUpdate(0);
        if (D_82198D10->mode != 4) {
            Audio_StopMusic(0x1E);
        }
        return 1;
    }
    return 0;
}

// triggers on battle start: bug boy in glc (Stadium 1 note; Zero has no Gym Leader Castle)
// Preserve the picked prefix and append missing roster indices 0..5 in order.
// This completes the copy order; it does not choose additional battle participants.
/**
 * Appends the roster slots (0 to 5) that were not picked to the end of the picked order.
 * Not reached in play (2026-11-13): did not run in the 165-move battle sweep (each move used once,
 * from the command menu to the end of its turn) or in a tour of the menus and a COM battle.
 * @unverified Name from Stadium 1.
 */
void Battle_CompleteRosterOrder(u8* roster_order, s32 number_of_pokemon_picked) {
    s32 roster_index;
    s32 picked_index;

    for (roster_index = 0; roster_index < 6; roster_index++) {
        for (picked_index = 0; picked_index < number_of_pokemon_picked; picked_index++) {
            if (roster_index == roster_order[picked_index]) {
                break;
            }
        }

        if (picked_index == number_of_pokemon_picked) {
            roster_order[number_of_pokemon_picked++] = roster_index;
        }
    }
}

extern u8 D_82189170[];
extern u8 D_82189174[];
void BattleAi_SelectTeam(TeamRoster*, TeamRoster*, s32, u8*, s32);

/**
 * triggers on battle start: bug boy in glc (Stadium 1 note; Zero has no Gym Leader Castle)
 * Ask the COM selection routine for the picked prefix, then copy the brought
 * roster in that order. numberOfPokemonChosen keeps only the prefix length.
 * @src/fragments/battle_engine/battle_engine_com_decision_logic.c
 * Seen in play (2026-11-12): ran once when 1P confirmed its order for a COM free battle, before
 * the first send-out; COM then brought Pinsir (カイのすけ), Gengar (ゲンのすけ) and Pikachu (ピカのすけ) in that
 * order.
 */
void Battle_SelectComRoster(void) {
    UNUSED s32 pad; // FAKE: stack padding
    u8 order_of_picked_pokemon[8];
    s32 difficulty;
    TeamRoster* com_roster;
    TeamRoster* player_roster;
    s32 number_of_pokemon_picked;
    s32 i;


    player_roster = D_82198D10->battleSides[0].teamMember[0]; // PORT: was the N64 offset 0x103C
    com_roster = D_82198D10->battleSides[1].teamMember[0]; // PORT: was the N64 offset 0x1064
    switch (D_82198D10->mode) {
        case 0:
            difficulty = D_82189170[D_82198D10->ruleCategory];
            break;
        case 1:
            difficulty = 0;
            break;
        case 2:
            difficulty = D_82189174[D_82198D10->modeSelection];
            break;
    }

    if (com_roster->isHuman & 2) {
        number_of_pokemon_picked = com_roster->rosterInfo->numberOfPokemonCanBePicked;
        if (player_roster->numberOfPokemonBrought < number_of_pokemon_picked) {
            number_of_pokemon_picked = player_roster->numberOfPokemonBrought;
        }
        BattleAi_SelectTeam(player_roster, com_roster, difficulty, order_of_picked_pokemon, number_of_pokemon_picked);
        Battle_CompleteRosterOrder(order_of_picked_pokemon, number_of_pokemon_picked);
        com_roster->numberOfPokemonBrought = number_of_pokemon_picked;

        for (i = 0; i < com_roster->rosterInfo->numberOfPokemonCanBePicked; i++) {
            com_roster->pokemonPicked[i] = com_roster->rosterInfo->battleMon[order_of_picked_pokemon[i]];
        }
    }
}

// triggers at the start of battle: bug boy in glc (Stadium 1 note; Zero has no Gym Leader Castle)
// Seed icon/presentation state from the side's first trainer and first picked Pokemon.
/**
 * Sets up a side's model and display state from its first trainer's lead Pokémon and
 * requests its icon.
 * Not reached in play (2026-11-13): did not run in the 165-move battle sweep (each move used once,
 * from the command menu to the end of its turn) or in a tour of the menus and a COM battle.
 * @unverified Name from Stadium 1.
 */
void BattleScene_InitializeParticipantPresentation(BattleSide* side, unk_D_86002F30* model) {
    TeamRoster* first_trainer = side->teamMember[0];

    side->unk_18 = model->unk_08->unk_00[0];
    side->modelFlags |= 0xA0;
    side->unk_1C = 0;
    side->displayModel = first_trainer->pokemonPicked[0].species.id;
    side->displayMon = first_trainer->pokemonPicked;
    BattleSide_RequestModelLoad(side);
}

extern s32 D_82198D1C;
extern s32 sNextFaintBatch;
extern s32 sIsPaused;
extern GfxImage* D_82198CFC;
extern GfxImage* sSide1PokemonThumbnail;
extern GfxImage* sSide2PokemonThumbnail;
extern GraphNode* sStageRoot;
extern GraphNode* sSide1ThumbnailRoot;
extern GraphNode* sSide2ThumbnailRoot;
extern CameraNode sStageCamera;
extern CameraNode sSide1ThumbnailCamera;
extern CameraNode sSide2ThumbnailCamera;
extern u8 D_82188DD0[];
extern u8 D_82188E90[];
extern u8 D_82188F50[];
extern u8 D_82189010[];
extern u8 D_821890D0[];
extern u8 D_82189120[];
extern u8 fragment31_TEXT_START[];
extern u8 D_8F300000[];
extern u8 D_8F900000[];
extern u8 D_8FA00000[];
extern u8 D_8FB00000[];
extern u8 D_01000000[];
extern u8 D_03000000[];
extern u8 fragment31_ROM_START[];
extern u8 fragment31_relocs_ROM_END[];
extern u8 common_menu1_ui_ROM_START[];
extern u8 common_menu1_ui_ROM_END[];
extern u8 D_003F53F0[];
extern u8 transfer_pak_error_ui_ROM_START[];
extern u8 D_00320820[];
extern u8 D_00326700[];
extern u8 D_003139C0[];
extern u8 D_00317EF0[];
extern u8 D_0031C300[];
s32 Font_Init(s32 load_size, s32 side);
ret_func_80004454 Fragment_Load(s32 arg0, u8* rom_start, u8* rom_end); // PORT: signature from the definition (asset_archive.c)
void Battle_SelectComRoster(void);
void BattleScene_InitializeParticipantPresentation(BattleSide* side, unk_D_86002F30* model); // PORT: signature from the definition (fragments/battle/stage.c)
void Battle_ResetFaintBatches(void);
s32 BattleScene_DispatchLifecycle(s32 lifecycle_stage, BattleSide* session_teams); // PORT: signature from the definition (fragments/battle/move_animation.c)
s32 BattleThumbnail_DispatchOwnerCameraLifecycle(s32 state, CameraNode* side1_camera_node, CameraNode* side2_camera_node); // PORT: signature from the definition (fragments/battle/thumbnail.c)
s32 BattleScene_Dispatch(s32 arg0, CameraNode* arg1); // PORT: signature from the definition (fragments/battle/scene_update.c)

/**
 * Sets up the battle stage: fonts, icon framebuffers, the thumbnail images, the stage assets
 * and models, and runs the presentation, camera and participant setup for lifecycle stages 0
 * and 3.
 * @unverified Name from Stadium 1.
 */
s32 BattleScene_Init(StageContext* arg0) { // PORT: was s32* // FAKE: s32 return (value unused) fixes caller regalloc
    UNUSED s32 pad; // FAKE
    MemoryBlock* block;
    unk_D_86002F30* model;

    Battle_SetStageTintColor(0xFF, 0xFF, 0xFF); // #FFFFFF
    Battle_SetStageScale(1.0f);
    if (D_82198D10->mode == 4) {
        Font_Init(4, 0);
    } else {
        Font_Init(3, 0);
    }
    sBattleSides[0].modelLoadContext = PokeIcon_AllocFramebuffers(3);
    sBattleSides[1].modelLoadContext = PokeIcon_AllocFramebuffers(3);
    PokeIcon_OpenModelArchives();
    D_82198CFC = MainPool_Alloc(sizeof(GfxImage), 0); // PORT: was 0x10 (the N64 size)
    GfxImage_Initialize(D_82198CFC, 0, 2, 0x4C, 0x4C, (uintptr_t)arg0->renderTargets[0]->depth_p->img_p); // PORT: was ((s32**)((s32**)arg0)[6])[3][2], N64 strides
    sSide1PokemonThumbnail = GfxImage_Allocate(0, 2, 0x4C, 0x4C, 0);
    sSide2PokemonThumbnail = GfxImage_Allocate(0, 2, 0x4C, 0x4C, 0);
    GfxImage_AttachDepthBuffer(sSide1PokemonThumbnail, D_82198CFC);
    GfxImage_AttachDepthBuffer(sSide2PokemonThumbnail, D_82198CFC);
    sSide1PokemonThumbnailImage = sSide1PokemonThumbnail->img_p;
    sSide2PokemonThumbnailImage = sSide2PokemonThumbnail->img_p;
    Fragment_Load(((u32)((uintptr_t)fragment31_TEXT_START & 0x0FF00000) >> 0x14) - 0x10, fragment31_ROM_START, fragment31_relocs_ROM_END);
    Asset_LoadToSegment((u32)((uintptr_t)D_01000000 & 0x0F000000) >> 0x18, common_menu1_ui_ROM_START, common_menu1_ui_ROM_END, 0);
    Asset_LoadToSegment((u32)((uintptr_t)D_03000000 & 0x0F000000) >> 0x18, D_003F53F0, transfer_pak_error_ui_ROM_START, 0);
    switch (D_82198D1C) {
        case 0:
            Fragment_Load(((u32)((uintptr_t)D_8F300000 & 0x0FF00000) >> 0x14) - 0x10, D_00320820, D_00326700);
            break;
        case 1:
            Fragment_Load(((u32)((uintptr_t)D_8F900000 & 0x0FF00000) >> 0x14) - 0x10, D_003139C0, D_00317EF0);
            break;
        case 2:
            Fragment_Load(((u32)((uintptr_t)D_8FA00000 & 0x0FF00000) >> 0x14) - 0x10, D_00317EF0, D_0031C300);
            break;
        case 3:
            Fragment_Load(((u32)((uintptr_t)D_8FB00000 & 0x0FF00000) >> 0x14) - 0x10, D_0031C300, D_00320820);
            break;
    }
    model = Model_LoadByArchiveIndex(0x99);
    Battle_SelectComRoster();
    BattleScene_InitializeParticipantPresentation(&sBattleSides[0], model);
    BattleScene_InitializeParticipantPresentation(&sBattleSides[1], model);
    Battle_ResetFaintBatches();
    GeoNode_CreateCamera(NULL, &sStageCamera, 0, 0, 0x140, 0xF0);
    GeoNode_CreateCamera(NULL, &sSide1ThumbnailCamera, 0x1E, 0x50, 0x4C, 0x4C);
    GeoNode_CreateCamera(NULL, &sSide2ThumbnailCamera, 0xE2, 0x50, 0x4C, 0x4C);
    GeoCamera_SetPerspective(&sStageCamera, 30.0f, 192.0f, 24576.0f);
    ModelRenderer_InitDisplayRoots();
    BattleScene_DispatchLifecycle(0, sBattleSides);
    BattleThumbnail_DispatchOwnerCameraLifecycle(0, &sSide1ThumbnailCamera, &sSide2ThumbnailCamera);
    BattleScene_Dispatch(0, &sStageCamera);
    BattleAnim_DispatchPresentation(0, &sStageCamera);
    block = MainPool_AllocState(MainPool_GetAvailable(), 0);
    switch (D_82198D1C) {
        case 0:
            sStageRoot = GeoLayout_Process(block, D_82188DD0);
            break;
        case 1:
            sStageRoot = GeoLayout_Process(block, D_82188E90);
            break;
        case 2:
            sStageRoot = GeoLayout_Process(block, D_82188F50);
            break;
        case 3:
            sStageRoot = GeoLayout_Process(block, D_82189010);
            break;
    }
    sSide1ThumbnailRoot = GeoLayout_Process(block, D_821890D0);
    sSide2ThumbnailRoot = GeoLayout_Process(block, D_82189120);
    MainPool_FinalizeAllocation(block);
    BattleScene_DispatchLifecycle(3, sBattleSides);
    BattleThumbnail_DispatchOwnerCameraLifecycle(3, &sSide1ThumbnailCamera, &sSide2ThumbnailCamera);
    BattleScene_Dispatch(3, &sStageCamera);
    BattleAnim_DispatchPresentation(3, &sStageCamera);
    sNextFaintBatch = 1;
    sIsPaused = 0;
}

/**
 * Empty.
 * @unverified Name guessed from the code.
 */
void BattleStage_UnusedNopC(void) {
}

extern s32 D_82198D1C;
extern u8 D_82198D24;
void Audio_PlayMusicIfChanged(s32);
s32 Storage_GetDiskStatus(void);
void Audio_SetDiskReadyPolling(s32);
void Audio_WaitForIdle(s32);
/**
 * Stage entry: stores the session context, picks the battle kind (D_82198D1C) from the mode and
 * round, allocates the stage context, sets up the battle scene, starts the mode's music and runs
 * the stage loop.
 * @unverified Name guessed from the code.
 */
s32 BattleStage_Init(s32 unused, SessionContext *session)
{
  StageContext *stage_context;
  SessionContext *ctx;
  ctx = (D_82198D10 = session);
  sBattleSides = &ctx->battleSides[0]; // PORT: was ctx + 0x1034 (the N64 offset)
  sCompletionGate = -2;
  if (ctx->mode == 0)
  {
    D_82198D1C = 0;
  }
  else
    if (ctx->roundOrDemoId < 7)
  {
    D_82198D1C = 1;
  }
  else
    if (ctx->roundOrDemoId == 7)
  {
    D_82198D1C = 2;
  }
  else
    if (ctx->roundOrDemoId == 8)
  {
    D_82198D1C = 3;
  }
  MainPool_PushState('BATL');
  Gfx_InitDisplayListBuffers(0x20000, 0);
  stage_context = StageContext_Allocate(0, 1, 3, 1, 2, 1);
  BattleScene_Init(stage_context);
  switch (D_82198D10->mode)
  {
    case 3:
      Audio_PlayMusicIfChanged(1);
      if (Storage_GetDiskStatus() != 0)
    {
      D_82198D24 = 0;
      Audio_SetDiskReadyPolling(1);
    }
      break;

    case 4:
      Audio_PlayMusicIfChanged(8);
      break;

    case 6:
      Audio_PlayMusicIfChanged(11);
      break;

    default:
      Audio_PlayMusicIfChanged(50);
      break;

  }

  StageContext_Activate(stage_context);
  StageLoader_RunFrames(1);
  BgStage_WaitForCondition(Battle_FrameCallback, 0x20, 0x10);
  StageLoader_RunFrames(2);
  switch (D_82198D10->mode)
  {
    case 3:
      if (Storage_GetDiskStatus() != 0)
    {
      Audio_SetDiskReadyPolling(2);
    }
      Audio_WaitForIdle(1);
      break;

    case 4:
      StageLoader_RunFrames(30);
      break;

    case 5:
      StageLoader_RunFrames(15);
      Audio_WaitForIdle(1);
      break;

    case 6:
      StageLoader_RunFrames(30);
      Audio_WaitForIdle(1);
      break;

  }

  StageContext_Deactivate();
  Gfx_FreeDisplayListBuffers();
  MainPool_PopState('BATL');
  return 0;
}
