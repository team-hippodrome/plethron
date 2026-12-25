#include "pokemon.h"
/* Fixed-layout split; original translation-unit boundaries remain unconfirmed. */
#include "battle.h"

// Declared here instead of in a header: the callers of these disagree on their types.
M2C_UNK Particle_AnimateFramesForwardLooped(s8 *, M2C_UNK, M2C_UNK, M2C_UNK, s32, s32);
M2C_UNK Particle_AnimateFramesForwardLoopedThenAdvance(s8 *, M2C_UNK, M2C_UNK, M2C_UNK, s32, s32);
M2C_UNK Particle_ApproachPrimAlpha(s8 *, M2C_UNK, M2C_UNK);
M2C_UNK Particle_IncrementPhase(s8 *);
M2C_UNK Particle_SetParam0(s8 *, M2C_UNK);
s32 Particle_DecrementParam0ToZero(Particle* arg0); // PORT: signature from the definition (fragments/battle/particle.c)
void BattleAnim_RunDigHitDust(Particle* arg0);
void BattleAnim_RunDigHitRocks(Particle* arg0);
void BattleAnim_CallbackSharedAnimatedVerticalFade(Particle* arg0);

/**
 * Particle callback for an Acid Armor bubble: waits out its start delay, shows it, rises for 4 to
 * 7 frames, then keeps rising while playing frames 0 to 7 once and fading toward alpha 0x40, then
 * is marked inactive.
 * Seen in play (2026-11-12): in the per-move sweep (each of the 165 moves used once) it ran only
 * for Acid Armor.
 */
void BattleAnim_RunAcidArmorUseEffect2(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SetupAcidArmorUseEffect2(arg0);
            break;

        case 2:
            if (Particle_DecrementParam0ToZeroThenAdvance(arg0) != 0) {
                Particle_Param0_SetS16_0BCA8(arg0, ParticleMath_RandomRange(4) + 4);
                Particle_EnableRendering(arg0);
            }
            break;

        case 3:
            Particle_DecrementParam0ToZeroThenAdvance(arg0);
            Particle_RiseByStepMagnitude(arg0);
            break;

        case 4:
            Particle_AnimateFramesForwardLoopedThenAdvance(arg0, 0, 7, 1, 2, 0);
            Particle_PrimAlpha_Approach_0BC2C(arg0, 0x40, 4);
            Particle_RiseByStepMagnitude(arg0);
            break;

        case 5:
            Particle_MarkInactive(arg0);
            break;
    }
}


/**
 * Inits a particle of the shared vertical-fade family: a start delay of twice its spawn index,
 * recolored from its palette pair, then scale, random velocity, speed, alpha and animation speed
 * picked by its variant (0 to 12).
 * Seen in play (2026-11-13) (unattended Free Battle in which every Pokémon knows only Metronome, 40
 * turns): ran.
 * @unverified Name was previously used only by callers of this address; the definition was still func_.
 */
void BattleAnim_InitSharedVerticalFadeParticle(Particle* arg0) {
    Vec3s sp30;  /* scratch rotation vector used by the later cases */
    /* values the effect descriptor stored on the particle */
    s16 sp2E = Particle_SpawnIndex_GetS16_0C038(arg0);
    u16 sp2C = Particle_FieldCE_GetS32_0C040(arg0);

    /* common setup shared by every variant */
    Particle_ScratchB_SetS16_0BFEC(arg0, 2);
    Particle_Param0_SetS16_0BCA8(arg0, sp2E * 2);
    ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, Particle_GetByteParam1(arg0));

    /* sp2C selects which variant of the effect this particle belongs to (0..12) */
    switch (sp2C) {
        case 0:
            Particle_SetScaleScaled(arg0, 1.0f);
            Particle_SetRandomVelocityXYZ(arg0, 10, 10, 10);
            Particle_StepMagnitude_SetScaled_0AD8C(arg0, (ParticleMath_RandomRange(50) * 0.02f) + 0.5f);
            Particle_SetPrimAlpha(arg0, 0x64);
            Particle_ScratchA_SetS16_0BF4C(arg0, 4);
            break;

        case 1:
            Particle_SetScaleScaled(arg0, 1.0f);
            Particle_SetRandomVelocityXYZ(arg0, 10, 15, 60);
            Particle_StepMagnitude_SetScaled_0AD8C(arg0, (ParticleMath_RandomRange(50) * 0.04f) + 1.0f);
            Particle_SetPrimAlpha(arg0, 0x64);
            Particle_ScratchA_SetS16_0BF4C(arg0, 4);
            break;

        case 2:
            Particle_SetScaleScaled(arg0, 1.5f);
            Particle_SetRandomVelocityXYZ(arg0, 15, 20, 25);
            Particle_StepMagnitude_SetScaled_0AD8C(arg0, (ParticleMath_RandomRange(50) * 0.07f) + 4.0f);
            Particle_SetPrimAlpha(arg0, 0xA0);
            Particle_Param0_SetS16_0BCA8(arg0, sp2E);
            Particle_ScratchA_SetS16_0BF4C(arg0, 0xA);
            break;

        case 3:
            Particle_SetScaleScaled(arg0, 1.0f);
            Particle_SetRandomVelocityXYZ(arg0, 10, 0, 25);
            Particle_AddPositionOffsetAlongRotationY(arg0, 10.0f);
            Particle_PositionOffset_AddYScaled_08E90(arg0, 5.0f);
            Particle_StepMagnitude_SetScaled_0AD8C(arg0, (ParticleMath_RandomRange(10) * 0.05f) + 0.2f);
            Particle_SetPrimAlpha(arg0, 0xFF);
            Particle_ScratchA_SetS16_0BF4C(arg0, 2);
            Particle_ScratchB_SetS16_0BFEC(arg0, 2);
            break;

        case 8:
            /* Stadium 1 calls a separate helper here that also adjusts the offset
               for particular species.  The Zero code has only that helper's
               default path (no species adjustment) written out inline: the
               random offset, the XZ offset of 10.0 and the Y offset of 5.0. */
            Particle_SetScaleScaled(arg0, 1.2f);
            Particle_SetRandomVelocityXYZ(arg0, 10, 0, 35);
            Particle_AddPositionOffsetAlongRotationY(arg0, 10.0f);
            Particle_PositionOffset_AddYScaled_08E90(arg0, 5.0f);
            Particle_StepMagnitude_SetScaled_0AD8C(arg0, (ParticleMath_RandomRange(10) * 0.05f) + 0.2f);
            Particle_SetPrimAlpha(arg0, 0xFF);
            Particle_ScratchA_SetS16_0BF4C(arg0, 2);
            Particle_ScratchB_SetS16_0BFEC(arg0, 2);
            Particle_Param0_SetS16_0BCA8(arg0, sp2E);
            break;

        case 12:
            Particle_SetScaleScaled(arg0, 1.2f);
            Particle_SetRandomVelocityXYZ(arg0, 10, 0, 40);
            Particle_AddPositionOffsetAlongRotationY(arg0, 10.0f);
            Particle_PositionOffset_AddYScaled_08E90(arg0, 5.0f);
            Particle_StepMagnitude_SetScaled_0AD8C(arg0, (ParticleMath_RandomRange(10) * 0.05f) + 0.2f);
            Particle_SetPrimAlpha(arg0, 0xFF);
            Particle_ScratchA_SetS16_0BF4C(arg0, 2);
            Particle_ScratchB_SetS16_0BFEC(arg0, 2);
            Particle_Param0_SetS16_0BCA8(arg0, sp2E);
            break;

        case 4:
            Particle_SetScaleScaled(arg0, 0.5f);
            Particle_SetRandomVelocityXYZ(arg0, 10, 0, 20);
            Particle_StepMagnitude_SetScaled_0AD8C(arg0, (ParticleMath_RandomRange(10) * 0.05f) + 0.5f);
            Particle_SetPrimAlpha(arg0, 0xFF);
            Particle_ScratchA_SetS16_0BF4C(arg0, 2);
            Particle_ScratchB_SetS16_0BFEC(arg0, 2);
            break;

        case 5:
            Particle_SetScaleScaled(arg0, 1.0f);
            Particle_SetRandomVelocityXYZ(arg0, 0xF, 0xF, 0xF);
            Particle_StepMagnitude_SetScaled_0AD8C(arg0, (ParticleMath_RandomRange(50) * 0.02f) + 1.0f);
            Particle_SetPrimAlpha(arg0, 0x80);
            Particle_ScratchA_SetS16_0BF4C(arg0, 4);
            break;

        case 6:
            Particle_SetScaleScaled(arg0, 0.5f);
            Particle_SetRandomVelocityXYZ(arg0, 5, 5, 5);
            Particle_StepMagnitude_SetScaled_0AD8C(arg0, 0.5f);
            Particle_SetPrimAlpha(arg0, 0xC8);
            Particle_ScratchA_SetS16_0BF4C(arg0, 4);
            break;

        case 7:
            Particle_SetScaleScaled(arg0, 0.5f);
            Particle_SetRandomVelocityXYZ(arg0, 10, 0, 5);
            Particle_PositionOffset_AddYScaled_08E90(arg0, 10.0f);
            Particle_StepMagnitude_SetScaled_0AD8C(arg0, (ParticleMath_RandomRange(20) * 0.02f) + 0.5f);
            Particle_SetPrimAlpha(arg0, 0xC8);
            Particle_ScratchA_SetS16_0BF4C(arg0, 4);
            break;

        case 9:
            Particle_SetScaleScaled(arg0, 1.0f);
            Particle_SetRandomVelocityXYZ(arg0, 10, 0, 10);
            sp30.x = ParticleMath_RandomSigned(0x1800) - 0x4000;
            sp30.y = ParticleMath_RandomRange(0x10000);
            sp30.z = 0;
            Particle_Rotation_AddVecFromVec3s_0A4F0(arg0, sp30);
            Particle_StepMagnitude_SetScaled_0AD8C(arg0, (ParticleMath_RandomRange(20) * 0.15f) + 3.0f);
            Particle_SetMotionStepFromRotationXY(arg0);
            Particle_Param0_SetS16_0BCA8(arg0, sp2E);
            Particle_ScratchA_SetS16_0BF4C(arg0, 0xA);
            break;

        case 10:
            Particle_SetScaleScaled(arg0, 0.8f);
            Particle_SetRandomVelocityXYZ(arg0, 0xF, 0, 0xF);
            sp30.x = ParticleMath_RandomSigned(0x1000) - 0x4000;
            sp30.y = ParticleMath_RandomRange(0x10000);
            sp30.z = 0;
            Particle_Rotation_AddVecFromVec3s_0A4F0(arg0, sp30);
            Particle_StepMagnitude_SetScaled_0AD8C(arg0, (ParticleMath_RandomRange(20) * 0.15f) + 4.0f);
            Particle_SetMotionStepFromRotationXY(arg0);
            Particle_Param0_SetS16_0BCA8(arg0, 0);
            Particle_ScratchA_SetS16_0BF4C(arg0, 0xA);
            break;

        case 11:
            Particle_SetScaleScaled(arg0, 0.05f);
            Particle_SetRandomVelocityXYZ(arg0, 10, 0, 10);
            sp30.x = ParticleMath_RandomSigned(0x1000) - 0x4000;
            sp30.y = ParticleMath_RandomRange(0x10000);
            sp30.z = 0;
            Particle_Rotation_AddVecFromVec3s_0A4F0(arg0, sp30);
            Particle_StepMagnitude_SetScaled_0AD8C(arg0, (ParticleMath_RandomRange(20) * 0.3f) + 6.0f);
            Particle_SetMotionStepFromRotationXY(arg0);
            Particle_SetPrimAlpha(arg0, 0xFF);
            Particle_Param0_SetS16_0BCA8(arg0, sp2E);
            Particle_ScratchA_SetS16_0BF4C(arg0, 0xA);
            break;
    }

    /* the particle starts hidden and its lifecycle is advanced once */
    Particle_DisableRendering(arg0);
    Particle_AdvanceLifecycle(arg0);
}


/**
 * Particle callback: shared vertical-fade init, wait for the spawn step, the later stages,
 * then inactive.
 * @unverified Name guessed from the code.
 */
void BattleAnim_CallbackSharedAnimatedVerticalFade(Particle* particle) {
    s16 temp_v0;

    temp_v0 = particle->lifecycle;
    switch (temp_v0) {                              /* irregular */
    case 1:
        BattleAnim_InitSharedVerticalFadeParticle(particle);
        return;
    case 2:
        if (Particle_DecrementParam0ToZeroThenAdvance(particle) != 0) {
            Particle_EnableRendering(particle);
            return;
        }
        return;
    case 3:
        Particle_AnimateFramesForwardLoopedThenAdvance(particle, 0, 7, 1, (s32) particle->scratchB, 0);
        Particle_ApproachPrimAlpha(particle, 0x40, (u8)particle->scratchA /* PORT: low byte (0xAB on the big-endian N64) */);
        Particle_RiseByStepMagnitude(particle);
        return;
    case 4:
        Particle_MarkInactive(particle);
        break;
    }
}


/**
 * Moves a particle to the owner's mouth or front: 50 units forward and 30 up by default,
 * with per-species distances.
 * Seen in play (2026-11-13): ran in the 165-move battle sweep (1 of the moves).
 * Seen in play (2026-11-14) (Metronome bench, one movie per move, 1P Onix vs Pinsir on Splash, exec
 * breakpoint): ran only for Surf.
 * @unverified Name from Stadium 1.
 */
void BattleAnim_ApplySpeciesKeyedSpawnOffset(Particle* arg0) {
    f32 sp1C = 50.0f;
    f32 sp18 = 30.0f;

    switch (BattleAnim_GetOwnerSpecies(arg0->pokemon)) {
        case VENUSAUR:
            sp1C = 40.0f;
            break;

        case ONIX:
            sp1C = 25.0f;
            break;

        case EXEGGUTOR:
            sp1C = 35.0f;
            break;

        case CHANSEY:
            sp18 = 35.0f;
            break;

        case KANGASKHAN:
            sp1C = 40.0f;
            break;

        case GYARADOS:
            sp1C = 20.0f;
            break;

        case LAPRAS:
            sp1C = 30.0f;
            break;
    }

    Particle_AddPositionOffsetAlongRotationY(arg0, sp1C);
    Particle_PositionOffset_AddYScaled_08E90(arg0, sp18);
    Particle_MagnitudeStep_SetScaled_0ADA4(arg0, 0.4f);
}


/**
 * Particle callback for a water splash droplet: waits out its start delay, shows it with a
 * 20-frame timer, then plays frames 0 to 7, fades toward alpha 0x40 and moves outward until the
 * timer ends.
 * Moves: Surf (hit)
 * TODO: Human contributor add screenshot
 * Seen in play (2026-11-12): in the per-move sweep (each of the 165 moves used once) it ran only
 * for Surf.
 */
void BattleAnim_RunSplashOfWater(Particle* arg0) {
    s16 temp_v0;
    s16 temp_v0_2;

    temp_v0 = arg0->lifecycle;
    switch (temp_v0) {                              /* switch 1; irregular */
    case 1:                                         /* switch 1 */
        BattleAnim_InitSharedVerticalFadeParticle(arg0);
        BattleAnim_ApplySpeciesKeyedSpawnOffset(arg0);
        break;
    case 2:                                         /* switch 1 */
        if (Particle_DecrementParam0ToZeroThenAdvance(arg0) != 0) {
            Particle_EnableRendering(arg0);
            Particle_BeginPhase(arg0);
            Particle_SetParam0(arg0, 0x14);
        }
        break;
    case 3:                                         /* switch 1 */
        Particle_AnimateFramesForwardLooped(arg0, 0, 7, 1, 2, 0);
        Particle_ApproachPrimAlpha(arg0, 0x40, 2);
        Particle_AccelerateFall(arg0);
        Particle_StepBackwardAlongRotationY(arg0, 10.0f /* PORT: was 0x41200000 */); // 10.0f
        Particle_DecrementParam0ToZeroThenAdvance(arg0);
        break;
    case 4:                                         /* switch 1 */
        Particle_MarkInactive(arg0);
        break;
    }
    temp_v0_2 = arg0->phase;
    switch (temp_v0_2) {                            /* switch 2; irregular */
    case 1:                                         /* switch 2 */
        Particle_MagnitudeStep_Approach_0ADBC(arg0, 1.0f /* PORT: was 0x3F800000 */, 0.1f /* PORT: was 0x3DCCCCCD */); // 1.0f, 0.1f
        if (Particle_TickPhaseTimer(arg0, 4) != 0) {
            Particle_IncrementPhase(arg0);
            Particle_SetMagnitudeStepScaled(arg0, 0.2f /* PORT: was 0x3E4CCCCD */); // 0.2f
            return;
        }
        return;
    case 2:                                         /* switch 2 */
        Particle_MagnitudeStep_Approach_0ADBC(arg0, -0.5f /* PORT: was 0xBF000000 */, 0.2f /* PORT: was 0x3E4CCCCD */); // -0.5f, 0.2f
        break;
    }
}

/**
 * Particle callback for Dig's hit dust: waits out its start delay, plays frames 0 to 7 once and
 * fades toward alpha 0x40, then is marked inactive. While running it is pulled down by gravity.
 * Moves: Dig (hit)
 * TODO: Human contributor add screenshot
 * Seen in play (2026-11-12): in the per-move sweep (each of the 165 moves used once) it ran only
 * for Dig.
 */
void BattleAnim_RunDigHitDust(Particle* arg0) {
    s16 temp_v0;

    temp_v0 = arg0->lifecycle;
    switch (temp_v0) {                              /* irregular */
    case 1:
        BattleAnim_InitSharedVerticalFadeParticle(arg0);
        break;
    case 2:
        if (Particle_DecrementParam0ToZeroThenAdvance(arg0) != 0) {
            Particle_EnableRendering(arg0);
        }
        break;
    case 3:
        Particle_AnimateFramesForwardLoopedThenAdvance(arg0, 0, 7, 1, (s32) arg0->scratchB, 0);
        Particle_ApproachPrimAlpha(arg0, 0x40, (u8)arg0->scratchA /* PORT: low byte (0xAB on the big-endian N64) */);
        break;
    case 4:
        Particle_MarkInactive(arg0);
        break;
    }
    if (Particle_IsRunning(arg0) != 0) {
        Particle_MotionStep_DecrementXUntilAtMost_0B050(arg0, -2.0f /* PORT: was 0xC0000000 */, 0.3f /* PORT: was 0x3E99999A */); // -2.0f, 0.3f
        Particle_ApplyMotionStep(arg0);
    }
}

/**
 * Particle callback for Dig's hit rocks: waits out its start delay, then falls under strong
 * gravity and is marked inactive once below the ground.
 * Moves: Dig (hit)
 * TODO: Human contributor add screenshot
 * Seen in play (2026-11-12): in the per-move sweep (each of the 165 moves used once) it ran only
 * for Dig.
 */
void BattleAnim_RunDigHitRocks(Particle* arg0) {
    s16 temp_v0;

    temp_v0 = arg0->lifecycle;
    switch (temp_v0) {                              /* irregular */
    case 1:
        BattleAnim_InitSharedVerticalFadeParticle(arg0);
        break;
    case 2:
        if (Particle_DecrementParam0ToZeroThenAdvance(arg0) != 0) {
            Particle_EnableRendering(arg0);
        }
        break;
    case 3:
        if (arg0->worldPosition.y < 0.0f) {
            Particle_MarkInactive(arg0);
        }
        break;
    }
    if (Particle_IsRunning(arg0) != 0) {
        Particle_MotionStep_DecrementXUntilAtMost_0B050(arg0, -10.0f /* PORT: was 0xC1200000 */, 0.8f /* PORT: was 0x3F4CCCCD */); // -10.0f, 0.8f
        Particle_ApplyMotionStep(arg0);
    }
}

/**
 * Inits a Barrage puff: recolored from its palette pair, scale 0.5, a random direction, speed
 * 0.75, full alpha.
 * Seen in play (2026-11-12): in the per-move sweep (each of the 165 moves used once) it ran only
 * for Barrage.
 */
void BattleAnim_SetupBarrageUseEffect2(Particle* arg0) {
    UNUSED s32 pad; // FAKE: stack padding

    Particle_SpawnIndex_GetS16_0C038(arg0);
    Particle_FieldCD_GetU8_0C048(arg0);
    ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, Particle_GetByteParam1(arg0));
    Particle_SetScaleScaled(arg0, 0.5f);
    Particle_Rotation_AddVec_0A52C(arg0, ParticleMath_RandomRange(0x10000), ParticleMath_RandomRange(0x10000), 0);
    Particle_StepMagnitude_SetScaled_0AD8C(arg0, 0.75f);
    Particle_SetPrimAlpha(arg0, 0xFF);
    Particle_AdvanceLifecycle(arg0);
}

/**
 * Particle callback for a Barrage puff: plays frames 0 to 7 once while fading toward alpha 0x80
 * and moving along its rotation, then is marked inactive.
 * Seen in play (2026-11-12): in the per-move sweep (each of the 165 moves used once) it ran only
 * for Barrage.
 */
void BattleAnim_RunBarrageUseEffect2(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SetupBarrageUseEffect2(arg0);
            break;

        case 2:
            Particle_AnimateFramesForwardLoopedThenAdvance(arg0, 0, 7, 1, 2, 0);
            Particle_PrimAlpha_Approach_0BC2C(arg0, 0x80, 8);
            Particle_AddVelocityFromRotationTemplate1(arg0);
            break;

        case 3:
            Particle_MarkInactive(arg0);
            break;
    }
}

/**
 * Lifecycle init for a burst child: random direction around straight back, random speed,
 * palette color from the CF parameter.
 * Not reached in play (2026-11-13): did not run in the 165-move battle sweep (each move used once,
 * from the command menu to the end of its turn) or in a tour of the menus and a COM battle.
 * @unverified Name from Stadium 1.
 */
void BattleAnim_CallbackDesc50BurstChild_InitParticle(Particle* arg0) {
    Vec3s sp28;
    s16 sp26 = Particle_GetByteParam1(arg0);

    Particle_SpawnIndex_GetS16_0C038(arg0);
    sp28.x = ParticleMath_RandomSignedOffset(0x1000, -0x2000);
    sp28.y = ParticleMath_RandomSignedOffset(0x1000, 0x8000);
    sp28.z = 0;
    Particle_Rotation_AddVecFromVec3s_0A4F0(arg0, sp28);
    Particle_SetScaleScaled(arg0, 0.05f);
    Particle_SetScaleTarget(arg0, 0.25f);
    Particle_SetScaleStep(arg0, 0.02f);
    ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, sp26);
    Particle_Param0_SetS16_0BCA8(arg0, 8);
    Particle_StepMagnitude_SetScaled_0AD8C(arg0, (ParticleMath_RandomRange(8) * 0.25f) + 2.0f);
    Particle_SetMotionStepFromRotationXY(arg0);
    Particle_AdvanceLifecycle(arg0);
}

/**
 * Particle callback: init, loops frames 1-7 until the spawn step is done, then fades; falls
 * with speed -1.5 by 0.1 while running.
 * @unverified Name guessed from the code.
 */
void BattleAnim_CallbackDescriptor50BurstChild(Particle* particle) {
    s16 temp_v0;

    temp_v0 = particle->lifecycle;
    switch (temp_v0) {                              /* irregular */
    case 1:
        BattleAnim_CallbackDesc50BurstChild_InitParticle(particle);
        break;
    case 2:
        Particle_AnimateFramesForwardLoopedThenAdvance(particle, 1, 7, 1, 2, 0);
        if (Particle_DecrementParam0ToZero(particle) != 0) {
            Particle_ApproachPrimAlpha(particle, 0x64, 0x10);
        }
        break;
    case 3:
        Particle_MarkInactive(particle);
        break;
    }
    if (Particle_IsRunning(particle) != 0) {
        Particle_ApproachScaleTarget(particle);
        Particle_MotionStep_DecrementXUntilAtMost_0B050(particle, -1.5f /* PORT: was 0xBFC00000 */, 0.1f /* PORT: was 0x3DCCCCCD */); // -1.5f, 0.1f
        Particle_ApplyMotionStep(particle);
    }
}

/**
 * Lifecycle init for a burst emitter: one of several fixed positions by its A6 parameter,
 * with a 6-frame timer.
 * Not reached in play (2026-11-13): did not run in the 165-move battle sweep (each move used once,
 * from the command menu to the end of its turn) or in a tour of the menus and a COM battle.
 * @unverified Name from Stadium 1.
 */
void BattleAnim_CallbackDesc50BurstEmitter_InitParticle(Particle* arg0) {
    switch (arg0->param0) {
        case 0:
            Particle_SetPosition(arg0, 0.0f, -5.0f, -10.0f);
            break;

        case 1:
            Particle_SetPosition(arg0, 0.0f, 8.0f, 8.0f);
            break;

        case 2:
            Particle_SetPosition(arg0, 0.0f, 3.0f, 0.0f);
            break;

        case 3:
            Particle_SetPosition(arg0, 0.0f, -3.0f, 5.0f);
            break;
    }

    Particle_Param0_SetS16_0BCA8(arg0, 6);
    Particle_AdvanceLifecycle(arg0);
}

/**
 * Particle callback for a burst emitter: emits its burst children, then goes inactive.
 * No caller (2026-11-13): nothing in the built ROM jumps to it or holds its address (no jal or j,
 * no pointer word, no lui/addiu pair in any fragment), so play cannot reach it.
 * @unverified Name from Stadium 1.
 */
void BattleAnim_CallbackDescriptor50BurstEmitter(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_CallbackDesc50BurstEmitter_InitParticle(arg0);
            break;

        case 2:
            BattleAnim_EmitParticleBurst(arg0, BattleAnim_CallbackDescriptor50BurstChild, &gDefaultParticleDescriptor[0x50], 1);
            Particle_DecrementParam0ToZeroThenAdvance(arg0);
            break;

        case 3:
            Particle_MarkInactive(arg0);
            break;
    }
}

/**
 * Init hook for end effect 16: does nothing.
 * No caller (2026-11-13): nothing in the built ROM jumps to it or holds its address (no jal or j,
 * no pointer word, no lui/addiu pair in any fragment), so play cannot reach it.
 * @unverified Name from Stadium 1.
 */
void BattleAnim_EndEffect16_NoOpInit(void) {
}

/**
 * Like BattleAnim_CallbackDescriptor50BurstChild with the shared vertical-fade init and a fall step
 * of 0.2.
 * @unverified Name guessed from the code.
 */
void BattleAnim_CallbackVerticalFadeBurstChild(Particle* particle) {
    s16 temp_v0;

    temp_v0 = particle->lifecycle;
    switch (temp_v0) {                              /* irregular */
    case 1:
        BattleAnim_InitSharedVerticalFadeParticle(particle);
        break;
    case 2:
        Particle_AnimateFramesForwardLoopedThenAdvance(particle, 1, 7, 1, 2, 0);
        if (Particle_DecrementParam0ToZero(particle) != 0) {
            Particle_ApproachPrimAlpha(particle, 0x64, 0x10);
        }
        break;
    case 3:
        Particle_MarkInactive(particle);
        break;
    }
    if (Particle_IsRunning(particle) != 0) {
        Particle_ApproachScaleTarget(particle);
        Particle_MotionStep_DecrementXUntilAtMost_0B050(particle, -1.5f /* PORT: was 0xBFC00000 */, 0.2f /* PORT: was 0x3E4CCCCD */); // -1.5f, 0.2f
        Particle_ApplyMotionStep(particle);
    }
}

/**
 * Inits the Solar Beam glow: scale 0.2, 5 units up, recolored from its palette pair, alpha 0x40.
 * Seen in play (2026-11-12): in the per-move sweep (each of the 165 moves used once) it ran only
 * for Solar Beam.
 */
void BattleAnim_SetupSolarBeamUseEffect(Particle* arg0) {
    s16 sp26 = Particle_GetByteParam1(arg0);

    Particle_SetScaleScaled(arg0, 0.2f);
    Particle_PositionOffset_AddYScaled_08E90(arg0, 5.0f);
    ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, sp26);
    Particle_SetPrimAlpha(arg0, 0x40);
    Particle_AdvanceLifecycle(arg0);
}

/**
 * Particle callback for the Solar Beam glow: grows toward scale 8 and fades in to full alpha.
 * Seen in play (2026-11-12): in the per-move sweep (each of the 165 moves used once) it ran only
 * for Solar Beam.
 */
void BattleAnim_RunSolarBeamUseEffect(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SetupSolarBeamUseEffect(arg0);
            break;

        case 2:
            Particle_ApproachScale(arg0, 8.0f, 0.1f);
            Particle_PrimAlpha_Approach_0BC2C(arg0, 0xFF, 4);
            break;

        case 3:
            Particle_DisableAndDetach(arg0);
            break;
    }
}

/**
 * Inits an energy-charge spark: starts far out (speed 100) and pulls in by 3 per frame while
 * orbiting, recolored from its palette pair; each later spawn is smaller and fainter (alpha 0xFF
 * minus 16 per index); hidden for a start delay of its spawn index plus 1.
 * Seen in play (2026-11-12): in the per-move sweep (each of the 165 moves used once) it ran only
 * for Solar Beam, Mimic, Metronome, Sky Attack, Conversion.
 */
void BattleAnim_SetupQiChargeChild(Particle* arg0) {
    s16 sp26 = Particle_SpawnIndex_GetS16_0C038(arg0);
    s16 sp24 = Particle_GetByteParam1(arg0);

    Particle_StepMagnitude_SetScaled_0AD8C(arg0, 100.0f);
    Particle_MagnitudeStep_SetScaled_0ADA4(arg0, 3.0f);
    Particle_MotionTarget_SetYScaled_0A094(arg0, 2.0f);
    Particle_RotationStep_SetY_0A3D8(arg0, 0x400);
    ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, sp24);
    Particle_SetScaleScaled(arg0, 0.5f - (sp26 * D_FLT_82197850));
    Particle_SetPrimAlpha(arg0, (0xFF - (sp26 * 0x10)) & 0xFF);
    Particle_Param0_SetS16_0BCA8(arg0, sp26 + 1);
    Particle_DisableRendering(arg0);
    Particle_AdvanceLifecycle(arg0);
}

/**
 * Particle callback for an energy-charge spark: waits out its start delay, shows it for 24 frames,
 * shrinks it away, then detaches. While visible it spirals in toward the owner.
 * Moves: Conversion (use), Mimic (use), Recover (use), Sky Attack (use), Solar Beam (use)
 * TODO: Human contributor add screenshot
 * Seen in play (2026-11-12): in the per-move sweep (each of the 165 moves used once) it ran only
 * for Solar Beam, Mimic, Metronome, Sky Attack, Conversion.
 */
void BattleAnim_RunQiChargeChild(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SetupQiChargeChild(arg0);
            break;

        case 2:
            if (Particle_DecrementParam0ToZeroThenAdvance(arg0) != 0) {
                Particle_EnableRendering(arg0);
                Particle_Param0_SetS16_0BCA8(arg0, 24);
            }
            break;

        case 3:
            if ((Particle_DecrementParam0ToZero(arg0) != 0) && (Particle_ApproachScale(arg0, 0.0f, 0.05f) != 0)) {
                Particle_AdvanceLifecycle(arg0);
            }
            break;

        case 4:
            Particle_DisableAndDetach(arg0);
            break;
    }

    if (Particle_IsRenderingEnabled(arg0) != 0) {
        Particle_StepMagnitude_ApproachUsingMagnitudeStep(arg0, 0.0f);
        Particle_Rotation_AddYFromRotationStep_0A4C8(arg0);
        Particle_AddVelocityXZFromRotationYViaHelpers(arg0);
        Particle_ApproachMotionOffsetY(arg0, 0.0f);
        Particle_EnvB_Approach_0BBC0(arg0, 0xFF, 4);
        Particle_EnvG_Approach_0BBF0(arg0, 0xFF, 4);
    }
}

/**
 * Inits an energy-charge emitter: a random rotationY and height, then emits 5 charge sparks
 * (descriptor 0x44).
 * Seen in play (2026-11-12): in the per-move sweep (each of the 165 moves used once) it ran only
 * for Solar Beam, Mimic, Metronome, Sky Attack, Conversion.
 */
void BattleAnim_SetupQiCharge(Particle* arg0) {
    Particle_SpawnIndex_GetS16_0C038(arg0);
    Particle_Rotation_SetY_0A2B8(arg0, ParticleMath_RandomRange(0x10000));
    Particle_SetMotionOffsetYScaled(arg0, ParticleMath_RandomSignedOffsetBySign(0x28, 0x28));
    BattleAnim_EmitParticleBurst(arg0, BattleAnim_RunQiChargeChild, &gDefaultParticleDescriptor[0x44], 5);
    Particle_AdvanceLifecycle(arg0);
}

/**
 * Particle callback for the energy-charge emitter used by Solar Beam, Mimic and Conversion: emits
 * its sparks on the first frame, then detaches.
 * Seen in play (2026-11-13) in the 165-move sweep (each move used once by the 1P Pokémon): it ran
 * only for SolarBeam, Mimic, Sky Attack and Conversion.
 * Seen in play (2026-11-14) (Metronome bench, one movie per move, 1P Onix vs Pinsir on Splash, exec
 * breakpoint): ran only for Conversion, Mimic, Sky Attack, Solar Beam.
 * @unverified Name was previously used only by callers of this address; the definition was still func_.
 */
void BattleAnim_SolarbeamMimicBurstEmitter(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SetupQiCharge(arg0);
            break;

        case 2:
            Particle_DisableAndDetach(arg0);
            break;
    }
}

/**
 * Lifecycle init for a burst child: light cyan, scale growing with burst index, texture
 * frame 15.
 * Not reached in play (2026-11-13): did not run in the 165-move battle sweep (each move used once,
 * from the command menu to the end of its turn) or in a tour of the menus and a COM battle.
 * @unverified Name from Stadium 1.
 */
void BattleAnim_CallbackDesc26BurstChild_InitParticle(Particle* arg0) {
    s16 sp26 = Particle_SpawnIndex_GetS16_0C038(arg0);

    Particle_SetPrimColor(arg0, 0xDC, 0xFF, 0xFF); // #DCFFFF
    ParticleGfx_RecolorEnv(arg0, 0x33);
    arg0->scale = (sp26 * D_FLT_82197854) + 0.5f;
    Particle_StepMagnitude_SetScaled_0AD8C(arg0, 2.0f);
    Particle_SetPrimAlpha(arg0, (0xFF - (sp26 << 5)) & 0xFF);
    Particle_Param0_SetS16_0BCA8(arg0, sp26 + 1);
    Particle_SetTextureFrame(arg0, 0xF);
    Particle_DisableRendering(arg0);
    Particle_AdvanceLifecycle(arg0);
}
