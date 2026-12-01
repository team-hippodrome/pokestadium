#include "battle_engine.h"
#include "src/model_animation.h"
#include "src/geo_render.h"
#include "src/gfx_buffer.h"
#include "src/matrix.h"
#include "src/math_util.h"
#include "pokemon.h"
#include "moves.h"

/*
This file covers these classes of moves:
    - moves with over lay effects
        - moves that summon a "wind" effect (Gust, whirlwind, razor win)
        - draining moves (absorb, leech life, mega drain)
        - spore and powder moves
        - moves that create a bite particle (vicegrip, clamp, bite)
        - confusion
        - psychic
        - blizzard
        - meditate
        - rage (actually uses mega drain effects)
        - night shade
        - focus energy
        - dream eater
        - psywave
    - moves that creat a "spear" particle (Horn Attack, Fury attack)
    - moves that create a drill particle (horn drill, drill peck)
    - moves that create "motion gust" (fly, quick attack, take down)
    - moves that create "eye" effects (leer, glare)
    - damage by poison
    - the Zs created by sleeping
    - the ?s created by confusion and amnesia
    - moves that create a "slime" effect (acid, toxic, lick)
    - moves that create full screen smoke (mist, haze)
    - rock throwing moves (strength, rock throw, rock slide)
    - screens (barrier, light screen, reflect)
    - moves that summon props (swords dance, egg bomb, kinesis, lick, lovely kiss)
This file covers this {non obvious effect} for:
    - moves that creat a circular hit effect (mega punch/kick, body slam, stomp)
    - being hit by recoil


As well as effects for these specific moves:
    - pay day
    - ice punch
    - thunder punch
    - sonic boom
    - water gun
    - hydro pump
    - Surf
    - hyper beam
    - leech seed
    - solar beam
    - thunder shock
    - thunderbolt
    - thunder wave
    - thunder
    - earthquake
    - fissure
    - dig
    - teleport
    - confuse ray
    - withdraw
    - defense curle
    - sharpen
    - self-destruct
    - Waterfall
    - barrage
    - sky attack
    - dizzy punch
    - explosion
    - sharpen
*/

static f32 D_84387B00[] = {
    0.0f, 1.0f,  1.0f,  1.3f, 0.8f, 0.9f, 1.3f,  0.8f,  1.0f,  0.9f,  0.6f, 1.2f,  1.2f, 0.6f,  0.9f, 1.5f, 0.8f,
    1.5f, 1.5f,  0.8f,  1.0f, 0.8f, 1.0f, 0.65f, 1.1f,  0.75f, 0.8f,  0.8f, 0.8f,  0.8f, 1.0f,  1.0f, 0.8f, 1.2f,
    1.0f, 0.8f,  1.25f, 1.0f, 1.5f, 0.8f, 1.0f,  1.0f,  0.8f,  0.8f,  1.2f, 1.35f, 0.9f, 1.2f,  1.2f, 1.1f, 0.7f,
    1.1f, 0.9f,  1.5f,  1.0f, 0.9f, 1.0f, 1.3f,  1.0f,  1.38f, 1.15f, 1.4f, 1.3f,  1.2f, 1.0f,  1.0f, 0.9f, 1.3f,
    1.2f, 0.8f,  0.9f,  1.0f, 0.9f, 1.3f, 1.35f, 1.35f, 1.4f,  1.35f, 1.3f, 1.35f, 1.4f, 1.2f,  1.2f, 1.5f, 1.0f,
    1.0f, 0.85f, 1.0f,  1.2f, 1.7f, 1.2f, 1.3f,  1.2f,  1.2f,  0.9f,  1.5f, 1.0f,  1.0f, 1.3f,  2.0f, 0.8f, 1.2f,
    1.2f, 1.2f,  0.8f,  1.2f, 0.8f, 0.8f, 1.2f,  0.8f,  1.2f,  1.25f, 1.4f, 0.9f,  1.2f, 1.25f, 0.9f, 1.2f, 0.7f,
    1.1f, 1.0f,  1.2f,  1.0f, 0.8f, 1.2f, 1.2f,  1.2f,  1.2f,  1.2f,  1.2f, 1.35f, 1.2f, 0.8f,  0.8f, 1.2f, 0.9f,
    1.0f, 1.2f,  1.0f,  1.2f, 1.0f, 1.1f, 1.5f,  1.55f, 1.5f,  1.6f,  1.6f, 1.75f, 1.6f, 1.5f,  1.6f, 1.0f,
};
static f32 D_84387D60[] = {
    0.0f,   0.0f,   -8.0f, 0.0f,   -5.0f,  0.0f,   -10.0f, 0.0f,   -10.0f, 0.0f,   0.0f,   0.0f,   0.0f,   0.0f,
    -35.0f, 0.0f,   0.0f,  0.0f,   0.0f,   0.0f,   -10.0f, 0.0f,   0.0f,   -10.0f, -10.0f, -10.0f, -5.0f,  0.0f,
    -10.0f, -10.0f, 0.0f,  -10.0f, 0.0f,   0.0f,   -10.0f, 0.0f,   0.0f,   0.0f,   -15.0f, 0.0f,   0.0f,   0.0f,
    0.0f,   0.0f,   0.0f,  -15.0f, 0.0f,   0.0f,   0.0f,   0.0f,   -10.0f, -17.0f, 0.0f,   -10.0f, 0.0f,   0.0f,
    0.0f,   -10.0f, -5.0f, -10.0f, -10.0f, 0.0f,   0.0f,   0.0f,   0.0f,   0.0f,   0.0f,   0.0f,   0.0f,   -10.0f,
    0.0f,   0.0f,   0.0f,  0.0f,   0.0f,   0.0f,   0.0f,   0.0f,   -5.0f,  0.0f,   -22.0f, 0.0f,   -25.0f, -20.0f,
    10.0f,  0.0f,   0.0f,  0.0f,   10.0f,  -15.0f, 0.0f,   -5.0f,  0.0f,   -10.0f, 0.0f,   -10.0f, 0.0f,   10.0f,
    0.0f,   0.0f,   0.0f,  0.0f,   -35.0f, -10.0f, 0.0f,   0.0f,   0.0f,   0.0f,   -5.0f,  0.0f,   0.0f,   5.0f,
    -10.0f, 0.0f,   0.0f,  -2.0f,  0.0f,   0.0f,   -10.0f, -10.0f, 0.0f,   0.0f,   0.0f,   0.0f,   0.0f,   0.0f,
    -15.0f, 0.0f,   0.0f,  0.0f,   0.0f,   0.0f,   0.0f,   0.0f,   15.0f,  -5.0f,  0.0f,   0.0f,   0.0f,   0.0f,
    0.0f,   0.0f,   0.0f,  0.0f,   0.0f,   -15.0f, 0.0f,   -10.0f, -25.0f, -20.0f, -20.0f, 0.0f,
};

void BattleAnim_SetupReflectiveCamera(void) {
    Mtx* sp3C = Gfx_AllocDisplayList(sizeof(Mtx) * 1);
    LookAt* sp38 = Gfx_AllocDisplayList(sizeof(LookAt) * 1);
    CameraNode* temp_v0 = BattleAnim_GetCameraContext();

    guLookAtReflect(sp3C, sp38, temp_v0->view.eyePosition.x, temp_v0->view.eyePosition.y, temp_v0->view.eyePosition.z,
                    temp_v0->view.targetPosition.x, temp_v0->view.targetPosition.y, temp_v0->view.targetPosition.z,
                    temp_v0->view.upDirection.x, temp_v0->view.upDirection.y, temp_v0->view.upDirection.z);
}

void BattleAnim_SelectParticleModelFrames(Particle* arg0, s32 arg1) {
    f32 sp2C = 1.0f;
    s16 sp2A;
    s16 sp28;
    s16 sp26;
    s16 sp24 = Particle_FieldCD_GetU8_0C048(arg0);

    switch (Particle_FieldCF_GetS16_0C058(arg0)) {
        case 30:
            sp2A = 0x23;
            sp28 = 0x24;
            BattleAnim_ApplySpeciesMotionOffset(arg0);
            break;

        case 0:
            sp2A = 0x66;
            sp28 = 0x67;
            sp2C = 0.5f;
            BattleAnim_ApplySpeciesYOffsetVariantA(arg0);
            break;

        case 1:
            sp2A = 0x68;
            sp28 = 0x69;
            sp2C = 0.5f;
            break;

        case 2:
            sp2A = 0x6A;
            sp28 = 0x6B;
            sp2C = 0.5f;
            BattleAnim_ApplySpeciesYOffsetVariantB(arg0);
            break;

        case 3:
            sp2A = 0x73;
            sp28 = 0x74;
            sp2C = BattleAnim_GetSpeciesScaleAndApplyYOffset(arg0);
            break;

        case 4:
            sp2A = 0x78;
            sp28 = 0x79;
            Particle_SetPrimColor(arg0, 0x50, 0x46, 0x3C);
            Particle_SetEnvColor(arg0, 0xFF, 0, 0);
            break;

        case 5:
            sp2A = 0x7B;
            sp28 = 0x7C;
            break;

        case 6:
            sp2A = 0x7D;
            sp28 = 0x7E;
            break;

        case 7:
            sp2A = 0x7F;
            sp28 = 0x80;
            break;

        case 8:
            sp2A = 0x81;
            sp28 = 0x82;
            sp2C = 5.0f;
            ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, 0x17);
            Particle_SetPrimAlpha(arg0, 0x64);
            break;

        case 42:
            sp2A = 0x81;
            sp28 = 0x82;
            Particle_Field38_AddXZFromField94YOffset180_08F38(arg0, 300.0f);
            sp2C = 5.0f;
            ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, 0xC);
            Particle_SetPrimAlpha(arg0, 0x64);
            break;

        case 43:
            sp2A = 0x81;
            sp28 = 0x82;
            sp2C = 5.0f;
            ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, 0xF);
            Particle_SetPrimAlpha(arg0, 0x32);
            break;

        case 9:
            sp2A = 0x83;
            sp28 = 0x84;
            Particle_SetFlags(arg0, 0x800);
            Particle_PositionOffset_AddYScaled(arg0, 5.0f);
            break;

        case 10:
            sp2A = 0x85;
            sp28 = 0x86;
            sp2C = 0.5f;
            break;

        case 11:
            sp2A = 0x88;
            sp28 = 0x89;
            sp2C = BattleAnim_GetSpeciesScaleAndOffset(arg0);
            break;

        case 12:
            sp2A = 0x8A;
            sp28 = 0x8B;
            break;

        case 13:
            sp2A = 0x9A;
            sp28 = 0x9B;
            sp2C = 1.5f;
            BattleAnim_ApplySpeciesYOffsetVariantC(arg0);

            switch (sp24) {
                case 1:
                    Particle_Rotation_AddY(arg0, 0x6000);
                    break;

                case 2:
                    Particle_Rotation_AddY(arg0, -0x4000);
                    break;
            }
            break;

        case 14:
            sp2A = 0x9C;
            sp2C = BattleAnim_GetSpeciesScaleAdjustSmall(arg0);
            Particle_SetPrimAlpha(arg0, 0);
            break;

        case 15:
            sp2A = 0x9C;
            sp2C = 1.5f;
            Particle_SetPrimAlpha(arg0, 0);
            break;

        case 16:
            sp2A = 0x9D;
            sp28 = 0x9E;

            switch (BattleAnim_GetOwnerSpecies(arg0->pokemon)) {
                case 0x5F:
                    Particle_Field38_AddXZFromField94YOffset180_08F38(arg0, 15.0f);
                    Particle_PositionOffset_SetYScaled(arg0, 15.0f);
                    break;

                case 0x82:
                    Particle_Field38_AddXZFromField94YOffset180_08F38(arg0, 15.0f);
                    break;
            }
            break;

        case 17:
            sp2A = 0xA3;
            sp28 = 0xA5;
            break;

        case 18:
            sp2A = 0xA3;
            sp28 = 0xA4;
            sp2C = 1.5f;
            break;

        case 19:
            sp2A = 0xA3;
            sp28 = 0xBB;
            sp2C = 1.5f;
            break;

        case 20:
            sp2A = 0xAA;
            sp28 = 0xAB;
            sp2C = 1.5f;
            break;

        case 21:
            sp2A = 0xAD;
            Particle_FieldAE_SetS16_0BF4C(arg0, 0xBE);
            Particle_SetPrimAlpha(arg0, 0);
            break;

        case 22:
            sp2A = 0x5C;
            sp28 = 0x5D;
            BattleAnim_ApplySpeciesXZOffsetVariantB(arg0);
            break;

        case 23:
            sp2A = 0xAE;
            Particle_SetPrimAlpha(arg0, 0);
            break;

        case 24:
            sp2A = 0xAE;
            Particle_SetPrimAlpha(arg0, 0);
            break;

        case 25:
            sp2A = 0xAF;
            sp28 = 0xB0;
            Particle_SetPrimColor(arg0, 0xFF, 0xFF, 0);
            Particle_SetEnvColor(arg0, 0xFF, 0, 0);
            Particle_PositionOffset_SetYScaled(arg0, 10.0f);
            break;

        case 26:
            sp2A = 0xB6;
            sp2C = BattleAnim_GetSpeciesScaleAdjustTiny(arg0);
            Particle_SetPrimAlpha(arg0, 0);
            break;

        case 27:
            sp2A = 0xB3;
            sp28 = 0xB4;
            Particle_SetPrimAlpha(arg0, 0x64);
            Particle_SetPrimColor(arg0, 0xFF, 0xFF, 0);
            Particle_SetEnvColor(arg0, 0xFF, 0, 0);
            sp2C = 0.8f;
            break;

        case 28:
            sp2A = 0xB3;
            sp28 = 0xB5;
            Particle_SetPrimAlpha(arg0, 0x64);
            Particle_SetPrimColor(arg0, 0xFF, 0xFF, 0);
            Particle_SetEnvColor(arg0, 0xFF, 0, 0);
            sp2C = 0.8f;
            break;

        case 29:
            sp2A = 0xBE;
            sp28 = 0xBF;
            break;

        case 31:
            sp2A = 0xC0;
            sp28 = 0xC1;
            ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, 0x17);
            Particle_SetPrimAlpha(arg0, 0x32);
            sp2C = 1.2f;
            break;

        case 32:
            sp2A = 0xB1;
            sp28 = 0xB2;
            ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, 0);
            Particle_SetPrimAlpha(arg0, 0);
            break;

        case 33:
            sp2A = 0xB7;
            break;

        case 34:
            sp2A = 0x2E;
            sp28 = 0x2F;
            Particle_Rotation_AddY(arg0, -0x4000);
            sp2C = 0.5f;
            break;

        case 35:
            sp2A = 0x3B;
            sp28 = 0x3C;
            break;

        case 36:
            sp2A = 0x3D;
            sp28 = 0x3E;

            switch (sp24) {
                case 0:
                    sp26 = 0x6000;
                    break;

                case 1:
                    sp26 = 0x4000;
                    break;

                case 2:
                    sp26 = 0x2000;
                    break;
            }
            Particle_Rotation_AddY(arg0, sp26);
            break;

        case 37:
            sp2A = 0x40;
            sp28 = 0x41;
            break;

        case 38:
            sp2A = 0x4B;
            sp28 = 0x4C;
            break;

        case 39:
            sp2A = 0x4D;
            sp28 = 0x4E;
            BattleAnim_ApplySpeciesXZOffsetVariantA(arg0);
            Particle_SetPrimColor(arg0, 0xFF, 0xFF, 0xFF);
            Particle_SetEnvColor(arg0, 0x37, 0xFF, 0xFF);
            break;

        case 40:
            sp2A = 0x57;
            sp28 = 0x58;
            break;

        case 41:
            sp2A = 0x5A;
            sp28 = 0x5B;
            sp2C = BattleAnim_GetSpeciesScaleAdjust(arg0);
            break;
    }

    arg0->displayObject = BattleAnim_AllocOwnerDisplayContext(arg0);
    if (arg0->displayObject != NULL) {
        switch (arg1) {
            case 0:
                BattleAnim_InitModelWithAnim(arg0->displayObject, sp2A, sp28);
                break;

            case 1:
                BattleAnim_InitModel(arg0->displayObject, sp2A);
                BattleAnim_BindModelAnimReversed(arg0->displayObject, sp28);
                break;

            case 2:
                BattleAnim_InitModel(arg0->displayObject, sp2A);
                break;
        }
        Particle_Scale_SetScaled(arg0, sp2C);
        Particle_AdvanceLifecycle(arg0);
    } else {
        Particle_DisableAndDetach(arg0);
    }
}

void BattleAnim_CallbackInitModelAnimWait(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SelectParticleModelFrames(arg0, 0);
            break;

        case 2:
            if (ModelAnim_IsFinished(arg0->displayObject) != 0) {
                Particle_MarkInactive(arg0);
            }
            break;
    }
}

/*
    Moves: Barrier (use), Defense Curl (use), Dig (use/hit), Earthquake (hit), Fissure (hit), Light Screen
    (use), Pay Day (hit), Reflect (use), Sharpen (use), Withdraw (use)
    TODO: Human contributor add screenshot
*/
void BattleAnim_InitializeParticleModel(Particle* arg0) {
    if (arg0->lifecycle == 1) {
        BattleAnim_SelectParticleModelFrames(arg0, 0);
    }
}

/*
    Used for the Eyes in Leer and Glare.
    It is reused for additional flair in Sky Attack (hands an X shape on the bird)
*/
void BattleAnim_RunScaryEyes(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SelectParticleModelFrames(arg0, 0);
            break;

        case 2:
            Particle_PrimAlpha_ApproachAndStepState_0BC5C(arg0, arg0->unk_A6, Particle_FieldCE_GetS32_0C040(arg0));
            break;
    }
}

void BattleAnim_RunDreamEaterUseEffect(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SelectParticleModelFrames(arg0, 1);
            break;

        case 2:
            if (BattleAnim_IsModelAnimComplete(arg0->displayObject) != 0) {
                Particle_AdvanceLifecycle(arg0);
            }
            break;

        case 3:
            Particle_DisableAndDetach(arg0);
            break;
    }
}

void BattleAnim_CallbackInitModelAnimMode2(Particle* arg0) {
    if (arg0->lifecycle == 1) {
        BattleAnim_SelectParticleModelFrames(arg0, 2);
    }
}

/*
    Moves: Absorb (use), Bide (use), Confusion (use), Focus Energy (use), Leech Life (use), Mega Drain (use),
    Psychic (use), Rage (use), Solar Beam (use), Waterfall (use/hit)
    TODO: Human contributor add screenshot
*/
void BattleAnim_RunFillScreenOverlay(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SelectParticleModelFrames(arg0, 2);
            break;

        case 2:
            Particle_PrimAlpha_ApproachAndStepState_0BC5C(arg0, arg0->unk_A6, Particle_FieldCE_GetS32_0C040(arg0));
            break;
    }
}

Gfx* BattleAnim_BuildAnimatedTileDisplayList(Gfx* arg0, u8* arg1, s16 arg2, s16 arg3, s16 arg4, s16 arg5, s16 arg6,
                                             s16 arg7, s16 arg8, s16 arg9, s16 argA, s16 argB) {
    gDPLoadTextureTile_4b(arg0++, arg1, G_IM_FMT_I, arg2, 0, 0, 0, arg2 - 1, arg2 - 1, 0, G_TX_NOMIRROR | G_TX_WRAP,
                          G_TX_NOMIRROR | G_TX_WRAP, arg3, arg3, arg6, arg7);

    ParticleGfx_SetAnimatedTileSizeOnList(arg0++, arg4, arg5, arg2, arg2);

    gDPLoadMultiTile_4b(arg0++, arg1, 0x0100, 1, G_IM_FMT_I, arg2, 0, 0, 0, arg2 - 1, arg2 - 1, 0,
                        G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, arg3, arg3, argA, argB);

    ParticleGfx_SetAnimatedAuxTileSizeOnList(arg0++, arg8, arg9, arg2, arg2);
    return arg0;
}

Gfx* BattleAnim_BuildAnimatedTileDisplayListFromStruct(Gfx* arg0, arg1_func_8434E21C* arg1, s16 arg2, s16 arg3,
                                                       s16 arg4, s16 arg5, s16 arg6, s16 arg7, s16 arg8, s16 arg9,
                                                       s16 argA, s16 argB) {
    gDPLoadTextureTile_4b(arg0++, arg1->unk_00, G_IM_FMT_I, arg2, arg2, 0, 0, arg2 - 1, arg2 - 1, 0,
                          G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, arg3, arg3, arg6, arg7);

    ParticleGfx_SetAnimatedTileSizeOnList(arg0++, arg4, arg5, arg2, arg2);

    gDPLoadMultiTile_4b(arg0++, arg1->unk_04, 0x0100, 1, G_IM_FMT_I, arg2, arg2, 0, 0, arg2 - 1, arg2 - 1, 0,
                        G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, arg3, arg3, argA, argB);
    ParticleGfx_SetAnimatedAuxTileSizeOnList(arg0++, arg8, arg9, arg2, arg2);
    return arg0;
}

void Gfx_SetParticlePrimEnvColors(Gfx* arg0) {
    Particle* temp_v0 = BattleAnim_GetOwnerContextParticle(D_8006F09C);

    gDPPipeSync(arg0++);

    gDPSetPrimColor(arg0++, 0, 0, temp_v0->primRed, temp_v0->primGreen, temp_v0->primBlue, temp_v0->primAlpha);
    gDPSetEnvColor(arg0++, temp_v0->envRed, temp_v0->envGreen, temp_v0->envBlue, 255);

    gSPEndDisplayList(arg0++);
}

void ParticleEffect_AllocateGfxIfNeeded(s32 arg0, unk_func_80011B94* arg1) {
    if (arg0 == 2) {
        arg1->gfx = Gfx_AllocDisplayList(sizeof(Gfx) * 30);
        Gfx_SetParticlePrimEnvColors(arg1->gfx);
    }
}

void Gfx_DrawParticleTextureWithParams(Gfx* arg0, arg1_func_8434E21C* arg1, UNUSED u16 arg2) {
    s16 mask = 5;
    Particle* sp40;
    s16 var_a2;
    s16 sp3C;
    s16 sp3A;
    s16 sp38;
    s16 sp36;
    s16 w = 32;
    s16 h = 32;
    s16 sp30;
    s16 sp2E;
    s16 sp2C;
    s16 sp2A;
    s32 temp_v0_2;

    sp40 = BattleAnim_GetOwnerContextParticle(D_8006F09C);
    temp_v0_2 = Particle_FieldCE_GetS32_0C040(sp40);
    var_a2 = 0x80;

    switch (temp_v0_2) {
        case 0:
            var_a2 = 0x96;
            sp3C = 2;
            sp3A = 0;
            sp38 = -2;
            sp36 = 0;
            sp30 = 0xC;
            sp2E = 0;
            sp2C = 0xF;
            sp2A = 0;
            break;

        case 1:
            var_a2 = 0xFF;
            sp3C = 0;
            sp3A = 0;
            sp38 = 0xF;
            sp36 = 0;
            sp30 = 0xF;
            sp2E = 0;
            sp2C = 0xE;
            sp2A = 0xD;
            break;

        case 2:
            var_a2 = 0xFF;
            sp3C = 0;
            sp3A = 0;
            sp38 = 1;
            sp36 = 0;
            sp30 = 1;
            sp2E = 1;
            sp2C = 7;
            sp2A = 1;
            break;
    }

    gDPPipeSync(arg0++);
    gDPSetPrimColor(arg0++, 0, var_a2, sp40->primRed, sp40->primGreen, sp40->primBlue, sp40->primAlpha);
    gDPSetEnvColor(arg0++, sp40->envRed, sp40->envGreen, sp40->envBlue, 255);

    gDPLoadTextureTile_4b(arg0++, arg1->unk_00, G_IM_FMT_I, w, h, 0, 0, w - 1, h - 1, 0, G_TX_NOMIRROR | G_TX_WRAP,
                          G_TX_NOMIRROR | G_TX_WRAP, mask, mask, sp30, sp2E);

    ParticleGfx_SetAnimatedTileSizeOnList(arg0++, sp3C, sp3A, w, h);

    gDPLoadMultiTile_4b(arg0++, arg1->unk_04, 0x0100, 1, G_IM_FMT_I, w, h, 0, 0, w - 1, h - 1, 0,
                        G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, mask, mask, sp2C, sp2A);

    ParticleGfx_SetAnimatedAuxTileSizeOnList(arg0++, sp38, sp36, w, h);

    gSPEndDisplayList(arg0++);
}

void ParticleEffect_AllocateGfxAndDraw(s32 arg0, unk_func_80011B94* arg1) {
    if (arg0 == 2) {
        arg1->gfx = Gfx_AllocDisplayList(sizeof(Gfx) * 30);
        Gfx_DrawParticleTextureWithParams(arg1->gfx, (arg1_func_8434E21C*)arg1->node.callbackArg, D_8006F084);
    }
}

void BattleAnim_SetupThunderWaveHitEffect(Particle* arg0) {
    Particle_Scale_SetScaled(arg0, 3.0f);
    Particle_PositionOffset_AddYScaled(arg0, 10.0f);
    Particle_PositionOffset_AddXZFromRotationY(arg0, 15.0f);
    Particle_StepMagnitude_SetScaled(arg0, -5.0f);
    ParticleGfx_RecolorPrim(arg0, 0xA);
    ParticleGfx_RecolorEnv(arg0, 0x19);
    Particle_SetPrimAlpha(arg0, 0x96);
    Particle_AdvanceLifecycle(arg0);
}

void BattleAnim_RunThunderWaveHitEffect(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SetupThunderWaveHitEffect(arg0);
            break;

        case 2:
            Particle_FieldA6_DecrementToZeroStep1AndStepState_0BDD0(arg0);
            break;

        case 3:
            Particle_PrimAlpha_ApproachAndStepState_0BC5C(arg0, 0, 0x20);
            break;

        case 4:
            Particle_DisableAndDetach(arg0);
            break;
    }

    Particle_Scale_Approach(arg0, 0.0f, 0.1f);
    Particle_AddVelocityXZFromRotationYViaImpulse(arg0);
}

void BattleAnim_ApplyThunderWaveUseSpeciesOffset(Particle* arg0) {
    f32 sp1C = 0.0f;
    f32 sp18 = 0.0f;

    switch (BattleAnim_GetOwnerSpecies(arg0->pokemon)) {
        case 0x2D:
            sp1C = 15.0f;
            break;

        case 0x36:
            sp18 = 10.0f;
            break;

        case 0x3B:
            sp1C = 10.0f;
            sp18 = 10.0f;
            break;

        case 0x4D:
            sp1C = 10.0f;
            break;

        case 0x4F:
            sp1C = 10.0f;
            sp18 = -10.0f;
            break;

        case 0x59:
            sp1C = 20.0f;
            sp18 = -10.0f;
            break;

        case 0x60:
            sp1C = 15.0f;
            break;

        case 0x66:
            sp1C = 10.0f;
            break;

        case 0x67:
            sp1C = 15.0f;
            break;

        case 0x6C:
            sp1C = 15.0f;
            break;

        case 0x6F:
            sp1C = 15.0f;
            break;

        case 0x73:
            sp1C = 15.0f;
            break;

        case 0x7A:
            sp1C = 15.0f;
            break;

        case 0x7D:
            sp1C = 15.0f;
            break;

        case 0x7F:
            sp18 = 15.0f;
            break;

        case 0x82:
            sp1C = 15.0f;
            sp18 = 5.0f;
            break;

        case 0x94:
            sp1C = 15.0f;
            break;
    }
    Particle_PositionOffset_AddXZFromRotationY(arg0, sp1C);
    Particle_PositionOffset_AddYScaled(arg0, sp18);
}

void BattleAnim_SetupThunderWaveUseEffect(Particle* arg0) {
    Vec3f sp34;
    UNUSED s32 pad[2];
    s16 sp2A = Particle_FieldCD_GetU8_0C048(arg0);

    Particle_Scale_SetScaled(arg0, 0.05f);

    switch (sp2A) {
        case 0:
            sp34.x = 0;
            sp34.y = -5.0f;
            sp34.z = 0.0f;
            break;

        case 1:
            sp34.x = 0;
            sp34.y = 5.0f;
            sp34.z = 10.0f;
            break;

        case 2:
            sp34.x = 0;
            sp34.y = 5.0f;
            sp34.z = -10.0f;
            break;
    }

    Particle_PositionOffset_AddVecScaledFromVec3f(arg0, sp34);
    Particle_PositionOffset_AddYScaled(arg0, 10.0f);
    BattleAnim_ApplyThunderWaveUseSpeciesOffset(arg0);
    Particle_StepMagnitude_SetScaled(arg0, 0.0f);
    ParticleGfx_RecolorPrim(arg0, 0xA);
    ParticleGfx_RecolorEnv(arg0, 0x19);
    Particle_SetPrimAlpha(arg0, 0x96);
    Particle_AdvanceLifecycle(arg0);
}

void BattleAnim_RunThunderWaveUseEffect(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SetupThunderWaveUseEffect(arg0);
            break;

        case 2:
            Particle_FieldA6_DecrementToZeroStep1AndStepState_0BDD0(arg0);
            break;

        case 3:
            Particle_PrimAlpha_ApproachAndStepState_0BC5C(arg0, 0, 0x10);
            break;

        case 4:
            Particle_DisableAndDetach(arg0);
            break;
    }

    Particle_Scale_Approach(arg0, 10.0f, 0.05f);
    Particle_AddVelocityXZFromRotationYViaImpulse(arg0);
}

void BattleAnim_InitializeThunderWaveUse(void) {
    BattleAnim_SpawnCategory17MarkerSlot(0x55, 1);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0, 8, 0xC, BattleAnim_RunThunderWaveUseEffect,
                                                        &gBattleAnimParticleDescriptors[0x24], 0xA, 1, 4, 0, 0, 0);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0, 8, 0xC, BattleAnim_RunThunderWaveUseEffect,
                                                        &gBattleAnimParticleDescriptors[0x24], 0xA, 1, 4, 1, 0, 0);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0, 8, 0xC, BattleAnim_RunThunderWaveUseEffect,
                                                        &gBattleAnimParticleDescriptors[0x24], 0xA, 1, 4, 2, 0, 0);
}

void BattleAnim_InitializeThunderWaveHit(void) {
    BattleAnim_SpawnGlobalTintColorFadeDetach(0x30, 0x20, 0xA);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0, 0xC, 0xA, BattleAnim_RunThunderWaveHitEffect,
                                                        &gBattleAnimParticleDescriptors[0x24], 0x14, 1, 4,
                                                        gBattleAnimCurrentAnchor, 0, 0);
}

void BattleAnim_ApplyEffect1SpeciesMotion(Particle* arg0) {
    f32 sp24 = 0.0f;
    f32 sp20 = 0.0f;
    f32 sp1C = 0.12f;

    switch (BattleAnim_GetOwnerSpecies(arg0->pokemon)) {
        case 0x4:
            sp24 = 5.0f;
            break;
        case 0xF:
            sp24 = 5.0f;
            break;
        case 0x16:
            sp24 = 3.0f;
            break;
        case 0x1F:
            sp24 = 5.0f;
            break;
        case 0x22:
            sp24 = 3.0f;
            break;
        case 0x24:
            sp24 = 15.0f;
            sp20 = 15.0f;
            break;
        case 0x2A:
            sp20 = 12.0f;
            break;
        case 0x2D:
            sp24 = -15.0f;
            sp20 = 20.0f;
            break;
        case 0x39:
            sp24 = 10.0f;
            break;
        case 0x41:
            sp24 = 8.0f;
            break;
        case 0x4A:
            sp24 = 10.0f;
            break;
        case 0x4C:
            sp24 = 2.0f;
            break;
        case 0x4F:
            sp20 = 8.0f;
            sp24 = 7.0f;
            break;
        case 0x50:
            sp20 = 5.0f;
            sp24 = 7.0f;
            break;
        case 0x54:
            sp20 = 20.0f;
            sp24 = 20.0f;
            break;
        case 0x55:
            sp24 = 20.0f;
            sp20 = 25.0f;
            break;
        case 0x5A:
            sp24 = -15.0f;
            sp20 = 7.0f;
            break;
        case 0x5B:
            sp24 = -10.0f;
            break;
        case 0x5E:
            sp24 = 5.0f;
            break;
        case 0x61:
            sp24 = 5.0f;
            break;
        case 0x73:
            sp24 = 12.0f;
            break;
        case 0x7F:
            sp24 = 3.0f;
            break;
        case 0x80:
            sp24 = 3.0f;
            break;
        case 0x82:
            sp1C = 0.08f;
            sp20 = 5.0f;
            break;
        case 0x83:
            sp1C = 0.08f;
            sp24 = 5.0f;
            break;
        case 0x86:
            sp24 = 3.0f;
            break;
        case 0x88:
            sp24 = 3.0f;
            break;
        case 0x8A:
            sp24 = 15.0f;
            break;
        case 0x8C:
            sp24 = 12.0f;
            sp20 = 10.0f;
            break;
        case 0x8E:
            sp24 = 10.0f;
            break;
        case 0x91:
            sp24 = 3.0f;
            break;
    }

    Particle_PositionOffset_AddXZFromRotationY(arg0, sp24 + 5.0f);
    Particle_PositionOffset_AddYScaled(arg0, sp20);
    Particle_Scale_SetScaled(arg0, sp1C);
}

void BattleAnim_SetupEffect1Descriptor2F(Particle* arg0) {
    BattleAnim_ApplyEffect1SpeciesMotion(arg0);
    Particle_AdvanceLifecycle(arg0);
}

void BattleAnim_CallbackStartEffect1Descriptor2FPhaseFadeOut(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SetupEffect1Descriptor2F(arg0);
            break;

        case 3:
            Particle_PrimAlpha_ApproachAndStepState_0BC5C(arg0, 0, 0x20);
            break;

        case 4:
            Particle_DisableAndDetach(arg0);

        case 2:
            break;
    }
}

void BattleAnim_StartEffect1Descriptor2FPhaseFadeOut(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackStartEffect1Descriptor2FPhaseFadeOut,
                                               &gBattleAnimParticleDescriptors[0x2F], 0, 1, 0x10,
                                               gBattleAnimCurrentAnchor, 0, 0);
}

void BattleAnim_ApplyModelSpeciesOffset(Particle* arg0) {
    f32 var_fs0 = 0.0f;

    switch (BattleAnim_GetOwnerSpecies(arg0->pokemon)) {
        case 0xF:
            var_fs0 = -13.0f;
            break;
        case 0x10:
            var_fs0 = -35.0f;
            Particle_PositionOffset_AddXZFromRotationY(arg0, -5.0f);
            break;
        case 0x11:
            var_fs0 = -45.0f;
            Particle_PositionOffset_AddXZFromRotationY(arg0, -10.0f);
            break;
        case 0x12:
            var_fs0 = -45.0f;
            Particle_PositionOffset_AddXZFromRotationY(arg0, -10.0f);
            break;
        case 0x16:
            var_fs0 = -15.0f;
            break;
        case 0x19:
            var_fs0 = -10.0f;
            break;
        case 0x22:
            var_fs0 = 10.0f;
            break;
        case 0x29:
            Particle_PositionOffset_AddXZFromRotationY(arg0, -10.0f);
            var_fs0 = -60.0f;
            break;
        case 0x34:
            var_fs0 = -10.0f;
            break;
        case 0x36:
            var_fs0 = -5.0f;
            break;
        case 0x3B:
            var_fs0 = 25.0f;
            break;
        case 0x4A:
            var_fs0 = -30.0f;
            break;
        case 0x4C:
            var_fs0 = -10.0f;
            break;
        case 0x4D:
            var_fs0 = -5.0f;
            break;
        case 0x51:
            var_fs0 = -30.0f;
            break;
        case 0x52:
            var_fs0 = -8.0f;
            break;
        case 0x5A:
            var_fs0 = -12.0f;
            break;
        case 0x5B:
            var_fs0 = -15.0f;
            break;
        case 0x64:
            var_fs0 = -12.0f;
            break;
        case 0x66:
            var_fs0 = -20.0f;
            break;
        case 0x67:
            var_fs0 = 5.0f;
            Particle_PositionOffset_AddXZFromRotationY(arg0, 10.0f);
            break;
        case 0x6C:
            var_fs0 = 10.0f;
            break;
        case 0x70:
            var_fs0 = 15.0f;
            Particle_PositionOffset_AddXZFromRotationY(arg0, -10.0f);
            break;
        case 0x74:
            var_fs0 = -20.0f;
            break;
        case 0x75:
            var_fs0 = -10.0f;
            break;
        case 0x79:
            var_fs0 = -8.0f;
            break;
        case 0x7A:
            var_fs0 = -5.0f;
            break;
        case 0x7B:
            var_fs0 = -5.0f;
            break;
        case 0x7F:
            var_fs0 = 5.0f;
            break;
        case 0x80:
            var_fs0 = -12.0f;
            break;
        case 0x82:
            var_fs0 = -10.0f;
            Particle_Scale_SetScaled(arg0, 0.15f);
            break;
        case 0x86:
            var_fs0 = -5.0f;
            Particle_Field38_AddXZFromField94YOffsetMinus90_0901C(arg0, 5.0f);
            break;
        case 0x87:
            var_fs0 = -15.0f;
            break;
        case 0x89:
            var_fs0 = -30.0f;
            break;
        case 0x93:
            var_fs0 = 18.0f;
            Particle_PositionOffset_AddXZFromRotationY(arg0, -15.0f);
            break;
        case 0x94:
            var_fs0 = 15.0f;
            break;
        case 0x97:
            var_fs0 = -13.0f;
            break;
    }
    Particle_PositionOffset_AddYScaled(arg0, var_fs0);
}

void BattleAnim_InitModelAnimationSlot(Particle* arg0, s16 arg1) {
    Vec3f sp24;

    arg0->displayObject = BattleAnim_AllocOwnerDisplayContext(arg0);

    if (arg0->displayObject != NULL) {
        BattleAnim_InitModelWithAnim(arg0->displayObject, 0x21, 0x22);
        Particle_Scale_SetScaled(arg0, 0.2f);
        BattleAnim_ApplyModelSpeciesOffset(arg0);
        Vec3f_SetComponentsDuplicate(&sp24, (arg1 * 5.0f * 2) + -10.0f, 5.0f, 10.0f);
        Particle_AddPositionOffsetRotatedY(arg0, sp24);

        switch (arg1) {
            case 0:
                Particle_Rotation_SetZ(arg0, 0x1400);
                break;

            case 1:
                Particle_PositionOffset_AddYScaled(arg0, 2.0f);
                Particle_Rotation_SetZ(arg0, 0);
                break;

            case 2:
                Particle_Rotation_SetZ(arg0, -0x1400);
                break;
        }

        Particle_AdvanceLifecycle(arg0);
    } else {
        Particle_DisableAndDetach(arg0);
    }
}

void BattleAnim_CallbackStartEffects12And129DelayedModelAnimWait(Particle* arg0) {
    s16 sp26 = Particle_FieldAC_GetS16_0C038(arg0);

    switch (arg0->lifecycle) {
        case 1:
            Particle_FieldA6_SetS16_0BCA8(arg0, sp26 * 8);
            Particle_AdvanceLifecycle(arg0);
            break;

        case 2:
            if (Particle_FieldA6_DecrementToZeroStep1_0BDAC(arg0) != 0) {
                BattleAnim_InitModelAnimationSlot(arg0, sp26);
            }
            break;

        case 3:
            if (ModelAnim_IsFinished(arg0->displayObject) != 0) {
                Particle_AdvanceLifecycle(arg0);
            }
            break;

        case 4:
            Particle_DisableAndDetach(arg0);
            break;
    }
}

void BattleAnim_InitializeAmnesiaUse(void) {
    BattleAnim_SpawnCategory17MarkerSlot(0x55, 1);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackStartEffects12And129DelayedModelAnimWait,
                                               &sDefaultParticleDescriptor, 0x1E, 3, 6, 0, 0, 0);
}

void BattleAnim_ApplySpeciesMotionOffset(Particle* arg0) {
    f32 sp1C = 10.0f;
    f32 sp18 = 0.0f;

    switch (BattleAnim_GetOwnerSpecies(arg0->pokemon)) {
        case CHARMELEON:
            sp18 = 10.0f;
            break;
        case METAPOD:
            sp1C = 20.0f;
            break;
        case BUTTERFREE:
            sp1C = 8.0f;
            break;
        case WEEDLE:
            sp1C = 15.0f;
            break;
        case BEEDRILL:
            sp1C = -10.0f;
            break;
        case PIDGEOTTO:
            sp18 = 35.0f;
            sp1C = 0.0f;
            break;
        case PIDGEOT:
            sp18 = 35.0f;
            sp1C = -5.0f;
            break;
        case SPEAROW:
            sp1C = 4.0f;
            break;
        case FEAROW:
            sp18 = 5.0f;
            sp1C = 0.0f;
            break;
        case ARBOK:
            sp18 = 8.0f;
            break;
        case SANDSLASH:
            sp18 = 5.0f;
            break;
        case NIDORINO:
            sp18 = 5.0f;
            break;
        case NINETALES:
            sp1C = 15.0f;
            sp18 = 15.0f;
            break;
        case WIGGLYTUFF:
            sp1C = 15.0f;
            sp18 = 5.0f;
            break;
        case ZUBAT:
            sp1C = 0.0f;
            break;
        case GOLBAT:
            sp18 = 20.0f;
            break;
        case ODDISH:
            sp1C = 15.0f;
            break;
        case VILEPLUME:
            sp1C = 10.0f;
            sp18 = 15.0f;
            Particle_Field38_AddXZFromField94YOffsetMinus90_0901C(arg0, -1.0f);
            break;
        case VENONAT:
            sp18 = 30.0f;
            sp1C = -2.0f;
            Particle_Field38_AddXZFromField94YOffsetMinus90_0901C(arg0, -5.0f);
            break;
        case VENOMOTH:
            sp1C = 5.0f;
            break;
        case DIGLETT:
            sp1C = 20.0f;
            break;
        case DUGTRIO:
            sp1C = 25.0f;
            break;
        case MEOWTH:
            sp1C = 20.0f;
            break;
        case PSYDUCK:
            sp1C = 15.0f;
            break;
        case ARCANINE:
            sp1C = 20.0f;
            sp18 = 10.0f;
            break;
        case POLIWAG:
            sp1C = 5.0f;
            break;
        case POLIWHIRL:
            sp1C = 5.0f;
            break;
        case ABRA:
            sp1C = 5.0f;
            break;
        case KADABRA:
            sp18 = 10.0f;
            sp1C = 0.0f;
            break;
        case ALAKAZAM:
            sp1C = 20.0f;
            break;
        case MACHOKE:
            sp1C = 0.0f;
            break;
        case MACHAMP:
            sp18 = 8.0f;
            break;
        case WEEPINBELL:
            sp1C = -15.0f;
            break;
        case VICTREEBEL:
            sp1C = -5.0f;
            break;
        case TENTACOOL:
            sp1C = -8.0f;
            break;
        case TENTACRUEL:
            sp1C = 0.0f;
            break;
        case GRAVELER:
            sp1C = 0.0f;
            break;
        case GOLEM:
            sp1C = 0.0f;
            break;
        case PONYTA:
            sp1C = -10.0f;
            sp18 = 15.0f;
            break;
        case RAPIDASH:
            sp1C = -5.0f;
            break;
        case SLOWPOKE:
            sp18 = 10.0f;
            break;
        case MAGNEMITE:
            sp1C = 0.0f;
            break;
        case DODUO:
            sp1C = 5.0f;
            break;
        case DODRIO:
            sp1C = 5.0f;
            break;
        case SEEL:
            sp1C = 15.0f;
            sp18 = 15.0f;
            break;
        case GRIMER:
            sp18 = 15.0f;
            break;
        case MUK:
            sp18 = 40.0f;
            break;
        case CLOYSTER:
            sp1C = 0.0f;
            break;
        case GASTLY:
            sp18 = 10.0f;
            break;
        case HAUNTER:
            sp18 = 15.0f;
            break;
        case GENGAR:
            sp1C = 5.0f;
            sp18 = 5.0f;
            break;
        case ONIX:
            Particle_Field38_AddXZFromField94YOffsetMinus90_0901C(arg0, 23.0f);
            sp1C = -10.0f;
            sp18 = 0.0f;
            break;
        case DROWZEE:
            sp1C = 5.0f;
            sp18 = 10.0f;
            break;
        case HYPNO:
            sp18 = 10.0f;
            break;
        case KRABBY:
            sp18 = 10.0f;
            break;
        case KINGLER:
            sp1C = 15.0f;
            sp18 = 60.0f;
            break;
        case ELECTRODE:
            sp1C = 0.0f;
            sp18 = 20.0f;
            break;
        case EXEGGCUTE:
            sp18 = 10.0f;
            break;
        case EXEGGUTOR:
            sp18 = 40.0f;
            break;
        case CUBONE:
            sp1C = 15.0f;
            break;
        case HITMONLEE:
            sp1C = 8.0f;
            break;
        case HITMONCHAN:
            sp1C = 15.0f;
            break;
        case LICKITUNG:
            sp18 = 15.0f;
            break;
        case KOFFING:
            sp1C = 5.0f;
            break;
        case WEEZING:
            sp1C = 5.0f;
            break;
        case RHYHORN:
            sp18 = 15.0f;
            sp1C = 0.0f;
            break;
        case RHYDON:
            sp1C = 17.0f;
            sp18 = 10.0f;
            break;
        case KANGASKHAN:
            sp18 = 50.0f;
            break;
        case SEADRA:
            sp1C = -10.0f;
            sp18 = 25.0f;
            break;
        case SEAKING:
            sp1C = 0.0f;
            break;
        case STARMIE:
            sp18 = 10.0f;
            sp1C = 5.0f;
            Particle_Field38_AddXZFromField94YOffsetMinus90_0901C(arg0, -3.0f);
            break;
        case SCYTHER:
            sp1C = 5.0f;
            break;
        case JYNX:
            sp18 = 10.0f;
            break;
        case ELECTABUZZ:
            sp18 = 10.0f;
            break;
        case PINSIR:
            sp1C = 25.0f;
            break;
        case TAUROS:
            sp18 = 5.0f;
            sp1C = -5.0f;
            Particle_Field38_AddXZFromField94YOffsetMinus90_0901C(arg0, 3.0f);
            break;
        case GYARADOS:
            sp1C = 15.0f;
            sp18 = 20.0f;
            Particle_Field38_AddXZFromField94YOffsetMinus90_0901C(arg0, 3.0f);
            break;
        case LAPRAS:
            sp18 = 10.0f;
            break;
        case DITTO:
            sp1C = 15.0f;
            break;
        case EEVEE:
            sp1C = 20.0f;
            break;
        case VAPOREON:
            sp18 = 10.0f;
            break;
        case OMASTAR:
            sp1C = 5.0f;
            break;
        case KABUTOPS:
            sp18 = 15.0f;
            sp1C = 0.0f;
            break;
        case AERODACTYL:
            sp1C = -15.0f;
            sp18 = 25.0f;
            break;
        case SNORLAX:
            sp1C = 15.0f;
            sp18 = 30.0f;
            break;
        case ARTICUNO:
            sp18 = 15.0f;
            break;
        case ZAPDOS:
            sp1C = 15.0f;
            sp18 = 10.0f;
            break;
        case MOLTRES:
            sp1C = 15.0f;
            sp18 = 20.0f;
            break;
        case DRAGONAIR:
            sp18 = 15.0f;
            break;
        case DRAGONITE:
            Particle_PositionOffset_AddXZFromRotationYOffset90(arg0, 1.0f);
            sp1C = 10.0f;
            sp18 = 15.0f;
            break;
        case MEWTWO:
            sp18 = 20.0f;
            sp1C = 7.0f;
            break;
        case MEW:
            break;
    }
    Particle_PositionOffset_AddYScaled(arg0, sp1C);
    Particle_PositionOffset_AddXZFromRotationY(arg0, sp18);
}

/*
    Moves: Barrier (use), Light Screen (use), Reflect (use)
    TODO: Human contributor add screenshot
*/
void BattleAnim_InitializeScreenMove(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_InitializeParticleModel, &sDefaultParticleDescriptor, 0x1E,
                                               1, 0xB, 0, 0x1E, 0);
    BattleAnim_AddSpawnDelay(0xF);

    switch (BattleAnim_GetQueuedMoveId()) {
        case BARRIER:
            BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(
                0, 0x10, 8, BattleAnim_RunSparkleHit, &gBattleAnimParticleDescriptors[0x44], 0, 4, 0xB, 0, 0x18, 5);
            break;

        case LIGHT_SCREEN:
            BattleAnim_SpawnGlobalTintColorFadeDetach(0, 0x10, 0x20);
            BattleAnim_SpawnOwnerModelTintPulseDetach(0, 0, 0xA, 0, 0xFF, 0x30);
            BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(
                0, 0x10, 8, BattleAnim_RunSparkleHit, &gBattleAnimParticleDescriptors[0x44], 0, 8, 0xB, 0, 0x17, 5);
            BattleAnim_SpawnWhiteHueChange(0, 1, 0x20, 0xA, 0xFF);
            break;

        case REFLECT:
            BattleAnim_SpawnGlobalTintColorFadeDetach(0, 0x10, 0x20);
            BattleAnim_SpawnOwnerModelTintPulseDetach(0, 0, 0xA, 0, 0xFF, 0x30);
            BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(
                0, 0x10, 8, BattleAnim_RunSparkleHit, &gBattleAnimParticleDescriptors[0x44], 0, 8, 0xB, 0, 0, 5);
            BattleAnim_SpawnWhiteHueChange(0, 1, 0x20, 0xA, 0xFF);
            break;
    }
}

void BattleAnim_BuildReflectiveTextureDisplayList(Gfx* arg0, s32 arg1, u16 arg2) {
    BattleAnim_SetupReflectiveCamera();

    switch (BattleAnim_GetQueuedMoveId()) {
        case 0x70:
            gDPPipeSync(arg0++);
            gDPSetPrimColor(arg0++, 0, 0x80, 255, 255, 255, 255);
            gDPSetEnvColor(arg0++, 155, 255, 255, 255);
            break;

        case 0x71:
            gDPPipeSync(arg0++);
            gDPSetPrimColor(arg0++, 0, 0x80, 255, 255, 255, 255);
            gDPSetEnvColor(arg0++, 255, 255, 100, 255);
            break;

        case 0x73:
            gDPPipeSync(arg0++);
            gDPSetPrimColor(arg0++, 0, 0x80, 255, 255, 100, 255);
            gDPSetEnvColor(arg0++, 255, 100, 0, 255);
            break;
    }

    arg0 = BattleAnim_BuildAnimatedTileDisplayList(arg0, arg1, 0x20, 5, 0, 2, 0, 0, 0, 1, 0, 0);

    gSPEndDisplayList(arg0++);
}

void BattleAnim_AllocateReflectiveTextureDisplayList(s32 arg0, unk_func_80011B94* arg1) {
    if (arg0 == 2) {
        arg1->gfx = Gfx_AllocDisplayList(sizeof(Gfx) * 30);
        BattleAnim_BuildReflectiveTextureDisplayList(arg1->gfx, arg1->node.callbackArg, D_8006F084);
    }
}

void BattleAnim_ApplyEffect125ModelScaleOffset(Particle* arg0) {
    f32 sp24 = 1.2f;
    f32 sp20 = 0.0f;
    s32 temp_v0 = BattleAnim_GetOwnerSpecies(arg0->pokemon);

    if (temp_v0 < 0x98) {
        sp24 = D_84387B00[temp_v0];
        sp20 = D_84387D60[temp_v0];
    }

    switch (temp_v0) {
        case 0x29:
            Particle_PositionOffset_AddYScaled(arg0, 35.0f);
            break;

        case 0x57:
            Particle_PositionOffset_AddYScaled(arg0, -10.0f);
            break;

        case 0x94:
            Particle_Field38_AddXZFromField94YOffsetMinus90_0901C(arg0, 15.0f);
            break;
    }

    Particle_Scale_SetScaled(arg0, sp24);
    Particle_PositionOffset_AddXZFromRotationY(arg0, sp20);
}

void BattleAnim_InitEffect125Model(Particle* arg0, UNUSED s16 arg1) {
    arg0->displayObject = BattleAnim_AllocOwnerDisplayContext(arg0);
    if (arg0->displayObject != NULL) {
        BattleAnim_InitModelWithAnim(arg0->displayObject, 0x25, 0x26);
        BattleAnim_ApplyEffect125ModelScaleOffset(arg0);
        Particle_FieldA6_SetS16_0BCA8(arg0, 0x20);
        Particle_AdvanceLifecycle(arg0);
    } else {
        Particle_DisableAndDetach(arg0);
    }
}

void BattleAnim_CallbackStartEffect125ModelBurstEmitter(Particle* arg0) {
    s16 temp_a1 = Particle_FieldAC_GetS16_0C038(arg0);

    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_InitEffect125Model(arg0, temp_a1);
            break;

        case 2:
            if (Particle_FieldA6_DecrementToZeroStep1_0BDAC(arg0) != 0) {
                BattleAnim_EmitParticleBurstWithMetadata(arg0, BattleAnim_RunSparkleHit,
                                                         &gBattleAnimParticleDescriptors[0x42], 8, 0x18, 3);
                Particle_FieldA6_SetS16_0BCA8(arg0, 0x10);
            }
            break;

        case 3:
            Particle_Scale_ApproachAndStepState(arg0, 0.0f, 0.05f);
            Particle_PrimAlpha_Approach_0BC2C(arg0, 0, 8);
            break;

        case 4:
            Particle_DisableAndDetach(arg0);
            break;
    }
}

void BattleAnim_BuildEffect125DisplayList(Gfx* arg0, u16 arg1) {
    DisplayObject* tmp = D_8006F09C;

    gDPPipeSync(arg0++);

    gDPSetPrimColor(arg0++, 0, 0x80, 255, 255, 255, tmp->lodFraction);

    ParticleGfx_SetAnimatedTileSizeOnList(arg0++, 1, 1, 0x20, 0x20);
    ParticleGfx_SetAnimatedAuxTileSizeOnList(arg0++, 2, 2, 0x20, 0x20);

    gSPEndDisplayList(arg0++);
}

void BattleAnim_AllocateEffect125DisplayList(s32 arg0, unk_func_80011B94* arg1) {
    if (arg0 == 2) {
        arg1->gfx = Gfx_AllocDisplayList(sizeof(Gfx) * 10);
        BattleAnim_BuildEffect125DisplayList(arg1->gfx, D_8006F084);
    }
}

void ParticleEffect_RegisterCallbacks(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackStartEffect125ModelBurstEmitter,
                                               &sDefaultParticleDescriptor, 0x1E, 1, 7, 0, 0, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0x14, BattleAnim_CallbackStartEffect125OwnerColorAlphaFade,
                                               &sDefaultParticleDescriptor, 0x50, 1, 0, 0, 0x35, 0);
}

void BattleAnim_InitEffect65Overlay(Particle* arg0) {
    s16 move;
    u16 sp24;
    u16 sp22;

    move = BattleAnim_GetQueuedMoveId();
    sp24 = 0x19;
    sp22 = 0xA;
    Particle_FieldCA_SetU8_0BECC(arg0, 7);
    Particle_Scale_SetScaled(arg0, 1.0f);
    Particle_SetPosition(arg0, 160.0f, 120.0f, 0.0f);

    switch (move) {
        case STUN_SPORE:
        case SPORE:
            break;

        case POISONPOWDER:
            sp24 = 0x3E;
            sp22 = 0;
            break;

        case SLEEP_POWDER:
            sp24 = 0x35;
            break;
    }

    ParticleGfx_RecolorPrim(arg0, sp24);
    ParticleGfx_RecolorEnv(arg0, sp22);
    Particle_SetPrimAlpha(arg0, 0);
    Particle_AdvanceLifecycle(arg0);
}

/*
    Moves: Poison Powder (use), Sleep Powder (use), Spore (use), Stun Spore (use)
    TODO: Human contributor add screenshot
*/
void BattleAnim_RunSporePowderMoveOverlay(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_InitEffect65Overlay(arg0);
            break;

        case 2:
            Particle_PrimAlpha_ApproachAndStepState_0BC5C(arg0, 0xFF, 4);
            break;
    }
}

void ParticleEffect_RegisterParticleNodes(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(8, BattleAnim_RunSporePowderMoveOverlay,
                                               &gBattleAnimParticleDescriptors[0x32], 0, 1, 0x18, 0, 0, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(8, BattleAnim_RunSporePowderMoveOverlay,
                                               &gBattleAnimParticleDescriptors[0x31], 0, 1, 0x18, 0, 0, 0);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(
        0, 3, 0x14, BattleAnim_CallbackStartEffects28And53And65And76Descriptor47AnimatedScaleMotion,
        &gBattleAnimParticleDescriptors[0x47], 0, 1, 0x10, 0x64, 0, 0);
}

void BattleAnim_InitEffect28Overlay(Particle* arg0) {
    s16 sp26 = Particle_FieldCF_GetS16_0C058(arg0);

    Particle_FieldCA_SetU8_0BECC(arg0, 7);
    Particle_Scale_SetScaled(arg0, 1.0f);
    Particle_SetPosition(arg0, 160.0f, 120.0f, 0.0f);
    ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, sp26);
    Particle_SetPrimAlpha(arg0, 0);
    Particle_AdvanceLifecycle(arg0);
}

/*
    Moves: Haze (use), Mist (use), Poison Gas (use), Smog (use), Smokescreen (use)
    TODO: Human contributor add screenshot
*/
void BattleAnim_RunGasAttack(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_InitEffect28Overlay(arg0);
            break;

        case 2:
            Particle_PrimAlpha_ApproachAndStepState_0BC5C(arg0, 0xB4, 8);
            break;
    }
}

/*
    Moves: Haze (use), Poison Gas (use), Smokescreen (use)
    TODO: Human contributor add screenshot
*/
void BattleAnim_InitializeSmokeScreenHazePoisonGasUse(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(8, BattleAnim_RunGasAttack, &gBattleAnimParticleDescriptors[0x33], 0, 1,
                                               0x18, 0, 0x1C, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(
        0, BattleAnim_CallbackStartEffects28And53And65And76Descriptor47AnimatedScaleMotion,
        &gBattleAnimParticleDescriptors[0x47], 0, 0xF, 0x11, gBattleAnimCurrentAnchor, 0, 0);
}

void BattleAnim_InitializeSmogUse(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(8, BattleAnim_RunGasAttack, &gBattleAnimParticleDescriptors[0x33], 0, 1,
                                               0x18, 0, 0x1E, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(
        0, BattleAnim_CallbackStartEffects28And53And65And76Descriptor47AnimatedScaleMotion,
        &gBattleAnimParticleDescriptors[0x47], 0, 0xF, 0x11, gBattleAnimCurrentAnchor, 0, 0);
}

// initalizes using Mist
void BattleAnim_InitializeMistUse(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(8, BattleAnim_RunGasAttack, &gBattleAnimParticleDescriptors[0x33], 0, 1,
                                               0x18, 0, 0x1D, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(
        0, BattleAnim_CallbackStartEffects28And53And65And76Descriptor47AnimatedScaleMotion,
        &gBattleAnimParticleDescriptors[0x47], 0, 0xF, 0x11, gBattleAnimCurrentAnchor, 0, 0);
}

void BattleAnim_SetupLeechSeedUseEffect1(Particle* arg0) {
    Particle_Scale_SetScaled(arg0, 0.2f);
    ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, 0xD);
    Particle_SetPrimAlpha(arg0, 0xFF);
    Particle_AdvanceLifecycle(arg0);
}

void BattleAnim_RunLeechSeedUseEffect1(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SetupLeechSeedUseEffect1(arg0);
            break;

        case 2:
            Particle_AnimateFramesForwardAndAdvanceLifecycle(arg0, 0, 7, 1, 2, 0);
            Particle_PrimAlpha_Approach_0BC2C(arg0, 0x20, 0x18);
            break;

        case 3:
            Particle_DisableAndDetach(arg0);
            break;
    }

    Particle_Scale_Approach(arg0, 0.1f, 0.01f);
}

void BattleAnim_SetupLeechSeedUseEffect2(Particle* arg0) {
    s16 sp2E = Particle_FieldAC_GetS16_0C038(arg0);

    Particle_Scale_SetScaled(arg0, 0.5f);
    Particle_StepMagnitude_SetScaled(arg0, 4.5f);
    Particle_Rotation_AddVec(arg0, ParticleMath_RandomSignedOffset(0x800, -0x3800), ParticleMath_RandomSigned(0x1400),
                             0);
    Particle_FieldA6_SetS16_0BCA8(arg0, sp2E * 2);
    Particle_DisableRendering(arg0);
    Particle_AdvanceLifecycle(arg0);
}

void BattleAnim_RunLeechSeedUseEffect2(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SetupLeechSeedUseEffect2(arg0);
            break;

        case 2:
            if (Particle_FieldA6_DecrementToZeroStep1AndStepState_0BDD0(arg0) != 0) {
                arg0->displayObject = BattleAnim_AllocOwnerDisplayContext(arg0);
                BattleAnim_InitModel(arg0->displayObject, 0x9F);
                Particle_EnableRendering(arg0);
                Particle_FieldA6_SetS16_0BCA8(arg0, ParticleMath_RandomRange(3));
            }
            break;

        case 3:
            if (Particle_FieldA6_DecrementToZeroStep1AndStepState_0BDD0(arg0) != 0) {
                BattleAnim_EmitParticleBurstWithMetadata(arg0, BattleAnim_RunSparkleHit,
                                                         &gBattleAnimParticleDescriptors[0x42], 1, 0x17, 4);
            }
            break;

        case 4:
            Particle_TickDelayAndAdvanceLifecycle(arg0, 0x1E);
            break;

        case 5:
            Particle_DisableAndDetach(arg0);
            break;
    }

    if (Particle_IsRenderingEnabled(arg0) != 0) {
        Particle_ApproachRotationXTo(arg0, 0x1800, 0x400);
        Particle_AddMotionOffsetFromRotationTemplate1(arg0);
        Particle_Rotation_AddZ(arg0, 0x2000);
        BattleAnim_EmitParticleBurst(arg0, BattleAnim_RunLeechSeedUseEffect1, &gBattleAnimParticleDescriptors[0x4A], 1);
    }
}

void BattleAnim_ApplyLeechSeedHitSpeciesOffset(Particle* arg0) {
    f32 sp1C = 0.0f;

    if (BattleAnim_GetOwnerSpecies(arg0->pokemon) == 0x8C) {
        sp1C = 5.0f;
    }
    Particle_PositionOffset_AddYScaled(arg0, sp1C);
}

void BattleAnim_SetupLeechSeedHitEffect(Particle* arg0) {
    arg0->displayObject = BattleAnim_AllocOwnerDisplayContext(arg0);
    if (arg0->displayObject != NULL) {
        BattleAnim_InitModelWithAnim(arg0->displayObject, 0x2B, 0x2C);
        Particle_Scale_SetScaled(arg0, 0.25f);
        Particle_Rotation_SetY(arg0, ParticleMath_RandomRange(0x10000));
        BattleAnim_ApplyLeechSeedHitSpeciesOffset(arg0);
        Particle_AdvanceLifecycle(arg0);
    } else {
        Particle_DisableAndDetach(arg0);
    }
}

void BattleAnim_RunLeechSeedHitEffect(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            Particle_FieldA6_SetS16_0BCA8(arg0, ParticleMath_RandomRange(0x18));
            Particle_AdvanceLifecycle(arg0);
            break;

        case 2:
            if (Particle_FieldA6_DecrementToZeroStep1_0BDAC(arg0) != 0) {
                BattleAnim_SetupLeechSeedHitEffect(arg0);
                BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunSparkleHit,
                                                           &gBattleAnimParticleDescriptors[0x42], 0, 1, 0x10,
                                                           arg0->unk_CD, 0x17, 4);
            }
            break;

        case 3:
            if (ModelAnim_IsFinished(arg0->displayObject) != 0) {
                Particle_AdvanceLifecycle(arg0);
            }
            break;
    }
}

void BattleAnim_InitializeLeechSeedUse(void) {
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0, 4, 5, BattleAnim_RunLeechSeedUseEffect2,
                                                        &sDefaultParticleDescriptor, 0, 2, 0x11,
                                                        gBattleAnimCurrentAnchor, 0, 0);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0, 8, 3, BattleAnim_RunSharedAnimatedVerticalFade,
                                                        &gBattleAnimParticleDescriptors[0x4A], 0, 1, 0x11,
                                                        gBattleAnimCurrentAnchor, 0x33, 6);
}

void BattleAnim_InitializeLeechSeedHit(void) {
    s32 i;
    s32 var_s2 = 0;
    s32 tmp;
    s32 end = gBattleAnimCurrentOwner->displayObject.anchorCount;

    if (end != 0) {
        for (i = 0; i < end; i++) {
            tmp = gBattleAnimCurrentOwner->displayObject.anchors[i].id;
            BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunLeechSeedHitEffect, &sDefaultParticleDescriptor,
                                                       0, 1, 0x10, tmp, 0, 0);
            var_s2++;
            if (var_s2 >= 8) {
                break;
            }
        }
    }
}

// initializes being hit by Pay Day
void BattleAnim_InitializePayDayHit(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_InitializeParticleModel, &sDefaultParticleDescriptor, 0, 1,
                                               0xA, 0, 0x22, 0);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(4, 2, 4, BattleAnim_RunSparkleHit,
                                                        &gBattleAnimParticleDescriptors[0x42], 0, 4, 9, 0, 0x17, 1);
}

void ParticleEffect_DrawSimple(Gfx* arg0, u8* arg1) {
    BattleAnim_SetupReflectiveCamera();
    arg0 = BattleAnim_BuildAnimatedTileDisplayList(arg0, arg1, 0x20, 5, 2, 0, 0, 0, 1, 0, 0, 0);
    gSPEndDisplayList(arg0++);
}

void ParticleEffect_CreateSimpleDL(s32 arg0, unk_func_80011B94* arg1) {
    if (arg0 == 2) {
        arg1->gfx = Gfx_AllocDisplayList(sizeof(Gfx) * 30);
        ParticleEffect_DrawSimple(arg1->gfx, (u8*)arg1->node.callbackArg);
    }
}

void BattleAnim_SetupBlizzardHitSpark(Particle* arg0) {
    arg0->displayObject = BattleAnim_AllocParticleDisplayContext(arg0);
    if (arg0->displayObject != NULL) {
        BattleAnim_InitModel(arg0->displayObject, 0x30);
        Particle_SetFlags(arg0, 0x200);
        Particle_SetScale(arg0, 5.3f);
        Particle_SetPrimAlpha(arg0, 0);
        Particle_AdvanceLifecycle(arg0);
    } else {
        Particle_DisableAndDetach(arg0);
    }
}

void BattleAnim_RunBlizzardHitSpark(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SetupBlizzardHitSpark(arg0);
            break;

        case 2:
            Particle_PrimAlpha_ApproachAndStepState_0BC5C(arg0, 0xFF, 0x20);
            break;
    }

    if (Particle_IsRunning(arg0) != 0) {
        BattleAnim_GetPointAlongCameraRay(&arg0->motionOffset, 3700.0f);
    }
}

void BattleAnim_SetupBlizzard(Particle* arg0) {
    UNUSED s32 pad[2];
    s16 sp26 = Particle_FieldAC_GetS16_0C038(arg0);
    UNUSED s16 pad2;
    s16 sp22;

    Particle_FieldCE_GetS32_0C040(arg0);
    sp22 = Particle_FieldCF_GetS16_0C058(arg0);
    Particle_FieldA6_SetS16_0BCA8(arg0, sp26 * 2);
    ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, Particle_FieldCF_GetS16_0C058(arg0));
    Particle_Scale_SetScaled(arg0, 1.2f);
    Particle_SetScaleParameter20(arg0, 1.0f);
    Particle_SetScaleParameter24(arg0, 0.02f);
    Particle_SetRandomPositionOffsetXYZ(arg0, 5, 0xF, 0xF);
    Particle_PositionOffset_AddYScaled(arg0, 10.0f);
    Particle_StepMagnitude_SetScaled(arg0, (ParticleMath_RandomRange(0xA) * 0.5f) + 8.0f);
    ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, sp22);
    Particle_SetPrimAlpha(arg0, 0xC8);
    Particle_FieldAE_SetS16_0BF4C(arg0, 4);
    Particle_DisableRendering(arg0);
    Particle_AdvanceLifecycle(arg0);
}

void BattleAnim_RunBlizzard(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SetupBlizzard(arg0);
            break;

        case 2:
            if (Particle_FieldA6_DecrementToZeroStep1AndStepState_0BDD0(arg0) != 0) {
                Particle_EnableRendering(arg0);
                Particle_FieldA6_SetS16_0BCA8(arg0, 4);
            }
            break;

        case 3:
            Particle_ApproachScaleUsingFields20And24(arg0);
            Particle_AnimateFramesForwardAndAdvanceLifecycle(arg0, 1, 7, 1, 2, 0);
            Particle_AddVelocityXZFromRotationYPlusHalfTurn(arg0);
            Particle_PrimAlpha_Approach_0BC2C(arg0, 0x40, 8);
            break;

        case 4:
            Particle_MarkInactive(arg0);
            break;
    }
}

// initializes using blizzard
void BattleAnim_InitializeBlizzardUse(void) {
    BattleAnim_SpawnGlobalTintColorFadeDetach(0, 0x10, 0x35);
    BattleAnim_SpawnDescriptor25AlphaFadeInHold(0, 0xFF, 0x10, 0xA, 0x96);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunBlizzardHitSpark, &sDefaultParticleDescriptor, 0x1E, 1,
                                               0x14, 0, 0, 0);
}

// initializes being hit by blizzard
void BattleAnim_InitializeBlizzardHit(void) {
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0, 0xA, 2, BattleAnim_CallbackInitModelAnimWait,
                                                        &sDefaultParticleDescriptor, 0, 1, 0xC, 0, 0x2A, 0);
    BattleAnim_SpawnIceBeamBlizzardHitHueChange(4, 0xA, 0x35, 8, 0xC8, 0x18);
    BattleAnim_SetSpawnDelay(4);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0, 5, 5, BattleAnim_RunBlizzard,
                                                        &gBattleAnimParticleDescriptors[0x4A], 0, 4, 0xB, 9, 0x13, 0);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0, 3, 8, BattleAnim_RunBlizzardHitEffect,
                                                        &gBattleAnimParticleDescriptors[0x44], 0, 4, 0xB, 9, 0x18, 0xB);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0, 7, 3, BattleAnim_RunBlizzardHitUpwardColdAir,
                                                        &gBattleAnimParticleDescriptors[0x19], 0, 6, 0x10,
                                                        gBattleAnimCurrentAnchor, 0x26, 0);
    BattleAnim_SpawnGlobalTintColorFadeDetach(0x32, 0x20, 0xA);
}

void ParticleEffect_DrawNode(Gfx* arg0, s32 arg1, u16 arg2) {
    Particle* temp_v0 = BattleAnim_GetOwnerContextParticle(D_8006F09C);

    gDPPipeSync(arg0++);
    gDPSetPrimColor(arg0++, 0, 0x80, 255, 255, 255, temp_v0->primAlpha);

    arg0 = BattleAnim_BuildAnimatedTileDisplayListFromStruct(arg0, arg1, 0x40, 6, -4, 0xF, 0, 0, -0xF, 5, 0, 0);

    gSPEndDisplayList(arg0++);
}

void ParticleEffect_CreateNodeDL(s32 arg0, unk_func_80011B94* arg1) {
    if (arg0 == 2) {
        arg1->gfx = Gfx_AllocDisplayList(sizeof(Gfx) * 30);
        ParticleEffect_DrawNode(arg1->gfx, arg1->node.callbackArg, D_8006F084);
    }
}

void ParticleEffect_DrawNodeVariant(Gfx* arg0, arg1_func_8434E21C* arg1, UNUSED u16 arg2) {
    arg0 = BattleAnim_BuildAnimatedTileDisplayListFromStruct(arg0, arg1, 0x40, 6, -4, 0xF, 0, 0, -5, 5, 0, 0);

    gSPEndDisplayList(arg0++);
}

void ParticleEffect_CreateNodeVariantDL(s32 arg0, unk_func_80011B94* arg1) {
    if (arg0 == 2) {
        arg1->gfx = Gfx_AllocDisplayList(sizeof(Gfx) * 30);
        ParticleEffect_DrawNodeVariant(arg1->gfx, (arg1_func_8434E21C*)arg1->node.callbackArg, D_8006F084);
    }
}

void ParticleEffect_DrawSimpleOffsetTileNoCamera(Gfx* arg0, u8* arg1, UNUSED u16 arg2) {
    arg0 = BattleAnim_BuildAnimatedTileDisplayList(arg0, arg1, 0x20, 5, -8, -0x1E, 0, 0, -0xB, -0xA, 0, 0);

    gSPEndDisplayList(arg0++);
}

void ParticleEffect_CreateSimpleOffsetTileNoCameraDL(s32 arg0, unk_func_80011B94* arg1) {
    if (arg0 == 2) {
        arg1->gfx = Gfx_AllocDisplayList(sizeof(Gfx) * 30);
        ParticleEffect_DrawSimpleOffsetTileNoCamera(arg1->gfx, (u8*)arg1->node.callbackArg, D_8006F084);
    }
}

void func_84345490(void) {
}

void BattleAnim_ApplyDizzyPunchHitSpeciesOffset(Particle* arg0) {
    f32 sp1C = 5.0f;

    switch (BattleAnim_GetOwnerSpecies(arg0->pokemon)) {
        case 0xF:
            sp1C = -10.0f;
            break;

        case 0x10:
            sp1C = -30.0f;
            break;

        case 0x11:
            sp1C = -35.0f;
            break;

        case 0x12:
            sp1C = -35.0f;
            break;

        case 0x29:
            sp1C = -50.0f;
            break;

        case 0x3B:
            sp1C = 23.0f;
            break;

        case 0x4A:
            sp1C = -25.0f;
            break;

        case 0x5A:
            sp1C = -8.0f;
            break;

        case 0x5F:
            sp1C = -20.0f;
            Particle_Field38_AddXZFromField94YOffsetMinus90_0901C(arg0, 10.0f);
            break;

        case 0x64:
            sp1C = -10.0f;
            break;

        case 0x89:
            sp1C = -25.0f;
            break;

        case 0x93:
            sp1C = 17.0f;
            break;

        case 0x97:
            sp1C = -10.0f;
            break;
    }
    Particle_PositionOffset_AddYScaled(arg0, sp1C);
}

void BattleAnim_SetupDizzyPunchHitEffect(Particle* arg0) {
    s16 sp26 = Particle_FieldCF_GetS16_0C058(arg0);
    s16 sp24;

    arg0->displayObject = BattleAnim_AllocOwnerDisplayContext(arg0);

    if (arg0->displayObject != NULL) {
        BattleAnim_InitModelWithAnim(arg0->displayObject, 0x31, 0x32);
        Particle_Scale_SetScaled(arg0, 0.25f);
        BattleAnim_ApplyDizzyPunchHitSpeciesOffset(arg0);
        switch (sp26) {
            case 0:
                sp24 = 0;
                break;

            case 1:
                sp24 = 0x5555;
                break;

            case 2:
                sp24 = -0x5556;
                break;
        }

        Particle_Rotation_AddY(arg0, sp24);
        Particle_AdvanceLifecycle(arg0);
    } else {
        Particle_DisableAndDetach(arg0);
    }
}

void BattleAnim_RunDizzyPunchHitEffect(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SetupDizzyPunchHitEffect(arg0);
            break;

        case 2:
            if (ModelAnim_IsFinished(arg0->displayObject) != 0) {
                Particle_AdvanceLifecycle(arg0);
            }
            break;

        case 3:
            Particle_DisableAndDetach(arg0);
            break;
    }
}

void BattleAnim_InitializeDizzyPunchHit(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunDizzyPunchHitEffect, &sDefaultParticleDescriptor, 0x1E,
                                               1, 6, gBattleAnimCurrentAnchor, 0, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunDizzyPunchHitEffect, &sDefaultParticleDescriptor, 0x1E,
                                               1, 6, gBattleAnimCurrentAnchor, 1, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunDizzyPunchHitEffect, &sDefaultParticleDescriptor, 0x1E,
                                               1, 6, gBattleAnimCurrentAnchor, 2, 0);
}

void BattleAnim_InitEffect49Model(Particle* arg0) {
    s16 sp26 = Particle_FieldCF_GetS16_0C058(arg0);
    u16 sp24;

    switch (BattleAnim_GetQueuedMoveId()) {
        case 0x47:
            sp24 = 0x18;
            break;

        case 0x48:
            sp24 = 0x1F;
            break;

        case 0x8D:
            sp24 = 0x21;
            break;
    }

    ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, sp24);

    arg0->displayObject = BattleAnim_AllocOwnerDisplayContext(arg0);
    if (arg0->displayObject != NULL) {
        BattleAnim_InitModel(arg0->displayObject, 0x33);
        if (sp26 == 0) {
            BattleAnim_BindModelAnim(arg0->displayObject, 0x34);
        } else {
            BattleAnim_BindModelAnimReversed(arg0->displayObject, 0x34);
        }
        Particle_Scale_SetScaled(arg0, 1.0f);
        Particle_AdvanceLifecycle(arg0);
    } else {
        Particle_DisableAndDetach(arg0);
    }
}

void BattleAnim_CallbackEndEffect49Model33Anim34WaitCleanup(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_InitEffect49Model(arg0);
            break;

        case 2:
            if (BattleAnim_IsModelAnimComplete(arg0->displayObject) != 0) {
                Particle_AdvanceLifecycle(arg0);
            }
            break;

        case 3:
            Particle_DisableAndDetach(arg0);
            break;
    }
}

/*
    Handles Particles that spawn from being hit by a health draining move
*/
void BattleAnim_RunHealthAbsorptionParticles(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_InitEffect49Model(arg0);
            break;

        case 2:
            if (ModelAnim_IsFinished(arg0->displayObject) != 0) {
                Particle_AdvanceLifecycle(arg0);
            }
            break;

        case 3:
            Particle_DisableAndDetach(arg0);
            break;
    }
}

void BattleAnim_BuildEffect49DisplayList(Gfx* arg0, UNUSED s32 arg1, UNUSED u16 arg2) {
    Particle* temp_v0 = BattleAnim_GetOwnerContextParticle(D_8006F09C);

    gDPPipeSync(arg0++);

    gDPSetPrimColor(arg0++, 0, 0, temp_v0->primRed, temp_v0->primGreen, temp_v0->primBlue, temp_v0->primAlpha);
    gDPSetEnvColor(arg0++, temp_v0->envRed, temp_v0->envGreen, temp_v0->envBlue, 0);

    gSPEndDisplayList(arg0++);
}

void BattleAnim_AllocateEffect49DisplayList(s32 arg0, unk_func_80011B94* arg1) {
    if (arg0 == 2) {
        arg1->gfx = Gfx_AllocDisplayList(sizeof(Gfx) * 30);
        BattleAnim_BuildEffect49DisplayList(arg1->gfx, arg1->node.callbackArg, D_8006F084);
    }
}

void ParticleEffect_RegisterColorAnim(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackEndEffect49Model33Anim34WaitCleanup,
                                               &sDefaultParticleDescriptor, 0, 1, 2, gBattleAnimCurrentAnchor, 1, 0);
}

void ParticleEffect_RegisterModeSpecific(void) {
    switch (BattleAnim_GetQueuedMoveId()) {
        case 0x8D:
            BattleAnim_SpawnDrainFlameHueChange(0, 0xC, 0x41, 2, 0xC8, 0x10);
            break;

        case 0x47:
            BattleAnim_SpawnDrainFlameHueChange(0, 0x37, 0x41, 2, 0xC8, 0x10);
            break;

        case 0x48:
            BattleAnim_SpawnDrainFlameHueChange(0, 0x29, 0x41, 2, 0xC8, 0x10);
            break;
    }

    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunHealthAbsorptionParticles, &sDefaultParticleDescriptor,
                                               0, 1, 2, gBattleAnimCurrentAnchor, 0, 0);
}

void BattleAnim_SetupFlyUpwardMovementEffect(Particle* arg0) {
    arg0->displayObject = BattleAnim_AllocOwnerDisplayContext(arg0);
    if (arg0->displayObject != NULL) {
        BattleAnim_InitModel(arg0->displayObject, 0x35);
        Particle_Scale_SetScaled(arg0, 5.0f);
        Particle_PositionOffset_AddYScaled(arg0, -100.0f);
        Particle_SetPrimAlpha(arg0, 0);
        Particle_AdvanceLifecycle(arg0);
    } else {
        Particle_DisableAndDetach(arg0);
    }
}

/*
    Handles the lines that give the impression of upward movement on the first turn of using fly.
*/
void BattleAnim_RunFlyUpwardMovementEffect(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SetupFlyUpwardMovementEffect(arg0);
            break;

        case 2:
            Particle_PrimAlpha_ApproachAndStepState_0BC5C(arg0, 0x80, 0x10);
            break;

        case 3:
            Particle_FieldA6_DecrementToZeroStep1AndStepState_0BDD0(arg0);
            break;

        case 4:
            Particle_PrimAlpha_ApproachAndStepState_0BC5C(arg0, 0, 0x20);
            break;
    }
}

// initializes the first turn of using fly
void BattleAnim_InitializeFlyUse(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunFlyUpwardMovementEffect, &sDefaultParticleDescriptor,
                                               0xA, 1, 0xA, 0, 0, 0);
}

void BattleAnim_SetupTeleportUseEffect(Particle* arg0) {
    arg0->displayObject = BattleAnim_AllocOwnerDisplayContext(arg0);
    if (arg0->displayObject != NULL) {
        BattleAnim_InitModel(arg0->displayObject, 0x35);
        Particle_Scale_SetScaled(arg0, 5.0f);
        Particle_PositionOffset_AddYScaled(arg0, -100.0f);
        Particle_SetPrimAlpha(arg0, 0);
        Particle_AdvanceLifecycle(arg0);
    } else {
        Particle_DisableAndDetach(arg0);
    }
}

void BattleAnim_RunTeleportUseEffect(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SetupTeleportUseEffect(arg0);
            break;

        case 2:
            Particle_PrimAlpha_ApproachAndStepState_0BC5C(arg0, 0x80, 0x10);
            break;

        case 3:
            Particle_FieldA6_DecrementToZeroStep1AndStepState_0BDD0(arg0);
            break;

        case 4:
            Particle_PrimAlpha_ApproachAndStepState_0BC5C(arg0, 0, 0x20);
            break;
    }
}

void BattleAnim_InitializeTeleportUse(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunTeleportUseEffect, &sDefaultParticleDescriptor, 0x40, 1,
                                               0xA, 0, 0, 0);
    BattleAnim_SpawnInvisibility(0, 0xFF, 0, 0x10);
    BattleAnim_SpawnInvisibility(0x2D, 0, 0xFF, 0x20);
}

void BattleAnim_BuildEffect63DisplayList(Gfx* arg0, s32 arg1, u16 arg2) {
    UNUSED s32 pad;
    Particle* sp28 = BattleAnim_GetOwnerContextParticle(D_8006F09C);

    ParticleGfx_SetAnimatedTileSizeOnList(arg0++, 1, 0x28, 0x20, 0x20);
    ParticleGfx_SetAnimatedAuxTileSizeOnList(arg0++, -1, 0x1E, 0x20, 0x20);

    gDPPipeSync(arg0++);

    gDPSetPrimColor(arg0++, 0, 0x80, 255, 255, 255, sp28->primAlpha);
    gDPSetEnvColor(arg0++, 255, 55, 100, 255);

    gSPEndDisplayList(arg0++);
}

void BattleAnim_AllocateEffect63DisplayList(s32 arg0, unk_func_80011B94* arg1) {
    if (arg0 == 2) {
        arg1->gfx = Gfx_AllocDisplayList(sizeof(Gfx) * 30);
        BattleAnim_BuildEffect63DisplayList(arg1->gfx, arg1->node.callbackArg, D_8006F084);
    }
}

void BattleAnim_BuildEffect75DisplayList(Gfx* arg0, UNUSED s32 arg1, UNUSED u16 arg2) {
    Particle* temp_v0 = BattleAnim_GetOwnerContextParticle(D_8006F09C);

    gDPPipeSync(arg0++);

    gDPSetPrimColor(arg0++, 0, 0x80, 255, 255, 255, temp_v0->primAlpha);
    gDPSetEnvColor(arg0++, 255, 255, 100, 255);

    gSPEndDisplayList(arg0++);
}

void BattleAnim_AllocateEffect75DisplayList(s32 arg0, unk_func_80011B94* arg1) {
    if (arg0 == 2) {
        arg1->gfx = Gfx_AllocDisplayList(sizeof(Gfx) * 30);
        BattleAnim_BuildEffect75DisplayList(arg1->gfx, arg1->node.callbackArg, D_8006F084);
    }
}

void BattleAnim_InitEffects63And75Model(Particle* arg0) {
    s16 sp26 = Particle_FieldCF_GetS16_0C058(arg0);

    arg0->displayObject = BattleAnim_AllocOwnerDisplayContext(arg0);
    if (arg0->displayObject != NULL) {
        if (sp26 == 0) {
            BattleAnim_InitModelWithAnim(arg0->displayObject, 0x36, 0x37);
            Particle_Scale_SetScaled(arg0, 0.75f);
        } else {
            BattleAnim_InitModelWithAnim(arg0->displayObject, 0x61, 0x62);
            Particle_Scale_SetScaled(arg0, 1.0f);
        }
        Particle_AdvanceLifecycle(arg0);
    } else {
        Particle_DisableAndDetach(arg0);
    }
}

/*
    Moves: Rock Slide (use), Rock Throw (use), Strength (use)
    TODO: Human contributor add screenshot
*/
void BattleAnim_RunRaisingRock(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_InitEffects63And75Model(arg0);
            break;

        case 2:
            if (ModelAnim_IsFinished(arg0->displayObject) != 0) {
                Particle_AdvanceLifecycle(arg0);
            }
            break;

        case 3:
            Particle_DisableAndDetach(arg0);
            break;
    }
}

void BattleAnim_InitEffects10And50Model(Particle* arg0) {
    u16 sp26 = Particle_FieldCF_GetS16_0C058(arg0);

    arg0->displayObject = BattleAnim_AllocOwnerDisplayContext(arg0);
    if (arg0->displayObject != NULL) {
        BattleAnim_InitModelWithAnim(arg0->displayObject, 0x39, 0x3A);
        Particle_Scale_SetScaled(arg0, 0.5f);

        switch (sp26) {
            case 0:
                break;

            case 1:
                Particle_PositionOffset_AddVecScaled(arg0, -10.0f, 0.0f, 20.0f);
                break;

            case 2:
                Particle_PositionOffset_AddVecScaled(arg0, 10.0f, 0.0f, -20.0f);
                break;

            case 3:
                Particle_PositionOffset_AddVecScaled(arg0, 20.0f, 0.0f, -20.0f);
                break;

            case 4:
                Particle_PositionOffset_AddVecScaled(arg0, -20.0f, 0.0f, 20.0f);
                break;

            case 5:
                Particle_PositionOffset_AddVecScaled(arg0, 15.0f, 0.0f, -25.0f);
                break;

            case 6:
                Particle_PositionOffset_AddVecScaled(arg0, 20.0f, 0.0f, 30.0f);
                break;

            case 7:
                Particle_PositionOffset_AddVecScaled(arg0, 15.0f, 0.0f, -10.0f);
                break;

            case 8:
                Particle_Scale_SetScaled(arg0, 1.5f);
                break;
        }
        Particle_SetPrimColor(arg0, 0xFF, 0xFF, 0xFF);
        Particle_AdvanceLifecycle(arg0);
    } else {
        Particle_DisableAndDetach(arg0);
    }
}

/*
    Moves: Rock Slide (hit), Rock Throw (hit), Strength (hit)
    TODO: Human contributor add screenshot
*/
void BattleAnim_RunFallingRock(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_InitEffects10And50Model(arg0);
            break;

        case 2:
            Particle_TickDelayAndAdvanceLifecycle(arg0, 0xA);
            break;

        case 3:
            Particle_PrimR_Approach_0BAE4(arg0, 0, 0x10);
            Particle_PrimG_Approach_0BB14(arg0, 0, 0x20);
            if (ModelAnim_IsFinished(arg0->displayObject) != 0) {
                Particle_AdvanceLifecycle(arg0);
            }
            break;

        case 4:
            Particle_DisableAndDetach(arg0);
            break;
    }
}

void BattleAnim_ApplyEffects63And75SpeciesScaleOffset(Particle* particle) {
    f32 scale = 0.6f;
    f32 magnitude = 0.0f;

    switch (BattleAnim_GetOwnerSpecies(particle->pokemon)) {
        case VENUSAUR:
            scale = 1.0f;
            magnitude = 5.0f;
            break;

        case NIDOKING:
            scale = 1.0f;
            magnitude = 5.0f;
            break;

        case GOLEM:
            scale = 0.8f;
            magnitude = 5.0f;
            break;

        case GENGAR:
            scale = 0.8f;
            magnitude = 5.0f;
            break;

        case TAUROS:
            scale = 0.8f;
            magnitude = 10.0f;
            break;

        case GYARADOS:
            magnitude = 20.0f;
            break;

        case FLAREON:
            scale = 1.2f;
            magnitude = 10.0f;
            break;

        case AERODACTYL:
            scale = 1.2f;
            magnitude = 20.0f;
            break;

        case ZAPDOS:
            scale = 1.2f;
            magnitude = 15.0f;
            break;

        case DRAGONITE:
            magnitude = 10.0f;
            break;
    }

    Particle_Scale_SetScaled(particle, scale);
    Particle_Field38_AddXZFromField94YOffset180_08F38(particle, magnitude);
}

void BattleAnim_InitEffects63And75Model38(Particle* arg0) {
    arg0->displayObject = BattleAnim_AllocOwnerDisplayContext(arg0);
    if (arg0->displayObject != NULL) {
        BattleAnim_InitModel(arg0->displayObject, 0x38);
        BattleAnim_ApplyEffects63And75SpeciesScaleOffset(arg0);
        Particle_SetPrimAlpha(arg0, 0);
        Particle_AdvanceLifecycle(arg0);
    } else {
        Particle_DisableAndDetach(arg0);
    }
}

/*
    Moves: Rock Slide (use), Rock Throw (use), Strength (use)
    TODO: Human contributor add screenshot
*/
void BattleAnim_RunRockLiftingMotionEffect(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_InitEffects63And75Model38(arg0);
            break;

        case 2:
            Particle_PrimAlpha_ApproachAndStepState_0BC5C(arg0, 0xFF, 4);
            break;
    }
}

void Gfx_DrawParticleAlpha(Gfx* arg0, s32 arg1, u16 arg2) {
    Particle* temp_v0 = BattleAnim_GetOwnerContextParticle(D_8006F09C);

    gDPPipeSync(arg0++);

    gDPSetPrimColor(arg0++, 0, 0xC8, 255, 255, 255, temp_v0->primAlpha);
    gDPSetEnvColor(arg0++, 255, 155, 0, 255);

    arg0 = BattleAnim_BuildAnimatedTileDisplayListFromStruct(arg0, arg1, 0x20, 5, 1, 0, 0, 0, -1, 0, 0, 0);

    gSPEndDisplayList(arg0++);
}

void Particle_CreateDisplayList_Alpha(s32 arg0, unk_func_80011B94* arg1) {
    if (arg0 == 2) {
        arg1->gfx = Gfx_AllocDisplayList(sizeof(Gfx) * 30);
        Gfx_DrawParticleAlpha(arg1->gfx, arg1->node.callbackArg, D_8006F084);
    }
}

void Gfx_DrawParticleTexture4b(Gfx* arg0, u8* arg1, UNUSED u16 arg2) {
    Particle* temp_v0 = BattleAnim_GetOwnerContextParticle(D_8006F09C);

    gDPPipeSync(arg0++);

    gDPSetPrimColor(arg0++, 0, 0, 255, 255, 255, temp_v0->primRed);
    gDPSetEnvColor(arg0++, 255, 155, 0, 255);
    gDPSetCombineLERP(arg0++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0, 0, 0, 0, COMBINED,
                      0, 0, 0, COMBINED);
    gDPSetTextureLUT(arg0++, G_TT_NONE);
    gSPTexture(arg0++, 0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_ON);
    gDPLoadTextureBlock_4b(arg0++, arg1, G_IM_FMT_I, 32, 32, 0, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP,
                           G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);

    gSPEndDisplayList(arg0++);
}

void Particle_CreateDisplayList_Texture4b(s32 arg0, unk_func_80011B94* arg1) {
    if (arg0 == 2) {
        arg1->gfx = Gfx_AllocDisplayList(sizeof(Gfx) * 30);
        Gfx_DrawParticleTexture4b(arg1->gfx, (u8*)arg1->node.callbackArg, D_8006F084);
    }
}

void Gfx_DrawParticleGreenPrim(Gfx* arg0, u8* arg1, UNUSED u16 arg2) {
    Particle* temp_v0 = BattleAnim_GetOwnerContextParticle(D_8006F09C);

    gDPPipeSync(arg0++);

    gDPSetPrimColor(arg0++, 0, 0, 255, 255, 255, temp_v0->primGreen);
    gDPSetEnvColor(arg0++, 255, 255, 0, 255);
    gDPSetCombineLERP(arg0++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0, 0, 0, 0, COMBINED,
                      0, 0, 0, COMBINED);
    gDPSetTextureLUT(arg0++, G_TT_NONE);
    gSPTexture(arg0++, 0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_ON);
    gDPLoadTextureBlock_4b(arg0++, arg1, G_IM_FMT_I, 32, 32, 0, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP,
                           G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);

    gSPEndDisplayList(arg0++);
}

void Particle_CreateDisplayList_GreenPrim(s32 arg0, unk_func_80011B94* arg1) {
    if (arg0 == 2) {
        arg1->gfx = Gfx_AllocDisplayList(sizeof(Gfx) * 30);
        Gfx_DrawParticleGreenPrim(arg1->gfx, (u8*)arg1->node.callbackArg, D_8006F084);
    }
}

void ParticleEffect_RegisterHandlers_Default(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunRaisingRock, &sDefaultParticleDescriptor, 0, 1, 0xA, 0,
                                               0, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunRockLiftingMotionEffect, &sDefaultParticleDescriptor, 0,
                                               1, 0xA, 0, 0, 0);
}

void BattleAnim_InitializeRockSlideRockThrowHit(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunFallingRock, &sDefaultParticleDescriptor, 0, 1, 0xA, 0,
                                               1, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(2, BattleAnim_RunFallingRock, &sDefaultParticleDescriptor, 0, 1, 0xA, 0,
                                               2, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(5, BattleAnim_RunFallingRock, &sDefaultParticleDescriptor, 0, 1, 0xA, 0,
                                               3, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(8, BattleAnim_RunFallingRock, &sDefaultParticleDescriptor, 0, 1, 0xA, 0,
                                               0, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(9, BattleAnim_RunFallingRock, &sDefaultParticleDescriptor, 0, 1, 0xA, 0,
                                               5, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0xA, BattleAnim_RunFallingRock, &sDefaultParticleDescriptor, 0, 1, 0xA,
                                               0, 6, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0xD, BattleAnim_RunFallingRock, &sDefaultParticleDescriptor, 0, 1, 0xA,
                                               0, 7, 0);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(
        0xA, 3, 2, BattleAnim_CallbackSharedDescriptors3EAnd3FAnimatedRiseFade, &gBattleAnimParticleDescriptors[0x3F],
        0, 0x10, 0xA, 0, 0x11, 0);
}

void BattleAnim_InitializeStrengthUse(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunRaisingRock, &sDefaultParticleDescriptor, 0, 1, 0xA, 0,
                                               1, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunRockLiftingMotionEffect, &sDefaultParticleDescriptor, 0,
                                               1, 0xA, 0, 0, 0);
}

void BattleAnim_InitializeStrengthHit(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunFallingRock, &sDefaultParticleDescriptor, 0, 1, 0xA, 0,
                                               8, 0);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(
        0xA, 3, 2, BattleAnim_CallbackSharedDescriptors3EAnd3FAnimatedRiseFade, &gBattleAnimParticleDescriptors[0x3E],
        0, 0x10, 0xA, 0, 0x11, 0);
}

void BattleAnim_InitializeEggBombUse(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackInitModelAnimWait, &sDefaultParticleDescriptor, 0,
                                               1, 0xA, 0, 0x23, 0);
}

void BattleAnim_InitializeSoftBoiledUse(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackInitModelAnimWait, &sDefaultParticleDescriptor, 0,
                                               1, 0xA, 0, 0x24, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(8, BattleAnim_CallbackInitModelAnimWait, &sDefaultParticleDescriptor, 0,
                                               1, 0xA, 1, 0x24, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0x10, BattleAnim_CallbackInitModelAnimWait, &sDefaultParticleDescriptor,
                                               0, 1, 0xA, 2, 0x24, 0);
    BattleAnim_SpawnOwnerModelTintPulseDetach(0x5F, 0, 0xA, 0, 0xFF, 8);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0x5F, 8, 0xC, BattleAnim_RunSparkleHit,
                                                        &gBattleAnimParticleDescriptors[0x42], 0, 8, 9, 0, 0x17, 6);
}

void BattleAnim_SetupStrongWinds(Particle* arg0) {
    arg0->displayObject = BattleAnim_AllocOwnerDisplayContext(arg0);
    if (arg0->displayObject != NULL) {
        BattleAnim_InitModel(arg0->displayObject, 0x60);
        Particle_FieldCA_SetU8_0BECC(arg0, 7);
        Particle_SetFlags(arg0, 0x200);
        Particle_SetScale(arg0, 3.3f);
        Particle_SetPrimAlpha(arg0, 0);
        Particle_AdvanceLifecycle(arg0);
    } else {
        Particle_DisableAndDetach(arg0);
    }
}

/*
    Moves: Gust (use), Razor Wind (use), Whirlwind (use)
    TODO: Human contributor add screenshot
*/
void BattleAnim_RunStrongWinds(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SetupStrongWinds(arg0);
            break;

        case 2:
            Particle_PrimAlpha_Approach_0BC2C(arg0, 0x9B, 8);
            break;

        case 3:
            Particle_MarkInactive(arg0);
            break;
    }

    if (Particle_IsRunning(arg0) != 0) {
        BattleAnim_GetPointAlongCameraRay(&arg0->motionOffset, 200.0f);
    }
}

void Gfx_DrawParticleCyanEnv(Gfx* arg0, arg1_func_8434E21C* arg1, UNUSED u16 arg2) {
    BattleAnim_GetOwnerContextParticle(D_8006F09C);

    gDPPipeSync(arg0++);
    gDPSetEnvColor(arg0++, 155, 255, 255, 255);

    arg0 = BattleAnim_BuildAnimatedTileDisplayListFromStruct(arg0, arg1, 0x20, 5, 2, 1, 0xE, 0xF, 0, 4, 0xC, 5);

    gSPEndDisplayList(arg0++);
}

void Particle_CreateDisplayList_CyanEnv(s32 arg0, unk_func_80011B94* arg1) {
    if (arg0 == 2) {
        arg1->gfx = Gfx_AllocDisplayList(sizeof(Gfx) * 30);
        Gfx_DrawParticleCyanEnv(arg1->gfx, (arg1_func_8434E21C*)arg1->node.callbackArg, D_8006F084);
    }
}

void Gfx_DrawParticleBluePrim(Gfx* arg0, arg1_func_8434E21C* arg1, UNUSED u16 arg2) {
    Particle* temp_v0 = BattleAnim_GetOwnerContextParticle(D_8006F09C);

    gDPPipeSync(arg0++);
    gDPSetPrimColor(arg0++, 0, 0x80, 255, 255, 255, temp_v0->primAlpha);
    gDPSetEnvColor(arg0++, 0, 255, 255, 255);

    arg0 = BattleAnim_BuildAnimatedTileDisplayListFromStruct(arg0, arg1, 0x20, 5, -3, -5, 0xD, 3, 0, -2, 0xF, 2);

    gSPEndDisplayList(arg0++);
}

void Particle_CreateDisplayList_BluePrim(s32 arg0, unk_func_80011B94* arg1) {
    if (arg0 == 2) {
        arg1->gfx = Gfx_AllocDisplayList(sizeof(Gfx) * 30);
        Gfx_DrawParticleBluePrim(arg1->gfx, (arg1_func_8434E21C*)arg1->node.callbackArg, D_8006F084);
    }
}

/*
    Full screen overlay for gust, razor wind, and whirlwind
*/
void BattleAnim_InitializeStrongWind(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackInitModelAnimWait, &sDefaultParticleDescriptor, 0,
                                               1, 0xE, 0, 0x25, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunStrongWinds, &sDefaultParticleDescriptor, 0, 1, 0x14, 0,
                                               0, 0);
}

// initializes charging razor wind
void BattleAnim_InitializeRazorWindUse(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackInitModelAnimWait, &sDefaultParticleDescriptor, 0,
                                               1, 0xE, 0, 0x25, 0);
}

void BattleAnim_ApplySpeciesXZOffsetVariantA(Particle* arg0) {
    f32 var_fs0 = 0.0f;

    switch (BattleAnim_GetOwnerSpecies(arg0->pokemon)) {
        case CHARMELEON:
            Particle_Field38_AddXZFromField94YOffset180_08F38(arg0, 10.0f);
            break;

        case BUTTERFREE:
            var_fs0 = 20.0f;
            break;

        case WEEDLE:
            var_fs0 = -5.0f;
            Particle_Field38_AddXZFromField94YOffset180_08F38(arg0, 15.0f);
            break;

        case MEOWTH:
            var_fs0 = -10.0f;
            break;

        case GEODUDE:
            var_fs0 = 10.0f;
            break;

        case PONYTA:
            var_fs0 = 10.0f;
            Particle_PositionOffset_AddXZFromRotationY(arg0, 10.0f);
            break;

        case SHELLDER:
            var_fs0 = -5.0f;
            Particle_PositionOffset_AddXZFromRotationY(arg0, 5.0f);
            break;

        case EXEGGCUTE:
            var_fs0 = -5.0f;
            break;

        case HITMONLEE:
            var_fs0 = 15.0f;
            break;

        case ZAPDOS:
            var_fs0 = 15.0f;
            break;

        case DRAGONAIR:
            var_fs0 = -15.0f;
            break;

        case MEW:
            var_fs0 = 20.0f;
            break;
    }

    if (var_fs0 != 0.0f) {
        Particle_PositionOffset_AddYScaled(arg0, var_fs0);
    }
}

void BattleAnim_RunBoomUseEffect1(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SelectParticleModelFrames(arg0, 0);
            break;

        case 2:
            Particle_TickDelayAndAdvanceLifecycle(arg0, arg0->unk_A6);
            break;

        case 3:
            Particle_DisableAndDetach(arg0);
            break;
    }
}

void BattleAnim_SetupBoomUseEffect2(Particle* arg0) {
    Particle_Scale_SetScaled(arg0, 2.0f);
    Particle_Field38_AddXZFromField94YOffset180_08F38(arg0, 10.0f);
    ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, Particle_FieldCF_GetS16_0C058(arg0));
    Particle_SetPrimAlpha(arg0, 0xC8);
    Particle_SetTextureFrame(arg0, 1);
    Particle_Rotation_SetZ(arg0, ParticleMath_RandomRange(0x10000));
    Particle_AdvanceLifecycle(arg0);
}

void BattleAnim_RunBoomUseEffect2(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SetupBoomUseEffect2(arg0);
            break;

        case 2:
            Particle_Scale_ApproachAndStepState(arg0, 10.0f, 1.0f);
            break;

        case 3:
            Particle_Scale_ApproachAndStepState(arg0, 0.0f, 1.0f);
            Particle_PrimAlpha_Approach_0BC2C(arg0, 0x40, 0x20);
            break;

        case 4:
            Particle_DisableAndDetach(arg0);
            break;
    }
}

void BattleAnim_SetupBoomUseEffect3(Particle* arg0) {
    UNUSED s16 pad;
    s16 sp34;
    Vec3s sp2C;
    UNUSED s32 pad2[3];

    Particle_FieldAC_GetS16_0C038(arg0);
    sp34 = Particle_FieldCF_GetS16_0C058(arg0);
    Particle_SetRandomPositionOffsetXYZ(arg0, 5, 5, 5);
    Particle_Scale_SetScaled(arg0, 1.5f);
    Particle_StepMagnitude_SetScaled(arg0, 1.5f);
    sp2C.x = ParticleMath_RandomRange(0x2000) - 0x1000;
    sp2C.y = ParticleMath_RandomRange(0x10000);
    sp2C.z = 0;
    Particle_Rotation_AddVecFromVec3s(arg0, sp2C);
    Particle_AddRotationTargetXY(arg0, sp2C.x, sp2C.y);
    Particle_RotationStep_SetXY(arg0, 0, 0);
    ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, sp34);
    Particle_SetPrimAlpha(arg0, 0x80);
    Particle_FieldA6_SetS16_0BCA8(arg0, arg0->unk_AC * 2);
    Particle_DisableRendering(arg0);
    Particle_AdvanceLifecycle(arg0);
}

void BattleAnim_RunBoomUseEffect3(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SetupBoomUseEffect3(arg0);
            break;

        case 2:
            if (Particle_FieldA6_DecrementToZeroStep1AndStepState_0BDD0(arg0) != 0) {
                Particle_FieldA6_SetS16_0BCA8(arg0, 0xA);
                Particle_EnableRendering(arg0);
            }
            break;

        case 3:
            Particle_AnimateFramesForwardAndAdvanceLifecycle(arg0, 0, 7, 1, 2, 0);
            Particle_Scale_Approach(arg0, 2.5f, 0.25f);
            Particle_AddMotionOffsetFromRotationTemplate1(arg0);
            Particle_PositionOffset_AddYScaled(arg0, 0.5f);
            if (Particle_FieldA6_DecrementToZeroStep1_0BDAC(arg0) != 0) {
                Particle_PrimAlpha_Approach_0BC2C(arg0, 0x20, 0x10);
                Particle_PrimG_Approach_0BB14(arg0, 0, 0x14);
                Particle_EnvR_Approach_0BB90(arg0, 0, 0x14);
            }
            break;

        case 4:
            Particle_MarkInactive(arg0);
            break;
    }
}

void BattleAnim_SetupBoomUseEffect4(Particle* arg0) {
    UNUSED s32 pad[2];
    UNUSED s16 pad2;
    s16 sp24;

    Particle_FieldAC_GetS16_0C038(arg0);
    sp24 = Particle_FieldCF_GetS16_0C058(arg0);
    Particle_FieldCE_GetS32_0C040(arg0);
    Particle_Scale_SetScaled(arg0, 1.0f);
    Particle_SetRandomPositionOffsetXYZ(arg0, 0xF, 0xF, 0x14);
    Particle_StepMagnitude_SetScaled(arg0, (ParticleMath_RandomRange(0x32) * 0.02f) + 1.0f);
    ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, sp24);
    Particle_SetPrimAlpha(arg0, 0x80);
    Particle_DisableRendering(arg0);
    Particle_AdvanceLifecycle(arg0);
}

void BattleAnim_RunBoomUseEffect4(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SetupBoomUseEffect4(arg0);
            break;

        case 2:
            if (Particle_FieldA6_DecrementToZeroStep1AndStepState_0BDD0(arg0) != 0) {
                Particle_EnableRendering(arg0);
                Particle_FieldA6_SetS16_0BCA8(arg0, 5);
            }
            break;

        case 3:
            Particle_AnimateFramesForwardAndAdvanceLifecycle(arg0, 0, 7, 1, 2, 0);
            Particle_AddVerticalMotionScalar(arg0);
            if (Particle_FieldA6_DecrementToZeroStep1_0BDAC(arg0) != 0) {
                Particle_PrimG_Approach_0BB14(arg0, 0, 0x14);
                Particle_EnvR_Approach_0BB90(arg0, 0, 0x14);
                Particle_PrimAlpha_Approach_0BC2C(arg0, 0x20, 4);
            }
            break;

        case 4:
            Particle_MarkInactive(arg0);
            break;
    }
}

void Gfx_DrawParticleCustomColors(Gfx* arg0, arg1_func_8434E21C* arg1, UNUSED u16 arg2) {
    Particle* temp_v0 = BattleAnim_GetOwnerContextParticle(D_8006F09C);

    gDPPipeSync(arg0++);

    gDPSetPrimColor(arg0++, 0, 0x78, temp_v0->primRed, temp_v0->primGreen, temp_v0->primBlue, temp_v0->primAlpha);
    gDPSetEnvColor(arg0++, temp_v0->envRed, temp_v0->envGreen, temp_v0->envBlue, temp_v0->unk_B0);
    gDPSetCombineLERP(arg0++, TEXEL1, TEXEL0, PRIM_LOD_FRAC, TEXEL0, TEXEL1, TEXEL0, PRIM_LOD_FRAC, TEXEL0, PRIMITIVE,
                      ENVIRONMENT, COMBINED, ENVIRONMENT, COMBINED, 0, PRIMITIVE, ENVIRONMENT);

    arg0 = BattleAnim_BuildAnimatedTileDisplayListFromStruct(arg0, arg1, 0x20, 5, 2, 0xA, 0xD, 0xF, -2, 5, 0xE, 0xF);

    gSPEndDisplayList(arg0++);
}

void Particle_CreateDisplayList_CustomColors(s32 arg0, unk_func_80011B94* arg1) {
    if (arg0 == 2) {
        arg1->gfx = Gfx_AllocDisplayList(sizeof(Gfx) * 30);
        Gfx_DrawParticleCustomColors(arg1->gfx, (arg1_func_8434E21C*)arg1->node.callbackArg, D_8006F084);
    }
}

void BattleAnim_RunBoomUseEffect5(Particle* arg0) {
    Particle_FieldCE_GetS32_0C040(arg0);

    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SelectParticleModelFrames(arg0, 2);
            Particle_Scale_SetScaled(arg0, 0.5f);
            Particle_FieldB0_SetS16_0BFEC(arg0, 0x64);
            ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, 0x17);
            Particle_FieldA6_SetS16_0BCA8(arg0, 5);
            break;

        case 2:
            Particle_Scale_Approach(arg0, 7.0f, 0.25f);
            if (Particle_FieldA6_DecrementToZeroStep1AndStepState_0BDD0(arg0) != 0) {
                Particle_FieldA6_SetS16_0BCA8(arg0, 5);
            }
            break;

        case 3:
            Particle_Scale_Approach(arg0, 7.0f, 0.25f);
            ParticleGfx_ApproachPrimEnvPalettePair(arg0, 0x1A, 0x19);
            if (Particle_FieldA6_DecrementToZeroStep1_0BDAC(arg0) != 0) {
                Particle_FieldB0_Approach_0C000(arg0, 0, 8);
                Particle_PrimAlpha_ApproachAndStepState_0BC5C(arg0, 0, 0x10);
            }
            break;

        case 4:
            Particle_MarkInactive(arg0);
            break;
    }
}

void BattleAnim_RunBoomUseEffect6(Particle* arg0) {
    s16 sp26 = Particle_FieldCE_GetS32_0C040(arg0);

    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SelectParticleModelFrames(arg0, 2);
            Particle_Scale_SetScaled(arg0, 0.5f);
            Particle_FieldB0_SetS16_0BFEC(arg0, 0x64);
            ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, 0x17);
            Particle_FieldA6_SetS16_0BCA8(arg0, 5);

            switch (sp26) {
                case 0:
                    Particle_PositionOffset_SetXScaled(arg0, 15.0f);
                    Particle_PositionOffset_SetYScaled(arg0, 15.0f);
                    break;

                case 1:
                    Particle_PositionOffset_SetXScaled(arg0, -15.0f);
                    Particle_PositionOffset_SetZScaled(arg0, 15.0f);
                    Particle_PositionOffset_SetYScaled(arg0, -10.0f);
                    break;

                case 2:
                    Particle_PositionOffset_SetXScaled(arg0, -10.0f);
                    Particle_PositionOffset_SetZScaled(arg0, -15.0f);
                    break;
            }
            break;

        case 2:
            Particle_Scale_Approach(arg0, 5.0f, 0.15f);
            if (Particle_FieldA6_DecrementToZeroStep1AndStepState_0BDD0(arg0) != 0) {
                Particle_FieldA6_SetS16_0BCA8(arg0, 5);
            }
            break;

        case 3:
            Particle_Scale_Approach(arg0, 5.0f, 0.15f);
            ParticleGfx_ApproachPrimEnvPalettePair(arg0, 0x1A, 0x19);
            if (Particle_FieldA6_DecrementToZeroStep1_0BDAC(arg0) != 0) {
                Particle_FieldB0_Approach_0C000(arg0, 0, 8);
                Particle_PrimAlpha_ApproachAndStepState_0BC5C(arg0, 0, 0x10);
            }
            break;

        case 4:
            Particle_MarkInactive(arg0);
            break;
    }
}

void BattleAnim_RunBoomHitEffect1(Particle* arg0) {
    Particle_FieldCE_GetS32_0C040(arg0);

    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SelectParticleModelFrames(arg0, 2);
            Particle_Scale_SetScaled(arg0, 0.25f);
            Particle_FieldB0_SetS16_0BFEC(arg0, 0x64);
            ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, 0x17);
            Particle_FieldA6_SetS16_0BCA8(arg0, 5);
            Particle_PositionOffset_AddXZFromRotationY(arg0, 30.0f);
            break;

        case 2:
            Particle_Scale_Approach(arg0, 5.0f, 0.3f);
            if (Particle_FieldA6_DecrementToZeroStep1AndStepState_0BDD0(arg0) != 0) {
                Particle_FieldA6_SetS16_0BCA8(arg0, 5);
            }
            break;

        case 3:
            Particle_Scale_Approach(arg0, 5.0f, 0.3f);
            ParticleGfx_ApproachPrimEnvPalettePair(arg0, 0x1A, 0x19);
            if (Particle_FieldA6_DecrementToZeroStep1_0BDAC(arg0) != 0) {
                Particle_FieldB0_Approach_0C000(arg0, 0, 8);
                Particle_PrimAlpha_ApproachAndStepState_0BC5C(arg0, 0, 0x10);
            }
            break;

        case 4:
            Particle_MarkInactive(arg0);
            break;
    }
}

void BattleAnim_SetupBoomHitEffect2(Particle* arg0) {
    UNUSED s32 pad[2];
    s16 sp26 = Particle_FieldAC_GetS16_0C038(arg0);

    Particle_FieldCE_GetS32_0C040(arg0);
    Particle_FieldCF_GetS16_0C058(arg0);
    Particle_FieldA6_SetS16_0BCA8(arg0, sp26 * 2);
    ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, Particle_FieldCF_GetS16_0C058(arg0));
    Particle_Scale_SetScaled(arg0, 1.2f);
    Particle_SetScaleParameter20(arg0, 1.0f);
    Particle_SetScaleParameter24(arg0, 0.02f);
    Particle_SetRandomPositionOffsetXYZ(arg0, 5, 0xF, 0xF);
    Particle_PositionOffset_AddYScaled(arg0, 10.0f);
    Particle_StepMagnitude_SetScaled(arg0, (ParticleMath_RandomRange(0xA) * 0.5f) + 8.0f);
    ParticleGfx_RecolorPrim(arg0, 0x19);
    ParticleGfx_RecolorEnv(arg0, 0x19);
    Particle_SetPrimAlpha(arg0, 0xC8);
    Particle_FieldAE_SetS16_0BF4C(arg0, 4);
    Particle_DisableRendering(arg0);
    Particle_AdvanceLifecycle(arg0);
}

void BattleAnim_RunBoomHitEffect2(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SetupBoomHitEffect2(arg0);
            break;

        case 2:
            if (Particle_FieldA6_DecrementToZeroStep1AndStepState_0BDD0(arg0) != 0) {
                Particle_EnableRendering(arg0);
                Particle_FieldA6_SetS16_0BCA8(arg0, 4);
            }
            break;

        case 3:
            Particle_ApproachScaleUsingFields20And24(arg0);
            Particle_AnimateFramesForwardAndAdvanceLifecycle(arg0, 1, 7, 1, 2, 0);
            Particle_AddVelocityXZFromRotationYPlusHalfTurn(arg0);
            Particle_PrimG_Approach_0BB14(arg0, 0, 0x20);
            Particle_ApproachEnvGreen(arg0, 0, 0x20);
            if (Particle_FieldA6_DecrementToZeroStep1_0BDAC(arg0) != 0) {
                break;
            }
            break;

        case 4:
            Particle_MarkInactive(arg0);
            break;
    }
}

void BattleAnim_SetupBoomHitEffect3(Particle* arg0) {
    UNUSED s32 pad[2];
    s16 sp26 = Particle_FieldAC_GetS16_0C038(arg0);
    UNUSED s16 pad2;
    s16 sp22;

    Particle_FieldCE_GetS32_0C040(arg0);
    sp22 = Particle_FieldCF_GetS16_0C058(arg0);
    Particle_FieldA6_SetS16_0BCA8(arg0, sp26 * 2);
    ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, Particle_FieldCF_GetS16_0C058(arg0));
    Particle_Scale_SetScaled(arg0, 1.0f);
    Particle_SetScaleParameter20(arg0, 0.5f);
    Particle_SetScaleParameter24(arg0, 0.01f);
    Particle_SetRandomPositionOffsetXYZ(arg0, 0xA, 0, 0xF);
    Particle_PositionOffset_AddXZFromRotationY(arg0, 10.0f);
    Particle_PositionOffset_AddYScaled(arg0, 5.0f);
    Particle_StepMagnitude_SetScaled(arg0, (ParticleMath_RandomRange(0xA) * 0.5f) + 8.0f);
    ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, sp22);
    Particle_SetPrimAlpha(arg0, 0xB4);
    Particle_FieldAE_SetS16_0BF4C(arg0, 4);
    Particle_DisableRendering(arg0);
    Particle_AdvanceLifecycle(arg0);
}

void BattleAnim_RunBoomHitEffect3(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SetupBoomHitEffect3(arg0);
            break;

        case 2:
            if (Particle_FieldA6_DecrementToZeroStep1AndStepState_0BDD0(arg0) != 0) {
                Particle_EnableRendering(arg0);
                Particle_FieldA6_SetS16_0BCA8(arg0, 4);
            }
            break;

        case 3:
            Particle_PrimAlpha_ApproachAndStepState_0BC5C(arg0, 0x40, 0x10);
            if (Particle_FieldA6_DecrementToZeroStep1_0BDAC(arg0) != 0) {
                ParticleGfx_ApproachPrimEnvPalettePair(arg0, 0x16, 0x20);
            }
            Particle_StepMagnitude_Approach(arg0, 4.0f, 0.5f);
            Particle_AddVelocityXZFromRotationYPlusHalfTurn(arg0);
            break;

        case 4:
            Particle_MarkInactive(arg0);
            break;
    }

    if (Particle_IsRenderingEnabled(arg0) != 0) {
        Particle_ApproachScaleUsingFields20And24(arg0);
        Particle_AnimateFramesForward(arg0, 0, 7, 1, 2, 0);
    }
}

void BattleAnim_InitializeBoomUse(void) {
    BattleAnim_SpawnGlobalTintColorFadeDetach(0, 0x10, 6);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunBoomUseEffect1, &sDefaultParticleDescriptor, 0x19, 1,
                                               0xE, 0, 0x27, 0);
    BattleAnim_SpawnDescriptor25AlphaFadeInHold(0, 0, 4, 0x1C, 0x80);
    BattleAnim_CreateEffectSlotForCurrentOwner(0x16, BattleAnim_RunBoomUseEffect2,
                                               &gBattleAnimParticleDescriptors[0x54], 0, 1, 0xC, 0, 0x25, 0);
    BattleAnim_SpawnDescriptor25AlphaHoldFadeOut(0x1A, 3, 0x20, 0x1C, 0x96);
    BattleAnim_CreateEffectSlotForCurrentOwner(0x1B, BattleAnim_RunBoomUseEffect5, &sDefaultParticleDescriptor, 0, 1, 9,
                                               0, 0x21, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0x1E, BattleAnim_RunBoomUseEffect6, &sDefaultParticleDescriptor, 0, 1, 9,
                                               0, 0x21, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0x22, BattleAnim_RunBoomUseEffect6, &sDefaultParticleDescriptor, 0, 1, 9,
                                               0, 0x21, 1);
    BattleAnim_CreateEffectSlotForCurrentOwner(0x26, BattleAnim_RunBoomUseEffect6, &sDefaultParticleDescriptor, 0, 1, 9,
                                               0, 0x21, 2);
    BattleAnim_CreateEffectSlotForCurrentOwner(0x28, BattleAnim_RunBoomUseEffect3,
                                               &gBattleAnimParticleDescriptors[0x48], 0, 6, 0x10, 9, 0x1A, 0);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0x32, 2, 2, BattleAnim_RunBoomUseEffect4,
                                                        &gBattleAnimParticleDescriptors[0x4A], 0, 1, 9, 0, 0x1A, 0);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0x33, 2, 2, BattleAnim_RunBoomUseEffect4,
                                                        &gBattleAnimParticleDescriptors[0x4A], 0, 1, 9, 0, 0x1A, 0);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0x34, 2, 2, BattleAnim_RunBoomUseEffect4,
                                                        &gBattleAnimParticleDescriptors[0x4A], 0, 1, 9, 0, 0x1A, 0);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0x36, 2, 2, BattleAnim_RunBoomUseEffect4,
                                                        &gBattleAnimParticleDescriptors[0x4A], 0, 1, 9, 0, 0x1A, 0);
    BattleAnim_SpawnOwnerModelTintRampDetach(0x16, 0xA, 0, 0xFF, 0x40);
    BattleAnim_SpawnOwnerModelTintRampDetach(0x24, 0xA, 0xFF, 0xDC, 0xC);
    BattleAnim_SpawnOwnerModelTintPaletteApproachInactiveAlt(0x28, 0xA, 0x19, 0x10, 0xDC);
    BattleAnim_SpawnOwnerModelTintPaletteApproachInactiveAlt(0x38, 0x19, 0x13, 0x10, 0xDC);
    BattleAnim_SpawnOwnerModelTintPaletteApproachInactiveAlt(0x40, 0x13, 0x10, 0x10, 0xDC);
    BattleAnim_SpawnOwnerModelTintRampDetach(0x48, 0x10, 0xDC, 0xB4, 6);
}

void BattleAnim_InitializeBoomHit(void) {
    BattleAnim_SpawnGlobalTintColorFadeDetach(0, 0xFF, 6);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunBoomHitEffect1, &sDefaultParticleDescriptor, 0, 1, 0xB,
                                               0, 0x21, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(4, BattleAnim_RunBoomHitEffect1, &sDefaultParticleDescriptor, 0, 1, 0xB,
                                               0, 0x21, 0);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0xA, 8, 4, BattleAnim_CallbackInitModelAnimWait,
                                                        &sDefaultParticleDescriptor, 0, 1, 0xC, 0, 0x2B, 0);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0xC, 8, 5, BattleAnim_RunBoomSmallExplosion,
                                                        &gBattleAnimParticleDescriptors[0x46], 0, 5, 0x10, 9, 0x48, 0);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0xC, 4, 0xA, BattleAnim_RunBoomHitEffect2,
                                                        &gBattleAnimParticleDescriptors[0x4A], 0, 4, 0xB, 9, 0, 0);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0xC, 4, 0xA, BattleAnim_RunBoomHitEffect3,
                                                        &gBattleAnimParticleDescriptors[0x4F], 0, 4, 0xE, 9, 0x1A, 0);
    BattleAnim_SpawnOwnerModelTintRampDetach(3, 0xA, 0, 0xFF, 0x40);
    BattleAnim_SpawnOwnerModelTintRampDetach(0xA, 0xA, 0xFF, 0xE6, 5);
    BattleAnim_SpawnOwnerModelTintPaletteApproachInactiveAlt(0x10, 0xA, 0x19, 0x10, 0xDC);
    BattleAnim_SpawnOwnerModelTintPaletteApproachInactiveAlt(0x18, 0x19, 0xB, 0x10, 0xD2);
    BattleAnim_SpawnOwnerModelTintPaletteApproachInactiveAlt(0x28, 0xB, 0x10, 0x10, 0xC8);
    BattleAnim_SpawnOwnerModelTintRampDetach(0x30, 0x10, 0xC8, 0xB4, 6);
}

void func_84348C6C(UNUSED s32 arg0, UNUSED s32 arg1) {
}

void ParticleEffect_Noop(UNUSED s32 arg0, UNUSED s32 arg1) {
}

void BattleAnim_SetupBitingEffect(Particle* arg0) {
    s16 sp26 = Particle_FieldCF_GetS16_0C058(arg0);

    arg0->displayObject = BattleAnim_AllocParticleDisplayContext(arg0);
    if (arg0->displayObject != NULL) {
        if (sp26 == 0) {
            BattleAnim_InitModel(arg0->displayObject, 0x55);
        } else {
            BattleAnim_InitModel(arg0->displayObject, 0x63);
        }
        BattleAnim_BindModelAnim(arg0->displayObject, 0x56);
        Particle_SetFlags(arg0, 0x200);
        Particle_FieldCA_SetU8_0BECC(arg0, 7);
        Particle_SetScale(arg0, 1.0f);
        ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, 0x24);
        Particle_SetPrimAlpha(arg0, 0);
        Particle_AdvanceLifecycle(arg0);
    } else {
        Particle_DisableAndDetach(arg0);
    }
}

/*
    Moves: Bite (use), Clamp (use), Guillotine (use), Hyper Fang (use), Super Fang (use), Vice Grip (use)
    TODO: Human contributor add screenshot
*/
void BattleAnim_RunBitingEffect(Particle* arg0) {
    s16 sp26 = Particle_FieldCF_GetS16_0C058(arg0);
    s32 sp20 = 0;
    f32 var_fv0;

    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SetupBitingEffect(arg0);
            break;

        case 2:
            Particle_TickDelayAndAdvanceLifecycle(arg0, 0xE);
            Particle_PrimG_Approach_0BB14(arg0, 0xFF, 7);
            Particle_PrimB_Approach_0BB44(arg0, 0xFF, 0x13);
            Particle_ApproachEnvGreen(arg0, 0xFF, 0x13);
            Particle_PrimAlpha_Approach_0BC2C(arg0, 0xFF, 0x13);
            break;

        case 3:
            Particle_TickDelayAndAdvanceLifecycle(arg0, 0x10);
            Particle_PrimB_Approach_0BB44(arg0, 0, 0x11);
            Particle_ApproachEnvGreen(arg0, 0, 0x11);
            Particle_PrimAlpha_Approach_0BC2C(arg0, 0, 0x11);
            break;

        case 4:
            if (ModelAnim_IsFinished(arg0->displayObject) != 0) {
                Particle_MarkInactive(arg0);
            }
            break;
    }

    if (Particle_IsRunning(arg0) != 0) {
        if (BattleAnim_GetOwnerSpecies(arg0->pokemon) == 0x5F) {
            sp20 = 1;
        } else if (BattleAnim_GetOwnerSpecies(arg0->pokemon) == 0x82) {
            sp20 = 1;
        }

        if (sp26 == 0) {
            if (sp20 != 0) {
                var_fv0 = 120.0f;
            } else {
                var_fv0 = 170.0f;
            }
            BattleAnim_GetPointAlongCameraRay(&arg0->motionOffset, var_fv0);
        } else {
            if (sp20 != 0) {
                var_fv0 = 90.0f;
            } else {
                var_fv0 = 140.0f;
            }
            BattleAnim_GetPointAlongCameraRay(&arg0->motionOffset, var_fv0);
        }
    }
}

void Gfx_DrawParticleFromTempColors(Gfx* arg0, s32 arg1, u16 arg2) {
    Particle* temp_v0 = BattleAnim_GetOwnerContextParticle(D_8006F09C);

    gDPPipeSync(arg0++);

    gDPSetPrimColor(arg0++, 0, 0, temp_v0->primRed, temp_v0->primGreen, temp_v0->primBlue, temp_v0->primAlpha);
    gDPSetEnvColor(arg0++, temp_v0->envRed, temp_v0->envGreen, temp_v0->envBlue, 0);

    arg0 = BattleAnim_BuildAnimatedTileDisplayListFromStruct(arg0, arg1, 0x20, 5, 0, 0, 0, 0, 0, 0, 0, 0);

    gSPEndDisplayList(arg0++);
}

void Particle_CreateDisplayList_TempColors(s32 arg0, unk_func_80011B94* arg1) {
    if (arg0 == 2) {
        arg1->gfx = Gfx_AllocDisplayList(sizeof(Gfx) * 30);
        Gfx_DrawParticleFromTempColors(arg1->gfx, arg1->node.callbackArg, D_8006F084);
    }
}

void BattleAnim_InitializeClampViceGripUse(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunBitingEffect, &sDefaultParticleDescriptor, 0, 1, 0x14,
                                               0, 0, 0);
}

// initializes using guillotine
void BattleAnim_InitializeGuillotineUse(void) {
    BattleAnim_SpawnGlobalTintColorFadeDetach(0, 0x20, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunBitingEffect, &sDefaultParticleDescriptor, 0, 1, 0x14,
                                               0, 0, 0);
}

/*
    Moves: Bite (use), Hyper Fang (use), Super Fang (use)
    TODO: Human contributor add screenshot
*/
void BattleAnim_InitializeBitingMoveUse(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunBitingEffect, &sDefaultParticleDescriptor, 0, 1, 0x14,
                                               0, 1, 0);
}

/*
    Moves: Bite (hit), Clamp (hit), Hyper Fang (hit), Super Fang (hit), Vice Grip (hit)
    TODO: Human contributor add screenshot
*/
void BattleAnim_InitializeBitingMoveHit(void) {
    BattleAnim_InitializeBitingMoveEndEffect();
}

// initializes being hit by guillotine
void BattleAnim_InitializeGuillotineHit(void) {
    BattleAnim_SpawnOwnerModelTintRampDetach(0, 0xC, 0, 0xFF, 0x40);
    BattleAnim_InitializeBitingMoveEndEffect();
    BattleAnim_SpawnOwnerModelTintRampDetach(0x30, 0xC, 0xFF, 0, 2);
}

void Gfx_DrawParticleDualTileDiagonal4(Gfx* arg0, u8* arg1, UNUSED u16 arg2) {
    BattleAnim_GetOwnerContextParticle(D_8006F09C);
    arg0 = BattleAnim_BuildAnimatedTileDisplayList(arg0, arg1, 0x20, 5, -4, -4, 0xD, 6, 4, 4, 0xF, 1);

    gSPEndDisplayList(arg0++);
}

void Particle_CreateDisplayList_DualTileDiagonal4(s32 arg0, unk_func_80011B94* arg1) {
    if (arg0 == 2) {
        arg1->gfx = Gfx_AllocDisplayList(sizeof(Gfx) * 30);
        Gfx_DrawParticleDualTileDiagonal4(arg1->gfx, (u8*)arg1->node.callbackArg, D_8006F084);
    }
}

void Gfx_DrawParticleDualTileAntiDiagonal1(Gfx* arg0, u8* arg1, UNUSED u16 arg2) {
    BattleAnim_GetOwnerContextParticle(D_8006F09C);
    arg0 = BattleAnim_BuildAnimatedTileDisplayList(arg0, arg1, 0x20, 5, 1, -1, 0xE, 0xE, -1, 1, 2, 2);

    gSPEndDisplayList(arg0++);
}

void Particle_CreateDisplayList_DualTileAntiDiagonal1(s32 arg0, unk_func_80011B94* arg1) {
    if (arg0 == 2) {
        arg1->gfx = Gfx_AllocDisplayList(sizeof(Gfx) * 30);
        Gfx_DrawParticleDualTileAntiDiagonal1(arg1->gfx, (u8*)arg1->node.callbackArg, D_8006F084);
    }
}

// initializes using swords dance
void BattleAnim_InitializeSwordsDanceUse(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackInitModelAnimWait, &sDefaultParticleDescriptor, 0,
                                               1, 2, 0, 0x28, 0);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(4, 8, 0xC, BattleAnim_RunSparkleHit,
                                                        &gBattleAnimParticleDescriptors[0x42], 0, 8, 9, 0, 0x22, 6);
}

f32 BattleAnim_GetSpeciesScaleAdjust(Particle* arg0) {
    f32 sp1C = 1.0f;

    switch (BattleAnim_GetOwnerSpecies(arg0->pokemon)) {
        case ARCANINE:
            sp1C = 1.45f;
            break;

        case ONIX:
            Particle_Field38_AddXZFromField94YOffsetMinus90_0901C(arg0, 20.0f);
            sp1C = 0.9f;
            break;

        case GYARADOS:
            sp1C = 0.9f;
            break;
    }
    return sp1C;
}

void BattleAnim_CallbackStartEffect69ModelPhaseWait(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SelectParticleModelFrames(arg0, 0);
            break;

        case 2:
            break;

        case 3:
            Particle_DisableAndDetach(arg0);
            break;
    }
}

void BattleAnim_StartEffect69ModelPhaseWaitAndFallingParticles(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackStartEffect69ModelPhaseWait,
                                               &sDefaultParticleDescriptor, 0, 1, 0xA, 0, 0x29, 0);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(5, 2, 0xA, BattleAnim_RunDigHitDust,
                                                        &gBattleAnimParticleDescriptors[0x4A], 0, 2, 0xA, 0, 0x44, 9);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0xA, 5, 6, BattleAnim_RunDigHitRocks,
                                                        &gBattleAnimParticleDescriptors[0x30], 0, 3, 0xA, 0, 0x44, 0xB);
}

void BattleAnim_ApplySpeciesXZOffsetVariantB(Particle* arg0) {
    if (BattleAnim_GetOwnerSpecies(arg0->pokemon) == ONIX) {
        Particle_Field38_AddXZFromField94YOffsetMinus90_0901C(arg0, 20.0f);
    }
}

void BattleAnim_InitializeDigUse(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_InitializeParticleModel, &sDefaultParticleDescriptor, 0, 1,
                                               0xA, 0, 0x16, 0);
}

void BattleAnim_InitializeDigHit(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_InitializeParticleModel, &sDefaultParticleDescriptor, 0, 1,
                                               0xA, 0, 0x1D, 0);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0, 3, 3, BattleAnim_RunDefaultHitSpark,
                                                        &gBattleAnimParticleDescriptors[0x34], 0, 1, 0xE, 9, 0, 0xF);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(
        4, 1, 4, BattleAnim_RunDigHitDust, &gBattleAnimParticleDescriptors[0x4A], 0, 8, 0x1B, 0, 0x44, 0xA);
    BattleAnim_CreateEffectSlotForCurrentOwner(4, BattleAnim_RunDigHitRocks, &gBattleAnimParticleDescriptors[0x30], 0,
                                               0xC, 0x1B, 0, 0x44, 0xB);
}

void BattleAnim_ApplySpeciesYOffsetVariantA(Particle* arg0) {
    f32 sp1C = 0.0f;

    switch (BattleAnim_GetOwnerSpecies(arg0->pokemon)) {
        case DEWGONG:
            sp1C = -20.0f;
            Particle_Field38_AddXZFromField94YOffsetMinus90_0901C(arg0, 10.0f);
            break;

        case ONIX:
            sp1C = -20.0f;
            Particle_Field38_AddXZFromField94YOffsetMinus90_0901C(arg0, 15.0f);
            break;
    }
    Particle_PositionOffset_AddYScaled(arg0, sp1C);
}

void BattleAnim_InitializeKinesisUse(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackInitModelAnimWait, &sDefaultParticleDescriptor, 0,
                                               1, 0xB, 0, 0, 0);
    BattleAnim_SpawnCategory19MarkerSlot(0x28, 1);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(4, 4, 3, BattleAnim_RunSparkleHit,
                                                        &gBattleAnimParticleDescriptors[0x42], 0, 4, 0xB, 0, 0x17, 0xA);
}

void BattleAnim_InitializeBoneClubUse(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackInitModelAnimWait, &sDefaultParticleDescriptor, 0,
                                               1, 4, 0, 1, 0);
    BattleAnim_SpawnDescriptor25AlphaHoldFadeOutFullAlpha(0x1D, 2, 0x20, 0x14);
}

void BattleAnim_ApplySpeciesYOffsetVariantB(Particle* arg0) {
    f32 sp1C = 0.0f;
    f32 sp18 = 0.0f;

    switch (BattleAnim_GetOwnerSpecies(arg0->pokemon)) {
        case ARCANINE:
            sp1C = 30.0f;
            break;

        case SLOWPOKE:
            sp18 = 10.0f;
            break;

        case EXEGGCUTE:
            sp1C = 15.0f;
            break;
    }

    if (sp18 != 0.0f) {
        Particle_PositionOffset_AddXZFromRotationY(arg0, sp18);
    }

    if (sp1C != 0.0f) {
        Particle_PositionOffset_SetYScaled(arg0, sp1C);
    }
}

void BattleAnim_InitializeBonemerangUse(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackInitModelAnimWait, &sDefaultParticleDescriptor, 0,
                                               1, 0xB, gBattleAnimCurrentAnchor, 2, 0);
}

void BattleAnim_CallbackStartEffect17ModelAnimFinish_InitParticle(Particle* arg0) {
    Particle_FieldCD_GetU8_0C048(arg0);
    arg0->displayObject = BattleAnim_AllocOwnerDisplayContext(arg0);
    if (arg0->displayObject != NULL) {
        BattleAnim_InitModelWithAnim(arg0->displayObject, 0x71, 0x72);
        Particle_Scale_SetScaled(arg0, 1.0f);
        Particle_FieldA6_SetS16_0BCA8(arg0, 0x1E);
        Particle_AdvanceLifecycle(arg0);
    } else {
        Particle_DisableAndDetach(arg0);
    }
}

void BattleAnim_CallbackStartEffect17ModelAnimFinish(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_CallbackStartEffect17ModelAnimFinish_InitParticle(arg0);
            break;

        case 2:
            if (ModelAnim_IsFinished(arg0->displayObject) != 0) {
                Particle_MarkInactive(arg0);
            }
            break;
    }
}

void BattleAnim_SetupSlimePuddle(Particle* arg0) {
    s16 sp26 = Particle_FieldCD_GetU8_0C048(arg0);

    arg0->displayObject = BattleAnim_AllocOwnerDisplayContext(arg0);
    if (arg0->displayObject != NULL) {
        switch (sp26) {
            case 0:
                Particle_SetPosition(arg0, 8.0f, 0.0f, -10.0f);
                break;

            case 1:
                Particle_SetPosition(arg0, -10.0f, 0.0f, 12.0f);
                break;

            case 2:
                Particle_SetPosition(arg0, 0.0f, 0.0f, -2.0f);
                break;

            case 3:
                Particle_SetPosition(arg0, 15.0f, 0.0f, 3.0f);
                break;
        }

        BattleAnim_InitModelWithAnim(arg0->displayObject, 0x6E, 0x6F);
        Particle_Scale_SetScaled(arg0, 1.0f);
        Particle_FieldA6_SetS16_0BCA8(arg0, 0x1E);
        Particle_AdvanceLifecycle(arg0);
    } else {
        Particle_DisableAndDetach(arg0);
    }
}

/*
    Moves: Acid (hit), Lick (hit), Sludge (hit), Toxic (hit)
    TODO: Human contributor add screenshot
*/
void BattleAnim_RunSlimePuddle(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SetupSlimePuddle(arg0);
            break;

        case 2:
            Particle_FieldA6_DecrementToZeroStep1AndStepState_0BDD0(arg0);
            break;

        case 3:
            Particle_Scale_ApproachAndStepState(arg0, 0.0f, 0.05f);
            Particle_PrimAlpha_ApproachAndStepState_0BC5C(arg0, 0, 0x10);
            break;

        case 4:
            Particle_DisableAndDetach(arg0);
            break;
    }
}

void Gfx_DrawParticlePaletteBased(Gfx* arg0, u8* arg1, UNUSED u16 arg2) {
    UNUSED s32 pad[2];
    s16 sp2E = Particle_FieldCF_GetS16_0C058(BattleAnim_GetOwnerContextParticle(D_8006F09C));
    u8 sp2D;
    u8 sp2C;
    u8 sp2B;
    u8 sp2A;
    u8 sp29;
    u8 sp28;

    gDPLoadTextureBlock(arg0++, arg1, G_IM_FMT_RGBA, G_IM_SIZ_16b, 32, 32, 0, G_TX_NOMIRROR | G_TX_WRAP,
                        G_TX_NOMIRROR | G_TX_WRAP, 5, 5, G_TX_NOLOD, G_TX_NOLOD);

    ParticleGfx_SetAnimatedTileSizeOnList(arg0++, 5, 0, 0x20, 0x20);

    switch (sp2E) {
        case 0:
            sp2D = 0x96;
            sp2C = 0x32;
            sp2B = 0x32;
            sp2A = 0;
            sp29 = 0;
            sp28 = 0;
            break;

        case 1:
            sp2D = 0x78;
            sp2C = 0x96;
            sp2B = 0;
            sp2A = 0x64;
            sp29 = 0x78;
            sp28 = 0;
            break;

        case 2:
            sp2D = 0x46;
            sp2C = 0;
            sp2B = 0x78;
            sp2A = 0x64;
            sp29 = 0;
            sp28 = 0x96;
            break;

        case 3:
            sp2D = 0x64;
            sp2C = 0x96;
            sp2B = 0x96;
            sp2A = 0x64;
            sp29 = 0x96;
            sp28 = 0x96;
            break;
    }

    gDPSetPrimColor(arg0++, 0, 0xFF, sp2D, sp2C, sp2B, 255);
    gDPSetEnvColor(arg0++, sp2A, sp29, sp28, 255);

    gSPEndDisplayList(arg0++);
}

void Gfx_ParticlePaletteCallback(s32 arg0, unk_func_80011B94* arg1) {
    if (arg0 == 2) {
        arg1->gfx = Gfx_AllocDisplayList(sizeof(Gfx) * 30);
        Gfx_DrawParticlePaletteBased(arg1->gfx, (u8*)arg1->node.callbackArg, D_8006F084);
    }
}

void Gfx_ParticlePaletteDL(Gfx* arg0, UNUSED arg1_func_8434E21C* arg1, UNUSED u16 arg2) {
    DisplayObject* sp24 = D_8006F09C;
    s32 tmp = BattleAnim_GetOwnerContextParticle(D_8006F09C);
    UNUSED u8 sp1F;
    UNUSED u8 sp1E;
    u8 sp1D;
    u8 sp1C;
    u8 sp1B;
    u8 sp1A;
    u8 sp19;
    u8 sp18;

    switch (Particle_FieldCF_GetS16_0C058(tmp)) {
        case 0:
            sp1D = 0xFF;
            sp1C = 0x96;
            sp1B = 0x32;
            sp1A = 0;
            sp19 = 0;
            sp18 = 0;
            break;

        case 1:
            sp1D = 0xFF;
            sp1C = 0xFF;
            sp1B = 0xFF;
            sp1A = 0x96;
            sp19 = 0xB4;
            sp18 = 0;
            break;

        case 2:
            sp1D = 0xFF;
            sp1C = 0xFF;
            sp1B = 0xFF;
            sp1A = 0x96;
            sp19 = 0;
            sp18 = 0xC8;
            break;

        case 3:
            sp1D = 0x64;
            sp1C = 0xFF;
            sp1B = 0xFF;
            sp1A = 0xC8;
            sp19 = 0xFF;
            sp18 = 0xFF;
            break;
    }

    gDPSetCombineLERP(arg0++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0, 0, 0, 0, COMBINED,
                      0, 0, 0, COMBINED);
    gDPSetPrimColor(arg0++, 0, 0xFF, sp1D, sp1C, sp1B, sp24->lodFraction);
    gDPSetEnvColor(arg0++, sp1A, sp19, sp18, 255);

    gSPEndDisplayList(arg0++);
}

void Gfx_ParticlePaletteColorOnlyCallback(s32 arg0, unk_func_80011B94* arg1) {
    if (arg0 == 2) {
        arg1->gfx = Gfx_AllocDisplayList(sizeof(Gfx) * 30);
        Gfx_ParticlePaletteDL(arg1->gfx, (arg1_func_8434E21C*)arg1->node.callbackArg, D_8006F084);
    }
}

/*
    Moves: Acid (use/hit), Lick (hit), Sludge (use/hit), Toxic (use/hit)
    TODO: Human contributor add screenshot
*/
s16 BattleAnim_GetSlimeVariantIndex(void) {
    s16 index;

    switch (BattleAnim_GetQueuedMoveId()) {
        case SLUDGE:
            index = 0;
            break;

        case ACID:
            index = 1;
            break;

        case TOXIC:
            index = 2;
            break;

        case LICK:
            index = 3;
            break;
    }

    return index;
}

s16 BattleAnim_GetMoveKeyedTintRampParam(void) {
    s16 sp1E;

    switch (BattleAnim_GetQueuedMoveId()) {
        case SLUDGE:
            sp1E = 18;
            break;

        case ACID:
            sp1E = 43;
            break;

        case TOXIC:
            sp1E = 62;
            break;

        case LICK:
            sp1E = 57;
            break;
    }

    return sp1E;
}

s16 BattleAnim_GetMoveKeyedTrailVariantParam(void) {
    s16 sp1E;

    switch (BattleAnim_GetQueuedMoveId()) {
        case SLUDGE:
            sp1E = 8;
            break;

        case ACID:
            sp1E = 0x33;
            break;

        case TOXIC:
            sp1E = 0x33;
            break;

        case LICK:
            sp1E = 0x33;
            break;
    }

    return sp1E;
}

/*
    Handles the slime using in Toxic, Sludge, and Acid
*/
void BattleAnim_InitializeSlimeMove(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackStartEffect17ModelAnimFinish,
                                               &sDefaultParticleDescriptor, 0, 1, 0x11, gBattleAnimCurrentAnchor,
                                               BattleAnim_GetSlimeVariantIndex(), 0);
}

void ParticleEffect_PaletteMultiBurst(void) {
    s16 sp4E;
    s16 sp44;
    s16 sp4A;

    sp4E = BattleAnim_GetSlimeVariantIndex();
    sp44 = BattleAnim_GetMoveKeyedTintRampParam();
    sp4A = BattleAnim_GetMoveKeyedTrailVariantParam();

    BattleAnim_SpawnOwnerModelTintRampDetach(4, sp44, 0, 0xFF, 0x10);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunSlimePuddle, &sDefaultParticleDescriptor, 0, 1, 0xA, 0,
                                               sp4E, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(4, BattleAnim_RunSlimePuddle, &sDefaultParticleDescriptor, 0, 1, 0xA, 1,
                                               sp4E, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(8, BattleAnim_RunSlimePuddle, &sDefaultParticleDescriptor, 0, 1, 0xA, 2,
                                               sp4E, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0xC, BattleAnim_RunSlimePuddle, &sDefaultParticleDescriptor, 0, 1, 0xA,
                                               3, sp4E, 0);
    BattleAnim_SpawnOwnerModelTintRampDetach(0x28, sp44, 0xFF, 0, 0x10);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(6, 4, 0xA, BattleAnim_RunSharedAnimatedVerticalFade,
                                                        &gBattleAnimParticleDescriptors[0x3D], 0, 1, 9, 0, sp4A, 0);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(7, 8, 5, BattleAnim_RunSharedAnimatedVerticalFade,
                                                        &gBattleAnimParticleDescriptors[0x3D], 0, 1, 9, 0, sp4A, 0);
}

f32 BattleAnim_GetSpeciesScaleAndApplyYOffset(Particle* arg0) {
    f32 sp1C = 0.5f;
    f32 sp18 = 0.0f;

    switch (BattleAnim_GetOwnerSpecies(arg0->pokemon)) {
        case DEWGONG:
            sp18 = -15.0f;
            break;

        case ONIX:
            sp1C = 0.3f;
            break;

        case GYARADOS:
            sp18 = 10.0f;
            break;

        case LAPRAS:
            sp1C = 0.4f;
            sp18 = 7.0f;
            break;
    }

    Particle_SetPrimAlpha(arg0, 0);
    Particle_PositionOffset_AddYScaled(arg0, sp18 + 5.0f);
    return sp1C;
}

void Gfx_ParticleTextureTileCallback(Gfx* arg0, arg1_func_8434E21C* arg1, UNUSED u16 arg2) {
    BattleAnim_GetOwnerContextParticle(D_8006F09C);
    arg0 = BattleAnim_BuildAnimatedTileDisplayListFromStruct(arg0, arg1, 0x20, 5, 0, 0, 1, 1, 0, -3, 1, 1);

    gSPEndDisplayList(arg0++);
}

void Gfx_ParticleTextureTileAllocCallback(s32 arg0, unk_func_80011B94* arg1) {
    if (arg0 == 2) {
        arg1->gfx = Gfx_AllocDisplayList(sizeof(Gfx) * 30);
        Gfx_ParticleTextureTileCallback(arg1->gfx, (arg1_func_8434E21C*)arg1->node.callbackArg, D_8006F084);
    }
}

void Gfx_ParticleRedPrimCallback(Gfx* arg0, UNUSED arg1_func_8434E21C* arg1, UNUSED u16 arg2) {
    Particle* temp_v0 = BattleAnim_GetOwnerContextParticle(D_8006F09C);

    gDPPipeSync(arg0++);

    gDPSetPrimColor(arg0++, 0, 0, 255, 0, 0, temp_v0->primAlpha);
    gSPEndDisplayList(arg0++);
}

void Gfx_ParticleRedPrimAllocCallback(s32 arg0, unk_func_80011B94* arg1) {
    if (arg0 == 2) {
        arg1->gfx = Gfx_AllocDisplayList(sizeof(Gfx) * 30);
        Gfx_ParticleRedPrimCallback(arg1->gfx, (arg1_func_8434E21C*)arg1->node.callbackArg, D_8006F084);
    }
}

void BattleAnim_InitializeGlareLeerUse(void) {
    BattleAnim_SpawnGlobalTintColorFadeDetach(0, 0x10, 6);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunScaryEyes, &sDefaultParticleDescriptor, 0x64, 1, 0xB, 0,
                                               3, 6);
}

// initializes using hyper beam
void BattleAnim_InitializeHyperBeamUseSequence(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackInitModelAnimWait, &sDefaultParticleDescriptor, 0,
                                               1, 0xA, 0, 0x26, 0);
}

void BattleAnim_InitializeEarthquakeFissureUse(void) {
    UNUSED s16 pad;
    s16 sp34;

    switch (BattleAnim_GetQueuedMoveId()) {
        case 0x59:
            sp34 = 0x10;
            break;

        case 0x5A:
            sp34 = 0;
            break;
    }

    BattleAnim_SpawnGlobalTintColorFadeDetach(0, 0x10, sp34);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackInitModelAnimWait, &sDefaultParticleDescriptor, 0,
                                               1, 0xA, 0, 0x26, 0);
}

void BattleAnim_InitializeEarthquakeFissureHit(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(6, BattleAnim_InitializeParticleModel, &sDefaultParticleDescriptor, 0, 1,
                                               0xA, 0, 4, 2);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackInitModelAnimWait, &sDefaultParticleDescriptor, 0,
                                               1, 0xA, 0, 5, 0);
    BattleAnim_InitializeEarthquakeFissureHitSequence();
}

void BattleAnim_InitializeEarthquakeHit(void) {
    BattleAnim_InitializeEarthquakeFissureHit();
}

void BattleAnim_InitializeDefenseCurlUse(void) {
    BattleAnim_SpawnOwnerModelTintRampDetach(4, 0xA, 0, 0xFF, 0x40);
    BattleAnim_SpawnOwnerModelAlphaFadeZeroStartPreset(8);
    BattleAnim_CreateEffectSlotForCurrentOwner(0xC, BattleAnim_InitializeParticleModel, &sDefaultParticleDescriptor, 0,
                                               1, 0xE, 0, 6, 0);
    BattleAnim_InitializeDefenseCurlSharpenUseSequence();
}

void BattleAnim_InitializeSharpenUse(void) {
    BattleAnim_SpawnOwnerModelTintRampDetach(6, 0xA, 0, 0xFF, 0x40);
    BattleAnim_SpawnOwnerModelAlphaFadeZeroStartPreset(0xA);
    BattleAnim_CreateEffectSlotForCurrentOwner(0xC, BattleAnim_InitializeParticleModel, &sDefaultParticleDescriptor, 0,
                                               1, 0xA, 0, 7, 0);
    BattleAnim_InitializeDefenseCurlSharpenUseSequence();
}

void Gfx_PokemonPortraitCallback(Gfx* arg0, u8 arg1, UNUSED u16 arg2) {
    u8* var_a3;
    s32 idx = arg1 * 0xB48;

    if (BattleScene_GetParticipantSideIndex(BattleAnim_GetOwnerContextParticle(D_8006F09C)->pokemon) == 0) {
        var_a3 = sSide1PokemonThumbnailImage + idx;
    } else {
        var_a3 = sSide2PokemonThumbnailImage + idx;
    }

    gDPLoadTextureTile(arg0++, var_a3, G_IM_FMT_RGBA, G_IM_SIZ_16b, 76, 0, 0, 0, 75, 18, 0, G_TX_NOMIRROR | G_TX_CLAMP,
                       G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);

    gSPEndDisplayList(arg0++);
}

void Gfx_PokemonPortraitAllocCallback(s32 arg0, unk_func_80011B94* arg1) {
    if (arg0 == 2) {
        arg1->gfx = Gfx_AllocDisplayList(sizeof(Gfx) * 30);
        Gfx_PokemonPortraitCallback(arg1->gfx, arg1->node.callbackArg, D_8006F084);
    }
}

/*
    Moves: Double-Edge (use), Hi Jump Kick (use), Quick Attack (use), Skull Bash (use), Take Down (use)
    TODO: Human contributor add screenshot
*/
void BattleAnim_InitializeSpeedLines(void) {
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0, 8, 6, BattleAnim_CallbackInitModelAnimWait,
                                                        &sDefaultParticleDescriptor, 0, 1, 9, 0, 8, 0);
}

void BattleAnim_InitializeSkullBashUse(void) {
    BattleAnim_SpawnGlobalTintColorFadeDetach(0, 0x20, 0x10);
    BattleAnim_InitializeSpeedLines();
}

void BattleAnim_InitializeWithdrawUse(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_InitializeParticleModel, &sDefaultParticleDescriptor, 0, 1,
                                               0xE, 0, 9, 0);
}

void BattleAnim_InitializeLickUse(void) {
    s32 var_s0 = 0;

    if (BattleAnim_IsCurrentOwnerSpecies(0x5C) != 0) {
        var_s0 = 1;
    } else if (BattleAnim_IsCurrentOwnerSpecies(0x5D) != 0) {
        var_s0 = 1;
    } else if (BattleAnim_IsCurrentOwnerSpecies(0x5E) != 0) {
        var_s0 = 1;
    } else if (BattleAnim_IsCurrentOwnerSpecies(0x5A) != 0) {
        var_s0 = 1;
    } else if (BattleAnim_IsCurrentOwnerSpecies(0x6C) != 0) {
        var_s0 = 1;
    } else if (BattleAnim_IsCurrentOwnerSpecies(0x2A) != 0) {
        var_s0 = 1;
    }

    if (var_s0 == 0) {
        BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackInitModelAnimWait, &sDefaultParticleDescriptor,
                                                   0, 1, 0x10, gBattleAnimCurrentAnchor, 0xA, 0);
    }
}

f32 BattleAnim_GetSpeciesScaleAndOffset(Particle* arg0) {
    f32 sp1C = 0.0f;
    f32 sp18 = 1.0f;

    switch (BattleAnim_GetOwnerSpecies(arg0->pokemon)) {
        case CLEFABLE:
            sp18 = 1.2f;
            sp1C = 10.0f;
            break;

        case MEOWTH:
            sp18 = 0.8f;
            break;

        case PSYDUCK:
            sp1C = 15.0f;
            break;

        case ARCANINE:
            sp1C = 30.0f;
            sp18 = 0.8f;
            break;

        case SHELLDER:
            sp1C = 10.0f;
            break;

        case ONIX:
            Particle_Field38_AddXZFromField94YOffsetMinus90_0901C(arg0, 15.0f);
            sp1C = 10.0f;
            sp18 = 0.5f;
            break;

        case EXEGGCUTE:
            sp1C = 15.0f;
            sp18 = 0.8f;
            break;

        case ELECTABUZZ:
            sp1C = 8.0f;
            break;

        case MAGMAR:
            sp1C = 15.0f;
            sp18 = 0.8f;
            break;

        case GYARADOS:
            sp1C = 10.0f;
            sp18 = 0.4f;
            break;

        case LAPRAS:
            sp1C = 10.0f;
            sp18 = 0.4f;
            break;
    }

    Particle_PositionOffset_AddYScaled(arg0, sp1C);
    return sp18;
}

void BattleAnim_InitializeLovelyKissUse(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackInitModelAnimWait, &sDefaultParticleDescriptor, 0,
                                               1, 0xB, 0, 0xB, 0);
    BattleAnim_SpawnGlobalTintColorFadeDetach(0x2A, 0x10, 0x17);
}

void BattleAnim_InitializeLovelyKissHit(void) {
    BattleAnim_SpawnOwnerModelTintPulseDetach(0, 1, 0x18, 0xFF, 0, 8);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackInitModelAnimWait, &sDefaultParticleDescriptor, 0,
                                               1, 9, 0, 0xC, 0);
}

void BattleAnim_ApplySpeciesYOffsetVariantC(Particle* arg0) {
    f32 sp1C = 0.0f;

    switch (BattleAnim_GetOwnerSpecies(arg0->pokemon)) {
        case MEOWTH:
            sp1C = 12.0f;
            break;

        case PSYDUCK:
            sp1C = 20.0f;
            break;
    }
    Particle_PositionOffset_AddYScaled(arg0, sp1C);
}

void BattleAnim_SetupPsychedelicOverlay(Particle* arg0) {
    s16 sp26 = Particle_FieldCD_GetU8_0C048(arg0);

    arg0->displayObject = BattleAnim_AllocOwnerDisplayContext(arg0);

    if (arg0->displayObject != NULL) {
        if ((sp26 == 0) || (sp26 == 1)) {
            BattleAnim_InitModel(arg0->displayObject, 0x8C);
        } else if ((sp26 == 2) || (sp26 == 3)) {
            BattleAnim_InitModel(arg0->displayObject, 0x8E);
        } else {
            BattleAnim_InitModel(arg0->displayObject, 0x8D);
        }

        Particle_Scale_SetScaled(arg0, 1.0f);
        BattleAnim_ApplySpeciesYOffsetVariantC(arg0);
        Particle_SetPrimAlpha(arg0, 0);
        Particle_AdvanceLifecycle(arg0);
    } else {
        Particle_DisableAndDetach(arg0);
    }
}

/*
    Used to make the overlays for mediate, night shade, and dream eater
*/
void BattleAnim_RunPsychedelicOverlay(Particle* arg0) {
    u32 temp_v0 = Particle_FieldCD_GetU8_0C048(arg0);

    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SetupPsychedelicOverlay(arg0);
            break;

        case 2:
            if ((temp_v0 == 0) || ((s32)temp_v0 == 1)) {
                Particle_PrimAlpha_ApproachAndStepState_0BC5C(arg0, 0x80, 8);
            } else if (temp_v0 == 3) {
                Particle_PrimAlpha_ApproachAndStepState_0BC5C(arg0, 0xFF, 0xFF);
            } else {
                Particle_PrimAlpha_ApproachAndStepState_0BC5C(arg0, 0xFF, 4);
            }
            break;
    }
}

void Gfx_PaletteParticleDL(Gfx* arg0, u8* arg1, UNUSED u16 arg2) {
    u8* a1;
    Particle* spC8;
    u8 var_t0;
    s16 spC4;
    s16 spC2;
    s16 spC0;
    s16 spBE;
    s16 var_a1;
    s16 var_a2;
    s16 var_a3;
    s16 var_s1;
    UNUSED s16 pad2;
    s16 spB2;
    s16 spB0;
    s16 spAE;
    s16 spAC;
    u16 temp_v0_2;
    s16 var_t2;
    s16 var_t1;

    spC8 = BattleAnim_GetOwnerContextParticle(D_8006F09C);
    temp_v0_2 = Particle_FieldCD_GetU8_0C048(spC8);
    var_s1 = 0x20;
    var_t1 = 5;
    var_t2 = 5;
    var_a3 = 0;
    var_a1 = 0;
    var_a2 = 0;
    var_t0 = spC8->primAlpha;

    switch (temp_v0_2) {
        case 0:
            spC4 = -1;
            spC2 = -1;
            spC0 = 1;
            spBE = -1;
            spB2 = 0xF;
            spB0 = 0;
            spAE = 0xE;
            spAC = 0xF;
            break;

        case 1:
            spC4 = -1;
            spC2 = 1;
            spC0 = 1;
            spBE = 1;
            spB2 = 0xF;
            spB0 = 0;
            spAE = 0xE;
            spAC = 0xF;
            break;

        case 2:
            spC4 = -2;
            spC2 = 2;
            spC0 = 2;
            var_a3 = 0xFF;
            spBE = 3;
            spB2 = 0xC;
            spB0 = 1;
            spAE = 0xC;
            spAC = 0;
            break;

        case 3:
            spC4 = -2;
            spC2 = -2;
            spC0 = 2;
            var_a3 = 0xFF;
            spBE = -3;
            spB2 = 0xC;
            spB0 = 1;
            spAE = 0xC;
            spAC = 0;
            break;

        case 4:
            var_a2 = 0xFF;
            var_a1 = 0x9B;
            spC4 = 1;
            spC2 = 1;
            spC0 = -1;
            spBE = -1;
            spB2 = 0xC;
            spB0 = 1;
            spAE = 0xC;
            spAC = 0;

            break;

        case 5:
            spC0 = -0xA;
            spBE = -0xF;
            spC4 = 0;
            spC2 = 0;
            spB2 = 0xF;
            spB0 = 1;
            spAE = 0xF;
            spAC = 1;
            var_a2 = 0xFF;
            var_a1 = 0xFF;
            var_a3 = 0xFF;
            var_t0 = 0x32;
            break;

        case 6:
            spC4 = 2;
            spC2 = -1;
            spC0 = -2;
            spBE = -2;
            spB2 = 0xD;
            spB0 = 0xE;
            spAE = 0xC;
            spAC = 0xE;
            var_a2 = 0xFF;
            var_a1 = 0xFF;
            var_a3 = 0xFF;
            var_s1 = 0x40;
            var_t1 = 6;
            var_t2 = 6;
            break;

        case 7:
            spC4 = 1;
            spC2 = 1;
            spC0 = -1;
            spBE = -1;
            spB2 = 0xD;
            spB0 = 0xF;
            spAE = 0xF;
            spAC = 0xE;
            var_a2 = 0xFF;
            var_a3 = 0x80;
            break;

        case 8:
            spC4 = 1;
            spC2 = 1;
            spC0 = -1;
            spBE = -1;
            spB2 = 0xD;
            spB0 = 0xF;
            spAE = 0xF;
            spAC = 0xE;
            var_a1 = 0xFF;
            var_a3 = 0xFF;
            break;

        case 9:
            spC4 = 1;
            spC2 = 1;
            spC0 = -1;
            spBE = -1;
            spB2 = 0xD;
            spB0 = 0xF;
            spAE = 0xF;
            spAC = 0xE;
            var_a2 = 0x64;
            var_a1 = 0xFF;
            break;

        case 10:
            spC4 = -1;
            spC2 = -1;
            spC0 = 1;
            spBE = -1;
            spB2 = 0xD;
            spB0 = 0;
            spAE = 0xC;
            spAC = 0xF;
            var_a2 = 0xC8;
            var_a1 = 0x64;
            break;

        case 11:
            spC4 = -1;
            spC2 = -1;
            spC0 = 1;
            spBE = -1;
            spB2 = 0xD;
            spB0 = 0;
            spAE = 0xC;
            spAC = 0xF;
            var_a1 = 0xFF;
            var_a3 = 0xFF;
            break;

        case 12:
            spC4 = -1;
            spC2 = -1;
            spC0 = 1;
            spBE = -1;
            spB2 = 0xD;
            spB0 = 0;
            spAE = 0xC;
            spAC = 0xF;
            var_a2 = 0xC8;
            var_a1 = 0xFF;
            break;

        case 13:
            spC4 = -1;
            spC2 = -1;
            spC0 = 1;
            spBE = -1;
            spB2 = 0xD;
            spB0 = 0;
            spAE = 0xC;
            spAC = 0xF;
            var_a2 = 0xFF;
            break;
    }

    a1 = arg1;

    gDPPipeSync(arg0++);
    gDPSetPrimColor(arg0++, 0, 0x80, var_a2, var_a1, var_a3, var_t0);

    gDPLoadTextureTile_4b(arg0++, arg1, G_IM_FMT_I, var_s1, var_s1, 0, 0, var_s1 - 1, var_s1 - 1, 0,
                          G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, var_t2, var_t1, spB2, spB0);

    ParticleGfx_SetAnimatedTileSizeOnList(arg0++, spC4, spC2, var_s1, var_s1);

    gDPLoadMultiTile_4b(arg0++, a1, 0x0100, 1, G_IM_FMT_I, var_s1, var_s1, 0, 0, var_s1 - 1, var_s1 - 1, 0,
                        G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, var_t2, var_t1, spAE, spAC);

    ParticleGfx_SetAnimatedAuxTileSizeOnList(arg0++, spC0, spBE, var_s1, var_s1);

    gSPEndDisplayList(arg0++);
}

void Gfx_PaletteParticleDLCallback(s32 arg0, unk_func_80011B94* arg1) {
    if (arg0 == 2) {
        arg1->gfx = Gfx_AllocDisplayList(sizeof(Gfx) * 30);
        Gfx_PaletteParticleDL(arg1->gfx, (u8*)arg1->node.callbackArg, D_8006F084);
    }
}

void BattleAnim_InitializeDreamEaterUse(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunPsychedelicOverlay, &sDefaultParticleDescriptor, 0, 1,
                                               0xC, 0, 0, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunDreamEaterUseEffect, &sDefaultParticleDescriptor, 0, 1,
                                               9, 0, 0xD, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(4, BattleAnim_RunDreamEaterUseEffect, &sDefaultParticleDescriptor, 0, 1,
                                               9, 1, 0xD, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(8, BattleAnim_RunDreamEaterUseEffect, &sDefaultParticleDescriptor, 0, 1,
                                               9, 2, 0xD, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0xC, BattleAnim_RunDreamEaterUseEffect, &sDefaultParticleDescriptor, 0,
                                               1, 9, 0, 0xD, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0x10, BattleAnim_RunDreamEaterUseEffect, &sDefaultParticleDescriptor, 0,
                                               1, 9, 1, 0xD, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0x14, BattleAnim_RunDreamEaterUseEffect, &sDefaultParticleDescriptor, 0,
                                               1, 9, 2, 0xD, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0x18, BattleAnim_RunDreamEaterUseEffect, &sDefaultParticleDescriptor, 0,
                                               1, 9, 0, 0xD, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0x1C, BattleAnim_RunDreamEaterUseEffect, &sDefaultParticleDescriptor, 0,
                                               1, 9, 1, 0xD, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0x20, BattleAnim_RunDreamEaterUseEffect, &sDefaultParticleDescriptor, 0,
                                               1, 9, 2, 0xD, 0);
    BattleAnim_SpawnGlobalTintColorFadeDetach(0, 8, 0x35);
}

void BattleAnim_InitializeDreamEaterHit(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunPsychedelicOverlay, &sDefaultParticleDescriptor, 0, 1,
                                               0xC, 1, 0, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackInitModelAnimWait, &sDefaultParticleDescriptor, 0,
                                               1, 9, 0, 0xD, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(4, BattleAnim_CallbackInitModelAnimWait, &sDefaultParticleDescriptor, 0,
                                               1, 9, 1, 0xD, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(8, BattleAnim_CallbackInitModelAnimWait, &sDefaultParticleDescriptor, 0,
                                               1, 9, 2, 0xD, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0xC, BattleAnim_CallbackInitModelAnimWait, &sDefaultParticleDescriptor,
                                               0, 1, 9, 0, 0xD, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0x10, BattleAnim_CallbackInitModelAnimWait, &sDefaultParticleDescriptor,
                                               0, 1, 9, 1, 0xD, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0x14, BattleAnim_CallbackInitModelAnimWait, &sDefaultParticleDescriptor,
                                               0, 1, 9, 2, 0xD, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0x18, BattleAnim_CallbackInitModelAnimWait, &sDefaultParticleDescriptor,
                                               0, 1, 9, 0, 0xD, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0x1C, BattleAnim_CallbackInitModelAnimWait, &sDefaultParticleDescriptor,
                                               0, 1, 9, 1, 0xD, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0x20, BattleAnim_CallbackInitModelAnimWait, &sDefaultParticleDescriptor,
                                               0, 1, 9, 2, 0xD, 0);
}

/*
    Moves: Absorb (use), Leech Life (use), Mega Drain (use)
    TODO: Human contributor add screenshot
*/
void BattleAnim_CreateDrainingMoveOverlay(void) {
    switch (BattleAnim_GetQueuedMoveId()) {
        case LEECH_LIFE:
            BattleAnim_SpawnGlobalTintColorFadeDetach(0, 0x10, 6);
            BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunFillScreenOverlay, &sDefaultParticleDescriptor,
                                                       0x80, 1, 0xC, 0xD, 0x1A, 0x20);
            break;

        case ABSORB:
            BattleAnim_SpawnGlobalTintColorFadeDetach(0, 0x10, 0x3A);
            BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunFillScreenOverlay, &sDefaultParticleDescriptor,
                                                       0x80, 1, 0xC, 0xB, 0x1A, 0x20);
            break;

        case MEGA_DRAIN:
            BattleAnim_SpawnGlobalTintColorFadeDetach(0, 0x10, 0x21);
            BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunFillScreenOverlay, &sDefaultParticleDescriptor,
                                                       0x80, 1, 0xC, 0xC, 0x1A, 0x20);
            break;
    }
}

void BattleAnim_InitializeMeditateUse(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunPsychedelicOverlay, &sDefaultParticleDescriptor, 0, 1,
                                               0xC, 4, 0, 0);
}

void BattleAnim_InitializeNightShadeUse(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunPsychedelicOverlay, &sDefaultParticleDescriptor, 0, 1,
                                               0xC, 2, 0, 0);
    BattleAnim_SpawnGlobalTintColorFadeDetach(0, 8, 0);
    BattleAnim_AddSpawnDelay(0x40);
    BattleAnim_SpawnDescriptor25AlphaHoldFadeOutFullAlpha(0, 2, 0x10, 0xA);
}

// initialize getting hit by Night Shade
/*
    Moves: Night Shade (hit)
    TODO: Human contributor add screenshot
*/
void BattleAnim_InitializeNightShadeHit(void) {
    BattleAnim_SpawnDescriptor25AlphaHoldFadeOutFullAlpha(0, 2, 0x10, 0xA);
    BattleAnim_SpawnOwnerModelTintRampDetach(4, 0xA, 0xFF, 0, 8);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunPsychedelicOverlay, &sDefaultParticleDescriptor, 0, 1,
                                               0xC, 3, 0, 0);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(4, 4, 4, BattleAnim_RunDefaultHitSpark,
                                                        &gBattleAnimParticleDescriptors[0x34], 0, 3, 9, 0, 0x18, 0xD);
}

void BattleAnim_SetupConfuseRayUseSpotlight(Particle* arg0) {
    arg0->displayObject = BattleAnim_AllocOwnerDisplayContext(arg0);
    if (arg0->displayObject != NULL) {
        BattleAnim_InitModelWithAnim(arg0->displayObject, 0x42, 0xC2);
        Particle_Scale_SetScaled(arg0, 1.0f);
        ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, 0x23);
        Particle_SetPrimAlpha(arg0, 0);
        Particle_FieldAE_SetS16_0BF4C(arg0, 0);
        Particle_AdvanceLifecycle(arg0);
    } else {
        Particle_DisableAndDetach(arg0);
    }
}

/*
    Moves: Confuse Ray (use)
    TODO: Human contributor add screenshot
*/
void BattleAnim_RunConfuseRayUseSpotlight(Particle* arg0) {
    s16 sp26;

    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SetupConfuseRayUseSpotlight(arg0);
            break;

        case 2:
            Particle_PrimAlpha_Approach_0BC2C(arg0, 0xFF, 8);
            Particle_FieldAE_Approach_0BF60(arg0, 0xC8, 6);
            break;
    }

    BattleAnim_GetCameraEyeYaw(&sp26);
    Particle_Rotation_SetY(arg0, sp26);
}

void BattleAnim_SetupConfuseRayHitSpotlight(Particle* arg0) {
    arg0->displayObject = BattleAnim_AllocOwnerDisplayContext(arg0);
    if (arg0->displayObject != NULL) {
        BattleAnim_InitModelWithAnim(arg0->displayObject, 0x42, 0xC2);
        BattleAnim_SetModelAnimFrame(arg0->displayObject, 0x28);
        Particle_Scale_SetScaled(arg0, 1.0f);
        ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, 0x23);
        Particle_FieldAE_SetS16_0BF4C(arg0, 0xFF);
        Particle_AdvanceLifecycle(arg0);
    } else {
        Particle_DisableAndDetach(arg0);
    }
}

/*
    Moves: Confuse Ray (hit)
    TODO: Human contributor add screenshot
*/
void BattleAnim_RunConfuseRayHitSpotlight(Particle* arg0) {
    s16 sp1E;

    if (arg0->lifecycle == 1) {
        BattleAnim_SetupConfuseRayHitSpotlight(arg0);
    }
    BattleAnim_GetCameraEyeYaw(&sp1E);
    Particle_Rotation_SetY(arg0, sp1E);
}

void Gfx_WaterAnimPrimEnvDL(Gfx* arg0, u8 arg1, UNUSED u16 arg2) {
    Particle* temp_v0 = BattleAnim_GetOwnerContextParticle(D_8006F09C);

    switch (arg1) {
        case 0:
            gDPPipeSync(arg0++);
            gDPSetPrimColor(arg0++, 0, 0, temp_v0->primRed, temp_v0->primGreen, temp_v0->primBlue, temp_v0->primAlpha);
            break;

        case 1:
            gDPPipeSync(arg0++);
            gDPSetPrimColor(arg0++, 0, 0, temp_v0->primRed, temp_v0->primGreen, temp_v0->primBlue, temp_v0->unk_AE);
            break;
    }

    gDPSetEnvColor(arg0++, temp_v0->envRed, temp_v0->envGreen, temp_v0->envBlue, 0);
    gDPSetCombineLERP(arg0++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0, 0, 0, 0, COMBINED,
                      0, 0, 0, COMBINED);

    gSPEndDisplayList(arg0++);
}

void Gfx_WaterAnimPrimEnvDLCallback(s32 arg0, unk_func_80011B94* arg1) {
    if (arg0 == 2) {
        arg1->gfx = Gfx_AllocDisplayList(sizeof(Gfx) * 30);
        Gfx_WaterAnimPrimEnvDL(arg1->gfx, arg1->node.callbackArg, D_8006F084);
    }
}

void ParticleEffect_WaterAnimBurst(void) {
    BattleAnim_SpawnGlobalTintColorFadeDetach(0, 8, 3);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunConfuseRayUseSpotlight, &sDefaultParticleDescriptor, 0,
                                               1, 0xA, 0, 0, 0);
}

void ParticleEffect_WaterAnimBurstTintFadeOnly(void) {
    BattleAnim_SpawnGlobalTintColorFadeDetach(0x10, 0x10, 0xA);
}

void BattleAnim_InitializeConfuseRayUse(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunConfuseRayUseSpotlight, &sDefaultParticleDescriptor, 0,
                                               1, 0xA, 0, 0, 0);
    BattleAnim_SpawnGlobalTintColorFadeDetach(0, 0x20, 3);
    BattleAnim_SpawnOwnerModelTintRampDetach(8, 0xA, 0, 0xFF, 0x40);
    BattleAnim_SpawnDescriptor25AlphaFadeInHoldFullAlpha(0xC, 5, 0x10, 0xA);
    BattleAnim_CreateEffectSlotForCurrentOwner(0xC, BattleAnim_RunDefaultHitSpark,
                                               &gBattleAnimParticleDescriptors[0x34], 0, 4, 9, 0, 0x18, 0xD);
    BattleAnim_AddSpawnDelay(0x21);
    BattleAnim_SpawnDescriptor25AlphaHoldFadeOutFullAlpha(0, 0, 0x10, 0xA);
    BattleAnim_SpawnOwnerModelTintRampDetach(0, 0xA, 0xFF, 0, 0x10);
}

/*
    Moves: Confuse Ray (hit)
    TODO: Human contributor add screenshot
*/
void BattleAnim_InitializeConfuseRayHit(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunConfuseRayHitSpotlight, &sDefaultParticleDescriptor, 0,
                                               1, 0xA, 0, 0, 0);
    BattleAnim_SpawnDescriptor25AlphaHoldFadeOutFullAlpha(0, 0, 0x10, 0xA);
    BattleAnim_SpawnGlobalTintColorFadeDetach(0, 0x20, 3);
    BattleAnim_SpawnOwnerModelTintRampDetach(8, 0xA, 0, 0xFF, 0x40);
    BattleAnim_CreateEffectSlotForCurrentOwner(0xC, BattleAnim_RunDefaultHitSpark,
                                               &gBattleAnimParticleDescriptors[0x34], 0, 4, 9, 0, 0x18, 0xD);
    BattleAnim_AddSpawnDelay(0x21);
    BattleAnim_SpawnOwnerModelTintRampDetach(0, 0xA, 0xFF, 0, 0x10);
}

void Gfx_WaterAnimDL(Gfx* arg0, u8* arg1, UNUSED u16 arg2) {
    Particle* temp_v0 = BattleAnim_GetOwnerContextParticle(D_8006F09C);

    gDPPipeSync(arg0++);
    gDPSetPrimColor(arg0++, 0, 0x80, 100, 200, 255, temp_v0->primAlpha);

    gDPLoadTextureTile_4b(arg0++, arg1, G_IM_FMT_I, 32, 0, 0, 0, 31, 31, 0, G_TX_NOMIRROR | G_TX_WRAP,
                          G_TX_NOMIRROR | G_TX_WRAP, 5, 5, 14, 15);

    ParticleGfx_SetPartiallyAnimatedTileSize(arg0++, -0xB, -8, 0x20, 0x20);

    gDPLoadMultiTile_4b(arg0++, arg1, 0x0100, 1, G_IM_FMT_I, 32, 0, 0, 0, 31, 31, 0, G_TX_NOMIRROR | G_TX_WRAP,
                        G_TX_NOMIRROR | G_TX_WRAP, 5, 5, 13, 15);

    ParticleGfx_SetPartiallyAnimatedAuxTileSize(arg0++, 0x35, -4, 0x20, 0x20);

    gSPEndDisplayList(arg0++);
}

void Gfx_WaterAnimDLCallback(s32 arg0, unk_func_80011B94* arg1) {
    if (arg0 == 2) {
        arg1->gfx = Gfx_AllocDisplayList(sizeof(Gfx) * 30);
        Gfx_WaterAnimDL(arg1->gfx, (u8*)arg1->node.callbackArg, D_8006F084);
    }
}

f32 BattleAnim_GetSpeciesScaleAdjustSmall(Particle* arg0) {
    f32 sp1C = 2.5f;

    if (BattleAnim_GetOwnerSpecies(arg0->pokemon) == ONIX) {
        sp1C = 1.75f;
    }
    return sp1C;
}

void BattleAnim_InitializeWaterfallUse(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunFillScreenOverlay, &sDefaultParticleDescriptor, 0xFF, 1,
                                               0xC, 0, 0xE, 8);
    BattleAnim_AddSpawnDelay(4);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0, 4, 0x10, BattleAnim_RunSharedAnimatedVerticalFade,
                                                        &gBattleAnimParticleDescriptors[0x4A], 0, 2, 0xE, 0, 0x4E, 3);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0, 4, 0x10, BattleAnim_RunSharedAnimatedVerticalFade,
                                                        &gBattleAnimParticleDescriptors[0x19], 0, 2, 0xE, 0, 0x4D, 3);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0, 4, 0x10, BattleAnim_RunSharedAnimatedVerticalFade,
                                                        &gBattleAnimParticleDescriptors[0xE], 0, 2, 0xE, 0, 0x4D, 3);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0, 8, 5, BattleAnim_RunSharedAnimatedVerticalFade,
                                                        &gBattleAnimParticleDescriptors[0xA], 0, 2, 0xE, 0, 0x4D, 4);
}

void BattleAnim_InitializeWaterfallHit(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunFillScreenOverlay, &sDefaultParticleDescriptor, 0xFF, 1,
                                               0xC, 0, 0xF, 0x40);
    BattleAnim_SpawnBeamBoomWaterfallHueChange(4, 0xA, 0x35, 0xC, 0xFF);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunExpandingHitSpark, &gBattleAnimParticleDescriptors[4],
                                               0, 1, 0x10, gBattleAnimCurrentAnchor, 0x35, 0);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0, 5, 3, BattleAnim_RunStrongOutwardMovingLargeHitSpark,
                                                        &gBattleAnimParticleDescriptors[0x19], 0, 8, 0x10,
                                                        gBattleAnimCurrentAnchor, 0x4D, 0);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0xA, 1, 3, BattleAnim_RunStrongOutwardMovingSmallHitSpark,
                                                        &gBattleAnimParticleDescriptors[0x19], 0, 8, 0x11,
                                                        gBattleAnimCurrentAnchor, 0x4D, 0);
    BattleAnim_AddSpawnDelay(0x10);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0, 4, 5, BattleAnim_RunSharedAnimatedVerticalFade,
                                                        &gBattleAnimParticleDescriptors[0xA], 0, 1, 0xE, 0, 0x4D, 4);
}

// initializes using Surf
void BattleAnim_InitializeSurfUse(void) {
    BattleAnim_AddSpawnDelay(0x41);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0, 4, 0x20, BattleAnim_RunSharedAnimatedVerticalFade,
                                                        &gBattleAnimParticleDescriptors[0x4A], 0, 2, 7, 0, 0x33, 8);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0, 4, 0x20, BattleAnim_RunSharedAnimatedVerticalFade,
                                                        &gBattleAnimParticleDescriptors[0x19], 0, 2, 7, 0, 0xC, 8);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0, 4, 0x20, BattleAnim_RunSharedAnimatedVerticalFade,
                                                        &gBattleAnimParticleDescriptors[0xE], 0, 2, 7, 0, 0xC, 8);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0, 8, 0xA, BattleAnim_RunSharedAnimatedVerticalFade,
                                                        &gBattleAnimParticleDescriptors[0xA], 0, 2, 7, 0, 0xC, 4);
}

// initializes getting hit by Surf
/*
    Moves: Surf (hit)
    TODO: Human contributor add screenshot
*/
void BattleAnim_InitializeSurfHit(void) {
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0, 4, 4, BattleAnim_RunSplashOfWater,
                                                        &gBattleAnimParticleDescriptors[0x4A], 0, 3, 0xE, 0, 0x33, 0xC);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0, 4, 4, BattleAnim_RunSplashOfWater,
                                                        &gBattleAnimParticleDescriptors[0x19], 0, 3, 0xE, 0, 0xC, 0xC);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0, 4, 4, BattleAnim_RunSplashOfWater,
                                                        &gBattleAnimParticleDescriptors[0xE], 0, 3, 0xE, 0, 0xC, 0xC);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0, 4, 4, BattleAnim_RunSplashOfWater,
                                                        &gBattleAnimParticleDescriptors[0xA], 0, 3, 0xE, 0, 0xC, 4);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0, 2, 0xC, BattleAnim_RunSurfHitSpark,
                                                        &gBattleAnimParticleDescriptors[0x45], 0, 4, 0x11, 7, 0x33, 0);
}

void BattleAnim_InitializeCrabhammerUse(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackInitModelAnimWait, &sDefaultParticleDescriptor, 0,
                                               1, 0x13, gBattleAnimCurrentAnchor, 0x10, 0);
    BattleAnim_SpawnDescriptor25AlphaHoldFadeOutFullAlpha(0x22, 0, 0x10, 0xA);
}

void BattleAnim_SetupBarrageEffect(Particle* arg0) {
    Particle_Scale_SetScaled(arg0, 0.2f);
    ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, 0x33);
    Particle_SetPrimAlpha(arg0, 0xFF);
    Particle_AdvanceLifecycle(arg0);
}

void BattleAnim_RunBarrageEffect(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SetupBarrageEffect(arg0);
            break;

        case 2:
            Particle_AnimateFramesForwardAndAdvanceLifecycle(arg0, 0, 7, 1, 2, 0);
            Particle_PrimAlpha_Approach_0BC2C(arg0, 0x20, 0x40);
            break;

        case 3:
            Particle_DisableAndDetach(arg0);
            break;
    }
    Particle_Scale_Approach(arg0, 0.5f, 0.1f);
}

void BattleAnim_SetupBarrageUseEffect1(Particle* arg0) {
    Particle_FieldAC_GetS16_0C038(arg0);
    Particle_Scale_SetScaled(arg0, 0.3f);
    Particle_Rotation_AddVec(arg0, -0x1000, 0, 0);
    Particle_RotationTarget_SetY(arg0, BattleAnim_GetParticleAngleYToTertiaryOwner(arg0));
    Particle_RotationStep_SetY(arg0, 0x80);
    Particle_DisableRendering(arg0);
    Particle_AdvanceLifecycle(arg0);
}

void BattleAnim_RunBarrageUseEffect1(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SetupBarrageUseEffect1(arg0);
            break;

        case 2:
            if (Particle_FieldA6_DecrementToZeroStep1AndStepState_0BDD0(arg0) != 0) {
                arg0->displayObject = BattleAnim_AllocOwnerDisplayContext(arg0);
                BattleAnim_InitModelWithAnim(arg0->displayObject, 0xA0, 0xA1);
                Particle_EnableRendering(arg0);
            }
            break;

        case 3:
            if (Particle_TickDelayAndAdvanceLifecycle(arg0, 0xA) != 0) {
                Particle_StepMagnitude_SetScaled(arg0, 8.0f);
                BattleAnim_EmitParticleBurst(arg0, BattleAnim_RunBarrageEffect, &gBattleAnimParticleDescriptors[0x4A],
                                             1);
                BattleAnim_EmitParticleBurstWithMetadata(arg0, BattleAnim_RunBarrageUseEffect2,
                                                         &gBattleAnimParticleDescriptors[0x3D], 0xC, 0x33, 0);
            }
            break;

        case 4:
            BattleAnim_EmitParticleBurst(arg0, BattleAnim_RunBarrageEffect, &gBattleAnimParticleDescriptors[0x4A], 1);
            Particle_ApproachRotationXTo(arg0, 0x1000, 0x200);
            Particle_ApproachRotationTargetY(arg0);
            Particle_TickDelayAndAdvanceLifecycle(arg0, 0xF);
            break;

        case 5:
            Particle_DisableAndDetach(arg0);
            break;
    }

    if (Particle_IsRenderingEnabled(arg0) != 0) {
        Particle_AddMotionOffsetFromRotationTemplate1(arg0);
    }
}

void BattleAnim_InitializeBarrageUse(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunBarrageUseEffect1, &sDefaultParticleDescriptor, 0, 1,
                                               0x11, gBattleAnimCurrentAnchor, 0, 0);
}

void BattleAnim_SetupBarrageHitEffect(Particle* arg0) {
    Particle_FieldAC_GetS16_0C038(arg0);
    Particle_Scale_SetScaled(arg0, 0.4f);
    Particle_PositionOffset_SetYScaled(arg0, 15.0f);
    Particle_PositionOffset_AddXZFromRotationY(arg0, 50.0f);
    Particle_Rotation_AddVec(arg0, 0x800, -0x8000, 0);
    Particle_StepMagnitude_SetScaled(arg0, 8.0f);
    Particle_AdvanceLifecycle(arg0);
    arg0->displayObject = BattleAnim_AllocOwnerDisplayContext(arg0);
    BattleAnim_InitModel(arg0->displayObject, 0xA0);
}

void BattleAnim_RunBarrageHitEffect(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SetupBarrageHitEffect(arg0);
            break;

        case 2:
            BattleAnim_EmitParticleBurst(arg0, BattleAnim_RunBarrageEffect, &gBattleAnimParticleDescriptors[0x4A], 1);
            Particle_ApproachRotationXTo(arg0, 0x1000, 0x80);
            Particle_TickDelayAndAdvanceLifecycle(arg0, 7);
            break;

        case 3:
            Particle_DisableAndDetach(arg0);
            break;
    }

    if (Particle_IsRenderingEnabled(arg0) != 0) {
        Particle_AddMotionOffsetFromRotationTemplate1(arg0);
    }
}

void BattleAnim_InitializeBarrageHit(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunBarrageHitEffect, &sDefaultParticleDescriptor, 0, 1,
                                               0x11, gBattleAnimCurrentAnchor, 0, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(5, BattleAnim_RunDefaultHitSpark, &gBattleAnimParticleDescriptors[0x34],
                                               0, 1, 0x11, 9, 0, 6);
    BattleAnim_CreateEffectSlotForCurrentOwner(7, BattleAnim_RunPhysicalHitPurpleSmoke,
                                               &gBattleAnimParticleDescriptors[0x3D], 0, 8, 0x11, 9, 0, 0);
}

void BattleAnim_SetupPsywaveEffect(Particle* arg0) {
    arg0->displayObject = BattleAnim_AllocOwnerDisplayContext(arg0);
    if (arg0->displayObject != NULL) {
        BattleAnim_InitModel(arg0->displayObject, 0xA2);
        Particle_Scale_SetScaled(arg0, 1.0f);
        Particle_SetPrimAlpha(arg0, 0);
        Particle_AdvanceLifecycle(arg0);
    } else {
        Particle_DisableAndDetach(arg0);
    }
}

void BattleAnim_RunPsywaveEffect(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SetupPsywaveEffect(arg0);
            break;

        case 2:
            Particle_PrimAlpha_ApproachAndStepState_0BC5C(arg0, 0x80, 8);
            break;
    }
}

void Gfx_SimpleNodeDL(Gfx* arg0, arg1_func_8434E21C* arg1, UNUSED u16 arg2) {
    UNUSED s32 pad;
    Particle* sp48 = BattleAnim_GetOwnerContextParticle(D_8006F09C);
    UNUSED s16 pad2;
    s16 sp44;
    s16 sp42;

    switch (Particle_FieldCF_GetS16_0C058(sp48)) {
        case 0:
            sp44 = -5;
            sp42 = 3;
            break;

        case 1:
            sp44 = 5;
            sp42 = -3;
            break;
    }

    gDPPipeSync(arg0++);
    gDPSetPrimColor(arg0++, 0, 0x80, 55, 255, 255, sp48->primAlpha);

    arg0 =
        BattleAnim_BuildAnimatedTileDisplayListFromStruct(arg0++, arg1, 0x20, 5, 1, sp44, 0xD, 0xC, -1, sp42, 0xB, 0xD);
    gSPEndDisplayList(arg0++);
}

void Gfx_SimpleNodeDLCallback(s32 arg0, unk_func_80011B94* arg1) {
    if (arg0 == 2) {
        arg1->gfx = Gfx_AllocDisplayList(sizeof(Gfx) * 30);
        Gfx_SimpleNodeDL(arg1->gfx, (arg1_func_8434E21C*)arg1->node.callbackArg, D_8006F084);
    }
}

void BattleAnim_InitializePsywaveUse(void) {
    BattleAnim_SpawnGlobalTintColorFadeDetach(0, 0x10, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunPsywaveEffect, &sDefaultParticleDescriptor, 0, 1, 9, 0,
                                               0, 0);
}

void BattleAnim_InitializePsywaveHit(void) {
    BattleAnim_SpawnOwnerModelTintPulseDetach(0, 2, 0xA, 0xFF, 0, 0x10);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunPsywaveEffect, &sDefaultParticleDescriptor, 0, 1, 9, 0,
                                               1, 0);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(4, 4, 4, BattleAnim_RunDefaultHitSpark,
                                                        &gBattleAnimParticleDescriptors[0x34], 0, 3, 9, 0, 0x18, 0xD);
}

void BattleAnim_RunConfusionPsychicHitEffect(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SelectParticleModelFrames(arg0, 2);
            break;

        case 2:
            Particle_PrimAlpha_ApproachAndStepState_0BC5C(arg0, arg0->unk_A6, Particle_FieldCE_GetS32_0C040(arg0));
            break;

        case 3:
            Particle_TickDelayAndAdvanceLifecycle(arg0, 0x20);
            break;

        case 4:
            Particle_PrimAlpha_ApproachAndStepState_0BC5C(arg0, 0, 0xA);
            break;

        case 5:
            Particle_DisableAndDetach(arg0);
            break;
    }
}

void BattleAnim_InitializePsychicUse(void) {
    BattleAnim_SpawnGlobalTintColorFadeDetach(0, 5, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunFillScreenOverlay, &sDefaultParticleDescriptor, 0xFF, 1,
                                               0xC, 8, 0x18, 5);
    BattleAnim_SpawnOwnerModelTintPulseDetach(0x32, 1, 0xA, 0, 0xFF, 0x20);
    BattleAnim_SpawnWhiteHueChange(0x32, 1, 0x20, 0xA, 0xFF);
}

void BattleAnim_InitializeConfusionUse(void) {
    BattleAnim_SpawnGlobalTintColorFadeDetach(0, 6, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunFillScreenOverlay, &sDefaultParticleDescriptor, 0xFF, 1,
                                               0xC, 7, 0x17, 6);
    BattleAnim_SpawnWhiteHueChange(0x32, 1, 0x20, 0xA, 0xFF);
    BattleAnim_SpawnOwnerModelTintPulseDetach(0x32, 1, 0xA, 0, 0xFF, 0x20);
}

void BattleAnim_InitializePsychicHit(void) {
    BattleAnim_SpawnGlobalTintColorFadeDetach(0, 0x40, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunConfusionPsychicHitEffect, &sDefaultParticleDescriptor,
                                               0xFF, 1, 0xC, 8, 0x18, 0x20);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(4, 4, 4, BattleAnim_RunDefaultHitSpark,
                                                        &gBattleAnimParticleDescriptors[0x34], 0, 3, 9, 0, 0x18, 0xD);
    BattleAnim_SpawnOwnerModelTintRampDetach(8, 0xA, 0, 0xFF, 0x40);
    BattleAnim_SpawnDescriptor25AlphaHoldFadeOutFullAlpha(0, 0, 0x10, 0xA);
    BattleAnim_AddSpawnDelay(0x21);
    BattleAnim_SpawnOwnerModelTintRampDetach(0, 0xA, 0xFF, 0, 4);
    BattleAnim_SpawnGlobalTintColorFadeDetach(8, 4, 0xA);
}

void BattleAnim_InitializeConfusionHit(void) {
    BattleAnim_SpawnGlobalTintColorFadeDetach(0, 0x40, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunConfusionPsychicHitEffect, &sDefaultParticleDescriptor,
                                               0xFF, 1, 0xC, 7, 0x17, 0x20);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(4, 4, 4, BattleAnim_RunDefaultHitSpark,
                                                        &gBattleAnimParticleDescriptors[0x34], 0, 3, 9, 0, 0x18, 0xD);
    BattleAnim_SpawnOwnerModelTintRampDetach(8, 0xA, 0, 0xFF, 0x40);
    BattleAnim_SpawnDescriptor25AlphaHoldFadeOutFullAlpha(0, 0, 0x10, 0xA);
    BattleAnim_AddSpawnDelay(0x21);
    BattleAnim_SpawnOwnerModelTintRampDetach(0, 0xA, 0xFF, 0, 4);
    BattleAnim_SpawnGlobalTintColorFadeDetach(8, 4, 0xA);
}

f32 BattleAnim_GetSpeciesScaleAdjustTiny(Particle* arg0) {
    f32 sp1C = 1.0f;

    if (BattleAnim_GetOwnerSpecies(arg0->pokemon) == MEOWTH) {
        sp1C = 1.75f;
    }
    return sp1C;
}

void BattleAnim_InitializeFocusEnergyUse(void) {
    s16 sp46 = 7;

    if (BattleAnim_IsCurrentOwnerSpecies(0x14) != 0) {
        sp46 = gBattleAnimCurrentAnchor;
    }
    BattleAnim_SpawnGlobalTintColorFadeDetach(0, 0x10, 6);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunFillScreenOverlay, &sDefaultParticleDescriptor, 0x80, 1,
                                               0xC, 0xA, 0x1A, 4);
    BattleAnim_SpawnOwnerModelTintPulseDetach(0, 1, 0xC, 0, 0xC8, 3);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0x3C, 4, 0xE, BattleAnim_RunSharedAnimatedVerticalFade,
                                                        &gBattleAnimParticleDescriptors[0x3D], 0, 1, 0x11, sp46, 0x33,
                                                        7);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0x3D, 8, 7, BattleAnim_RunSharedAnimatedVerticalFade,
                                                        &gBattleAnimParticleDescriptors[0x3D], 0, 1, 0x11, sp46, 0x33,
                                                        7);
}

void BattleAnim_InitializeBideRageUseSequence(void) {
    BattleAnim_SpawnGlobalTintColorFadeDetach(0, 0x20, 6);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunFillScreenOverlay, &sDefaultParticleDescriptor, 0x80, 1,
                                               0xC, 0xA, 0x1A, 0x20);
}

void BattleAnim_InitializeSkyAttackUse1(void) {
    BattleAnim_InitializeQiCharge(0xE);
    BattleAnim_SpawnGlobalTintColorFadeDetach(0, 2, 0x10);
    BattleAnim_SpawnOwnerModelTintRampDetach(0, 0xC, 0, 0xC8, 4);
    BattleAnim_SpawnBeamBoomWaterfallHueChange(0x32, 0xC, 0x19, 2, 0xC8);
    BattleAnim_CreateEffectSlotForCurrentOwner(0x40, BattleAnim_RunOscillatingFlameUnderneathPokemon,
                                               &gBattleAnimParticleDescriptors[0x4F], 0, 0x20, 7, 0, 0, 0);
}

void BattleAnim_InitializeSkyAttackUse2(void) {
    BattleAnim_SpawnGlobalTintColorFadeDetach(0, 0x20, 6);
    BattleAnim_SpawnOwnerModelTintRampDetach(0, 0x14, 0, 0x80, 0x10);
    BattleAnim_SpawnInvisibility(0, 0xFF, 0, 0x10);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunScaryEyes, &sDefaultParticleDescriptor, 0xFF, 1, 9,
                                               gBattleAnimCurrentAnchor, 0x12, 0x20);
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0, 1, 0xC, BattleAnim_RunSharedAnimatedVerticalFade,
                                                        &gBattleAnimParticleDescriptors[0x3D], 0, 1, 9, 0, 0x16, 5);
}

void BattleAnim_InitializeSkyAttackHit(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackInitModelAnimWait, &sDefaultParticleDescriptor, 0,
                                               1, 9, 0, 0x13, 0);
    BattleAnim_SetSpawnDelay(4);
    BattleAnim_InitializeSkyAttackHitSequence();
}

void ParticleEffect_DrawQuad(Gfx* arg0, arg1_func_8434E21C* arg1, UNUSED u16 arg2) {
    Particle* temp_v0;
    UNUSED s32 pad;
    s16 var_t2;
    s16 tmp;
    s16 sp82;
    s16 sp80;
    s16 sp7E;
    s16 sp7C;
    s16 sp7A;
    s16 sp78;
    s16 sp76;
    s16 sp74;
    s16 var_s1;
    s16 var_t1;
    UNUSED s16 pad2;
    s16 var_t5;

    temp_v0 = BattleAnim_GetOwnerContextParticle(D_8006F09C);
    var_t1 = 0x96;
    var_t2 = 0xFF;
    var_s1 = 0x20;
    var_t5 = 5;
    tmp = arg1->unk_0A;

    switch (tmp) {
        case 1:
            sp82 = -5;
            sp80 = -0xF;
            sp7E = -0xA;
            sp7C = -0xA;
            sp7A = 0;
            sp78 = 1;
            sp76 = 0;
            sp74 = 1;
            break;

        case 2:
            sp82 = 5;
            sp80 = -0xF;
            sp7E = 0;
            sp7C = -0xA;
            sp7A = 0;
            sp78 = 0xF;
            sp76 = 0;
            sp74 = 0xF;
            break;

        case 3:
            sp82 = 5;
            sp80 = -0xF;
            sp7C = -0xA;
            sp7E = 0;
            sp7A = 1;
            sp78 = 1;
            sp76 = 1;
            sp74 = 1;
            break;

        case 4:
            sp82 = 5;
            sp80 = -0xF;
            sp7E = 0;
            sp7C = -0xA;
            sp7A = 0;
            sp78 = 0;
            sp76 = 0;
            sp74 = 0;
            break;

        case 5:
            sp82 = -5;
            sp80 = -0xA;
            sp7E = 0;
            sp7C = 0;
            sp7A = 1;
            sp78 = 0;
            sp76 = 0;
            sp74 = 0;
            var_t1 = 0x78;
            var_t2 = 0xC8;
            var_s1 = 0x40;
            var_t5 = 6;
            break;

        case 6:
            sp82 = 0;
            sp80 = -0xA;
            sp7E = 0;
            sp7C = 0;
            sp7A = 1;
            sp78 = 1;
            sp76 = 0;
            sp74 = 0;
            var_t1 = 0x78;
            var_t2 = 0xC8;
            var_s1 = 0x40;
            var_t5 = 6;
            break;
    }

    gDPPipeSync(arg0++);
    gDPSetPrimColor(arg0++, 0, var_t1, 255, var_t2, 0, temp_v0->primAlpha);

    gDPLoadTextureTile_4b(arg0++, arg1->unk_00, G_IM_FMT_I, 32, 32, 0, 0, 31, 31, 0, G_TX_NOMIRROR | G_TX_WRAP,
                          G_TX_NOMIRROR | G_TX_WRAP, 5, 5, sp7A, sp78);

    ParticleGfx_SetAnimatedTileSizeOnList(arg0++, sp82, sp80, 0x20, 0x20);

    gDPLoadMultiTile_4b(arg0++, arg1->unk_04, 0x0100, 1, G_IM_FMT_I, var_s1, 0, 0, 0, var_s1 - 1, var_s1 - 1, 0,
                        G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, var_t5, var_t5, sp76, sp74);

    ParticleGfx_SetAnimatedAuxTileSizeOnList(arg0++, sp7E, sp7C, var_s1, var_s1);

    gSPEndDisplayList(arg0++);
}

void ParticleEffect_AllocateDisplayList(s32 arg0, unk_func_80011B94* arg1) {
    if (arg0 == 2) {
        arg1->gfx = Gfx_AllocDisplayList(sizeof(Gfx) * 30);
        ParticleEffect_DrawQuad(arg1->gfx, (arg1_func_8434E21C*)arg1->node.callbackArg, D_8006F084);
    }
}

void BattleAnim_InitializeThunderHitSequence(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackInitModelAnimWait, &sDefaultParticleDescriptor, 0,
                                               1, 0xE, 5, 0x14, 0);
}

void BattleAnim_InitializeSolarBeamUse2(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunFillScreenOverlay, &sDefaultParticleDescriptor, 0xBE, 1,
                                               9, 6, 0x15, 2);
    BattleAnim_SpawnOwnerModelTintRampDetach(8, 0xA, 0, 0xFF, 4);
    BattleAnim_InitializeSolarBeamUseSequence();
}

void BattleAnim_CallbackEndEffect76DefaultDescriptorModelFade(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SelectParticleModelFrames(arg0, 0);
            Particle_FieldA6_SetS16_0BCA8(arg0, 2);
            break;

        case 2:
            Particle_PrimG_Approach_0BB14(arg0, 0, 0x20);

            if (Particle_FieldA6_DecrementToZeroStep1_0BDAC != NULL) {
                Particle_PrimAlpha_Approach_0BC2C(arg0, 0, 0x20);
            }

            if (ModelAnim_IsFinished(arg0->displayObject) != 0) {
                Particle_MarkInactive(arg0);
            }
            break;
    }
}

/*
    Using to make a horizontal cylindrical hit spark for Skull Bash, Mega Punch, and Mega Kick
*/
void BattleAnim_InitializeLargePhysicalHitSpark(void) {
    BattleAnim_SpawnOwnerModelTintRampDetach(4, 0xA, 0xFF, 0, 0x20);
    BattleAnim_CreateEffectSlotForCurrentOwner(4, BattleAnim_CallbackEndEffect76DefaultDescriptorModelFade,
                                               &sDefaultParticleDescriptor, 0, 1, 9, 0, 0x19, 0);
}

// initializes using drill peck
void BattleAnim_InitializeDrillPeckUse(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackInitModelAnimWait, &sDefaultParticleDescriptor, 0,
                                               1, 0x11, gBattleAnimCurrentAnchor, 0x1B, 1);
}

// initializes being hit by drill peck
void BattleAnim_InitializeDrillPeckHit(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackInitModelAnimWait, &sDefaultParticleDescriptor, 0,
                                               1, 0x11, gBattleAnimCurrentAnchor, 0x1C, 1);
}

// initializes getting using horn drill
void BattleAnim_InitializeHornDrillUse(void) {
    BattleAnim_SpawnGlobalTintColorFadeDetach(0, 0x20, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackInitModelAnimWait, &sDefaultParticleDescriptor, 0,
                                               1, 0x11, gBattleAnimCurrentAnchor, 0x1B, 1);
}

// initializes getting hit by horn drill
void BattleAnim_InitializeHornDrillHit(void) {
    BattleAnim_SpawnOwnerModelTintRampDetach(0, 0xC, 0, 0xFF, 0x40);
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackInitModelAnimWait, &sDefaultParticleDescriptor, 0,
                                               1, 0x11, gBattleAnimCurrentAnchor, 0x1C, 1);
    BattleAnim_SpawnOwnerModelTintRampDetach(0x30, 0xC, 0xFF, 0, 2);
}

/*
    Used to create the spear projectile for fury attack, peck, and horn attack
*/
void BattleAnim_RunWeakSpear(Particle* arg0) {
    s16 sp26 = Particle_FieldCE_GetS32_0C040(arg0);

    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SelectParticleModelFrames(arg0, 0);
            if (sp26 == 1) {
                Particle_Scale_SetScaled(arg0, 1.5f);
                Particle_Field38_AddXZFromField94YOffset180_08F38(arg0, 40.0f);
            }
            break;

        case 2:
            ParticleGfx_ApproachPrimEnvPalettePair(arg0, 0x33, 0x40);
            Particle_PrimAlpha_ApproachAndStepState_0BC5C(arg0, 0xFF, 0x40);
            break;

        case 3:
            ParticleGfx_ApproachPrimEnvPalettePair(arg0, 0, 0x40);
            Particle_PrimAlpha_ApproachAndStepState_0BC5C(arg0, 0, 0x40);
            break;

        case 4:
            Particle_MarkInactive(arg0);
            break;
    }
}

void BattleAnim_InitializeFuryAttackPeckUse(void) {
    BattleAnim_CreateRepeatingEffectSlotForCurrentOwner(0, 2, 3, BattleAnim_RunWeakSpear, &sDefaultParticleDescriptor,
                                                        0, 1, 0x11, gBattleAnimCurrentAnchor, 0x20, 0);
}

// initializes using horn attack
void BattleAnim_InitializeHornAttackUse(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunWeakSpear, &sDefaultParticleDescriptor, 0, 1, 0x11,
                                               gBattleAnimCurrentAnchor, 0x20, 1);
}

/*
    Used in Fly, Stomp, Body Slam, and Seismic Toss
*/
void BattleAnim_RunVerticalLandingHitSpark(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_SelectParticleModelFrames(arg0, 0);
            break;

        case 2:
            ParticleGfx_ApproachPrimEnvPalettePair(arg0, 0x33, 0x24);
            Particle_PrimAlpha_Approach_0BC2C(arg0, 0xFF, 0x1D);
            if (ModelAnim_IsFinished(arg0->displayObject) != 0) {
                Particle_MarkInactive(arg0);
            }
            break;
    }
}

/*
    Moves: Body Slam (hit), Fly (hit), Seismic Toss (hit), Stomp (hit)
    TODO: Human contributor add screenshot
*/
void BattleAnim_InitializeVerticalLandingHitSpark(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunVerticalLandingHitSpark, &sDefaultParticleDescriptor, 0,
                                               1, 0xA, 0, 0x1F, 0);
}

// initializes using Sonicboom
/*
    Moves: Sonic Boom (use)
    TODO: Human contributor add screenshot
*/
void BattleAnim_InitializeSonicBoomUse(void) {
    BattleAnim_SpawnGlobalTintColorFadeDetach(0, 8, 0x22);
}

void BattleAnim_CallbackStartEffects127And128Descriptor39ScaleFade_InitParticle(Particle* arg0) {
    s16 sp26 = Particle_FieldAC_GetS16_0C038(arg0);
    s16 sp24 = Particle_FieldCF_GetS16_0C058(arg0);

    Particle_FieldCE_GetS32_0C040(arg0);

    switch (sp26) {
        case 0:
            Particle_SetPosition(arg0, 0.0f, 0.0f, 0.0f);
            break;

        case 1:
            Particle_SetPosition(arg0, 0.0f, 10.0f, 10.0f);
            break;

        case 2:
            Particle_SetPosition(arg0, 0.0f, 15.0f, -15.0f);
            break;
    }

    Particle_Scale_SetScaled(arg0, 0.1f);
    Particle_SetScaleParameter20(arg0, 2.0f);
    Particle_SetScaleParameter24(arg0, 0.0625f);
    ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, sp24);
    Particle_SetPrimAlpha(arg0, 0xFF);
    Particle_FieldA6_SetS16_0BCA8(arg0, sp26 * 8);
    Particle_DisableRendering(arg0);
    Particle_AdvanceLifecycle(arg0);
}

void BattleAnim_CallbackStartEffects127And128Descriptor39ScaleFade(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_CallbackStartEffects127And128Descriptor39ScaleFade_InitParticle(arg0);
            break;

        case 2:
            if (Particle_FieldA6_DecrementToZeroStep1AndStepState_0BDD0(arg0) != 0) {
                Particle_EnableRendering(arg0);
                Particle_FieldA6_SetS16_0BCA8(arg0, 0xA);
            }
            break;

        case 3:
            Particle_ApproachScaleUsingFields20And24(arg0);
            if (Particle_FieldA6_DecrementToZeroStep1_0BDAC(arg0) != 0) {
                Particle_PrimAlpha_ApproachAndStepState_0BC5C(arg0, 0, 0x10);
            }
            break;

        case 4:
            Particle_MarkInactive(arg0);
            break;
    }
}

void BattleAnim_StartEffect127Descriptor39ScaleFade(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackStartEffects127And128Descriptor39ScaleFade,
                                               &gBattleAnimParticleDescriptors[0x39], 8, 3, 2, 0, 0x45, 0);
}

void BattleAnim_StartEffect128Descriptor39ScaleFade(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackStartEffects127And128Descriptor39ScaleFade,
                                               &gBattleAnimParticleDescriptors[0x39], 8, 3, 2, 0, 0x47, 0);
}

void ParticleEffect_CreateTypeX(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackStartEffects12And129DelayedModelAnimWait,
                                               &sDefaultParticleDescriptor, 0x1E, 3, 6, 0, 0, 0);
}

void ParticleEffect_CreateSmoke(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_RunDefaultHitSpark, &gBattleAnimParticleDescriptors[0x34],
                                               0, 1, 0x11, 9, 0, 6);
}

void ParticleEffect_CreateSmokeHighPriority(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0x10, BattleAnim_RunDefaultHitSpark,
                                               &gBattleAnimParticleDescriptors[0x34], 0, 1, 0x11, 9, 0, 6);
}

void BattleAnim_CallbackStartEffect132Descriptor39DelayedRiseFade_InitParticle(Particle* arg0) {
    s16 sp26 = Particle_FieldAC_GetS16_0C038(arg0);
    s16 sp24 = Particle_FieldCF_GetS16_0C058(arg0);

    Particle_FieldCE_GetS32_0C040(arg0);

    switch (sp26) {
        case 0:
            Particle_SetPosition(arg0, 0.0f, 0.0f, 0.0f);
            break;

        case 1:
            Particle_SetPosition(arg0, 0.0f, 10.0f, 10.0f);
            break;

        case 2:
            Particle_SetPosition(arg0, 0.0f, 15.0f, -15.0f);
            break;
    }

    Particle_Scale_SetScaled(arg0, 0.01f);
    Particle_SetScaleParameter20(arg0, 0.5f);
    Particle_SetScaleParameter24(arg0, 0.05f);
    ParticleGfx_RecolorPrimEnvFromPalettePair(arg0, sp24);
    Particle_SetPrimAlpha(arg0, 0xFF);
    Particle_FieldA6_SetS16_0BCA8(arg0, sp26 * 8);
    Particle_DisableRendering(arg0);
    Particle_AdvanceLifecycle(arg0);
}

void BattleAnim_CallbackStartEffect132Descriptor39DelayedRiseFade(Particle* arg0) {
    switch (arg0->lifecycle) {
        case 1:
            BattleAnim_CallbackStartEffect132Descriptor39DelayedRiseFade_InitParticle(arg0);
            break;

        case 2:
            if (Particle_FieldA6_DecrementToZeroStep1AndStepState_0BDD0(arg0) != 0) {
                Particle_EnableRendering(arg0);
                Particle_FieldA6_SetS16_0BCA8(arg0, 0xA);
            }
            break;

        case 3:
            Particle_ApproachScaleUsingFields20And24(arg0);
            Particle_MotionOffset_AddYScaled(arg0, 1.0f);
            if (Particle_FieldA6_DecrementToZeroStep1AndStepState_0BDD0(arg0) != 0) {
                Particle_FieldA6_SetS16_0BCA8(arg0, 0x10);
            }
            break;

        case 4:
            Particle_StepMagnitude_Approach(arg0, 4.0f, 0.5f);
            Particle_MotionOffset_AddYScaled(arg0, arg0->stepMagnitude);
            Particle_PrimAlpha_Approach_0BC2C(arg0, 0, 0x10);
            if (Particle_FieldA6_DecrementToZeroStep1AndStepState_0BDD0(arg0) != 0) {
                break;
            }
            break;

        case 5:
            Particle_MarkInactive(arg0);
            break;
    }
}

void ParticleEffect_CreateDual(void) {
    BattleAnim_CreateEffectSlotForCurrentOwner(0, BattleAnim_CallbackStartEffect132Descriptor39DelayedRiseFade,
                                               &gBattleAnimParticleDescriptors[0x39], 8, 3, 2, 0, 0x46, 0);
    BattleAnim_CreateEffectSlotForCurrentOwner(0x10, BattleAnim_CallbackStartEffect132Descriptor39DelayedRiseFade,
                                               &gBattleAnimParticleDescriptors[0x39], 8, 3, 2, 0, 0x46, 0);
}
