/* Stadium Zero fragment012_17ED00. */
/* C ported from the Stadium 1 decomp: src/fragments/battle_engine/battle_engine_328F10.c, src/gallery.c. */

#include "battle.h"
#include "fragments/title_screen/title_screen.h"

typedef struct {
    /* 0x00 */ s16 unk_00;
    /* 0x02 */ s16 unk_02;
    /* 0x04 */ s16 unk_04;
    /* 0x06 */ s16 unk_06;

    /* 0x08 */ s16 unk_08;
    /* 0x0A */ s16 unk_0A;
    /* 0x0C */ s16 unk_0C;
    /* 0x0E */ s16 unk_0E;
} unk_D_800761B0;
typedef struct unk_func_8003013C_arg1 {
    /* 0x00 */ u8 pad00[0x1C];
    /* 0x1C */ s16 unk_1C;
    /* 0x1E */ s16 unk_1E;
} unk_func_8003013C_arg1;
typedef struct unk_func_80031660_sp24 {
    /* 0x00 */ u8 pad00[0x18];
    /* 0x18 */ s32 unk_18;
} unk_func_80031660_sp24;
s32 Gallery_ConfigurePhotoCamera();
s32 Gallery_SetScenePoseCamera();
s32 Gallery_SetCameraAngleOffsets();
s32 Gallery_SetCameraAngleOffsetsAlternate();
s32 Gallery_SetSceneModelNode();
s32 Gallery_SetSceneRenderState();
s32 Gallery_SetSceneGraphNode();
s32 func_800303C8();
void BattleAnim_StartEffect137RiseFadePair(void);
void ComAi_UnusedNopC(void);
typedef union unk_func_80026268_arg0_000_raw {
    struct {
        u8 unk_00;
        u8 unk_01;
        u16 unk_02;
    };
    f32 raw;
} unk_func_80026268_arg0_000_raw;
typedef struct unk_func_80026268_arg0_raw {
    /* 0x00 */ unk_func_80026268_arg0_000_raw unk_00;
    /* 0x04 */ u8 unk_04;
    /* 0x05 */ u8 unk_05;
    /* 0x06 */ s16 unk_06;
    /* 0x08 */ u8 unk_08;
    /* 0x09 */ u8 unk_09[4];
    /* 0x0D */ u8 pad0D;
    /* 0x0E */ u16 unk_0E;
    /* 0x10 */ u32 unk_10;
    /* 0x14 */ u16 unk_14;
    /* 0x16 */ u16 unk_16;
    /* 0x18 */ u16 unk_18;
    /* 0x1A */ u16 unk_1A;
    /* 0x1C */ u16 unk_1C;
    /* 0x1E */ u16 unk_1E;
    /* 0x20 */ u8 unk_20[4];
    /* 0x24 */ u8 unk_24;
    /* 0x25 */ u8 unk_25;
    /* 0x26 */ u16 unk_26;
    /* 0x28 */ u16 unk_28;
    /* 0x2A */ u16 unk_2A;
    /* 0x2C */ u16 unk_2C;
    /* 0x2E */ u16 unk_2E;
    /* 0x30 */ u8 unk_30[11];
    /* 0x3B */ u8 unk_3B[11];
    /* 0x46 */ u8 unk_46[11];
    /* 0x51 */ char unk51[0x1];
    /* 0x52 */ u8 unk_52;
    /* 0x53 */ u8 unk_53;
} unk_func_80026268_arg0_raw;
typedef struct unk_D_83403C60_raw {
    /* 0x00 */ unk_func_80026268_arg0_raw unk_00;
    /* 0x54 */ char unk54[0x18];
    /* 0x6C */ u8 unk_6C;
    /* 0x6D */ char unk6D[0x3];
    /* 0x70 */ unk_D_83407AC8 unk_70;
    /* 0x8A */ char unk8A[0x2];
} unk_D_83403C60_raw;

#include "m2c_macros.h"

void BattleAnim_InitStart139Desc42FallingScale(Particle* arg0);
void BattleAnim_InitStartEffect139Descriptor22SpinFade(Particle* arg0); // PORT: signature from the definition (fragments/battle/anim_start_effects.c)
void BattleAnim_InitExplosionOrbit(Particle* arg0);
void BattleAnim_InitExplosionBurst(Particle* arg0);
void BattleAnim_StartEffect138(void);
void BattleAnim_StartEffect140(void);
void BattleAnim_StartEffect122GlobalAndOwnerTintFade(void);

void BattleAnim_StartEffect137RiseFadePair(void);

/**
 * Lifecycle init for effect 135's rising particles: starts tiny and 2.5 units up, spreads
 * them evenly around Y by burst index with a random tilt, and colors them from the CF
 * parameter.
 * Not reached in play (2026-11-13): did not run in the 165-move battle sweep (each move used once,
 * from the command menu to the end of its turn) or in a tour of the menus and a COM battle.
 * @unverified Name from Stadium 1.
 */
void BattleAnim_InitStart135Desc1CRisingScale(Particle* arg0) {
    Vec3s sp28;
    s16 sp26 = Particle_GetByteParam1(arg0);
    s16 sp24 = Particle_SpawnIndex_GetS16_0C038(arg0);

    Particle_PositionOffset_SetYScaled_08CA0(arg0, 2.5f);
    Particle_SetScaleScaled(arg0, 0.065789476f);
    Particle_StepMagnitude_SetScaled_0AD8C(arg0, 0.0f);
    sp28.x = ParticleMath_RandomSigned(0x5000);
    sp28.y = sp24 * (0x10000 / arg0->param1);
    sp28.z = 0;
    Particle_Rotation_AddVecFromVec3s_0A4F0(arg0, sp28);
    ParticleGfx_RecolorPrim(arg0, sp26);
    Particle_DisableRendering(arg0);
    Particle_AdvanceLifecycle(arg0);
}

/**
 * Particle callback for effect 135's rising particles: waits a delay by burst index, grows
 * and spirals them upward, then fades them out.
 * Not reached in play (2026-11-13): did not run in the 165-move battle sweep (each move used once,
 * from the command menu to the end of its turn) or in a tour of the menus and a COM battle.
 * @unverified Name from Stadium 1.
 */
void BattleAnim_CallbackStart135Desc1CRisingScaleFade(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_InitStart135Desc1CRisingScale(arg0);
            break;

        case 2:
            if (Particle_TickDelayAndAdvanceLifecycle(arg0, Particle_SpawnIndex_GetS16_0C038(arg0)) != 0) {
                Particle_EnableRendering(arg0);
            }
            break;

        case 3:
            Particle_ApproachScale(arg0, 1.3157895f, 0.16447368f);
            Particle_DecrementParam0ToZeroThenAdvance(arg0);
            break;

        case 4:
            Particle_ApproachPrimAlphaThenAdvance(arg0, 0, 0x10);
            break;

        case 5:
            Particle_DisableAndDetach(arg0);
            break;
    }

    Particle_Rotation_AddY_0A594(arg0, 0x400);
    Particle_AddVelocityFromRotationTemplate1(arg0);
}

s16 Particle_GetByteParam1(Particle* arg0); // PORT: signature from the definition (fragments/battle/particle_fields.c)
void Particle_AdvanceLifecycle(Particle* arg0); // PORT: signature from the definition (fragments/battle/anim_owner_bones.c)
void Particle_SetScaleScaled(Particle* arg0, f32 arg1); // PORT: signature from the definition (fragments/battle/particle.c)
void ParticleGfx_RecolorPrimEnvFromPalettePair(Particle* arg0, u16 arg1); // PORT: signature from the definition (fragments/battle/particle_palette.c)
void BattleAnim_InitStartEffect135ExpandingFlash(Particle* arg0) // PORT: arg0 was s32
{
  u16 sp26;
  sp26 = Particle_GetByteParam1(arg0); // PORT: the argument was passed through a0
  Particle_SetScaleScaled(arg0, 0.65789473f /* PORT: was 0x3F286BCA */); // 0.657895f
  ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, sp26);
  if (!arg0)
  {
  }
  Particle_SetTextureFrame(arg0, 2);
  Particle_AdvanceLifecycle(arg0);
}

/**
 * Particle callback for effect 135's flash: grows it for 15 frames, holds, then fades it
 * out and detaches.
 * Not reached in play (2026-11-13): did not run in the 165-move battle sweep (each move used once,
 * from the command menu to the end of its turn) or in a tour of the menus and a COM battle.
 * @unverified Name from Stadium 1.
 */
void BattleAnim_CallbackStart135ExpandingFlashFade(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_InitStartEffect135ExpandingFlash(arg0);
            break;

        case 2:
            Particle_ApproachScale(arg0, 6.5789475f, 0.32894737f);
            Particle_TickDelayAndAdvanceLifecycle(arg0, 0xF);
            break;

        case 3:
            Particle_DecrementParam0ToZeroThenAdvance(arg0);
            break;

        case 4:
            Particle_ApproachPrimAlphaThenAdvance(arg0, 0, 0x20);
            break;

        case 5:
            Particle_DisableAndDetach(arg0);
            break;
    }
}

/**
 * Lifecycle init for effect 139's falling particles: tiny, randomly rotated, colored from
 * the CF parameter and delayed by burst index.
 * Not reached in play (2026-11-13): did not run in the 165-move battle sweep (each move used once,
 * from the command menu to the end of its turn) or in a tour of the menus and a COM battle.
 * @unverified Name from Stadium 1.
 */
void BattleAnim_InitStart139Desc42FallingScale(Particle* arg0) {
    s16 sp2E = Particle_GetByteParam1(arg0);
    s16 sp2C = Particle_SpawnIndex_GetS16_0C038(arg0);

    Particle_SetScaleScaled(arg0, 0.05f);
    Particle_SetRotation(arg0, ParticleMath_RandomRange(0x10000), ParticleMath_RandomRange(0x10000), 0);
    Particle_StepMagnitude_SetScaled_0AD8C(arg0, 1.2f);
    ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, sp2E);
    Particle_Param0_SetS16_0BCA8(arg0, sp2C * 1);
    Particle_DisableRendering(arg0);
    Particle_AdvanceLifecycle(arg0);
}

/**
 * Particle callback for effect 139's falling particles: after the delay, grows them, then
 * slows and drops them as they fade.
 * Not reached in play (2026-11-13): did not run in the 165-move battle sweep (each move used once,
 * from the command menu to the end of its turn) or in a tour of the menus and a COM battle.
 * @unverified Name from Stadium 1.
 */
void BattleAnim_CallbackStart139Desc42FallingScaleFade(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_InitStart139Desc42FallingScale(arg0);
            break;

        case 2:
            if (Particle_DecrementParam0ToZeroThenAdvance(arg0) != 0) {
                Particle_EnableRendering(arg0);
            }
            break;

        case 3:
            if (Particle_ApproachScale(arg0, 0.15f, 0.025f) != 0) {
                Particle_AdvanceLifecycle(arg0);
            }
            break;

        case 4:
            if (Particle_ApproachScale(arg0, 0.0f, 0.04f) != 0) {
                Particle_AdvanceLifecycle(arg0);
            }
            break;

        case 5:
            Particle_DisableAndDetach(arg0);
            break;
    }

    Particle_ApproachStepMagnitude(arg0, 0.2, 0.2f);
    Particle_AddVelocityFromRotationTemplate1(arg0);
    Particle_PositionOffset_AddYScaled_08E90(arg0, -1.0f);
}

/**
 * Lifecycle init for effect 139's spinning particle: randomly rotated, colored from the
 * CF parameter, at half alpha.
 * Not reached in play (2026-11-13): did not run in the 165-move battle sweep (each move used once,
 * from the command menu to the end of its turn) or in a tour of the menus and a COM battle.
 * @unverified Name from Stadium 1.
 */
void BattleAnim_InitStartEffect139Descriptor22SpinFade(Particle* arg0) {
    UNUSED s16 pad; // FAKE: stack padding
    s16 sp2C;

    Particle_SpawnIndex_GetS16_0C038(arg0);
    sp2C = Particle_GetByteParam1(arg0);
    Particle_SetScaleScaled(arg0, 0.175f);
    Particle_SetRotation(arg0, ParticleMath_RandomRange(0x10000), ParticleMath_RandomRange(0x10000), 0);
    ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, sp2C);
    Particle_SetPrimAlpha(arg0, 0x80);
    Particle_AdvanceLifecycle(arg0);
}

void Particle_DisableAndDetach(Particle* arg0);                      /* extern */
void Particle_AddVelocityFromRotationTemplate1(Particle* arg0); // PORT: signature from the definition (fragments/battle/particle.c)
s32 Particle_ApproachScale(Particle* arg0, f32 arg1, f32 arg2); // PORT: signature from the definition (fragments/battle/particle.c)
M2C_UNK Particle_ApproachPrimAlpha(s8 *, M2C_UNK, M2C_UNK);    /* extern */
s32 Particle_DecrementParam0ToZeroThenAdvance(Particle* arg0); // PORT: signature from the definition (fragments/battle/particle.c)
void BattleAnim_InitStartEffect139Descriptor22SpinFade(Particle* arg0); // PORT: signature from the definition (fragments/battle/anim_start_effects.c)

/**
 * Particle callback for start effect 137: initializes on lifecycle 1; on 2 grows, fades out by 8 a
 * frame and moves; detaches on 3.
 * @unverified Name guessed from the code.
 */
void BattleAnim_CallbackStartEffect137RiseFade(Particle* particle) {
    s16 temp_v0;

    temp_v0 = particle->lifecycle;
    switch (temp_v0) {                              /* irregular */
    case 1:
        BattleAnim_InitStartEffect139Descriptor22SpinFade(particle);
        return;
    case 2:
        Particle_ApproachScale(particle, 0.1f /* PORT: was 0x3DCCCCCD */, 0.01f /* PORT: was 0x3C23D70A */); // 0.1f, 0.01f
        Particle_ApproachPrimAlpha(particle, 0, 8);
        Particle_AddVelocityFromRotationTemplate1(particle);
        Particle_DecrementParam0ToZeroThenAdvance(particle);
        return;
    case 3:
        Particle_DisableAndDetach(particle);
        return;
    }
}

/**
 * Lifecycle init for effect 141: arranges the particles in a grid of rows of 8 by burst
 * index (row sets the tilt and delay, column the Y rotation), light cyan.
 * Not reached in play (2026-11-13): did not run in the 165-move battle sweep (each move used once,
 * from the command menu to the end of its turn) or in a tour of the menus and a COM battle.
 * @unverified Name from Stadium 1.
 */
void BattleAnim_InitStartEffect141Descriptor1CGridRise(Particle* arg0) {
    s16 sp2E;
    s16 sp2C;
    s16 temp_v0;
    Vec3s sp24;

    temp_v0 = Particle_SpawnIndex_GetS16_0C038(arg0);
    sp2E = temp_v0 / 8;
    sp2C = temp_v0 % 8;

    Particle_SetScaleScaled(arg0, 0.5f);
    sp24.x = 0x6000 - (sp2E * 0xC00);
    sp24.y = (sp2C << 0xC) + 0xB000;
    sp24.z = 0;
    Particle_Rotation_AddVecFromVec3s_0A4F0(arg0, sp24);
    Particle_SetPrimColor(arg0, 0xC8, 0xFF, 0xFF); // #C8FFFF
    Particle_SetPrimAlpha(arg0, 0xC8);
    Particle_Param0_SetS16_0BCA8(arg0, sp2E);
    Particle_DisableRendering(arg0);
    Particle_AdvanceLifecycle(arg0);
}

/**
 * Particle callback for effect 141: after the row delay, spins and grows each particle
 * for 10 frames, then fades it out.
 * Not reached in play (2026-11-13): did not run in the 165-move battle sweep (each move used once,
 * from the command menu to the end of its turn) or in a tour of the menus and a COM battle.
 * @unverified Name from Stadium 1.
 */
void BattleAnim_CallbackStart141Desc1CGridRiseFade(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_InitStartEffect141Descriptor1CGridRise(arg0);
            break;

        case 2:
            if (Particle_DecrementParam0ToZeroThenAdvance(arg0) != 0) {
                Particle_Param0_SetS16_0BCA8(arg0, 10);
                Particle_EnableRendering(arg0);
            }
            break;

        case 3:
            Particle_Rotation_AddY_0A594(arg0, 0x200);
            Particle_ApproachScale(arg0, 2.0f, 0.01f);
            Particle_DecrementParam0ToZeroThenAdvance(arg0);
            break;

        case 4:
            Particle_ApproachPrimAlphaThenAdvance(arg0, 0, 0x20);
            break;

        case 5:
            Particle_MarkInactive(arg0);
            break;
    }
}

/**
 * Init step for the Selfdestruct/Explosion orbit particles: random rotation, tiny scale, the
 * palette pair from arg CF, and a random lifetime, phase and spin speeds that depend on the
 * variant (arg CE). Delays the start by two frames per spawn index.
 * Seen in play (2026-11-13): ran in the 165-move battle sweep (2 of the moves).
 * @unverified Name guessed from the code.
 */
void BattleAnim_InitExplosionOrbit(Particle* arg0) {
    s16 sp36;
    s16 sp34;
    s16 sp32 = Particle_SpawnIndex_GetS16_0C038(arg0);
    s16 sp30 = Particle_GetByteParam1(arg0);
    s16 sp2E = Particle_FieldCE_GetS32_0C040(arg0);

    Particle_SetRotation(arg0, ParticleMath_RandomRange(0x10000), ParticleMath_RandomRange(0x10000), 0);
    Particle_SetScaleScaled(arg0, 0.01f);
    ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, sp30);

    switch (sp2E) {
        case 0:
            Particle_ScratchA_SetS16_0BF4C(arg0, ParticleMath_RandomRangeOffset(20, 20));
            Particle_ScratchB_SetS16_0BFEC(arg0, 0);
            sp36 = ParticleMath_RandomSignedOffsetBySign(0x200, 0x200);
            sp34 = ParticleMath_RandomSignedOffsetBySign(0x200, 0x200);
            Particle_Countdown_SetS16_0BE14(arg0, 8);
            break;

        case 1:
            Particle_ScratchA_SetS16_0BF4C(arg0, ParticleMath_RandomRangeOffset(40, 20));
            Particle_ScratchB_SetS16_0BFEC(arg0, 1);
            sp36 = ParticleMath_RandomSignedOffsetBySign(0x200, 0x200);
            sp34 = ParticleMath_RandomSignedOffsetBySign(0x200, 0x200);
            Particle_Countdown_SetS16_0BE14(arg0, 0x10);
            break;

        case 2:
            Particle_ScratchA_SetS16_0BF4C(arg0, ParticleMath_RandomRangeOffset(30, 20));
            Particle_ScratchB_SetS16_0BFEC(arg0, 2);
            sp36 = ParticleMath_RandomSignedOffsetBySign(0x200, 0x200);
            sp34 = ParticleMath_RandomSignedOffsetBySign(0x200, 0x200);
            Particle_Countdown_SetS16_0BE14(arg0, 0xA);
            break;

        case 3:
            Particle_ScratchA_SetS16_0BF4C(arg0, 0x1E - sp32);
            Particle_ScratchB_SetS16_0BFEC(arg0, 2);
            sp36 = ParticleMath_RandomSignedOffsetBySign(0x200, 0x200);
            sp34 = ParticleMath_RandomSignedOffsetBySign(0x200, 0x200);
            Particle_Countdown_SetS16_0BE14(arg0, 0xA);
            break;
    }

    Particle_RotationStep_SetX_0A3C4(arg0, sp36);
    Particle_RotationStep_SetY_0A3D8(arg0, sp34);
    Particle_Param0_SetS16_0BCA8(arg0, sp32 * 2);
    Particle_DisableRendering(arg0);
    Particle_AdvanceLifecycle(arg0);
}

void Particle_ApplyRotationStepX(Particle* arg0);
/**
 * Particle callback for the Selfdestruct/Explosion orbit: waits its delay, grows to 0.3,
 * holds, then swirls and fades before detaching. Rises by 10 each frame.
 * Seen in play (2026-11-13): ran in the 165-move battle sweep (2 of the moves).
 * @unverified Name guessed from the code.
 */
void BattleAnim_ExplosionOrbitSwirl(Particle* arg0) {
    Particle_FieldCE_GetS32_0C040(arg0);

    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_InitExplosionOrbit(arg0);
            break;

        case 2:
            if (Particle_DecrementParam0ToZeroThenAdvance(arg0) != 0) {
                Particle_EnableRendering(arg0);
                Particle_AdvancePhase(arg0);
            }
            break;

        case 3:
            if (Particle_ApproachScaleThenAdvance(arg0, 0.3f, 0.05f) != 0) {} // karodo
            break;

        case 4:
            if (Particle_TickDelayAndAdvanceLifecycle(arg0, arg0->countdown) != 0) {
                Particle_AdvancePhase(arg0);
            }
            break;

        case 5:
            Particle_ApproachScaleThenAdvance(arg0, 0.0f, 0.05f);
            break;

        case 6:
            Particle_MarkInactive(arg0);
            break;
    }

    if (Particle_IsRenderingEnabled(arg0) != 0) {
        switch (arg0->phase) {
            case 1:
                Particle_ApplyRotationStepX(arg0);
                Particle_SetPositionFromRotationTemplate1(arg0, arg0->scratchA);
                break;

            case 2:
                Particle_ApplyRotationStepX(arg0);
                Particle_ScratchA_Approach_0BF60(arg0, 0, arg0->scratchB);
                Particle_SetPositionFromRotationTemplate1(arg0, arg0->scratchA);
                break;
        }
    }

    Particle_PositionOffset_AddYScaled_08E90(arg0, 10.0f);
}

/**
 * Init step for the Selfdestruct/Explosion burst: scale 0.2, raised by 5, palette pair from
 * arg CF, alpha 64.
 * Seen in play (2026-11-13): ran in the 165-move battle sweep (2 of the moves).
 * @unverified Name guessed from the code.
 */
void BattleAnim_InitExplosionBurst(Particle* arg0) {
    s16 sp26 = Particle_GetByteParam1(arg0);

    Particle_SetScaleScaled(arg0, 0.2f);
    Particle_PositionOffset_AddYScaled_08E90(arg0, 5.0f);
    ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, sp26);
    Particle_SetPrimAlpha(arg0, 0x40);
    Particle_AdvanceLifecycle(arg0);
}

void Particle_AddMotionOffsetYScaled(Particle* arg0, f32 arg1); // PORT: signature from the definition (fragments/battle/particle.c)
/**
 * Particle callback for the Selfdestruct/Explosion burst: swells to scale 4 while fading in,
 * then shrinks and emits rings of six sparkle particles (descriptor 0x42) for several
 * frames before detaching.
 * Seen in play (2026-11-13): ran in the 165-move battle sweep (2 of the moves).
 * @unverified Name guessed from the code.
 */
void BattleAnim_ExplosionBurstEmitter(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_InitExplosionBurst(arg0);
            break;

        case 2:
            Particle_ApproachScale(arg0, 4.0f, 0.1f);
            Particle_PrimAlpha_Approach_0BC2C(arg0, 0xC8, 8);
            Particle_DecrementParam0ToZeroThenAdvance(arg0);
            break;

        case 3:
            Particle_ApproachScale(arg0, 0.25f, 0.5f);
            BattleAnim_EmitParticleBurstWithMetadata(arg0, BattleAnim_RunSparkleHit, &gBattleAnimParticleDescriptors[0x42], 6, 0x18, 7);
            if (Particle_TickDelayAndAdvanceLifecycle(arg0, 6) != 0) {
                Particle_AnchorMode_SetU8_0BF04(arg0, 9);
            }
            break;

        case 4:
            Particle_AddMotionOffsetYScaled(arg0, 15.0f);
            Particle_TickDelayAndAdvanceLifecycle(arg0, 10);
            BattleAnim_EmitParticleBurstWithMetadata(arg0, BattleAnim_RunSparkleHit, &gBattleAnimParticleDescriptors[0x42], 6, 0x18, 7);
            break;

        case 5:
            Particle_DisableAndDetach(arg0);
            break;
    }
}

BattleAnimEffectSlot* BattleAnim_CreateRepeatEffectSlotForCurrentOwner(s32 arg0, s32 arg1, s8 arg2, func_unk_D_8140E724 arg3, ParticleDescriptor* arg4, s16 arg5, s16 arg6, u8 arg7, u8 arg8, u8 arg9, u8 argA); // PORT: signature from the definition (fragments/battle/particle_pool.c)
extern M2C_UNK D_8218E698;
extern M2C_UNK D_8218E798;

/**
 * Queues BattleAnim_CallbackStartEffect137RiseFade and BattleAnim_CallbackStart139Desc42FallingScaleFade on the current owner, 30
 * repeats each.
 * @unverified Name guessed from the code.
 */
void BattleAnim_StartEffect137RiseFadePair(void) {
    BattleAnim_CreateRepeatEffectSlotForCurrentOwner(0, 1, 30, &BattleAnim_CallbackStartEffect137RiseFade, &D_8218E698, 0x10, 1, 0x1E, 0, 0x3B, 0);
    BattleAnim_CreateRepeatEffectSlotForCurrentOwner(0, 1, 30, &BattleAnim_CallbackStart139Desc42FallingScaleFade, &D_8218E798, 0x10, 2, 0x1E, 0, 0x3B, 0);
}

/**
 * Calls BattleAnim_StartEffect137RiseFadePair.
 * @unverified Name guessed from the code.
 */
void BattleAnim_StartEffect138(void) {
    BattleAnim_StartEffect137RiseFadePair();
}

extern M2C_UNK D_8218E668;

/**
 * Queues five sparkle hits, then after 16 frames a grid rise-fade and an alpha fade-in hold.
 * @unverified Name guessed from the code.
 */
void BattleAnim_StartEffect139SparkleGridRise(void) {
    BattleAnim_CreateRepeatEffectSlotForCurrentOwner(11, 1, 5, BattleAnim_RunSparkleHit, (ParticleDescriptor*)&D_8218E798, 0, 5, 0x1E, 0, 0x3B, 8);
    BattleAnim_SetSpawnDelay(0x10);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackStart141Desc1CGridRiseFade, (ParticleDescriptor*)&D_8218E668, 0, 0x40, 0x1E, 0, 8, 0);
    BattleAnim_SpawnDesc25AlphaFadeInHold(0, 2, 0x2C, 8, 0xFF);
}

/**
 * Calls BattleAnim_StartEffect139SparkleGridRise.
 * @unverified Name guessed from the code.
 */
void BattleAnim_StartEffect140(void) {
    BattleAnim_StartEffect139SparkleGridRise();
}

/**
 * Starts effect 135: a full-screen flash, white tint and invisibility on the owner, three
 * expanding flashes, rising particles, and a global tint fade at frame 50.
 * Not reached in play (2026-11-13): did not run in the 165-move battle sweep (each move used once,
 * from the command menu to the end of its turn) or in a tour of the menus and a COM battle.
 * @unverified Name from Stadium 1.
 */
void BattleAnim_Start135ExpandingFlashAndRisingScale(void) {
    UNUSED s32 pad; // FAKE: stack padding

    BattleAnim_SpawnDesc25AlphaHoldFadeOutFullAlpha(0, 0, 0x10, 8);
    BattleAnim_SpawnOwnerTintRampDetach(0, 0x8, 0xFF, 0xFF, 0xFF);
    BattleAnim_SpawnInvisibility(0, 0xFF, 0xFF, 0xFF);
    BattleAnim_SpawnOwnerTintRampDetach(20, 0x8, 0xFF, 0, 8);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackStart135ExpandingFlashFade, &gBattleAnimParticleDescriptors[0x21], 8, 1, 2, 0, 0x3C, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackStart135ExpandingFlashFade, &gBattleAnimParticleDescriptors[0x23], 8, 1, 2, 0, 0x3C, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackStart135ExpandingFlashFade, &gBattleAnimParticleDescriptors[0x17], 8, 1, 2, 0, 0x3C, 0);
    BattleAnim_CreateRepeatEffectSlotForCurrentOwner(0, 1, 4, BattleAnim_CallbackStart135Desc1CRisingScaleFade, &gBattleAnimParticleDescriptors[0x1C], 5, 0x10, 7, 0, 0x36, 0);
    BattleAnim_SpawnGlobalTintColorFadeDetach(50, 0x10, 0x8);
}

extern ParticleDescriptor gBattleAnimParticleDescriptors[86];
extern M2C_UNK D_8218E7A0;
extern M2C_UNK D_8218E748;
/**
 * Start effect 134: a global tint fade, swirls of orbiting particles from frames 0 to 30, an owner
 * tint ramp at frame 38, a burst emitter at frame 45, the owner turning invisible at frame 72 and
 * a last tint fade at frame 85.
 * Effect start init 132 (BattleAnim_RunEffectInitStart/End). Effect-id sweep, all 165 moves used:
 * it ran for exactly Explosion, Self Destruct.
 */
void BattleAnim_StartEffect134ModeOrbitAndMetadataBurst(void) {
    BattleAnim_SpawnGlobalTintColorFadeDetach(0, 8, 6);
    BattleAnim_CreateRepeatEffectSlotForCurrentOwner(0, 4, 5, BattleAnim_ExplosionOrbitSwirl, &D_8218E7A0, 0, 4, 9, 0, 0x3C, 1);
    BattleAnim_CreateRepeatEffectSlotForCurrentOwner(0, 4, 5, BattleAnim_ExplosionOrbitSwirl, &D_8218E7A0, 0, 4, 9, 0, 0x3C, 1);
    BattleAnim_CreateRepeatEffectSlotForCurrentOwner(24, 1, 4, BattleAnim_ExplosionOrbitSwirl, &D_8218E7A0, 0, 8, 9, 0, 0x3C, 2);
    BattleAnim_CreateRepeatEffectSlotForCurrentOwner(30, 1, 8, BattleAnim_ExplosionOrbitSwirl, &D_8218E7A0, 0, 8, 9, 0, 0x3C, 3);
    BattleAnim_CreateRepeatEffectSlotForCurrentOwner(30, 1, 8, BattleAnim_ExplosionOrbitSwirl, &D_8218E7A0, 0, 8, 9, 0, 0x3C, 3);
    BattleAnim_SpawnOwnerTintRampDetach(38, 0x8, 0, 0xFF, 4);
    BattleAnim_CreateEffectSlotForCurrentOwner(45, BattleAnim_ExplosionBurstEmitter, &D_8218E748, 0x1A, 1, 2, 0, 0x3C, 0);
    BattleAnim_SpawnInvisibility(72, 0x40, 0, 0xFF);
    BattleAnim_SpawnGlobalTintColorFadeDetach(85, 6, 0x8);
}

extern ParticleDescriptor gBattleAnimParticleDescriptors[86];
extern M2C_UNK D_8218E7A0;
extern M2C_UNK D_8218E748;
/**
 * Starts effect 143: a global tint, three waves of orbiting particles, a tint on the
 * owner, the burst emitter at frame 20, invisibility at frame 45 and a fade at frame 50.
 * Not reached in play (2026-11-13): did not run in the 165-move battle sweep (each move used once,
 * from the command menu to the end of its turn) or in a tour of the menus and a COM battle.
 * @unverified Name from Stadium 1.
 */
void BattleAnim_StartEffect143ModeOrbitAndMetadataBurst(void) {
    UNUSED s32 pad; // FAKE: stack padding

    BattleAnim_SpawnGlobalTintColorFadeDetach(0, 8, 6);
    BattleAnim_CreateRepeatEffectSlotForCurrentOwner(0, 1, 4, BattleAnim_ExplosionOrbitSwirl, &D_8218E7A0, 0, 8, 9, 0, 0x3C, 2);
    BattleAnim_CreateRepeatEffectSlotForCurrentOwner(6, 1, 8, BattleAnim_ExplosionOrbitSwirl, &D_8218E7A0, 0, 8, 9, 0, 0x3C, 3);
    BattleAnim_CreateRepeatEffectSlotForCurrentOwner(6, 1, 8, BattleAnim_ExplosionOrbitSwirl, &D_8218E7A0, 0, 8, 9, 0, 0x3C, 3);
    BattleAnim_SpawnOwnerTintRampDetach(14, 0x8, 0, 0xFF, 4);
    BattleAnim_CreateEffectSlotForCurrentOwner(20, BattleAnim_ExplosionBurstEmitter, &D_8218E748, 0x1A, 1, 2, 0, 0x3C, 0);
    BattleAnim_SpawnInvisibility(45, 0x40, 0, 0xFF);
    BattleAnim_SpawnGlobalTintColorFadeDetach(50, 6, 0x8);
}

extern ParticleDescriptor gBattleAnimParticleDescriptors[86];
/**
 * Starts effect 133: waves of orbiting particles, an owner tint, the burst emitter, a
 * white hue change and invisibility, then effect 135 from frame 80.
 * Not reached in play (2026-11-13): did not run in the 165-move battle sweep (each move used once,
 * from the command menu to the end of its turn) or in a tour of the menus and a COM battle.
 * @unverified Name from Stadium 1.
 */
void BattleAnim_Start133OrbitBurstThenStart135(void) {
    BattleAnim_SpawnGlobalTintColorFadeDetach(0, 8, 6);
    BattleAnim_CreateRepeatEffectSlotForCurrentOwner(0, 4, 5, BattleAnim_ExplosionOrbitSwirl, &D_8218E7A0, 0, 4, 9, 0, 0x3C, 1);
    BattleAnim_CreateRepeatEffectSlotForCurrentOwner(0, 4, 5, BattleAnim_ExplosionOrbitSwirl, &D_8218E7A0, 0, 4, 9, 0, 0x3C, 1);
    BattleAnim_CreateRepeatEffectSlotForCurrentOwner(24, 1, 4, BattleAnim_ExplosionOrbitSwirl, &D_8218E7A0, 0, 8, 9, 0, 0x3C, 2);
    BattleAnim_CreateRepeatEffectSlotForCurrentOwner(30, 1, 8, BattleAnim_ExplosionOrbitSwirl, &D_8218E7A0, 0, 8, 9, 0, 0x3C, 3);
    BattleAnim_CreateRepeatEffectSlotForCurrentOwner(30, 1, 8, BattleAnim_ExplosionOrbitSwirl, &D_8218E7A0, 0, 8, 9, 0, 0x3C, 3);
    BattleAnim_SpawnOwnerTintRampDetach(38, 0x8, 0, 0xFF, 8);
    BattleAnim_CreateEffectSlotForCurrentOwner(40, BattleAnim_ExplosionBurstEmitter, &D_8218E748, 0x18, 1, 2, 0, 0x3C, 0);
    BattleAnim_SpawnWhiteHueChange(60, 0, 0x40, 0x8, 0xFF);
    BattleAnim_SpawnInvisibility(0x40, 0xFF, 0, 0xFF);
    BattleAnim_SetSpawnDelay(80);
    BattleAnim_Start135ExpandingFlashAndRisingScale();
}

/**
 * Starts effect 122: a global tint fade, then a tint ramp on the owner at frame 20.
 * Not reached in play (2026-11-13): did not run in the 165-move battle sweep (each move used once,
 * from the command menu to the end of its turn) or in a tour of the menus and a COM battle.
 * @unverified Name from Stadium 1.
 */
void BattleAnim_StartEffect122GlobalAndOwnerTintFade(void) {
    BattleAnim_SpawnGlobalTintColorFadeDetach(0, 0xFF, 0);
    BattleAnim_SpawnOwnerTintRampDetach(20, 0, 0, 0xFF, 0x10);
}
