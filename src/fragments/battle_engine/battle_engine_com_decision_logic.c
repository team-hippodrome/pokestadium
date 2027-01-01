#include "battle_engine.h"
#include "include/math.h"
#include "src/jpeg_stream.h"
#include "src/gb_data.h"

/*AI logic*/

SpeciesLevelUpLearnset sAiLearnsets[18];
u8 sAiLearnsetSpecies[0x14];
AIDifficultyConfig* sAiDifficulty;
BattleAiSideState gBattleAI_ActivePokemon[2];
s32 pad_D_843C60A0;
// The COM's side and its foe's: the teams, the active Pokemon on each, and the battle state inside those.
BattleAiTeamState* sAiOwnTeam;
BattleAiTeamState* sAiFoeTeam;
BattleAiMonState* sAiOwnMon;
BattleAiMonState* sAiFoeMon;
BattleMonRuntime* sAiOwnRuntime;
BattleMonRuntime* sAiFoeRuntime;
s32 sAiFoeSwitchPredicted;         // Set while the COM scores its choices against a Pokemon it expects to come in.
AIDecisionScratch sAiDecisions[2]; // [0] against the active foe, [1] against the predicted one.
u8 sAiDecisionIndex;
BattleAiConfig sAiConfig;
u8 sLastRandomMove[2]; // Per side: the previous result of BattleAI_ResolveRandomMove.
u16 sAiPredictedDamage;
u16 sAiDamagePower;
u16 sAiDamageAttack;
u16 sAiDamageDefense;
u16 sAiDamageLevel;
u8 sAiCritExpected; // Set when the critical-hit chance is high enough to count on.
BattleAiMoveCache sAiMoveCache;
s32 sAiRandomLcg;
u32 sAiRandomLfsr;

// Predicted foe switches in a row that did not happen; each one halves the chance of predicting another.
s32 sAiWrongSwitchPredictions = 0;

static u8 D_8438AFB4[] = {
    0x05, 0x0D, 0x0E, 0x12, 0x19, 0x5C, 0x20, 0x22, 0x24, 0x26, 0x3D, 0x37, 0x3A, 0x3B, 0x3F, 0x06, 0x42, 0x44, 0x45,
    0x63, 0x48, 0x4C, 0x52, 0x55, 0x57, 0x59, 0x5A, 0x5B, 0x5E, 0x64, 0x66, 0x68, 0x73, 0x75, 0x76, 0x78, 0x79, 0x7E,
    0x81, 0x82, 0x87, 0x8A, 0x8F, 0x9C, 0x56, 0x95, 0x99, 0x9D, 0xA1, 0xA4, 0x0F, 0x13, 0x39, 0x46, 0x94, 0x00,
};

static u8 D_8438AFEC[] = {
    0x16, 0x49, 0x4F, 0x34, 0x35, 0x7E, 0x37, 0x6E, 0x38, 0x51, 0x6A, 0x4F, 0x28, 0x6A, 0x29, 0x10, 0x12, 0x13, 0x9E,
    0xA2, 0x77, 0x41, 0x23, 0x89, 0x55, 0x57, 0x1C, 0x9A, 0x2D, 0x28, 0x22, 0x1E, 0x20, 0x05, 0x76, 0x2F, 0x27, 0x6D,
    0x2F, 0x66, 0x30, 0x72, 0x47, 0x4E, 0x50, 0x4A, 0x93, 0x8D, 0x3C, 0x5B, 0x59, 0x06, 0x9A, 0x32, 0x38, 0x02, 0x45,
    0x2E, 0x7E, 0x91, 0x37, 0x42, 0x64, 0x86, 0x5E, 0x02, 0x43, 0x19, 0x4A, 0x23, 0x4B, 0x28, 0x5C, 0x6A, 0x58, 0x9D,
    0x34, 0x53, 0x9C, 0x85, 0x31, 0x56, 0x1F, 0x1F, 0xA1, 0x3E, 0x3A, 0x8B, 0x97, 0x80, 0x83, 0x6D, 0x7A, 0x65, 0x14,
    0x8A, 0x60, 0x0B, 0x98, 0x78, 0x99, 0x8C, 0x79, 0x7D, 0x9B, 0x88, 0x04, 0x6F, 0x7B, 0x7C, 0x1E, 0x20, 0x87, 0x84,
    0x92, 0x6C, 0x38, 0x27, 0x7F, 0x37, 0x69, 0x70, 0xA3, 0x8E, 0x09, 0x07, 0x0C, 0x24, 0x96, 0x52, 0x39, 0x90, 0x62,
    0x36, 0x2A, 0x53, 0xA0, 0x6E, 0x83, 0x6A, 0xA3, 0x13, 0x9C, 0x3B, 0x57, 0x8F, 0x23, 0x52, 0x3F, 0x5E, 0x76,
};
static u8 D_8438B084[] = {
    0x00, 0x00, 0x01, 0x00, 0x00, 0x03, 0x00, 0x03, 0x00, 0x01, 0x01, 0x00, 0x01, 0x03, 0x02, 0x00, 0x00, 0x01, 0x01,
    0x00, 0x02, 0x01, 0x00, 0x03, 0x02, 0x03, 0x01, 0x03, 0x03, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x02, 0x00, 0x02,
    0x00, 0x01, 0x01, 0x03, 0x02, 0x02, 0x03, 0x02, 0x03, 0x03, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
static u8 D_8438B0BC[] = {
    0x32, 0x75, 0x66, 0x76, 0x82,
};

static u8 D_8438B0C4[] = {
    0x63, 0x68, 0x80, 0x78, 0x14, 0x26, 0x99, 0x64, 0x5C, 0x24, 0x9C, 0x22, 0x3F, 0x53, 0x23, 0xA4, 0x66,
};

static u8 D_8438B0D8[] = {
    0xA,  0xB,  0xC,  0xD,  0xE,  0xF,  0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x32,
    0x33, 0x34, 0x35, 0x36, 0x37, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F, 0x40, 0x41,
};
static u8 D_8438B0F4[] = { 0x27, 0x2B };

void BattleAI_LoadConfiguration(s32 arg0, u32 arg1) {
    u32 temp_a1 = (u32)_7820E0_ROM_START + arg0 * 0x48;

    Dma_WriteChunks(arg1, temp_a1, temp_a1 + 0x48, 0);
}

void func_843767DC(void) {
}

s32 BattleAI_RandomBelowInclusive(s32 arg0) {
    s32 var_v1_1;
    u8 var_v1_2;
    s32 var_v1;

    if (arg0 <= 0) {
        return 0;
    }

    var_v1_1 = (osGetCount() & 0xFF0) >> 4;
    var_v1_2 = var_v1_1;
    while (var_v1_2 > 0) {
        sAiRandomLcg = (sAiRandomLcg * 0x49967AD5) + 0x3039;
        if (sAiRandomLfsr & 1) {
            sAiRandomLfsr ^= 0x8421;
        }
        sAiRandomLfsr >>= 1;
        var_v1_2--;
    }

    var_v1 = (sAiRandomLcg ^ sAiRandomLfsr) % (arg0 + 1);
    if (var_v1 < 0) {
        var_v1 = 0;
    }
    if (arg0 < var_v1) {
        var_v1 = arg0;
    }
    return var_v1;
}

void BattleAI_SeedRandomState(u8 arg0) {
    sAiRandomLcg ^= (osGetCount() * arg0);
    sAiRandomLfsr = ~sAiRandomLcg;
}

/* Critical-hit chance out of 255, as Battle_CheckCriticalHit works it out. */
u8 BattleAI_EstimateCriticalHitChance(BattleMonRuntime* arg0, BattleMonRuntime* arg1, u8 arg2) {
    s32 var_v1;

    if (sBattleMechanicsSetting[0] == 1) {
        var_v1 = (gSpeciesData[arg0->id - 1].baseSpeed + 0x4C) >> 2;
    } else {
        var_v1 = gSpeciesData[arg0->id - 1].baseSpeed >> 1;
    }

    if (sBattleMechanicsSetting[0] != 1) {
        if (arg0->volatileStatusFlags & 4) {
            var_v1 >>= 1;
        } else {
            var_v1 *= 2;
        }
    } else if (arg0->volatileStatusFlags & 4) {
        var_v1 += 0x28;
        var_v1 *= 4;
    } else {
        var_v1 *= 2;
    }

    if ((arg2 != 2) && (arg2 != 0x4B) && (arg2 != 0x98) && (arg2 != 0xA3)) {
        var_v1 >>= 1;
    } else {
        var_v1 *= 4;
        if (var_v1 >= 0x100) {
            var_v1 = 0xFF;
        }
    }

    if (var_v1 >= 0x100) {
        var_v1 = 0xFF;
    }

    if (var_v1 <= 0) {
        var_v1 = 1;
    }
    return var_v1;
}

/* Replace the predicted damage of Super Fang and fixed-damage moves. arg0 is the user. */
//!bug Super Fang halves the user's HP here; Battle_ResolveMoveDamage halves the target's.
//@src/fragments/battle_engine/battle_engine_mechanics.c
u16 BattleAI_ApplyMoveEffectDamageOverride(BattleMonRuntime* arg0, BattleMonRuntime* arg1) {
    s32 var_v0;

    switch (sAiMoveCache.effect) {
        case 38:
            break;

        case 40:
            sAiPredictedDamage = arg0->displayHp / 2;
            if (sAiPredictedDamage == 0) {
                sAiPredictedDamage = 1;
            }
            break;

        case 41:
            switch (sAiMoveCache.moveId) {
                case 0x45:
                case 0x65:
                    var_v0 = arg0->level;
                    break;

                case 0x31:
                    var_v0 = 0x14;
                    break;

                case 0x52:
                    var_v0 = 0x28;
                    break;

                default:
                    var_v0 = arg0->level;
                    var_v0 = (var_v0 >> 1) + (var_v0 >> 2);
            }

            sAiPredictedDamage = var_v0;
            break;

        default:
            if (sAiMoveCache.power == 0) {
                return sAiPredictedDamage;
            }
            break;
    }

    return sAiPredictedDamage;
}

void BattleAI_ClampDamageRatio(void) {
    if (sAiPredictedDamage >= 2) {
        sAiPredictedDamage = (sAiPredictedDamage * 0xFF) / 255;
    }
}

/* Apply STAB and the type matchups to the predicted damage; Struggle has neither. */
void BattleAI_ApplyTypeEffectAndStab(BattleMonRuntime* arg0, BattleMonRuntime* arg1) {
    TypeEffectivenessEntry* var_v0;
    u8 tmp1 = arg0->types[0];
    u8 tmp2 = arg0->types[1];
    u8 tmp11 = arg1->types[0];
    u8 tmp21 = arg1->types[1];
    u8 tmp3 = sAiMoveCache.type;

    if (sAiMoveCache.moveId != 0xA5) {
        if ((tmp3 == tmp1) || (tmp3 == tmp2)) {
            sAiPredictedDamage += sAiPredictedDamage >> 1;
        }

        var_v0 = sTypeEffects;
        while (var_v0->attackType != 0xFF) {
            if ((var_v0->attackType == tmp3) && ((var_v0->defenseType == tmp11) || (var_v0->defenseType == tmp21))) {
                sAiPredictedDamage = (sAiPredictedDamage * var_v0->multiplier) / 10;
            }
            var_v0++;
        }
    }
}

/* Cache a move and choose the stats and level it uses, as InitBattleParameters does. */
void BattleAI_PrepareDamageCalcState(BattleMonRuntime* arg0, BattleMonRuntime* arg1, u8 arg2) {
    MoveData* temp_v0 = &gMoveData[arg2 - 1];

    sAiMoveCache.moveId = temp_v0->moveId;
    sAiMoveCache.effect = temp_v0->effect;
    sAiMoveCache.power = temp_v0->power;
    sAiMoveCache.type = temp_v0->type;
    sAiMoveCache.accuracy = temp_v0->accuracy;
    sAiMoveCache.pp = temp_v0->pp;

    sAiPredictedDamage = 0;
    sAiDamagePower = sAiMoveCache.power;
    if (sAiDamagePower) {
        if (sAiMoveCache.type < 0x14) {
            sAiDamageDefense = arg1->modifiedDefense;
            if (arg1->uniqueStatusFlags & 4) {
                sAiDamageDefense *= 2;
            }

            if (sAiCritExpected != 0) {
                sAiDamageDefense = arg1->unmodifiedDefense;
                sAiDamageAttack = arg0->unmodifiedAttack;
            } else {
                sAiDamageAttack = arg0->modifiedAttack;
            }
        } else {
            sAiDamageDefense = arg1->modifiedSpecial;
            if (arg1->uniqueStatusFlags & 2) {
                sAiDamageDefense *= 2;
            }

            if (sAiCritExpected != 0) {
                sAiDamageDefense = arg1->unmodifiedSpecial;
                sAiDamageAttack = arg0->unmodifiedSpecial;
            } else {
                sAiDamageAttack = arg0->modifiedSpecial;
            }
        }

        if (sAiDamageAttack & 0xFF00) {
            if (sAiDamageDefense & 0xFF00) {
                sAiDamageAttack >>= 2;
                sAiDamageDefense >>= 2;
                if (sAiDamageAttack == 0) {
                    sAiDamageAttack = 1;
                }
            }
        }

        sAiDamageLevel = arg0->level;
        if (sAiCritExpected != 0) {
            sAiDamageLevel *= 2;
        }
    }
}

/* The damage formula of Battle_CalcDamage on the predicted values. */
void BattleAI_CalcDamage(BattleMonRuntime* arg0, BattleMonRuntime* arg1) {
    u8 tmp = sAiMoveCache.effect;

    if (tmp == 7) {
        sAiDamageDefense >>= 1;
        if (sAiDamageDefense == 0) {
            sAiDamageDefense = 1;
        }
    }

    if (sAiDamageDefense == 0) {
        sAiDamageDefense = 1;
    }

    sAiPredictedDamage +=
        (((((sAiDamageLevel * 2) / 5) + 2) * sAiDamagePower * sAiDamageAttack) / sAiDamageDefense) / 50;

    if (sAiPredictedDamage >= 0x3E5) {
        sAiPredictedDamage = 0x3E4;
    }

    if (sAiDamagePower != 0) {
        sAiPredictedDamage += 2;
    }
}

/* Predict the damage of move arg2 from arg0 to arg1; arg3 includes STAB and type matchups. */
u16 BattleAI_PredictDamage(BattleMonRuntime* arg0, BattleMonRuntime* arg1, u8 arg2, u8 arg3) {
    if (BattleAI_EstimateCriticalHitChance(arg0, arg1, arg2) >= (0xE6 - (sAiDifficulty->unk_04 / 2))) {
        sAiCritExpected = 1;
    } else {
        sAiCritExpected = 0;
    }

    BattleAI_PrepareDamageCalcState(arg0, arg1, arg2);
    BattleAI_CalcDamage(arg0, arg1);

    if (arg3 != 0) {
        BattleAI_ApplyTypeEffectAndStab(arg0, arg1);
    }

    BattleAI_ClampDamageRatio();
    return BattleAI_ApplyMoveEffectDamageOverride(arg0, arg1);
}

void BattleAI_ResetTeamState(BattleAiMonState* arg0) {
    u8 i;
    BattleMonRuntime* temp_v0 = &arg0->runtime;

    arg0->unk_04 = 0;
    for (i = 0; i < 6; i++) {
        temp_v0->statChanges[i] = 7;
    }

#if defined(VERSION_JP)
    temp_v0->uniqueStatusFlags = 0;
    temp_v0->volatileStatusFlags = 0;
    temp_v0->immobilizedReason = 0;
#else
    temp_v0->immobilizedReason = 0;
    temp_v0->volatileStatusFlags = 0;
    temp_v0->uniqueStatusFlags = 0;
#endif
}

s32 BattleAI_ScaleSignedRatio(s32 arg0, s32 arg1) {
    s32 var_a2;
    s32 var_v0;
    s32 var_v1;

    if (arg0 == 0) {
        var_v1 = 0;
    } else if (arg1 == 0) {
        if (arg0 >= 0) {
            var_a2 = 1;
        } else {
            var_a2 = -1;
        }
        var_v1 = var_a2 * 0xFF;
    } else {
        if (arg0 >= 0) {
            var_v0 = arg0;
        } else {
            var_v0 = -arg0;
        }

        if (arg1 >= 0) {
            var_a2 = arg1;
        } else {
            var_a2 = -arg1;
        }

        if (var_a2 < var_v0) {
            if (arg0 >= 0) {
                var_v0 = 1;
            } else {
                var_v0 = -1;
            }

            if (arg1 >= 0) {
                var_a2 = 1;
            } else {
                var_a2 = -1;
            }
            var_v1 = (var_a2 * var_v0) * 0xFF;
        } else {
            var_v1 = (arg0 * 0xFF) / arg1;
        }
    }

    if (var_v1 >= 0) {
        var_a2 = var_v1;
    } else {
        var_a2 = -var_v1;
    }

    if (var_a2 < 0x100) {
        return var_v1;
    }

    if (var_v1 >= 0) {
        var_a2 = 1;
    } else {
        var_a2 = -1;
    }
    return var_a2 * 0xFF;
}

void BattleAI_AppendTrainerTeamSpecies(TeamRoster* arg0) {
    u8 i;
    u8 j;
    s32 temp_v0;
    u8 temp_a0;

    if (arg0 == NULL) {
        return;
    }

    i = 0;
    while (i < 18 && sAiLearnsetSpecies[i] > 0) {
        i++;
    }

    for (j = 0; j < arg0->rosterInfo->numberOfPokemonCanBePicked; j++) {
        temp_v0 = i + j;
        if (temp_v0 >= 18) {
            break;
        }
        temp_a0 = arg0->pokemonPicked[j].species.id;
        sAiLearnsetSpecies[temp_v0] = temp_a0;
        Battle_DmaLoadLevelUpLearnset(temp_a0, &sAiLearnsets[temp_v0]);
    }
}

s32 BattleAI_FindSpeciesIndex(s32 arg0) {
    s32 temp_v0 = sAiFoeTeam->totalBrought + sAiOwnTeam->totalBrought;
    u8 i;

    for (i = 0; i < temp_v0; i++) {
        if (arg0 == sAiLearnsetSpecies[i]) {
            return i;
        }
    }

    return 0;
}

s32 BattleAI_IsThresholdMet(u8 arg0, u8 arg1) {
    if (arg0 >= D_8438B084[arg1 - 1]) {
        return 1;
    }
    return 0;
}

u16 BattleAI_ScaleStatHigh(BattleMonRuntime* arg0) {
    u16 var_v1 = arg0->unmodifiedSpeed << 2;

    if (arg0->pendingStatusCondition & 0x40) {
        var_v1 >>= 2;
    }

    if (var_v1 == 0) {
        var_v1++;
    }

    return var_v1;
}

u16 BattleAI_ScaleStatLow(BattleMonRuntime* arg0) {
    u16 var_v1 = arg0->unmodifiedSpeed >> 2;

    if (arg0->pendingStatusCondition & 0x40) {
        var_v1 >>= 2;
    }

    if (var_v1 == 0) {
        var_v1++;
    }
    return var_v1;
}

f32 Battle_GetTypeEffectiveness(u8 arg0, BattleMonRuntime* arg1) {
    TypeEffectivenessEntry* var_v0 = &sTypeEffects[0];
    u8 temp_v1 = arg1->types[0];
    u8 temp_a2 = arg1->types[1];
    f32 var_fv1 = 1.0f;

    while (var_v0->attackType != 0xFF) {
        if ((var_v0->attackType == arg0) && ((var_v0->defenseType == temp_v1) || (var_v0->defenseType == temp_a2))) {
            var_fv1 *= var_v0->multiplier / 10.0f;
        }
        var_v0++;
    }

    return var_fv1;
}

s32 BattleAI_AllCandidatesResistType(u8 arg0, BattleAiTeamState* arg1) {
    u8 i;
    u8 j;
    u8 var_s0;
    s32 var_a0;
    u8 end;

    for (i = 0; i < arg1->trainerCount; i++) {
        if (i) {
            var_s0 = arg1->broughtCounts[0];
        } else {
            var_s0 = 0;
        }

        if (arg1->pickedCounts[i] == arg1->revealedCounts[i]) {
            var_a0 = arg1->pickedCounts[i];
        } else {
            var_a0 = arg1->broughtCounts[i];
        }

        end = (s32)var_a0 + var_s0;
        for (j = var_s0; j < end; j++) {
            if ((arg1->mons[j].runtime.displayHp > 0) &&
                (Battle_GetTypeEffectiveness(arg0, &arg1->mons[j].runtime) == 0.0f)) {
                return 0;
            }
        }
    }
    return 1;
}

s32 BattleAI_IsTypeMatchupAllowed(u8 arg0, u8 arg1) {
    u8 temp_a1;
    s32 temp_a0;
    u8 var_a0;

    temp_a0 = arg0 - 1;
    temp_a1 = arg1 - 1;

    if ((arg0 == 0) || (arg1 == 0)) {
        return 0;
    }

    var_a0 = gSpeciesData[temp_a0].tmHmLearnset[temp_a1 / 8];

    switch (arg0) {
        case 0x6:
            if (temp_a1 / 8 == 6) {
                var_a0 |= 8;
            }
            break;

        case 0xC:
        case 0x30:
        case 0x31:
            if (temp_a1 / 8 == 6) {
                var_a0 |= 0x40;
            }
            break;

        case 0x32:
        case 0x33:
        case 0x8D:
            if (temp_a1 / 8 == 6) {
                var_a0 |= 4;
            }
            break;
    }

    return var_a0 & (1 << (temp_a1 & 7)) & 0xFF;
}

s32 BattleAI_HasCandidateStatusMask(BattleAiTeamState* arg0, u8 arg1) {
    u8 j;
    u8 i;
    u8 end;
    u8 var_a1;

    for (i = 0; i < arg0->trainerCount; i++) {
        var_a1 = (i) ? arg0->broughtCounts[0] : 0;

        end = arg0->pickedCounts[i] + var_a1;

        for (j = var_a1; j < end; j++) {
            if ((arg0->mons[j].runtime.pendingStatusCondition & arg1) && (arg0->mons[j].runtime.displayHp > 0)) {
                return 1;
            }
        }
    }

    return 0;
}

u8 BattleAI_ClassifyMoveAvailability(BattleAiMonState* arg0, BattleAiMonState* arg1, u8 arg2) {
    u8 i;
    u8 sp36;
    u8 temp_v0;
    BattleMonRuntime* sp30;

    sp30 = &arg1->runtime;
    if (arg1 == sAiOwnMon) {
        sp36 = gBattleAI_ActivePokemon->aiSide;
    } else {
        sp36 = 1 - gBattleAI_ActivePokemon->aiSide;
    }

    if (arg0 == arg1) {
        for (i = 0; i < 4; i++) {
            if (arg2 == sp30->moves[i]) {
                return 2;
            }
        }
        return 0;
    }

    temp_v0 = BattleAI_FindSpeciesIndex(sp30->id);

    for (i = 0; i < 4; i++) {
        if ((arg1->knownMoves | (arg1->knownMoves >> 4)) & (1 << i) && (arg2 == sp30->moves[i])) {
            return 2;
        }
    }

    if (((arg1->knownMoves | (arg1->knownMoves >> 4)) ^ 0xF) != 0) {
        for (i = 0; i < 4; i++) {
            if (arg2 == gSpeciesData[sp30->id - 1].startingMoves[i]) {
                return 1;
            }

            if ((sPlayerTagTeam[sp36]->firstPartner != 0) &&
                (arg2 == gSpeciesData[sPlayerTagTeam[sp36]->firstPartner - 1].startingMoves[i])) {
                return 1;
            }

            if ((sPlayerTagTeam[sp36]->secondPartner != 0) &&
                (arg2 == gSpeciesData[sPlayerTagTeam[sp36]->secondPartner - 1].startingMoves[i])) {
                return 1;
            }
        }

        for (i = 0; sAiLearnsets[temp_v0].levels[i] != 0 && sp30->level >= sAiLearnsets[temp_v0].levels[i]; i++) {
            if (arg2 == sAiLearnsets[temp_v0].moves[i]) {
                return 1;
            }
        }

        for (i = 1; i < 0x38; i++) {
            if ((BattleAI_IsTypeMatchupAllowed(sp30->id, i) != 0) && (arg2 == D_8438AFB4[i - 1])) {
                return 1;
            }
        }
    }

    return 0;
}

void func_843779C0(void) {
}

u8 BattleAI_FindHeuristicMove(BattleAiMonState* arg0, BattleAiMonState* arg1, u8 arg2, u8* arg3) {
    u8 temp_v0;

    switch (arg2) {
        case 1:
            *arg3 = 0xC;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }

            *arg3 = 0x20;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }

            *arg3 = 0x5A;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }
            break;

        case 0:
            *arg3 = 0x99;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }

            *arg3 = 0x78;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }
            break;

        case 2:
            *arg3 = 0x69;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }

            *arg3 = 0x87;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }

            *arg3 = 0x9C;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }
            break;

        case 3:
            *arg3 = 0x5B;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }

            *arg3 = 0x13;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }
            break;

        case 4:
            *arg3 = 0x4E;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }

            *arg3 = 0x56;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }

            *arg3 = 0x89;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }
            break;

        case 10:
            *arg3 = 0xE;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }

            *arg3 = 0x60;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }

            *arg3 = 0x9F;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }
            break;

        case 11:
            *arg3 = 0x70;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }

            *arg3 = 0x97;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }

            *arg3 = 0x6A;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }

            *arg3 = 0x6E;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }

            *arg3 = 0x6F;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }
            break;

        case 12:
            *arg3 = 0x61;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }
            break;

        case 13:
            *arg3 = 0x85;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }

            *arg3 = 0x4A;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }
            break;

        case 14:
            *arg3 = 0x68;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }

            *arg3 = 0x6B;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }
            break;

        case 20:
            *arg3 = 0x2D;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }
            break;

        case 21:
            *arg3 = 0x67;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }

            *arg3 = 0x27;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }

            *arg3 = 0x2B;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }
            break;

        case 22:
            *arg3 = 0x51;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }
            break;

        case 24:
            *arg3 = 0x1C;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }

            *arg3 = 0x6C;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }

            *arg3 = 0x86;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }

            *arg3 = 0x94;
            temp_v0 = BattleAI_ClassifyMoveAvailability(arg0, arg1, *arg3);
            if (temp_v0 != 0) {
                return temp_v0;
            }
            break;
    }
    return 0;
}

u8 BattleAI_SelectBestHeuristicCandidate(BattleAiMonState* arg0, BattleAiTeamState* arg1, u8* arg2, u8 arg3, u8* arg4) {
    s32 i;
    s32 j;
    u8 temp_v0;
    u8 var_s4;
    s32 var_a0;
    s32 var_v0;
    UNUSED s32 pad;

    var_s4 = 0;

    for (i = 0; i < arg1->trainerCount; i++) {
        var_v0 = (i != 0) ? arg1->broughtCounts[0] : 0;

        if (arg1->pickedCounts[i] == arg1->revealedCounts[i]) {
            var_a0 = arg1->pickedCounts[i];
        } else {
            var_a0 = arg1->broughtCounts[i];
        }

        for (j = var_v0; j < var_a0 + var_v0; j++) {
            if (arg1->mons[j].runtime.displayHp > 0) {
                temp_v0 = BattleAI_FindHeuristicMove(arg0, &arg1->mons[j], arg3, arg4);
                if (var_s4 < temp_v0) {
                    var_s4 = temp_v0;
                    *arg2 = j;
                }
            }
        }
    }

    return var_s4;
}

s32 BattleAI_IsPriorityTableMove(u8 arg0, u8 arg1) {
    if (arg0 == 0) {
        return 0;
    }

    if (arg1 == D_8438AFEC[arg0 - 1]) {
        return 1;
    }
    return 0;
}

u8 BattleAI_ScoreCategorySetLowPP(BattleAiMonState* arg0, BattleAiMonState* arg1) {
    u8 sp27;
    u8 temp_v0;
    u8 sp25 = 0;

    temp_v0 = BattleAI_FindHeuristicMove(arg0, arg1, 0xA, &sp27);
    if (temp_v0 && (arg1->runtime.statChanges[0] < 0xD) && (sp25 < temp_v0)) {
        sp25 = temp_v0;
    }

    temp_v0 = BattleAI_FindHeuristicMove(arg0, arg1, 0xB, &sp27);
    if (temp_v0 && (arg1->runtime.statChanges[1] < 0xD) && (sp25 < temp_v0)) {
        sp25 = temp_v0;
    }

    temp_v0 = BattleAI_FindHeuristicMove(arg0, arg1, 0xC, &sp27);
    if (temp_v0 && (arg1->runtime.statChanges[2] < 0xD) && (sp25 < temp_v0)) {
        sp25 = temp_v0;
    }

    temp_v0 = BattleAI_FindHeuristicMove(arg0, arg1, 0xD, &sp27);
    if (temp_v0 && (arg1->runtime.statChanges[3] < 0xD) && (sp25 < temp_v0)) {
        sp25 = temp_v0;
    }

    temp_v0 = BattleAI_FindHeuristicMove(arg0, arg1, 0xE, &sp27);
    if (temp_v0 && (arg1->runtime.statChanges[5] < 0xD) && (sp25 < temp_v0)) {
        sp25 = temp_v0;
    }

    return sp25;
}

u8 BattleAI_ScoreCategorySetReady(BattleAiMonState* arg0, BattleAiMonState* arg1) {
    u8 sp2F;
    u8 temp_v0;
    u8 sp2D = 0;
    UNUSED s32 pad[1];

    if (arg0->runtime.volatileStatusFlags & 0x12) {
        return 0;
    }

    temp_v0 = BattleAI_FindHeuristicMove(arg0, arg1, 0x14, &sp2F);
    if ((temp_v0 != 0) && (arg1->runtime.statChanges[0] >= 2) && (sp2D < temp_v0)) {
        sp2D = temp_v0;
    }

    temp_v0 = BattleAI_FindHeuristicMove(arg0, arg1, 0x15, &sp2F);
    if (temp_v0 != 0) {
        if ((arg1->runtime.statChanges[1] >= 2) && (sp2D < temp_v0)) {
            sp2D = temp_v0;
        }
    }

    temp_v0 = BattleAI_FindHeuristicMove(arg0, arg1, 0x16, &sp2F);
    if (temp_v0 != 0) {
        if ((arg1->runtime.statChanges[2] >= 2) && (sp2D < temp_v0)) {
            sp2D = temp_v0;
        }
    }

    temp_v0 = BattleAI_FindHeuristicMove(arg0, arg1, 0x18, &sp2F);
    if (temp_v0 != 0) {
        if ((arg1->runtime.statChanges[5] >= 2) && (sp2D < temp_v0)) {
            sp2D = temp_v0;
        }
    }
    return sp2D;
}

u8 BattleAI_HasExactlyOneUsableCandidate(BattleAiTeamState* arg0) {
    u8 i;
    u8 j;
    u8 temp_t2;
    u8 var_v0 = 0;
    u8 var_a2;

    for (i = 0; i < arg0->trainerCount; i++) {
        if (i) {
            var_a2 = arg0->broughtCounts[0];
        } else {
            var_a2 = 0;
        }

        temp_t2 = arg0->pickedCounts[i] + var_a2;

        for (j = var_a2; j < temp_t2; j++) {
            if (arg0->mons[j].runtime.displayHp > 0) {
                var_v0++;
            }
        }
    }

    if (var_v0 == 1) {
        return 1;
    }
    return 0;
}

void BattleAI_InitializeOrderCandidates(TeamRoster* arg0, TeamRoster* arg1, TeamRoster* arg2, BattleAiSideState* arg3,
                                        s32 arg4) {
    s32 i;

    switch (arg4) {
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
            for (i = 0; i < 2; i++) {
                arg3[i].trainerCount = 1;
                arg3[i].broughtCounts[0] = 6;
                arg3[i].broughtCounts[1] = 0;
                arg3[i].totalBrought = 6;
                arg3[i].pickedCounts[0] = 3;
                arg3[i].pickedCounts[1] = 0;
                arg3[i].totalPicked = 3;
            }
            break;

        case 0:
        case 8:
            if (arg1 == NULL) {
                arg3->trainerCount = 1;
                arg3->broughtCounts[1] = 0;
                arg3->pickedCounts[0] = arg0->numberOfPokemonBrought;
                arg3->pickedCounts[1] = 0;
            } else {
                arg3->trainerCount = 2;
                arg3->pickedCounts[0] = arg0->numberOfPokemonBrought;
                arg3->pickedCounts[1] = arg1->numberOfPokemonBrought;
                arg3->broughtCounts[1] = arg1->rosterInfo->numberOfPokemonCanBePicked;
            }

            arg3[0].broughtCounts[0] = arg0->rosterInfo->numberOfPokemonCanBePicked;
            arg3[0].totalBrought = arg3[0].broughtCounts[0] + arg3[0].broughtCounts[1];
            arg3[0].totalPicked = arg3[0].pickedCounts[0] + arg3[0].pickedCounts[1];

            arg3[1].trainerCount = 1;
            arg3[1].pickedCounts[0] = arg2->numberOfPokemonBrought;
            arg3[1].broughtCounts[1] = 0;
            arg3[1].pickedCounts[1] = 0;

            arg3[1].totalBrought = arg3[1].broughtCounts[0] = arg3[1].totalPicked = arg3[1].pickedCounts[0];
            break;
    }
}

void BattleAI_UpdateRememberedMoveCandidate(BattleAiMonState* arg0, u8 arg1) {
    u8 sp2F = arg0->lastUsedMove;
    UNUSED s32 pad;

    if ((sp2F > 0) && (sp2F < 0xA6) && (sp2F != arg0->rememberedMoves[arg1])) {
        if (!(arg0->runtime.pendingStatusCondition & 7) && !(arg0->runtime.pendingStatusCondition & 0x20) &&
            !(arg0->runtime.volatileStatusFlags & 0x20)) {
            if (gMoveData[sp2F - 1].power != 0) {
                if (Battle_GetTypeEffectiveness(gMoveData[sp2F - 1].type, &arg0->runtime) != 0.0f) {
                    if ((gMoveData[sp2F - 1].effect != 7) && (gMoveData[sp2F - 1].effect != 0x26) &&
                        (gMoveData[sp2F - 1].effect != 0x28)) {
                        arg0->rememberedMoves[arg1] = sp2F;
                    }
                }
            }
        }
    }
}

u16 BattleAI_ScoreMove(BattleMonRuntime* arg0, BattleMonRuntime* arg1, u8 arg2) {
    u16 var_v0;

    if (sAiDifficulty->flags & 0x10) {
        var_v0 = BattleAI_PredictDamage(arg0, arg1, arg2, 1);
    } else if (sAiDifficulty->flags & 0x20) {
        var_v0 = BattleAI_PredictDamage(arg0, arg1, arg2, 0);
    } else {
        var_v0 = BattleAI_PredictDamage(arg0, arg1, arg2, 1);
    }

    switch (gMoveData[arg2 - 1].effect) {
        case 0x3:
            if (arg1->volatileStatusFlags & 0x10) {
                var_v0 = 0;
            }
            break;

        case 0x8:
            if (!(arg1->pendingStatusCondition & 7) || (arg1->volatileStatusFlags & 0x10)) {
                var_v0 = 0;
            }
            break;

        case 0x1D:
            var_v0 *= 4;
            break;

        case 0x26:
            if ((arg0->modifiedSpeed >= arg1->modifiedSpeed) &&
                (!(sAiDifficulty->flags & 0x10) ||
                 (Battle_GetTypeEffectiveness(gMoveData[arg2 - 1].type, arg1) != 0.0f))) {
                var_v0 = 0x3E7;
            } else {
                var_v0 = 0;
            }
            break;

        case 0x2C:
        case 0x4D:
            var_v0 *= 2;
            break;

        case 0xA:
        case 0xB:
        case 0xD:
        case 0xF:
        case 0x12:
        case 0x13:
        case 0x14:
        case 0x16:
        case 0x18:
        case 0x19:
        case 0x1C:
        case 0x20:
        case 0x2E:
        case 0x2F:
        case 0x31:
        case 0x32:
        case 0x33:
        case 0x34:
        case 0x35:
        case 0x38:
        case 0x39:
        case 0x3B:
        case 0x40:
        case 0x41:
        case 0x42:
        case 0x43:
        case 0x4F:
        case 0x52:
        case 0x53:
        case 0x54:
        case 0x55:
        case 0x56:
            var_v0 = 0;
            break;
    }
    return var_v0;
}

void BattleAI_PickBestMove(BattleMonRuntime* arg0, BattleMonRuntime* arg1, u16* arg2, u8* arg3, u8 arg4, u8 arg5) {
    u16 temp_v0;
    u8 var_a1;
    u16 tmp = arg4;

    if ((arg4 != 0) && (gMoveData[arg4 - 1].power != 0)) {
        if (1) {}
        if (1) {}
        if (1) {}
        if (1) {}
        temp_v0 = BattleAI_ScoreMove(arg0, arg1, arg4);

        var_a1 = gMoveData[arg4 - 1].effect;

        if (((var_a1 != 0x26) && (gMoveData[arg4 - 1].effect != 7)) || (arg5 == 0)) {
            switch (arg5) {
                case 1:
                    if ((gMoveData[arg4 - 1].type < 0xA) && (temp_v0 >= *arg2)) {
                        *arg3 = arg4;
                        *arg2 = temp_v0;
                    }
                    break;

                case 2:
                    if ((gMoveData[arg4 - 1].type >= 0xB) && (temp_v0 >= *arg2)) {
                        *arg3 = arg4;
                        *arg2 = temp_v0;
                    }
                    break;

                case 3:
                    if ((gMoveData[arg4 - 1].type < 2) && (temp_v0 >= *arg2)) {
                        *arg3 = arg4;
                        *arg2 = temp_v0;
                    }
                    break;

                case 10:
                    temp_v0 *= (f32)gMoveData[arg4 - 1].accuracy / 255.0;
                    if ((gMoveData[arg4 - 1].effect != 0x1A) && (gMoveData[arg4 - 1].effect != 0x27) &&
                        (gMoveData[arg4 - 1].effect != 0x2B) && (gMoveData[arg4 - 1].effect != 0x50) &&
                        (arg0->modifiedSpeed >= arg1->modifiedSpeed)) {
                        temp_v0 *= 2;
                    }

                    if (*arg2 < temp_v0) {
                        *arg3 = arg4;
                        *arg2 = temp_v0;
                        return;
                    }
                    break;

                case 12:
                    if ((gMoveData[arg4 - 1].effect != 0x1A) && (gMoveData[arg4 - 1].effect != 0x27) &&
                        (gMoveData[arg4 - 1].effect != 0x2B) && (gMoveData[arg4 - 1].effect != 0x50)) {
                        temp_v0 *= 2;
                    }

                    if (*arg2 < temp_v0) {
                        *arg3 = arg4;
                        *arg2 = temp_v0;
                        return;
                    }
                    break;

                case 11:
                    if ((gMoveData[arg4 - 1].effect == 0x27) || (gMoveData[arg4 - 1].effect == 0x2B)) {
                        temp_v0 = 0;
                    }

                    if (*arg2 < temp_v0) {
                        *arg3 = arg4;
                        *arg2 = temp_v0;
                        return;
                    }
                    break;

                default:
                    if (*arg2 < temp_v0) {
                        *arg3 = arg4;
                        *arg2 = temp_v0;
                    }
                    break;
            }
        }
    }
}

s32 BattleAI_ScoreAllCandidateMoves(BattleAiMonState* arg0, BattleAiMonState* arg1, u8* arg2, u8 arg3) {
    u8 i;
    u8 spDE;
    u8 var_v0_2;
    u8 var_s0;
    UNUSED s32 pad;
    u16 spD6;
    BattleAiMonState sp60;
    s16 tmp;
    BattleMonRuntime* temp_s2;
    UNUSED s32 pad2;

    spD6 = 0;
    *arg2 = 0;
    temp_s2 = &arg0->runtime;
    spDE = BattleAI_FindSpeciesIndex(temp_s2->id);

    if (temp_s2->immobilizedReason & 1) {
        *arg2 = 0x75;

        switch (arg3) {
            case 1:
            case 3:
            case 11:
                if (temp_s2->effectTurnsLeft != 0) {
                    spD6 = 0;
                } else {
                    spD6 = temp_s2->effectCounter * 2;
                }
                break;

            case 12:
                if ((temp_s2->effectTurnsLeft - 1) > 0) {
                    spD6 = 0;
                } else {
                    spD6 = temp_s2->effectCounter * 2;
                }
                break;

            default:
                spD6 = BattleAI_ScoreMove(temp_s2, &arg1->runtime, 0x75);
                break;
        }
    } else if (temp_s2->immobilizedReason & 2) {
        i = (arg0 == sAiOwnMon) ? gBattleAI_ActivePokemon->aiSide : 1 - gBattleAI_ActivePokemon->aiSide;
        *arg2 = sActivePokemon[i]->state.runtime.usedMove;
        spD6 = BattleAI_ScoreMove(temp_s2, &arg1->runtime, *arg2);
    } else if ((temp_s2->immobilizedReason & 0x10) || (temp_s2->immobilizedReason & 0x20) ||
               (temp_s2->immobilizedReason & 0x40)) {
        i = (arg0 == sAiOwnMon) ? gBattleAI_ActivePokemon->aiSide : 1 - gBattleAI_ActivePokemon->aiSide;
        *arg2 = sActivePokemon[i]->state.runtime.usedMove;
        spD6 = BattleAI_ScoreMove(temp_s2, &arg1->runtime, *arg2);

        if (arg3 == 0xC) {
            _bcopy(arg0, &sp60, sizeof(BattleAiMonState));
            sp60.runtime.immobilizedReason &= ~0x30;
            spD6 += BattleAI_ScoreAllCandidateMoves(&sp60, arg1, arg2, 0xB);
        }
    } else if (temp_s2->volatileStatusFlags & 0x20) {
        *arg2 = 0x3F;
        if (arg3 == 0xC) {
            _bcopy(arg0, &sp60, sizeof(BattleAiMonState));
            sp60.runtime.volatileStatusFlags &= ~0x20;
            spD6 = BattleAI_ScoreAllCandidateMoves(&sp60, arg1, arg2, 0xB);
        } else {
            spD6 = 0;
        }
    } else if (temp_s2->volatileStatusFlags & 0x40) {
        *arg2 = 0x63;
        spD6 = BattleAI_ScoreMove(temp_s2, &arg1->runtime, 0x63);
    } else if (((arg0->knownMoves | (arg0->knownMoves >> 4)) ^ 0xF) != 0) {
        for (i = 0; i < 4; i++) {
            if ((arg0->knownMoves | (arg0->knownMoves >> 4)) & (1 << i)) {
                BattleAI_PickBestMove(temp_s2, &arg1->runtime, &spD6, arg2, temp_s2->moves[i], arg3);
            }
        }

        if (sAiDifficulty->flags & 0x2000) {
            if (arg0->rememberedMoves[arg1->teamSlot] != 0) {
                BattleAI_PickBestMove(temp_s2, &arg1->runtime, &spD6, arg2, arg0->rememberedMoves[arg1->teamSlot],
                                      arg3);
            }
        }

        if (spD6 == 0) {
            for (i = 0; i < 4 && (tmp = gSpeciesData[temp_s2->id - 1].startingMoves[i]); i++) {
                BattleAI_PickBestMove(temp_s2, &arg1->runtime, &spD6, arg2, tmp, arg3);
            }

            if (temp_s2 == sAiFoeRuntime) {
                var_v0_2 = 0;
            } else {
                var_v0_2 = 1;
            }

            if (sPlayerTagTeam[var_v0_2]->firstPartner != 0) {
                for (i = 0; i < 4 && (tmp = gSpeciesData[sPlayerTagTeam[var_v0_2]->firstPartner - 1].startingMoves[i]);
                     i++) {
                    BattleAI_PickBestMove(temp_s2, &arg1->runtime, &spD6, arg2, tmp, arg3);
                }
            }

            if (sPlayerTagTeam[var_v0_2]->secondPartner != 0) {
                for (i = 0;
                     i < 4 && (tmp = gSpeciesData[sPlayerTagTeam[var_v0_2]->secondPartner - 1].startingMoves[i]) != 0;
                     i++) {
                    BattleAI_PickBestMove(temp_s2, &arg1->runtime, &spD6, arg2, tmp, arg3);
                }
            }

            for (i = 0; i < 10; i++) {
                if ((sAiLearnsets[spDE].levels[i] != 0) && (temp_s2->level >= sAiLearnsets[spDE].levels[i])) {
                    tmp = sAiLearnsets[spDE].moves[i];
                    BattleAI_PickBestMove(temp_s2, &arg1->runtime, &spD6, arg2, tmp, arg3);
                }
            }

            for (i = 1; i < 0x38; i++) {
                if ((BattleAI_IsTypeMatchupAllowed(temp_s2->id, i) != 0) &&
                    (BattleAI_IsThresholdMet((sAiDifficulty->flags & 0xC000u) >> 0xE, i) != 0)) {
                    tmp = D_8438AFB4[i - 1];
                    BattleAI_PickBestMove(temp_s2, &arg1->runtime, &spD6, arg2, tmp, arg3);
                }
            }
        }
    } else {
        tmp = temp_s2->moves[0];
        for (i = 0; i < 4 && (tmp = temp_s2->moves[i]); i++) {
            if (temp_s2->pp[i] > 0) {
                BattleAI_PickBestMove(temp_s2, &arg1->runtime, &spD6, arg2, tmp, arg3);
            }
        }
    }
    return spD6;
}

s32 BattleAI_ScoreAllCandidateMovesRatioToMaxHp(BattleAiMonState* arg0, BattleAiMonState* arg1, u8* arg2, u8 arg3) {
    return BattleAI_ScaleSignedRatio(BattleAI_ScoreAllCandidateMoves(arg0, arg1, arg2, arg3), arg1->runtime.maxHp);
}

s32 BattleAI_ScoreAllCandidateMovesRatioToCurrentHp(BattleAiMonState* arg0, BattleAiMonState* arg1, u8* arg2, u8 arg3) {
    return BattleAI_ScaleSignedRatio(BattleAI_ScoreAllCandidateMoves(arg0, arg1, arg2, arg3), arg1->runtime.displayHp);
}

void func_8437921C(void) {
}

/* Accuracy of move arg2 after stages, paralysis and confusion; without arg3 the move itself counts as 255. */
u8 BattleAI_CalcStagedAccuracy(BattleMonRuntime* arg0, BattleMonRuntime* arg1, u8 arg2, u8 arg3) {
    s32 var_t0;
    s32 var_a3;
    StatStageMultiplier* var_a0;
    s32 tmp1;
    s32 tmp2;

    if (arg2 == 0) {
        return 0;
    }

    if (sBattleMechanicsSetting[0] == 1) {
        var_a0 = sAccuracyStageMultipliers;
    } else {
        var_a0 = &sStatStageMultipliers->multiplier;
    }

    tmp1 = arg0->statChanges[4];
    tmp2 = 14 - arg1->statChanges[5];

    if (arg3) {
        var_a3 = gMoveData[arg2 - 1].accuracy;
    } else {
        var_a3 = 0xFF;
    }

    var_t0 = (var_a3 * var_a0[tmp1 - 1].multiplier) / var_a0[tmp1 - 1].divisor;
    if (var_t0 == 0) {
        var_t0 = 1;
    }

    var_t0 = (var_t0 * var_a0[tmp2 - 1].multiplier) / var_a0[tmp2 - 1].divisor;
    if ((sBattleMechanicsSetting[0] == 1) && (arg2 == 0x81)) {
        var_t0 = 0xFF;
    }

    if (arg0->pendingStatusCondition & 0x40) {
        var_t0 *= 3;
        var_t0 /= 4;
    }

    if (arg0->immobilizedReason & 0x80) {
        var_t0 /= 2;
    }

    if (var_t0 == 0) {
        var_t0 = 1;
    }

    if (var_t0 >= 0x100) {
        var_t0 = 0xFF;
    }

    return var_t0;
}

void BattleAI_ApplyInverseWeightScale(u8 arg0, u8* arg1) {
    s32 temp_v0 = 0xFF - arg0;

    if (temp_v0 == 0) {
        *arg1 = 1;
        return;
    }

    *arg1 *= temp_v0 / 255.0f;
}

void BattleAI_BuildMoveCandidateScores(BattleAiMonState* arg0, BattleAiMonState* arg1, s32 arg2, u8 arg3, u8 arg4,
                                       BattleAiScoredMove* arg5) {
    u8 i;
    u8 sp10E;
    BattleMonRuntime* var_s0;
    BattleMonRuntime* var_s3;
    s16 sp102;
    s16 sp100;
    s16 var_v1;
    s16 spFC;
    u8 spFB;
    u8 spFA;
    u8 spF9;
    u8 spF8;
    u8 spF7;
    u8 spF6;
    u8 spF5;
    BattleAiScoredMove* var_s2;
    s16 var_s4;
    s16 var_s7;
    s16 var_v0;
    BattleAiMonState sp74;
    UNUSED s32 pad;
    s16 var_s1;

    var_s3 = &arg1->runtime;
    var_s0 = &arg0->runtime;

    if ((arg2 != 0) && (sAiFoeSwitchPredicted == 0)) {
        sp102 = BattleAI_ScoreMove(var_s3, var_s0, arg3);
    } else {
        sp102 = 0;
        var_s3 = &arg1->runtime;
        var_s0 = &arg0->runtime;
    }

    if ((arg2 != 0) && (sAiFoeSwitchPredicted == 0)) {
        spF9 = BattleAI_CalcStagedAccuracy(var_s3, var_s0, arg3, 0);
    } else {
        spF9 = 0;
    }

    _bcopy(arg1, &sp74, sizeof(BattleAiMonState));

    if (arg2 != 0) {
        var_s3->immobilizedReason &= 0xFF8F;
        var_s3->volatileStatusFlags &= 0xFFDF;
    }

    if (sAiFoeSwitchPredicted != 0) {
        if ((var_s0->pendingStatusCondition & 7) && (BattleAI_RandomBelowInclusive(2) != 0)) {
            var_s0->pendingStatusCondition = 0;
        }
        var_s0->immobilizedReason &= 0xFF8F;
        var_s0->volatileStatusFlags &= 0xFFDF;
    }

    sp100 = BattleAI_ScoreAllCandidateMoves(arg1, arg0, &spF7, 0xB);
    spF8 = BattleAI_CalcStagedAccuracy(var_s3, var_s0, spF7, 0);
    spF6 = spF7;

    if (arg0 == sAiFoeMon) {
        BattleAI_ScoreAllCandidateMoves(arg0, arg1, &spF5, 0xB);
    }

    for (i = 0; i < arg4; i++) {
        var_s4 = sp100;
        var_s7 = 0;
        spFA = spF8;
        spF7 = spF6;

        if (arg0 == sAiFoeMon) {
            var_s2 = &arg5[i];
            var_s2->moveId = spF5;
        } else {
            var_s2 = &arg5[i];
            var_s2->moveId = var_s0->moves[i];
        }

        var_s2->foeBestMove = spF7;
        if ((var_s2->moveId == 0x77) && (var_s0->modifiedSpeed >= var_s3->modifiedSpeed)) {
            if (var_s3->lastMove != 0) {
                var_s2->moveId = var_s3->lastMove;
            }
        }

        var_s1 = BattleAI_ScoreMove(var_s0, var_s3, var_s2->moveId);
        spFB = BattleAI_CalcStagedAccuracy(var_s0, var_s3, var_s2->moveId, 1);
        var_s2->critChance = BattleAI_EstimateCriticalHitChance(var_s0, var_s3, var_s2->moveId);

        var_s2->effect = gMoveData[var_s2->moveId - 1].effect;
        var_s2->unk_16 = 0;
        var_s2->unk_04 = 0xFF;
        var_s2->unk_0E = var_s2->unk_16;

        if ((var_s2->effect != 0x26) && (var_s2->effect != 0x28) && (var_s2->effect != 0x29) && (var_s1 > 0)) {
            var_s1 = var_s1 * ((((sAiDifficulty->unk_04 / 255.0f) * 38.0f) + 217.0f) / 255.0f);
            if (var_s1 == 0) {
                var_s1 += 1;
            }
        }

#if defined(VERSION_JP)
        if ((var_s3->immobilizedReason & 0x40) && (var_s0->modifiedSpeed >= var_s3->modifiedSpeed) &&
            (var_s2->effect != 0x27) && (var_s2->effect != 0x2B)) {
#else
        if ((var_s3->immobilizedReason & 0x40) && (var_s0->modifiedSpeed >= var_s3->modifiedSpeed) &&
            (var_s2->effect != 0x27) && (var_s2->effect != 0x2B) && (var_s2->effect != 0x11)) {
#endif
            var_s1 = 0;
        }

        if (((sAiFoeSwitchPredicted != 0) && (arg2 == 0)) || ((var_s3->pendingStatusCondition & 7) != 0) ||
            ((var_s0->immobilizedReason & 0x20) && (var_s0->effectTurnsLeft != 0)) ||
            ((var_s3->pendingStatusCondition & 0x20) && (gMoveData[var_s2->moveId - 1].effect != 4) &&
             (gMoveData[var_s2->moveId - 1].effect != 0x22))) {
            var_s4 = 0;
            sp102 = 0;
        }

        spFC = var_s0->displayHp;
        if (arg2 != 0) {
            if (sp102 >= var_s0->displayHp) {
                BattleAI_ApplyInverseWeightScale(spF9, &spFB);
            }

            if (sp102 >= var_s0->displayHp) {
                var_s0->displayHp = 0;
            } else {
                var_s0->displayHp -= sp102;
            }
        }

        switch (gMoveData[var_s2->moveId - 1].effect) {
            case 0x0:
                switch (var_s2->moveId) {
                    case 0x44:
                        if (var_s4 < var_s0->displayHp) {
                            if (gMoveData[spF7 - 1].type < 2) {
                                var_s1 = var_s4 * 2;
                                spFB *= ((f32)spFA * 0.7) / 255.0;
                            } else {
                                var_s1 = BattleAI_ScoreAllCandidateMoves(arg0, arg1, &spF7, 3) * 2;
                                spFB *= ((f32)spFA * 0.5) / 255.0;
                            }
                        } else {
                            var_s1 = 0;
                            BattleAI_ApplyInverseWeightScale(spFA, &spFB);
                        }
                        break;

                    case 0x62:
                        if (var_s3->immobilizedReason & 0x40) {
                            var_s1 = 0;
                        }
                        if (var_s1 >= var_s3->displayHp) {
                            BattleAI_ApplyInverseWeightScale(spFB, &spFA);
                        }
                        goto switch_end;
                }

            case 0x10:
            case 0x11:
            case 0x1B:
            case 0x1D:
            case 0x26:
            case 0x28:
            case 0x29:
            case 0x2C:
            case 0x2D:
            case 0x51:
                if (var_s0->modifiedSpeed >= var_s3->modifiedSpeed) {
                    if (var_s1 >= var_s3->displayHp) {
                        BattleAI_ApplyInverseWeightScale(spFB, &spFA);
                    }
                } else if (var_s4 >= var_s0->displayHp) {
                    BattleAI_ApplyInverseWeightScale(spFA, &spFB);
                }
                break;

            case 0x3:
                if (var_s0->modifiedSpeed >= var_s3->modifiedSpeed) {
                    if (var_s1 >= var_s3->displayHp) {
                        BattleAI_ApplyInverseWeightScale(spFB, &spFA);
                    } else {
                        var_s7 = var_s1 >> 1;
                        if (var_s0->maxHp < (var_s0->displayHp + var_s7)) {
                            var_s7 = var_s0->maxHp - var_s0->displayHp;
                        }
                    }
                } else if (var_s4 >= var_s0->displayHp) {
                    BattleAI_ApplyInverseWeightScale(spFA, &spFB);
                } else {
                    if (var_s1 < var_s3->displayHp) {
                        var_s7 = var_s1 >> 1;
                    }

                    if (var_s0->maxHp < (var_s0->displayHp + var_s7)) {
                        var_s7 = var_s0->maxHp - var_s0->displayHp;
                    }
                }
                break;

            case 0x27:
            case 0x2B:
                if ((sAiFoeSwitchPredicted != 0) && (var_s1 != 0)) {
                    if (BattleAI_AllCandidatesResistType(gMoveData[var_s2->moveId - 1].type, sAiFoeTeam) == 0) {
                        var_s1 = 0;
                    } else {
                        var_s1 *= 0.75;
                    }
                }

                if (var_s0->pendingStatusCondition & 0x40) {
                    spFB *= 0.75;
                }

                if (var_s0->immobilizedReason & 0x80) {
                    spFB /= 2;
                }

                if (spFB == 0) {
                    spFB++;
                }

                if ((var_s2->moveId != 0x5B) && (var_s2->moveId != 0x13)) {
                    if (var_s0->modifiedSpeed >= var_s3->modifiedSpeed) {
                        if ((BattleAI_FindHeuristicMove(arg0, arg1, 3, &sp10E) == 2) &&
                            !(var_s3->immobilizedReason & 0x50)) {
                            var_s1 = 0;
                        }

                        if (var_s4 >= var_s0->displayHp) {
                            var_s1 = var_s1 / 2;
                            BattleAI_ApplyInverseWeightScale(spFA, &spFB);
                        }

                        if (var_s1 < var_s3->displayHp) {
                            var_s4 = BattleAI_ScoreAllCandidateMoves(arg1, arg0, &spF7, 0xC);
                        }
                    } else {
                        if (BattleAI_FindHeuristicMove(arg0, arg1, 3, &sp10E) == 2) {
                            var_s1 = 0;
                        }

                        var_s4 = BattleAI_ScoreAllCandidateMoves(arg1, arg0, &spF7, 0xC);
                        if (var_s4 >= var_s0->displayHp) {
                            var_s1 = var_s1 / 2;
                            BattleAI_ApplyInverseWeightScale(spFA, &spFB);
                        }
                    }
                } else if (var_s0->modifiedSpeed >= var_s3->modifiedSpeed) {
                    if (var_s1 >= var_s3->displayHp) {
                        BattleAI_ApplyInverseWeightScale(spFB, &spFA);
                    }
                } else {
                    if (BattleAI_FindHeuristicMove(arg0, arg1, 3, &sp10E) == 2) {
                        var_s1 = 0;
                    }

                    if (var_s4 >= var_s0->displayHp) {
                        BattleAI_ApplyInverseWeightScale(spFA, &spFB);
                    }
                }
                break;

            case 0x2:
            case 0x4:
            case 0x5:
            case 0x6:
            case 0x1F:
            case 0x23:
            case 0x4C:
                var_s2->unk_04 = 0x1A;
                if (var_s0->modifiedSpeed >= var_s3->modifiedSpeed) {
                    if (var_s1 >= var_s3->displayHp) {
                        BattleAI_ApplyInverseWeightScale(spFB, &spFA);
                    }
                } else if (var_s4 >= var_s0->displayHp) {
                    BattleAI_ApplyInverseWeightScale(spFA, &spFB);
                }
                break;

            case 0x44:
            case 0x45:
            case 0x46:
            case 0x47:
                var_s2->unk_04 = 0x55;
                if (var_s0->modifiedSpeed >= var_s3->modifiedSpeed) {
                    if (var_s1 >= var_s3->displayHp) {
                        BattleAI_ApplyInverseWeightScale(spFB, &spFA);
                    }
                } else if (var_s4 >= var_s0->displayHp) {
                    BattleAI_ApplyInverseWeightScale(spFA, &spFB);
                }
                break;

            case 0x7:
                if (var_s0->modifiedSpeed >= var_s3->modifiedSpeed) {
                    if (var_s1 >= var_s3->displayHp) {
                        BattleAI_ApplyInverseWeightScale(spFB, &spFA);
                    }
                } else if (var_s4 >= var_s0->displayHp) {
                    BattleAI_ApplyInverseWeightScale(spFA, &spFB);
                }

                if (var_s0->displayHp >= 2) {
                    var_s2->unk_16 = var_s0->displayHp;
                } else {
                    var_s2->unk_16 = 1;
                }
                break;

            case 0x8:
                if (var_s1 < var_s3->displayHp) {
                    var_s7 = var_s1 >> 1;
                }

                if (var_s0->maxHp < (var_s0->displayHp + var_s7)) {
                    var_s7 = var_s0->maxHp - var_s0->displayHp;
                }

                if (var_s0->modifiedSpeed >= var_s3->modifiedSpeed) {
                    if (var_s1 >= var_s3->displayHp) {
                        BattleAI_ApplyInverseWeightScale(spFB, &spFA);
                    }
                } else if (var_s4 >= var_s0->displayHp) {
                    BattleAI_ApplyInverseWeightScale(spFA, &spFB);
                }
                break;

            case 0x9:
                if (var_s0->modifiedSpeed >= var_s3->modifiedSpeed) {
                    if ((var_s3->lastMove == 0) || (var_s3->lastMove == 0x77)) {
                        var_s1 = 0;
                        spFB = 0;
                    }
                } else {
                    var_s1 = BattleAI_ScoreMove(var_s0, var_s3, spF7);
                    spFB = BattleAI_CalcStagedAccuracy(var_s0, var_s3, spF7, 1);
                    if ((arg2 != 0) && (sp102 >= spFC)) {
                        BattleAI_ApplyInverseWeightScale(spF9, &spFB);
                    }
                }

                if (var_s0->modifiedSpeed >= var_s3->modifiedSpeed) {
                    if (var_s1 >= var_s3->displayHp) {
                        BattleAI_ApplyInverseWeightScale(spFB, &spFA);
                    }
                } else if (var_s4 >= var_s0->displayHp) {
                    BattleAI_ApplyInverseWeightScale(spFA, &spFB);
                }
                break;

            case 0x1A:
                var_s4 *= 2;
                var_s1 = var_s4;
                if (var_s4 >= var_s0->displayHp) {
                    var_s1 = 0;
                    BattleAI_ApplyInverseWeightScale(spFA, &spFB);
                }
                break;

            case 0x21:
            case 0x22:
            case 0x24:
            case 0x25:
                var_s2->unk_04 = 0x4D;
                if (var_s0->modifiedSpeed >= var_s3->modifiedSpeed) {
                    if (var_s1 >= var_s3->displayHp) {
                        BattleAI_ApplyInverseWeightScale(spFB, &spFA);
                    }
                } else if (var_s4 >= var_s0->displayHp) {
                    BattleAI_ApplyInverseWeightScale(spFA, &spFB);
                }
                break;

            case 0x2A:
                if (var_s0->modifiedSpeed >= var_s3->modifiedSpeed) {
                    if (var_s1 != 0) {
                        BattleAI_ApplyInverseWeightScale(spFB, &spFA);
                    }
                } else if (var_s4 >= var_s0->displayHp) {
                    BattleAI_ApplyInverseWeightScale(spFA, &spFB);
                }
                break;

            case 0x30:
                if (var_s0->modifiedSpeed >= var_s3->modifiedSpeed) {
                    if (var_s1 >= var_s3->displayHp) {
                        BattleAI_ApplyInverseWeightScale(spFB, &spFA);
                    }
                } else if (var_s4 >= var_s0->displayHp) {
                    BattleAI_ApplyInverseWeightScale(spFA, &spFB);
                }

                if (var_s1 < var_s3->displayHp) {
                    var_s4 = var_s4 + (var_s1 / 4);
                }
                break;

            case 0x4D:
                var_s2->unk_04 = 0x34;
                if (var_s0->modifiedSpeed >= var_s3->modifiedSpeed) {
                    if (var_s1 >= var_s3->displayHp) {
                        BattleAI_ApplyInverseWeightScale(spFB, &spFA);
                    }
                } else if (var_s4 >= var_s0->displayHp) {
                    BattleAI_ApplyInverseWeightScale(spFA, &spFB);
                }
                break;

            case 0x50:
                if (var_s0->modifiedSpeed >= var_s3->modifiedSpeed) {
                    if (var_s1 >= var_s3->displayHp) {
                        if (sBattleMechanicsSetting[0] != 1) {
                            BattleAI_ApplyInverseWeightScale(spFB, &spFA);
                        }
                    } else {
                        if (sAiFoeSwitchPredicted != 0) {
                            var_s4 = BattleAI_ScoreAllCandidateMoves(arg1, arg0, &spF7, 0xB);
                        } else {
                            var_s4 = BattleAI_ScoreAllCandidateMoves(arg1, arg0, &spF7, 0xC);
                        }
                    }
                } else {
                    if (var_s4 >= var_s0->displayHp) {
                        BattleAI_ApplyInverseWeightScale(spFA, &spFB);
                    }

                    if ((var_s1 >= var_s3->displayHp) && (sBattleMechanicsSetting[0] != 1)) {
                        BattleAI_ApplyInverseWeightScale(spFB, &spFA);
                    } else {
                        arg1->runtime.volatileStatusFlags &= 0xFFDF;
                        var_s4 += BattleAI_ScoreAllCandidateMoves(arg1, arg0, &spF7, 0xB);
                    }
                }
                break;

            case 0x38:
                spFB = 0xFF;
                if (var_s0->pendingStatusCondition & 0x40) {
                    spFB = 0xBF;
                }

                if (var_s0->immobilizedReason & 0x80) {
                    spFB /= 2;
                }

                if (spFB == 0) {
                    spFB++;
                }

                if ((arg2 != 0) && (sp102 >= spFC)) {
                    BattleAI_ApplyInverseWeightScale(spF9, &spFB);
                }
                break;

            case 0xA:
            case 0xB:
            case 0xD:
            case 0xF:
            case 0x18:
            case 0x19:
            case 0x1C:
            case 0x2E:
            case 0x2F:
            case 0x32:
            case 0x33:
            case 0x34:
            case 0x35:
            case 0x39:
            case 0x40:
            case 0x41:
            case 0x52:
            case 0x53:
            case 0x55:
            case 0x56:
                spFB = 0xFF;
                if (var_s0->pendingStatusCondition & 0x40) {
                    spFB = 0xBF;
                }

                if (var_s0->immobilizedReason & 0x80) {
                    spFB /= 2;
                }

                if (spFB == 0) {
                    spFB++;
                }

                if ((arg2 != 0) && (sp102 >= spFC)) {
                    BattleAI_ApplyInverseWeightScale(spF9, &spFB);
                }

            case 0x12:
            case 0x13:
            case 0x14:
            case 0x16:
            case 0x20:
            case 0x31:
            case 0x3B:
            case 0x42:
            case 0x43:
            case 0x54:
                var_s1 = 0;
                if ((var_s3->modifiedSpeed >= var_s0->modifiedSpeed) && (var_s4 >= var_s0->displayHp)) {
                    BattleAI_ApplyInverseWeightScale(spFA, &spFB);
                }
                break;

            case 0x4F:
                var_s1 = 0;
                if (var_s0->volatileStatusFlags & 0x10) {
                    spFB = 0;
                } else {
                    if (var_s0->displayHp < (var_s0->maxHp >> 2)) {
                        spFB = 0;
                    } else {
                        spFB = 0xFF;
                    }

                    if (var_s0->pendingStatusCondition & 0x40) {
                        spFB = (spFB * 3) / 4;
                    }

                    if (var_s0->immobilizedReason & 0x80) {
                        spFB /= 2;
                    }

                    if (spFB == 0) {
                        spFB++;
                    }

                    if ((arg2 != 0) && (sp102 >= spFC)) {
                        BattleAI_ApplyInverseWeightScale(spF9, &spFB);
                    }

                    if ((var_s3->modifiedSpeed >= var_s0->modifiedSpeed) && (var_s4 >= var_s0->displayHp)) {
                        BattleAI_ApplyInverseWeightScale(spFA, &spFB);
                    }

                    if ((var_s4 >= (var_s0->maxHp >> 2)) && (var_s0->displayHp >= (var_s0->maxHp >> 2)) &&
                        (var_s3->modifiedSpeed < var_s0->modifiedSpeed)) {
                        var_s4 = var_s0->maxHp / 4;
                    }
                }
                break;
        }

    switch_end:
        if (var_s0->pendingStatusCondition & 0x18) {
            if ((var_s0->maxHp >> 4) != 0) {
                var_v1 = var_s0->maxHp >> 4;
            } else {
                var_v1 = 1;
            }

            if (var_s0->uniqueStatusFlags & 1) {
                var_v1 *= var_s0->toxicCounter;
            }
            var_s2->unk_16 += var_v1;
        }

        if (var_s3->pendingStatusCondition & 0x18) {
            if ((var_s0->maxHp >> 4) != 0) {
                var_v0 = var_s3->maxHp >> 4;
            } else {
                var_v0 = 1;
            }

            if (var_s3->uniqueStatusFlags & 1) {
                var_v0 *= var_s3->toxicCounter;
            }
            var_s2->unk_0E += var_v0;
        }

        if (var_s0->volatileStatusFlags & 0x80) {
            if ((var_s0->maxHp >> 4) <= 0) {
                var_v1 = 1;
            } else {
                var_v1 = var_s0->maxHp >> 4;
            }

            if (var_s0->uniqueStatusFlags & 1) {
                var_v1 *= var_s0->toxicCounter + 1;
            }

            var_s2->unk_16 += var_v1;
            var_s2->unk_0E -= (var_s2->moveId != 0x9C) ? var_v1 : ((var_s0->maxHp >> 4) <= 0) ? 1 : var_s0->maxHp >> 4;
        }

        if (var_s3->volatileStatusFlags & 0x80) {
            if ((var_s3->maxHp >> 4) <= 0) {
                var_v0 = 1;
            } else {
                var_v0 = var_s3->maxHp >> 4;
            }

            if (var_s3->uniqueStatusFlags & 1) {
                var_v0 *= var_s3->toxicCounter + 1;
            }

            var_s2->unk_0E += var_v0;
            var_s2->unk_16 -= var_v0;
        }

        if (var_s0->volatileStatusFlags & 0x10) {
            var_s4 = 0;
        }

        if (var_s3->volatileStatusFlags & 0x10) {
            if (var_s3->substituteHp < var_s1) {
                var_s1 = var_s3->substituteHp;
            }
        }

        var_s2->damage = var_s1;
        var_s2->accuracy = spFB;
        var_s2->damageRatio = BattleAI_ScaleSignedRatio(var_s1, var_s3->displayHp);
        var_s2->unk_10 = BattleAI_ScaleSignedRatio(var_s2->unk_0E, var_s3->displayHp);
        var_s2->foeBestMove = spF7;
        var_s2->foeDamage = var_s4;
        var_s2->foeBestMoveAccuracy = spFA;
        var_s2->foeDamageRatio = BattleAI_ScaleSignedRatio(var_s4, var_s0->displayHp);
        var_s2->unk_18 = BattleAI_ScaleSignedRatio(var_s2->unk_16, var_s0->displayHp);
        var_s2->unk_1A = var_s7;
        var_s2->unk_1C = BattleAI_ScaleSignedRatio(var_s7, var_s0->displayHp);
        var_s2->unk_07 = arg3;
        var_s2->unk_1E = sp102;
        var_s2->unk_08 = spF9;
        var_s2->unk_20 = BattleAI_ScaleSignedRatio(sp102, spFC);

        if ((var_s2->damageRatio + var_s2->unk_10) >= 0x100) {
            var_s2->damageRatio = 0xFF - var_s2->unk_10;
        }

        if (0xFF < var_s2->foeDamageRatio + (var_s2->unk_18 - var_s2->unk_1C)) {
            var_s2->foeDamageRatio = 0xFF - (var_s2->unk_18 - var_s2->unk_1C);
        }
        var_s0->displayHp = spFC;
    }
    _bcopy(&sp74, arg1, sizeof(BattleAiMonState));
}

s32 BattleAI_HasScoredMoveAtValue(BattleAiScoredMove* arg0, u8 arg1, u8 arg2) {
    u8 i;

    for (i = 0; i < arg1; i++) {
        if ((arg2 == arg0[i].damageRatio) && (gMoveData[arg0[i].moveId - 1].effect != 0x26)) {
            return 1;
        }
    }

    return 0;
}

s32 BattleAI_IsCandidateScoreBelowPeers(BattleAiScoredMove* arg0, u8 arg1, u8 arg2, u8 arg3) {
    s32 i;
    s32 var_v1 = 0;

    for (i = 0; i < arg2; i++) {
        if ((arg3 < arg0[i].damageRatio) && (gMoveData[arg0[i].moveId - 1].effect != 0x26)) {
            var_v1 = 1;
        }
    }

    if (arg3 < arg0[arg1].damageRatio) {
        var_v1 = 0;
    }
    return var_v1;
}

u8 BattleAI_HasOtherCandidateAtLeastScore(BattleAiScoredMove* arg0, u8 arg1, u8 arg2, u8 arg3) {
    s32 i;
    u8 var_v1 = 0;

    if (arg3 >= 0x100) {
        arg3 = 0xFF;
    }

    if (arg3 < 0) {
        arg3 = 0;
    }

    for (i = 0; i < arg2; i++) {
        if (i != arg1) {
            if ((arg0[i].damageRatio >= arg3) && (gMoveData[arg0[i].moveId - 1].effect != 0x26)) {
                var_v1 = 1;
            }
        }
    }

    return var_v1;
}

void BattleAI_ApplyTypeResistance(BattleAiTeamState* arg0, BattleAiTeamState* arg1, u8 arg2, BattleAiScoredMove* arg3,
                                  u8 arg4) {
    u8 i;
    u8 j;
    u8 pad1;
    u8 sp104;
    u8 sp103;
    s32 spFC;
    s32 spF8;
    s32 var_s0;
    s32 var_s0_4;
    s32 var_s1;
    s32 var_s2;
    u8 var_s5;
    BattleMonRuntime* temp_s3;
    BattleMonRuntime* temp_s6;
    BattleAiMonState* temp_fp;
    BattleAiMonState* temp_s4;
    BattleAiScoredMove* temp_s7;
    s32 tmp6;
    s32 tmp7;
    BattleMonRuntime* oppMon;
    s32 spC0;
    u8 temp_s0;
    u8 temp_t0;
    u8 sp58;
    u8 sp78;
    u8 flags;
    u8 spBA;
    u8 pad6;
    u8 pad7;
    u8 spB7;
    u8 spB6;
    u8 spB5;
    u8 spB4;
    s32 tmp1;
    s32 tmp2;
    s32 tmp3;
    s32 tmp4;
    s32 tmp5;
    MoveData* sp9C;
    u8 sp64;
    sp58 = sAiDifficulty->unk_09;
    spBA = sAiDifficulty->unk_0E;
    temp_t0 = sAiDifficulty->unk_0A;
    spB5 = sAiDifficulty->unk_0B;
    spB7 = sAiDifficulty->unk_0C;
    spB6 = sAiDifficulty->unk_0D;
    sp78 = sAiDifficulty->unk_0F;
    spB4 = sAiDifficulty->unk_10;
    temp_fp = &arg0->mons[arg0->activeSlot];
    temp_s4 = &arg1->mons[arg1->activeSlot];
    oppMon = &temp_s4->runtime;
    temp_s6 = &temp_fp->runtime;
    for (i = 0; i < arg2; i++) {
        spFC = 0;
        spF8 = 0;
        temp_s7 = &arg3[i];
        sp9C = &gMoveData[temp_s7->moveId] - 1;
        var_s5 = 1;
        temp_s0 = BattleAI_IsPriorityTableMove(temp_s6->id, temp_s7->moveId);
        var_s1 = (((BattleAI_RandomBelowInclusive(4) * temp_s0) * sp78) * 3) / 2;
        switch (temp_s7->effect) {
            case 0x0:
                temp_s3 = oppMon;
                if (arg4) {
                    switch (temp_s7->moveId) {
                        case 0x44:
                            if (temp_s3->immobilizedReason & 0x80) {
                                var_s1 += spBA * 2;
                            }
                            if (BattleAI_HasOtherCandidateAtLeastScore(arg3, i, arg2, temp_s7->damageRatio * 2) != 0) {
                                var_s1 = 1;
                            }
                            break;

                        case 0x62:
                            if (temp_s3->immobilizedReason & 0x40) {
                                spF8 = 1;
                            }
                            break;
                    }
                }
                break;

            case 0x1:

            case 0x20:
                if (arg4) {
                    temp_s3 = oppMon;
                    if (((BattleAI_HasCandidateStatusMask(arg1, 7) == 0) && (!(temp_s3->volatileStatusFlags & 0x10))) &&
                        (temp_s3->pendingStatusCondition == 0)) {
                        var_s1 += spB7 * 5;
                        if (BattleAI_ClassifyMoveAvailability(temp_fp, temp_fp, 0x8A) != 0) {
                            var_s1 += spBA * 3;
                        }
                        if (BattleAI_IsCandidateScoreBelowPeers(arg3, i, arg2, 0xB2) != 0) {
                            var_s1 -= temp_t0 * 5;
                        }
                        if (BattleAI_HasScoredMoveAtValue(arg3, arg2, 0xFF) != 0) {
                            var_s1 = 1;
                        }
                    } else {
                        spF8 = 1;
                    }
                } else {
                    if (BattleAI_ClassifyMoveAvailability(temp_fp, temp_fp, 0x8A) != 0) {
                        var_s1 += spBA * 3;
                    }
                    var_s1 += spB7 * 5;
                }
                break;

            case 0x2:

            case 0x21:

            case 0x42:

            case 0x4D:
                temp_s3 = oppMon;
                if ((((temp_s3->pendingStatusCondition == 0) && (temp_s3->types[0] != 3)) && (temp_s3->types[1] != 3)) &&
                    (!(temp_s3->volatileStatusFlags & 0x10))) {
                    if (arg4) {
                        if (temp_s7->moveId == 0x5C) {
                            // FAKE: the "* 1"s are needed to match
                            var_s1 += (spB7 * 1);
                            var_s1 += (spB7 * 1) * BattleAI_HasExactlyOneUsableCandidate(arg1);
                            var_s1 += (spB7 * 1) * BattleAI_FindHeuristicMove(temp_fp, temp_s4, 2, &sp104);
                            var_s1 += (spB7 * 1) * BattleAI_FindHeuristicMove(temp_fp, temp_s4, 0xE, &sp104);
                            var_s1 -= ((temp_t0 * 1) * BattleAI_FindHeuristicMove(temp_fp, temp_s4, 0, &sp104)) / 2;
                            var_s1 += (spBA * 1) * BattleAI_ClassifyMoveAvailability(temp_fp, temp_fp, 0x49);
                            if (BattleAI_IsCandidateScoreBelowPeers(arg3, i, arg2, 0xB2) != 0) {
                                var_s1 -= (temp_t0 * 1);
                            }
                        }
                        var_s1 += spB7 * 2;
                        var_s1 += (spB7 * 2) * BattleAI_FindHeuristicMove(temp_fp, temp_s4, 0xE, &sp104);
                        var_s1 -= ((temp_t0 * 2) * BattleAI_FindHeuristicMove(temp_fp, temp_s4, 0, &sp104)) / 2;
                        if (BattleAI_IsCandidateScoreBelowPeers(arg3, i, arg2, 0xB2) != 0) {
                            var_s1 -= temp_t0 * 2;
                        }
                        if ((((temp_s6->modifiedSpeed >= temp_s3->modifiedSpeed) &&
                              (BattleAI_HasScoredMoveAtValue(arg3, arg2, 0xFF) != 0)) ||
                             ((temp_s4->lastUsedMove != 0xA5) &&
                              ((BattleAI_ClassifyMoveAvailability(temp_fp, temp_s4, 0x72) == 2) ||
                               (BattleAI_ClassifyMoveAvailability(temp_fp, temp_s4, 0x9C) == 2)))) ||
                            ((((temp_s7->foeDamageRatio >= 0x9A) &&
                               (BattleAI_HasExactlyOneUsableCandidate(arg0) != 0)) &&
                              (temp_s6->statChanges[5] == 7)) &&
                             (temp_s3->statChanges[4] == 7))) {
                            var_s1 = 1;
                        }
                    } else {
                        if (temp_s7->moveId == 0x5C) {
                            var_s1 += spB7 * 4;
                        }
                        var_s1 += spB7 * 2;
                    }
                } else {
                    spF8 = 1;
                }
                break;

            case 0x4:

            case 0x22:
                temp_s3 = oppMon;
                if ((((temp_s3->pendingStatusCondition == 0) && (temp_s3->types[0] != 0x14)) && (temp_s3->types[1] != 0x14)) &&
                    (!(temp_s3->volatileStatusFlags & 0x10))) {
                    if (arg4) {
                        var_s1 += spB7 * 2;
                        if ((temp_s7->foeDamageRatio >= 0x9A) && (BattleAI_HasExactlyOneUsableCandidate(arg0) != 0)) {
                            var_s1 -= temp_t0 * 2;
                        }
                        if (BattleAI_IsCandidateScoreBelowPeers(arg3, i, arg2, 0xB2) != 0) {
                            var_s1 -= temp_t0 * 2;
                        }
                        if (((temp_s4->lastUsedMove != 0xA5) &&
                             ((BattleAI_ClassifyMoveAvailability(temp_fp, temp_s4, 0x72) == 2) ||
                              (BattleAI_ClassifyMoveAvailability(temp_fp, temp_s4, 0x9C) == 2))) ||
                            (BattleAI_HasScoredMoveAtValue(arg3, arg2, 0xFF) != 0)) {
                            var_s1 = 1;
                        }
                    } else {
                        var_s1 += spB7 * 2;
                    }
                } else {
                    spF8 = 1;
                }
                break;

            case 0x5:

            case 0x23:
                temp_s3 = oppMon;
                if (((((BattleAI_HasCandidateStatusMask(arg1, 0x20) == 0) && (temp_s3->pendingStatusCondition == 0)) &&
                      (temp_s3->types[0] != 0x19)) &&
                     (temp_s3->types[1] != 0x19)) &&
                    (!(temp_s3->volatileStatusFlags & 0x10))) {
                    if (arg4) {
                        var_s1 += spB7 * 3;
                        if (((BattleAI_HasExactlyOneUsableCandidate(arg0) != 0) &&
                             (BattleAI_IsCandidateScoreBelowPeers(arg3, i, arg2, 0x4D) == 0)) &&
                            (temp_s7->foeDamageRatio >= 0x4E)) {
                            var_s1 += spB7 * 3;
                        }
                        if (BattleAI_IsCandidateScoreBelowPeers(arg3, i, arg2, 0xB2) != 0) {
                            var_s1 -= temp_t0 * 3;
                        }
                        if (BattleAI_HasScoredMoveAtValue(arg3, arg2, 0xFF) != 0) {
                            var_s1 = 1;
                        }
                    } else {
                        var_s1 += spB7 * 6;
                    }
                } else {
                    spF8 = 1;
                }
                break;

            case 0x6:

            case 0x24:
                temp_s3 = oppMon;
                if ((temp_s3->types[0] == sp9C[0].type) || (temp_s3->types[1] == sp9C[0].type)) {
                    spF8 = 1;
                    break;
                }

            case 0x43:
                temp_s3 = oppMon;
                if (arg4) {
                    if (((temp_s3->pendingStatusCondition == 0) && (!(temp_s3->volatileStatusFlags & 0x10))) &&
                        ((sp9C->type != 0x17) || ((temp_s3->types[0] != 4) && (temp_s3->types[1] != 4)))) {
                        if (temp_s3->modifiedSpeed >= temp_s6->modifiedSpeed) {
                            var_s1 += spB7 * 5;
                            if (BattleAI_FindHeuristicMove(temp_fp, temp_fp, 1, &sp104) == 2) {
                                var_s1 += spBA * 3;
                            }
                            if (BattleAI_FindHeuristicMove(temp_fp, temp_s4, 1, &sp104) == 2) {
                                var_s1 += spB6 * 3;
                            }
                        }
                        if ((BattleAI_SelectBestHeuristicCandidate(temp_fp, arg0, &sp103, 1, &sp104) != 0) &&
                            (temp_s3->modifiedSpeed >= arg0->mons[sp103].runtime.modifiedSpeed)) {
                            var_s1 += spBA * 3;
                        }
                        var_s1 += spB7 * 5;
                        if (BattleAI_IsCandidateScoreBelowPeers(arg3, i, arg2, 0xB2) != 0) {
                            var_s1 -= temp_t0 * 5;
                        }
                        if (((temp_s4->lastUsedMove != 0xA5) &&
                             ((BattleAI_ClassifyMoveAvailability(temp_fp, temp_s4, 0x9C) == 2) ||
                              (BattleAI_ClassifyMoveAvailability(temp_fp, temp_s4, 0x72) == 2))) ||
                            (BattleAI_HasScoredMoveAtValue(arg3, arg2, 0xFF) != 0)) {
                            var_s1 = 1;
                        }
                    } else {
                        spF8 = 1;
                    }
                } else {
                    if (temp_s3->modifiedSpeed >= temp_s6->modifiedSpeed) {
                        var_s1 += spB7 * 6;
                    }
                    var_s1 += spB7 * 6;
                }
                break;

            case 0x7:
                if (arg4) {
                    if (BattleAI_HasExactlyOneUsableCandidate(arg0) != 0) {
                        spFC = spF8 = 1;
                    }
                } else {
                    var_s1 += temp_t0 * 5;
                }
                break;

            case 0x8:
                temp_s3 = oppMon;
                if (!(temp_s3->pendingStatusCondition & 7)) {
                    spF8 = 1;
                }
                break;

            case 0x9:
                temp_s3 = oppMon;
                if ((temp_s6->modifiedSpeed >= temp_s3->modifiedSpeed) && (temp_s3->lastMove == 0)) {
                    spF8 = 1;
                }
                break;

            case 0x32:
                if (temp_s6->statChanges[0] < 0xC) {
                    var_s5 = 2;
                }

            case 0xA:
                if (arg4) {
                    if ((temp_s6->statChanges[0] < 0xD) && (temp_s6->modifiedAttack < 0x3E7)) {
                        var_s0 = 1;
                        var_s1 += spB7 * 6;
                        if (temp_s7->foeDamageRatio >= 0x9A) {
                            var_s1 -= temp_t0 * 6;
                        } else if (BattleAI_ClassifyMoveAvailability(temp_fp, temp_fp, 0x3F) != 0) {
                            var_s1 += spBA * 5;
                        }
                        if (temp_s7->foeDamageRatio == 0xFF) {
                            var_s1 -= temp_t0 * 6;
                        }
                        var_s1 *= (0xD - temp_s6->statChanges[0]) / 12.0f;
                        for (j = 0; j < arg2; j++) {
                            if ((gMoveData[arg3[j].moveId - 1].type < 0xA) && (arg3[j].damage != 0)) {
                                var_s0 = 0;
                            }
                        }

                        if (var_s0 != 0) {
                            var_s1 = 1;
                        }
                        if ((BattleAI_ClassifyMoveAvailability(temp_fp, temp_s4, 0x72) == 2) &&
                            (temp_s4->lastUsedMove != 0xA5)) {
                            var_s1 = 1;
                        }
                    } else {
                        spF8 = 1;
                    }
                } else {
                    if (BattleAI_ClassifyMoveAvailability(temp_fp, temp_fp, 0x3F) != 0) {
                        var_s1 += spBA * 5;
                    }
                    var_s0 = 1;
                    var_s1 += spB7 * 4;
                    for (j = 0; j < arg2; j++) {
                        if ((gMoveData[arg3[j].moveId - 1].type < 0xA) && (arg3[j].damage != 0)) {
                            var_s0 = 0;
                        }
                    }

                    if (var_s0 != 0) {
                        var_s1 = 1;
                    }
                }
                var_s1 *= var_s5;
                break;

            case 0x33:
                if (temp_s6->statChanges[1] < 0xC) {
                    var_s5 = 2;
                }

            case 0xB:
                if (arg4) {
                    if ((temp_s6->statChanges[1] < 0xD) && (temp_s6->modifiedDefense < 0x3E7)) {
                        var_s1 += spB6 * 6;
                        if (temp_s7->foeDamageRatio >= 0x9A) {
                            var_s1 -= temp_t0 * 6;
                        } else if (gMoveData[temp_s7->foeBestMove - 1].type < 0xA) {
                            var_s1 += spB6 * 6;
                        }
                        if (temp_s7->foeDamageRatio == 0xFF) {
                            var_s1 -= temp_t0 * 6;
                        }
                        var_s1 *= (0xD - temp_s6->statChanges[1]) / 12.0f;
                        if ((BattleAI_HasExactlyOneUsableCandidate(arg1) != 0) &&
                            (temp_s4->runtime.pendingStatusCondition & 0x20)) {
                            var_s1 = 1;
                        }
                        if ((BattleAI_ClassifyMoveAvailability(temp_fp, temp_s4, 0x72) == 2) &&
                            (temp_s4->lastUsedMove != 0xA5)) {
                            var_s1 = 1;
                        }
                    } else {
                        spF8 = 1;
                    }
                } else {
                    if (gMoveData[temp_s7->foeBestMove - 1].type < 0xA) {
                        var_s1 += spB6 * 4;
                    }
                    var_s1 += spB6 * 4;
                }
                var_s1 *= var_s5;
                break;

            case 0x34:
                if (temp_s6->statChanges[2] < 0xC) {
                    var_s5 = 2;
                }
                if (arg4) {
                    temp_s3 = oppMon;
                    if ((temp_s6->statChanges[2] < 0xD) && (temp_s6->modifiedSpeed < 0x3E7)) {
                        if (temp_s3->modifiedSpeed >= temp_s6->modifiedSpeed) {
                            var_s1 += spB7 * 3;
                            if (temp_s3->modifiedSpeed < BattleAI_ScaleStatHigh(temp_s6)) {
                                if (BattleAI_FindHeuristicMove(temp_fp, temp_fp, 1, &sp104) == 2) {
                                    var_s1 += spBA * 3;
                                }
                                if (BattleAI_FindHeuristicMove(temp_fp, temp_s4, 1, &sp104) == 2) {
                                    var_s1 += spB6 * 3;
                                }
                            }
                        }
                        if (temp_s7->foeDamageRatio >= 0x9A) {
                            var_s1 -= (temp_t0 * 3) * var_s5;
                        }
                        if (temp_s7->foeDamageRatio == 0xFF) {
                            var_s1 -= (temp_t0 * 3) * var_s5;
                        }
                        if ((BattleAI_ClassifyMoveAvailability(temp_fp, temp_s4, 0x72) == 2) &&
                            (temp_s4->lastUsedMove != 0xA5)) {
                            var_s1 = 1;
                        }
                        if ((BattleAI_HasExactlyOneUsableCandidate(arg1) != 0) &&
                            (BattleAI_ScaleStatHigh(temp_s6) < temp_s3->modifiedSpeed)) {
                            var_s1 = 1;
                        }
                    } else {
                        spF8 = 1;
                    }
                } else {
                    if (BattleAI_FindHeuristicMove(temp_fp, temp_fp, 1, &sp104) != 0) {
                        var_s1 += spBA * 5;
                    }
                    var_s1 += spB7 * 3;
                }
                var_s1 *= var_s5;
                break;

            case 0x35:
                if (temp_s6->statChanges[3] < 0xC) {
                    var_s5 = 2;
                }

            case 0xD:
                if (arg4) {
                    if ((temp_s6->statChanges[3] < 0xD) && (temp_s6->modifiedSpecial < 0x3E7)) {
                        var_s1 += spB7 * 7;
                        if (temp_s7->foeDamageRatio >= 0x9A) {
                            var_s1 -= temp_t0 * 7;
                        } else if (gMoveData[temp_s7->foeBestMove - 1].type >= 0xB) {
                            var_s1 += spB6 * 7;
                        }
                        if (temp_s7->foeDamageRatio == 0xFF) {
                            var_s1 -= temp_t0 * 7;
                        }
                        var_s1 *= (0xD - temp_s6->statChanges[3]) / 12.0f;
                        if ((BattleAI_ClassifyMoveAvailability(temp_fp, temp_s4, 0x72) == 2) &&
                            (temp_s4->lastUsedMove != 0xA5)) {
                            var_s1 = 1;
                        }
                    } else {
                        spF8 = 1;
                    }
                } else {
                    if (gMoveData[temp_s7->foeBestMove - 1].type >= 0xB) {
                        var_s1 += spB6 * 2;
                    }
                    var_s1 += spB7 * 2;
                    var_s1 += spB6 * 3;
                }
                var_s1 *= var_s5;
                break;

            case 0xF:
                temp_s3 = oppMon;
                if (arg4) {
                    if (temp_s6->statChanges[5] < 0xD) {
                        var_s1 += spB6 * 7;
                        if (BattleAI_FindHeuristicMove(temp_fp, temp_s4, 0, &sp104) != 0) {
                            var_s1 += (spB6 * 7) / 2;
                        }
                        if ((temp_s6->pendingStatusCondition & 8) || (temp_s6->volatileStatusFlags & 0x80)) {
                            var_s1 /= 2;
                        }
                        if (temp_s6->uniqueStatusFlags & 1) {
                            var_s1 /= 2;
                        }
                        if ((BattleAI_HasExactlyOneUsableCandidate(arg1) != 0) && (temp_s3->pendingStatusCondition & 0x20)) {
                            var_s1 = 1;
                        }
                        if ((BattleAI_ClassifyMoveAvailability(temp_fp, temp_s4, 0x72) == 2) &&
                            (temp_s4->lastUsedMove != 0xA5)) {
                            var_s1 = 1;
                        }
                        if ((BattleAI_ClassifyMoveAvailability(temp_fp, temp_s4, 0x81) == 2) &&
                            (temp_s7->foeBestMove == 0x81)) {
                            var_s1 = 1;
                        }
                        var_s1 *= (0xD - temp_s6->statChanges[5]) / 12.0f;
                    } else {
                        spF8 = 1;
                    }
                } else {
                    var_s1 += spB6 * 7;
                }
                break;

            case 0x12:

            case 0x44:
                temp_s3 = oppMon;
                if (arg4) {
                    if ((temp_s3->statChanges[0] >= 2) && (temp_s3->modifiedAttack >= 2)) {
                        var_s1 += spB6 * 5;
                        if (BattleAI_IsCandidateScoreBelowPeers(arg3, i, arg2, 0x99) != 0) {
                            var_s1 -= temp_t0 * 5;
                        }
                        if ((temp_s7->foeDamageRatio >= 0x9A) && (BattleAI_HasExactlyOneUsableCandidate(arg0) != 0)) {
                            var_s1 -= temp_t0 * 5;
                        }
                        var_s1 *= (temp_s3->statChanges[0] - 1) / 12.0f;
                        if (BattleAI_HasScoredMoveAtValue(arg3, arg2, 0xFF) != 0) {
                            var_s1 = 1;
                        }
                        if ((BattleAI_HasExactlyOneUsableCandidate(arg1) != 0) && (temp_s3->pendingStatusCondition & 0x20)) {
                            var_s1 = 1;
                        }
                        if ((BattleAI_ClassifyMoveAvailability(temp_fp, temp_s4, 0x72) == 2) &&
                            (temp_s4->lastUsedMove != 0xA5)) {
                            var_s1 = 1;
                        }
                    } else {
                        spF8 = 1;
                    }
                } else {
                    var_s1 += spB6 * 4;
                }
                break;

            case 0x3B:
                if (temp_s4->runtime.statChanges[1] >= 3) {
                    var_s5 = 2;
                }

            case 0x13:

            case 0x45:
                temp_s3 = oppMon;
                if (arg4) {
                    if ((temp_s3->statChanges[1] >= 2) && (temp_s3->modifiedDefense >= 2)) {
                        var_s1 += spB7 * 5;
                        if (temp_s3->immobilizedReason & 0x80) {
                            var_s1 += spBA * 5;
                        }
                        if ((temp_s7->foeDamageRatio >= 0x9A) && (BattleAI_HasExactlyOneUsableCandidate(arg0) != 0)) {
                            var_s1 -= temp_t0 * 5;
                        }
                        if (BattleAI_IsCandidateScoreBelowPeers(arg3, i, arg2, 0x99) != 0) {
                            var_s1 -= temp_t0 * 5;
                        }
                        var_s1 *= (temp_s3->statChanges[1] - 1) / 12.0f;
                        if (BattleAI_HasScoredMoveAtValue(arg3, arg2, 0xFF) != 0) {
                            var_s1 = 1;
                        }
                        if ((BattleAI_ClassifyMoveAvailability(temp_fp, temp_s4, 0x72) == 2) &&
                            (temp_s4->lastUsedMove != 0xA5)) {
                            var_s1 = 1;
                        }
                    } else {
                        spF8 = 1;
                    }
                } else {
                    var_s1 += spB7 * 4;
                }
                var_s1 *= var_s5;
                break;

            case 0x14:

            case 0x46:
                temp_s3 = oppMon;
                if (arg4) {
                    if ((temp_s3->statChanges[2] >= 2) && (temp_s3->modifiedSpeed >= 2)) {
                        if (temp_s3->modifiedSpeed >= temp_s6->modifiedSpeed) {
                            var_s1 += spB7 * 3;
                            if (BattleAI_ScaleStatLow(temp_s3) < temp_s6->modifiedSpeed) {
                                if (BattleAI_FindHeuristicMove(temp_fp, temp_fp, 1, &sp104) == 2) {
                                    var_s1 += spBA * 3;
                                }
                                if (BattleAI_FindHeuristicMove(temp_fp, temp_s4, 1, &sp104) == 2) {
                                    var_s1 += spB6 * 3;
                                }
                            }
                        }
                        if (BattleAI_SelectBestHeuristicCandidate(temp_fp, arg0, &sp103, 1, &sp104) != 0) {
                            if ((BattleAI_ScaleStatLow(temp_s3) < arg0->mons[sp103].runtime.modifiedSpeed) &&
                                (temp_s3->modifiedSpeed >= arg0->mons[sp103].runtime.modifiedSpeed)) {
                                var_s1 += spBA * 3;
                            }
                        }
                        if (BattleAI_IsCandidateScoreBelowPeers(arg3, i, arg2, 0x99) != 0) {
                            var_s1 -= temp_t0 * 3;
                        }
                        if (BattleAI_HasScoredMoveAtValue(arg3, arg2, 0xFF) != 0) {
                            var_s1 = 1;
                        }
                        if ((BattleAI_HasExactlyOneUsableCandidate(arg0) != 0) &&
                            (temp_s6->modifiedSpeed < BattleAI_ScaleStatLow(temp_s3))) {
                            var_s1 = 1;
                        }
                        if ((BattleAI_ClassifyMoveAvailability(temp_fp, temp_s4, 0x72) == 2) &&
                            (temp_s4->lastUsedMove != 0xA5)) {
                            var_s1 = 1;
                        }
                    } else {
                        spF8 = 1;
                    }
                } else {
                    if (BattleAI_FindHeuristicMove(temp_fp, temp_fp, 1, &sp104) != 0) {
                        var_s1 += spBA * 5;
                    }
                    var_s1 += spB7 * 3;
                }
                break;

            case 0x47:
                temp_s3 = oppMon;
                if (arg4) {
                    if ((temp_s3->statChanges[3] >= 2) && (temp_s3->modifiedSpecial >= 2)) {
                        var_s1 += spB7 * 7;
                        var_s1 += spB6 * 7;
                        if (BattleAI_IsCandidateScoreBelowPeers(arg3, i, arg2, 0x99) != 0) {
                            var_s1 -= temp_t0 * 7;
                        } else if (gMoveData[temp_s7->foeBestMove - 1].type >= 0xB) {
                            var_s1 += spB6 * 7;
                        }
                        if (BattleAI_HasScoredMoveAtValue(arg3, arg2, 0xFF) != 0) {
                            var_s1 -= temp_t0 * 7;
                        }
                        var_s1 *= (temp_s3->statChanges[3] - 1) / 12.0f;
                        if ((BattleAI_HasExactlyOneUsableCandidate(arg0) != 0) && (temp_s7->foeDamageRatio >= 0xE7)) {
                            var_s1 = 1;
                        }
                        if ((BattleAI_ClassifyMoveAvailability(temp_fp, temp_s4, 0x72) == 2) &&
                            (temp_s4->lastUsedMove != 0xA5)) {
                            var_s1 = 1;
                        }
                    } else {
                        spF8 = 1;
                    }
                } else {
                    var_s1 += spB7 * 2;
                    var_s1 += spB6 * 3;
                }
                break;

            case 0x16:

            case 0x48:
                temp_s3 = oppMon;
                if (arg4) {
                    if (temp_s3->statChanges[4] >= 2) {
                        var_s1 += spB6 * 6;
                        if (BattleAI_IsCandidateScoreBelowPeers(arg3, i, arg2, 0x99) != 0) {
                            var_s1 -= temp_t0 * 7;
                        }
                        if ((temp_s3->pendingStatusCondition & 8) || (temp_s3->volatileStatusFlags & 0x80)) {
                            var_s1 *= 2;
                        }
                        var_s1 *= (temp_s3->statChanges[4] - 1) / 12.0f;
                        if ((BattleAI_HasExactlyOneUsableCandidate(arg1) != 0) && (temp_s3->pendingStatusCondition & 0x20)) {
                            var_s1 = 1;
                        }
                        if ((BattleAI_ClassifyMoveAvailability(temp_fp, temp_s4, 0x72) == 2) &&
                            (temp_s4->lastUsedMove != 0xA5)) {
                            var_s1 = 1;
                        }
                        if ((BattleAI_ClassifyMoveAvailability(temp_fp, temp_s4, 0x81) == 2) &&
                            (temp_s7->foeBestMove == 0x81)) {
                            var_s1 = 1;
                        }
                    } else {
                        spF8 = 1;
                    }
                } else {
                    var_s1 += spB6 * 6;
                }
                break;

            case 0x18:
                temp_s3 = oppMon;
                if (arg4) {
                    if ((temp_s3->types[0] != temp_s6->types[0]) || (temp_s3->types[1] != temp_s6->types[1])) {
                        var_s1 += spB4 * 3;
                        if ((Battle_GetTypeEffectiveness(gMoveData[temp_s7->foeBestMove - 1].type, temp_s6) -
                             Battle_GetTypeEffectiveness(gMoveData[temp_s7->foeBestMove - 1].type, temp_s3)) > 0.0) {
                            var_s1 += spB6 * 3;
                        }
                        if (temp_s7->foeDamageRatio >= 0x9A) {
                            var_s1 -= temp_t0 * 3;
                        }
                    }
                } else if ((temp_s3->types[0] != temp_s6->types[0]) || (temp_s3->types[1] != temp_s6->types[1])) {
                    var_s1 += spB4 * 3;
                }
                break;

            case 0x19:
                temp_s3 = oppMon;
                if (arg4) {
                    var_s0 = 0;
                    if (temp_s6->pendingStatusCondition) {
                        switch (temp_s6->pendingStatusCondition) {
                            case 0x8:
                                var_s1 += spB6 * 2;
                                if (temp_s6->uniqueStatusFlags & 1) {
                                    var_s1 += spB6;
                                }
                                goto case_20;

                            case 0x10:
                                var_s1 += spB6 * 2;
                                var_s0 = 1;
                                goto case_20;

                            case 0x40:
                                var_s1 += spB6 * 5;

                            default:

                            case 0x20:
                            case_20:
                                var_s0 = 1;

                                break;
                        }
                    }

                    if (temp_s3->pendingStatusCondition != 0) {
                        var_s0 = 1;
                        switch (temp_s6->pendingStatusCondition) {
                            case 8:
                                var_s1 -= spB7 * 2;
                                if (temp_s6->uniqueStatusFlags & 1) {
                                    var_s1 -= spB7 / 2;
                                }
                                break;

                            case 16:
                                var_s1 -= (spB7 * 2) / 2;
                                break;

                            case 32:
                                var_s1 = 1;
                                break;

                            case 64:
                                var_s1 -= spB7 * 5;
                                break;

                            default:
                                var_s1 -= (spB7 * 5) / 2;
                        }
                    }
                    if (temp_s6->statChanges[0] != 7) {
                        var_s1 += (temp_s6->statChanges[0] - 7) * 6;
                        var_s0 = 1;
                    }
                    if (temp_s6->statChanges[1] != 7) {
                        var_s1 += (temp_s6->statChanges[1] - 7) * 6;
                        var_s0 = 1;
                    }
                    if (temp_s6->statChanges[2] != 7) {
                        var_s1 += (temp_s6->statChanges[2] - 7) * 3;
                        var_s0 = 1;
                    }
                    if (temp_s6->statChanges[3] != 7) {
                        var_s1 += (temp_s6->statChanges[3] - 7) * 7;
                        var_s0 = 1;
                    }
                    if (temp_s6->statChanges[5] != 7) {
                        var_s1 += (temp_s6->statChanges[4] - 7) * 7;
                        var_s0 = 1;
                    }
                    if (temp_s3->statChanges[0] != 7) {
                        var_s1 -= (temp_s3->statChanges[0] - 7) * 5;
                        var_s0 = 1;
                    }
                    if (temp_s3->statChanges[1] != 7) {
                        var_s1 -= (temp_s3->statChanges[1] - 7) * 5;
                        var_s0 = 1;
                    }
                    if (temp_s3->statChanges[2] != 7) {
                        var_s1 -= (temp_s3->statChanges[2] - 7) * 3;
                        var_s0 = 1;
                    }
                    if (temp_s3->statChanges[3] != 7) {
                        var_s1 -= (temp_s3->statChanges[3] - 7) * 7;
                        var_s0 = 1;
                    }
                    if (temp_s3->statChanges[4] != 7) {
                        var_s1 -= (temp_s3->statChanges[4] - 7) * 6;
                        var_s0 = 1;
                    }
                    if (var_s0 == 0) {
                        spF8 = 1;
                    }
                } else {
                    var_s1 += spB6 * 5;
                }
                break;

            case 0x1A:
                temp_s3 = oppMon;
                if (arg4) {
                    if (temp_s3->immobilizedReason & 0x80) {
                        var_s1 += spBA * 3;
                        if (BattleAI_IsCandidateScoreBelowPeers(arg3, i, arg2, 0x99) != 0) {
                            var_s1 -= temp_t0 * 3;
                        }
                        if (temp_s7->foeDamageRatio >= 0x81) {
                            var_s1 = 1;
                        }
                    }
                    if ((BattleAI_HasExactlyOneUsableCandidate(arg1) != 0) && (temp_s3->pendingStatusCondition & 0x20)) {
                        var_s1 = 1;
                    }
                }
                break;

            case 0x2E:
                if (arg4) {
                    if (!(temp_s6->volatileStatusFlags & 2)) {
                        for (j = 0; j < 6; j++) {
                            if (temp_s6->statChanges[j] < 6) {
                                break;
                            }
                        }

                        if (!((((f32)temp_s6->displayHp) / temp_s6->maxHp) <
                              ((sAiDifficulty->unk_08 + 0x33) / 255.0f))) {
                            var_s1 += spB6 * 2;
                            if ((BattleAI_HasExactlyOneUsableCandidate(arg1) != 0) &&
                                (temp_s4->runtime.pendingStatusCondition & 0x20)) {
                                var_s1 = 1;
                            }
                        }
                    } else {
                        spF8 = 1;
                    }
                } else {
                    var_s1 += spB6 * 3;
                }
                break;

            case 0x2F:
                if (arg4) {
                    if (!(temp_s6->volatileStatusFlags & 4)) {
                        if (sBattleMechanicsSetting[0] == 1) {
                            var_s1 += spB7 * 3;
                            if (temp_s7->foeDamageRatio >= 0x9A) {
                                var_s1 -= temp_t0 * 3;
                            }
                        }
                        if ((BattleAI_ClassifyMoveAvailability(temp_fp, temp_s4, 0x72) == 2) &&
                            (temp_s4->lastUsedMove != 0xA5)) {
                            var_s1 /= 2;
                        }
                    } else {
                        spF8 = 1;
                    }
                } else if (sBattleMechanicsSetting[0] == 1) {
                    var_s1 += spB7 * 3;
                }
                break;

            case 0x31:
                temp_s3 = oppMon;
                if (arg4) {
                    if ((!(temp_s3->immobilizedReason & 0x80)) && (!(temp_s3->volatileStatusFlags & 0x10))) {
                        var_s1 += spB7 * 4;
                        if (((BattleAI_ClassifyMoveAvailability(temp_fp, temp_fp, 0x75) != 0) ||
                             (BattleAI_ClassifyMoveAvailability(temp_fp, temp_fp, 0x44) != 0)) ||
                            (BattleAI_FindHeuristicMove(temp_fp, temp_fp, 0x15, &sp104) != 0)) {
                            var_s1 += spBA * 4;
                        }
                        if (BattleAI_IsCandidateScoreBelowPeers(arg3, i, arg2, 0x99) != 0) {
                            var_s1 -= temp_t0 * 4;
                        }
                        if (BattleAI_HasScoredMoveAtValue(arg3, arg2, 0xFF) != 0) {
                            var_s1 = 1;
                        }
                        if ((BattleAI_HasExactlyOneUsableCandidate(arg1) != 0) && (temp_s3->pendingStatusCondition & 0x20)) {
                            var_s1 = 1;
                        }
                    } else {
                        spF8 = 1;
                    }
                } else {
                    var_s1 += spB6 * 4;
                }
                break;

            case 0x38:
                if (arg4) {
                    if (temp_s6->displayHp != temp_s6->maxHp) {
                        var_s1 = 1;
                        switch (temp_s7->moveId) {
                            case 0x69:

                            case 0x87:
                                temp_s3 = oppMon;
                                if ((temp_s3->modifiedSpeed < temp_s6->modifiedSpeed) ||
                                    ((temp_s6->modifiedSpeed == temp_s3->modifiedSpeed) && (BattleAI_RandomBelowInclusive(1) != 0))) {
                                    if (BattleAI_ScaleSignedRatio(temp_s6->displayHp - temp_s7->unk_16,
                                                                  temp_s6->maxHp) >= (sAiDifficulty->unk_08 + 0x33)) {
                                        if (((((temp_s6->displayHp - temp_s7->unk_16) - temp_s7->foeDamage) -
                                              (((BattleAI_ClassifyMoveAvailability(temp_fp, temp_s4, 0x62) != 0) &&
                                                (BattleAI_RandomBelowInclusive(1) != 0))
                                                   ? (BattleAI_ScoreMove(temp_s3, temp_s6, 0x62))
                                                   : (0))) >= 0) ||
                                            (BattleAI_HasScoredMoveAtValue(arg3, arg2, 0xFF) != 0)) {
                                            break;
                                        }
                                    }
                                    var_s1 = (spB6 * 7) + 1;
                                } else if (BattleAI_ScaleSignedRatio((temp_s6->displayHp - temp_s7->foeDamage) -
                                                                         temp_s7->unk_16,
                                                                     temp_s6->maxHp) < (sAiDifficulty->unk_08 + 0x33)) {
                                    var_s1 = (spB6 * 7) + 1;
                                }
                                break;

                            case 0x9C:
                                temp_s3 = oppMon;
                                if ((temp_s3->modifiedSpeed < temp_s6->modifiedSpeed) ||
                                    ((temp_s6->modifiedSpeed == temp_s3->modifiedSpeed) && (BattleAI_RandomBelowInclusive(1) != 0))) {
                                    if ((BattleAI_ScaleSignedRatio(temp_s6->displayHp - temp_s7->unk_16,
                                                                   temp_s6->maxHp) < (sAiDifficulty->unk_08 - 0x33)) ||
                                        (((((temp_s6->displayHp - temp_s7->unk_16) - temp_s7->foeDamage) -
                                           (((BattleAI_ClassifyMoveAvailability(temp_fp, temp_s4, 0x62) != 0) &&
                                             (BattleAI_RandomBelowInclusive(1) != 0))
                                                ? (BattleAI_ScoreMove(temp_s3, temp_s6, 0x62))
                                                : (0))) < 0) &&
                                         (BattleAI_HasScoredMoveAtValue(arg3, arg2, 0xFF) == 0))) {
                                        var_s1 = (spB6 * 7) + 1;
                                    }
                                } else {
                                    if (BattleAI_ScaleSignedRatio((temp_s6->displayHp - temp_s7->foeDamage) -
                                                                      temp_s7->unk_16,
                                                                  temp_s6->maxHp) < (sAiDifficulty->unk_08 - 0x33)) {
                                        var_s1 = (spB6 * 7) + 1;
                                    }
                                    if ((BattleAI_FindHeuristicMove(temp_fp, temp_s4, 1, &sp104) == 2) &&
                                        (temp_s6->pendingStatusCondition & 0x40)) {
                                        var_s1 += spB6 * 7;
                                    }
                                }
                                switch (temp_s6->pendingStatusCondition) {
                                    case 8:
                                    case 16:
                                        break;

                                    case 64:
                                        var_s1 += spB6 * 6;
                                        if ((BattleAI_FindHeuristicMove(temp_fp, temp_s4, 1, &sp104) == 2) &&
                                            (temp_s6->modifiedSpeed < temp_s3->modifiedSpeed)) {
                                            var_s1 += spB6 * 7;
                                        }
                                        break;

                                    default:
                                        break;
                                }
                                if (temp_s7->foeDamageRatio >= 0x81) {
                                    var_s1 >>= 1;
                                }
                                break;
                        }

                        if (BattleAI_HasExactlyOneUsableCandidate(arg0) != 0) {
                            var_s1 *= 2;
                        }
                        if (temp_s7->foeDamageRatio >= 0x81) {
                            var_s1 >>= 1;
                        }
                    } else {
                        spF8 = 1;
                    }
                } else {
                    var_s1 += spB6 * 8;
                }
                break;

            case 0x39:
                temp_s3 = oppMon;
                if (((temp_s3->uniqueStatusFlags & 8) != 0) || (temp_s3->id == 0x84)) {
                    if ((temp_s3->uniqueStatusFlags & 8) != 0) {
                        if (((temp_s3 == sAiFoeRuntime)
                                 ? ((sActivePokemon[0]->state.transformedIntoSpecies ^ 0x84) != 0)
                                 : ((sActivePokemon[1]->state.transformedIntoSpecies ^ 0x84) != 0)) == 0) {
                            break;
                        }
                    } else {
                        break;
                    }
                }
                var_s1 += spB4 * 3;
                break;

            case 0x40:
                if (arg4) {
                    if (!(temp_s6->uniqueStatusFlags & 2)) {
                        var_s1 += spB6 * 7;
                        if (gMoveData[temp_s7->foeBestMove - 1].type >= 0xB) {
                            var_s1 += spB6 * 7;
                        }
                        if (temp_s7->foeDamageRatio >= 0x9A) {
                            var_s1 -= temp_t0 * 7;
                        }
                        if (temp_s7->foeDamageRatio == 0xFF) {
                            var_s1 -= temp_t0 * 7;
                        }
                        if ((BattleAI_ClassifyMoveAvailability(temp_fp, temp_s4, 0x72) == 2) &&
                            (temp_s4->lastUsedMove != 0xA5)) {
                            var_s1 = 1;
                        }
                        if ((BattleAI_HasExactlyOneUsableCandidate(arg1) != 0) &&
                            (temp_s4->runtime.pendingStatusCondition & 0x20)) {
                            var_s1 = 1;
                        }
                    } else {
                        spF8 = 1;
                    }
                } else {
                    if (gMoveData[temp_s7->foeBestMove - 1].type >= 0xB) {
                        var_s1 += spB6 * 3;
                    }
                    var_s1 += spB6 * 3;
                }
                break;

            case 0x41:
                if (arg4) {
                    if (!(temp_s6->uniqueStatusFlags & 4)) {
                        var_s1 += spB6 * 6;
                        if (gMoveData[temp_s7->foeBestMove - 1].type < 0xA) {
                            var_s1 += spB6 * 6;
                        }
                        if (temp_s7->foeDamageRatio >= 0x9A) {
                            var_s1 -= temp_t0 * 6;
                        }
                        if (temp_s7->foeDamageRatio == 0xFF) {
                            var_s1 -= temp_t0 * 6;
                        }
                        if ((BattleAI_ClassifyMoveAvailability(temp_fp, temp_s4, 0x72) == 2) &&
                            (temp_s4->lastUsedMove != 0xA5)) {
                            var_s1 = 1;
                        }
                        if ((BattleAI_HasExactlyOneUsableCandidate(arg1) != 0) &&
                            (temp_s4->runtime.pendingStatusCondition & 0x20)) {
                            var_s1 = 1;
                        }
                    } else {
                        spF8 = 1;
                    }
                } else {
                    if (gMoveData[temp_s7->foeBestMove - 1].type < 0xA) {
                        var_s1 += spB6 * 3;
                    }
                    var_s1 += spB6 * 3;
                }
                break;

            case 0x4F:
                if (((temp_s6->maxHp >> 2) < temp_s6->displayHp) && (!(temp_s6->volatileStatusFlags & 0x10))) {
                    if ((BattleAI_HasExactlyOneUsableCandidate(arg0) != 0) &&
                        (BattleAI_ClassifyMoveAvailability(temp_fp, temp_s4, 0x90) == 0)) {
                        if ((((sAiFoeSwitchPredicted == 0) ||
                              ((sAiFoeSwitchPredicted != 0) &&
                               (temp_s4->runtime.modifiedSpeed >= temp_s6->modifiedSpeed))) &&
                             (temp_s6->pendingStatusCondition == 0)) &&
                            ((BattleAI_FindHeuristicMove(temp_fp, temp_s4, 4, &sp104) == 2) ||
                             ((BattleAI_FindHeuristicMove(temp_fp, temp_s4, 4, &sp104) == 1) &&
                              (BattleAI_RandomBelowInclusive(2) != 0)))) {
                            var_s1 += spB6 * 7;
                            if (BattleAI_ScoreCategorySetReady(temp_fp, temp_s4) != 0) {
                                var_s1 += spB6 * 7;
                            }
                        }
                        if (BattleAI_ScaleSignedRatio(temp_s7->foeDamage, temp_s6->maxHp) < 0x3F) {
                            var_s1 += spB6 * 7;
                            if (BattleAI_FindHeuristicMove(temp_fp, temp_fp, 2, &sp104) == 2) {
                                var_s1 += spB6 * 7;
                            }
                        }
                        if (BattleAI_FindHeuristicMove(temp_fp, temp_s4, 1, &sp104) == 2) {
                            var_s1 += spB6 * 7;
                        }
                    } else {
                        var_s1 = 1;
                    }
                } else {
                    spF8 = 1;
                }
                break;

            case 0x52:
                if (arg4) {
                    var_s1 += spB4 * 3;
                    if (BattleAI_IsCandidateScoreBelowPeers(arg3, i, arg2, 0xB2) != 0) {
                        var_s1 -= temp_t0 * 3;
                    }
                    if ((temp_s7->foeDamageRatio >= 0xFB) &&
                        (temp_s6->modifiedSpeed < temp_s4->runtime.modifiedSpeed)) {
                        var_s1 -= temp_t0 * 3;
                    }
                } else {
                    var_s1 += spB4 * 3;
                }
                break;

            case 0x53:
                if (arg4) {
                    if (BattleAI_IsCandidateScoreBelowPeers(arg3, i, arg2, 0) == 0) {
                        var_s1 += temp_t0 * 3;
                    }
                    var_s1 += spB4 * 3;
                    if (BattleAI_IsCandidateScoreBelowPeers(arg3, i, arg2, 0xB2) != 0) {
                        var_s1 -= temp_t0 * 3;
                    }
                } else {
                    var_s1 += spB4 * 3;
                }
                break;

            case 0x54:
                temp_s3 = oppMon;
                if (arg4) {
                    if (((temp_s3->types[0] != 0x16) && (temp_s3->types[1] != 0x16)) && (!(temp_s3->volatileStatusFlags & 0x90))) {
                        var_s1 += spB7 * 3;
                        var_s1 += spB6 * 3;
                        if (temp_s3->uniqueStatusFlags & 1) {
                            var_s1 += spBA * 3;
                        }
                        if ((temp_s7->foeDamageRatio >= 0x9A) && (BattleAI_HasExactlyOneUsableCandidate(arg0) != 0)) {
                            var_s1 -= temp_t0 * 3;
                        }
                        if (BattleAI_FindHeuristicMove(temp_fp, temp_s4, 0, &sp104) != 0) {
                            var_s1 -= temp_t0 * 3;
                        }
                        if (BattleAI_IsCandidateScoreBelowPeers(arg3, i, arg2, 0x99) != 0) {
                            var_s1 -= temp_t0 * 3;
                        }
                        if (BattleAI_HasScoredMoveAtValue(arg3, arg2, 0xFF) != 0) {
                            var_s1 = 1;
                        }
                        if ((BattleAI_ClassifyMoveAvailability(temp_fp, temp_s4, 0x72) == 2) &&
                            (temp_s4->lastUsedMove != 0xA5)) {
                            var_s1 = 1;
                        }
                    } else {
                        spF8 = 1;
                    }
                } else {
                    var_s1 += spB7 * 3;
                    var_s1 += spB6 * 3;
                }
                break;

            case 0x56:
                if ((arg4 != 0) && (temp_s4->runtime.disabledMove != 0)) {
                    spF8 = 1;
                }
                break;
        }

        var_s0_4 = ((temp_s7->accuracy + sp58) > 0xFF) ? (0xFF) : (temp_s7->accuracy + sp58);
        spC0 = ((temp_s7->foeBestMoveAccuracy - sp58) < 0) ? (0) : (temp_s7->foeBestMoveAccuracy - sp58);
        var_s2 = ((temp_s7->unk_08 - sp58) < 0) ? (0) : (temp_s7->unk_08 - sp58);
        if (((temp_s4->unk_03 != 0) && (sp9C->type < 2)) && (temp_s7->damageRatio < 0xFF)) {
            var_s0_4 *= (BattleAI_RandomBelowInclusive(3) * 0x55) / 255.0f;
        }
        if (((temp_s7->moveId == 0x44) && (temp_fp->unk_03 != 0)) && (!(temp_s4->runtime.immobilizedReason & 0x80))) {
            var_s0_4 = (BattleAI_RandomBelowInclusive(2) * var_s0_4) / 2;
        }
        temp_s7->accuracy = var_s0_4;
        temp_s7->foeBestMoveAccuracy = spC0;
        temp_s7->unk_08 = var_s2;
        if (((temp_s7->effect >= 0x12) && (temp_s7->effect < 0x1A)) ||
            ((temp_s7->effect >= 0x3A) && (temp_s7->effect < 0x42))) {
            temp_s3 = oppMon;
            if (temp_s3->volatileStatusFlags & 0x12) {
                var_s1 = 0;
            }
            if ((temp_s3->modifiedSpeed < temp_s6->modifiedSpeed) && (temp_s3->id == 0x84)) {
                var_s1 = 1;
            }
        }
        if (sp9C->power != 0) {
            if (Battle_GetTypeEffectiveness(sp9C->type, oppMon) == 0.0f) {
                var_s1 = 0;
            }
        }
        if ((var_s1 < 0) || (spF8 != 0)) {
            var_s1 = 0;
        }
        temp_s7->unk_24 = var_s1;
        tmp1 = temp_s7->damageRatio * (temp_t0 * 0x11);
        tmp2 = temp_s7->unk_10 * (temp_t0 * 0x11);
        tmp3 = temp_s7->unk_04 * var_s1;
        tmp4 = temp_s7->foeDamageRatio * (spB5 * 0x14);
        tmp5 = temp_s7->unk_18 * (spB5 * 0x14);
        tmp6 = temp_s7->unk_1C * (spB5 * 0x14);
        tmp7 = temp_s7->unk_20 * (spB5 * 0x14);
        temp_s7->score = ((((((tmp1 + tmp6) + tmp3) * (var_s0_4 / 255.0f)) + tmp2) - (tmp4 * (spC0 / 255.0f))) - tmp5) -
                         (tmp7 * (var_s2 / 255.0f));
        if (arg4) {
            if (!(sAiDifficulty->flags & 0x30)) {
                temp_s7->score = BattleAI_RandomBelowInclusive(0xFE) + 1;
                if (gMoveData[temp_s7->moveId - 1].power == 0) {
                    if (spF8 != 0) {
                        temp_s7->score = 0;
                    }
                } else {
                    if (((gMoveData[temp_s7->moveId - 1].effect != 0x28) &&
                         (gMoveData[temp_s7->moveId - 1].effect != 0x29)) &&
                        (Battle_GetTypeEffectiveness(gMoveData[temp_s7->moveId - 1].type, oppMon) == 0.0f)) {
                        temp_s7->score = 0;
                    }
                    if (spFC != 0) {
                        temp_s7->score = -1;
                    }
                }
            } else if ((((spFC != 0) || (temp_s6->pp[i] <= 0)) ||
                        ((spF8 != 0) && ((sp9C->power == 0) || (temp_s7->damage == 0)))) ||
                       ((sp9C->power != 0) && (Battle_GetTypeEffectiveness(sp9C->type, oppMon) == 0.0f))) {
                temp_s7->score = -0x06666666;
            }
        }
    }
}

s32 BattleAI_IsScoreBetter(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    if (arg1 < arg0) {
        return 1;
    }

    if (arg0 == arg1) {
        if (sAiDifficulty->flags & 0x1000) {
            if (arg3 < arg2) {
                return 1;
            }

            if ((arg2 == arg3) && (BattleAI_RandomBelowInclusive(1) != 0)) {
                return 1;
            }
        } else if (BattleAI_RandomBelowInclusive(1) != 0) {
            return 1;
        }
    }
    return 0;
}

s32 BattleAI_SelectBestScoredMove(BattleAiMonState* arg0, UNUSED BattleAiMonState* arg1, u8 arg2,
                                  BattleAiScoredMove* arg3) {
    u8 i;
    s32 sp70;
    s32 sp6C;
    BattleMonRuntime* ptr;
    s32 var_s3;
    s32 var_s4;
    s32 var_s2;
    u8 sp5B;
    u8 var_v1;
    s32 var_s5;
    s32 tmp;

    sp5B = sAiDifficulty->unk_06;
    if ((sAiDifficulty->flags & 0x200000) && (arg0->unk_04 != 1) && (arg0->runtime.pp[0] > 0)) {
        return 0;
    }

    var_s2 = 0x80000002;
    var_s3 = 0x80000002;
    var_s4 = 0x80000002;
    var_s5 = 0x80000002;
    sp6C = 0;
    sp70 = ptr->disabledMove * 0;

    sAiDecisions[sAiDecisionIndex].moveCount = arg2;

    ptr = &arg0->runtime;
    for (i = 0; i < arg2; i++) {
        sAiDecisions[sAiDecisionIndex].moveScores[i] = arg3[i].score;

        if ((ptr->pp[i] > 0) && (arg3[i].moveId != ptr->disabledMove)) {
            if (BattleAI_IsScoreBetter(arg3[i].score, var_s5, arg3[i].damage, var_s3) != 0) {
                var_s4 = var_s5;
                var_s2 = var_s3;
                var_s5 = arg3[i].score;
                var_s3 = arg3[i].damage;
                sp6C = sp70;
                sp70 = i;
            } else if (BattleAI_IsScoreBetter(arg3[i].score, var_s4, arg3[i].damage, var_s2) != 0) {
                var_s4 = arg3[i].score;
                var_s2 = arg3[i].damage;
                sp6C = i;
            }
        }
    }

    if (arg2 >= 2) {
        ptr = &arg0->runtime;
        var_v1 = 0;
        for (i = 0; i < arg2; i++) {
            if ((ptr->pp[i] > 0) && (arg3[i].effect != 0x38)) {
                var_v1 = 1;
            }
        }

        for (i = 0; i < arg2 - 1; i++) {
            if (arg3[i].score != arg3[i + 1].score) {
                var_v1 = 0;
            }
        }

        if (var_v1) {
            ptr = &arg0->runtime;
            do {
                if (sAiDifficulty->unk_06) {}
                i = BattleAI_RandomBelowInclusive(arg2 - 1);
            } while (arg3[i].effect == 0x38 || ptr->pp[0, i] <= 0);

            if (sp6C == i) {
                sp6C = sp70;
                sp70 = i;
            }
        }
    }

    if (BattleAI_RandomBelowInclusive(0xFE) < sp5B) {
        tmp = arg0->runtime.pp[sp6C];

        if ((tmp != 0) && (tmp > 0) && ((arg3[sp6C].unk_24 >= 2) || (arg3[sp6C].damage != 0))) {
            return sp6C;
        }
    }
    return sp70;
}

s32 BattleAI_ChooseMoveForCandidate(void) {
    u8 i;
    BattleAiScoredMove sp2C[4];

    for (i = 0; i < 4 && sAiOwnRuntime->moves[i] != 0; i++) {}

    BattleAI_BuildMoveCandidateScores(sAiOwnMon, sAiFoeMon, 0, 0, i, sp2C);
    BattleAI_ApplyTypeResistance(sAiOwnTeam, sAiFoeTeam, i, sp2C, 1);
    return BattleAI_SelectBestScoredMove(sAiOwnMon, sAiFoeMon, i, sp2C);
}

u16 BattleAI_ComputeDifficultyThreshold(u8 arg0, u8 arg1) {
    u8 sp1C = (0xFF - sAiDifficulty->unk_04) / 17;
    u32 temp_t0 = (sp1C << 0xC) + 0xFFF;

    return (((((s32)sqrtf(temp_t0) / 4) + ((arg0 + sp1C) * 2)) * arg1) / 100) + 5;
}

u8 BattleAI_GetPpWeight(u8 arg0) {
    u8 var_a1 = gMoveData[arg0 - 1].pp;

    var_a1 += ((var_a1 / 5 >= 8) ? 7 : var_a1 / 5) * 3;
    return var_a1;
}

void BattleAI_InitTeamContext(TeamRoster* arg0, TeamRoster* arg1, BattleAiTeamState* arg2, u8 arg3) {
    u8 j;
    u8 k;
    u8 i;
    u8 var_v1;
    u8 sp73;
    SpeciesData* sp6C;
    BattleMon* sp64[2];
    BattleMon* temp_s7;

    sp64[0] = arg0->pokemonPicked;
    if (arg1 != NULL) {
        sp64[1] = arg1->pokemonPicked;
    } else {
        sp64[1] = NULL;
    }

    for (i = 0; i < arg2->trainerCount; i++) {
        temp_s7 = sp64[i];
        if (i) {
            var_v1 = arg2->broughtCounts[0];
        } else {
            var_v1 = 0;
        }

        for (j = 0; j < arg2->broughtCounts[i]; j++) {
            sp73 = temp_s7[j].level;
            sp6C = &gSpeciesData[temp_s7[j].species.id - 1];

            arg2->mons[j + var_v1].teamSlot = j;
            arg2->mons[j + var_v1].unk_04 = 0;
            arg2->mons[j + var_v1].runtime.id = temp_s7[j].species.id;
            arg2->mons[j + var_v1].runtime.types[0] = temp_s7[j].type1;
            arg2->mons[j + var_v1].runtime.types[1] = temp_s7[j].type2;
            arg2->mons[j + var_v1].runtime.level = temp_s7[j].level;

            _bcopy(temp_s7[j].moves, &arg2->mons[j + var_v1].runtime.moves[0], 4);

            for (k = 0; k < 4; k++) {
                if (arg3) {
                    arg2->mons[j + var_v1].runtime.pp[k] =
                        BattleAI_GetPpWeight(arg2->mons[j + var_v1].runtime.moves[k]);
                } else {
                    arg2->mons[j + var_v1].runtime.pp[k] = temp_s7[j].pp[k] & 0x3F;
                }
            }

            for (k = 0; k < 6; k++) {
                arg2->mons[j + var_v1].runtime.statChanges[k] = 7;
            }

            if (!arg3 && (sAiDifficulty->flags & 0x02000000)) {
                arg2->mons[j + var_v1].knownMoves = 0xF0;
            } else {
                arg2->mons[j + var_v1].knownMoves = 0;
            }

            if (arg3) {
                arg2->mons[j + var_v1].runtime.maxHp =
                    BattleAI_ComputeDifficultyThreshold(sp6C->baseHitPoints, sp73) + sp73 + 5;
            } else {
                arg2->mons[j + var_v1].runtime.maxHp = temp_s7[j].maxHp;
            }

            if (arg3) {
                arg2->mons[j + var_v1].runtime.modifiedAttack =
                    BattleAI_ComputeDifficultyThreshold(sp6C->baseAttack, sp73);
            } else {
                arg2->mons[j + var_v1].runtime.modifiedAttack = temp_s7[j].attack;
            }

            if (arg3) {
                arg2->mons[j + var_v1].runtime.modifiedDefense =
                    BattleAI_ComputeDifficultyThreshold(sp6C->baseDefense, sp73);
            } else {
                arg2->mons[j + var_v1].runtime.modifiedDefense = temp_s7[j].defense;
            }

            if (arg3) {
                arg2->mons[j + var_v1].runtime.modifiedSpeed =
                    BattleAI_ComputeDifficultyThreshold(sp6C->baseSpeed, sp73);
            } else {
                arg2->mons[j + var_v1].runtime.modifiedSpeed = temp_s7[j].speed;
            }

            if (arg3) {
                arg2->mons[j + var_v1].runtime.modifiedSpecial =
                    BattleAI_ComputeDifficultyThreshold(sp6C->baseSpecial, sp73);
            } else {
                arg2->mons[j + var_v1].runtime.modifiedSpecial = temp_s7[j].special;
            }

            arg2->mons[j + var_v1].runtime.displayHp = arg2->mons[j + var_v1].runtime.maxHp;
            arg2->mons[j + var_v1].runtime.unmodifiedAttack = arg2->mons[j + var_v1].runtime.modifiedAttack;
            arg2->mons[j + var_v1].runtime.unmodifiedDefense = arg2->mons[j + var_v1].runtime.modifiedDefense;
            arg2->mons[j + var_v1].runtime.unmodifiedSpeed = arg2->mons[j + var_v1].runtime.modifiedSpeed;
            arg2->mons[j + var_v1].runtime.unmodifiedSpecial = arg2->mons[j + var_v1].runtime.modifiedSpecial;
        }
    }
}

// In the Japanese version the result is inverted: it returns 1 when the species is in the list.
s32 BattleAI_IsSpeciesUnselected(BattleAiTeamState* arg0, u8* arg1, u8 arg2) {
    u8 i;
#if defined(VERSION_JP)
    s32 var_v1 = 0;
#else
    s32 var_v1 = 1;
#endif

    for (i = 0; i < arg2; i++) {
        if (arg0->unk_11 == arg1[i]) {
#if defined(VERSION_JP)
            var_v1 = 1;
#else
            var_v1 = 0;
#endif
        }
    }

    return var_v1;
}

s32 BattleAI_IsSpeciesInList(BattleAiTeamState* arg0, u8* arg1, u8 arg2, u8 arg3) {
    u8 i;
    s32 var_v1 = 0;

    for (i = 0; i < arg2; i++) {
        if (arg3 == arg1[i]) {
            var_v1 = 1;
        }
    }

    return var_v1;
}

s32 BattleAI_MeetsHpBudgetConstraint(BattleAiTeamState* arg0, u8* arg1, u8 arg2, s32 arg3) {
    u8 i;
    u8 j;
    u8 k;
    u16 var_a2;
    u16 var_a3;
    u16 var_t0;
    u16 var_t1;
    s32 var_v1;
    s32 temp_t0;

    switch (arg3) {
#if defined(VERSION_JP)
        case 1:
            var_t0 = 0x32;
            var_a3 = 0x37;
            var_a2 = 0x9B;
            break;

        case 2:
            var_t0 = 1;
            var_a3 = 0x1E;
            var_a2 = 0x5A;
            break;

        case 3:
            var_t0 = 1;
            var_a3 = 0x32;
            var_a2 = 0x96;
            break;
#else
        case 1:
        case 2:
        case 3:
            var_t0 = 0x32;
            var_a3 = 0x37;
            var_a2 = 0x9B;
            break;
#endif

        case 4:
            var_t0 = 0x19;
            var_a3 = 0x1E;
            var_a2 = 0x50;
            break;

        case 5:
            var_t0 = 0xF;
            var_a3 = 0x14;
            var_a2 = 0x32;
            break;

        default:
            return 1;
    }

    var_v1 = 0;

    for (i = 0; i < arg0->totalBrought - 2; i++) {
        for (j = i + 1; j < arg0->totalBrought - 1; j++) {
            for (k = j + 1; k < arg0->totalBrought; k++) {
                if (var_a2 >=
                    (arg0->mons[i].runtime.level + arg0->mons[j].runtime.level + arg0->mons[k].runtime.level)) {
                    var_v1 = 1;
                }
            }
        }
    }

    if (var_v1 != 0) {
        var_t1 = 0;

        for (i = 0; i < arg2; i++) {
            temp_t0 = arg0->mons[arg1[i]].runtime.level;
            if (temp_t0 < var_t0) {
                return 0;
            }

            if (var_a3 < temp_t0) {
                return 0;
            }

            var_t1 += temp_t0;
        }

        if (var_a2 < var_t1) {
            return 0;
        }
    }

    return var_v1;
}

s32 BattleAI_IsCandidateEligible(BattleAiTeamState* arg0, u8* arg1, u8 arg2, u8 arg3) {
    s32 sp1C = 0;

    if (BattleAI_MeetsHpBudgetConstraint(arg0, arg1, arg2, arg3) != 0) {
        if (sAiDifficulty->flags & 0x800000) {
            if (BattleAI_IsSpeciesInList(arg0, arg1, arg2, 0) != 0) {
                sp1C = 1;
            }
        } else if (sAiDifficulty->flags & 0x100000) {
            if (BattleAI_IsSpeciesUnselected(arg0, arg1, arg2) != 0) {
                sp1C = 1;
            }
        }
#if !defined(VERSION_JP)
        else {
            sp1C = 1;
        }
#endif
    }
    return sp1C;
}

typedef struct unk_func_8437F068_sp28 {
    /* 0x00 */ u8 unk_00;
    /* 0x01 */ u8 unk_01;
} unk_func_8437F068_sp28; // size = 0x2

s32 BattleAI_GroupSharesTypeWeakness(BattleAiTeamState* arg0, u8* arg1, u8 arg2) {
    u8 i;
    u8 j;
    unk_func_8437F068_sp28 sp28[3];
    f32 var_fv0;
    s32 var_a2;
    TypeEffectivenessEntry* var_a3;

    for (j = 0; j < arg2; j++) {
        sp28[j].unk_00 = arg0->mons[arg1[j]].runtime.types[0];
        sp28[j].unk_01 = arg0->mons[arg1[j]].runtime.types[1];
    }

    for (i = 0; i < 9; i++) {
        var_a2 = 0;

        for (j = 0; j < arg2; j++) {
            var_fv0 = 1.0f;

            var_a3 = &sTypeEffects[0];
            while (var_a3->attackType != 0xFF) {
                if ((var_a3->attackType == i) &&
                    ((var_a3->defenseType == sp28[j].unk_00) || (var_a3->defenseType == sp28[j].unk_01))) {
                    var_fv0 = (var_a3->multiplier * var_fv0) / 10.0f;
                }
                var_a3++;
            }

            if (var_fv0 < 1.0) {
                var_a2--;
            }

            if (var_fv0 > 1.0) {
                var_a2++;
            }
        }

        if (var_a2 >= 2) {
            return 1;
        }
    }

    for (i = 0x14; i < 0x1B; i++) {
        var_a2 = 0;

        for (j = 0; j < arg2; j++) {
            var_fv0 = 1.0f;

            var_a3 = &sTypeEffects[0];
            while (var_a3->attackType != 0xFF) {
                if ((var_a3->attackType == i) &&
                    ((var_a3->defenseType == sp28[j].unk_00) || (var_a3->defenseType == sp28[j].unk_01))) {
                    var_fv0 = (var_a3->multiplier * var_fv0) / 10.0f;
                }
                var_a3++;
            }

            if (var_fv0 < 1.0) {
                var_a2--;
            }

            if (var_fv0 > 1.0) {
                var_a2++;
            }
        }

        if (var_a2 >= 2) {
            return 1;
        }
    }

    return 0;
}

s32 BattleAI_ScoreAllTeamCandidates(BattleAiTeamState* arg0, BattleAiTeamState* arg1, u8* arg2, s32* arg3) {
    u8 i;
    u8 j;
    u8 k;
    u8 l;
    BattleMonRuntime* temp_s3;
    u8 sp13E;
    u8 m;
    u8 sp135;
    u8 sp134;
    u8 var_v1_2;
    u8 tmp;
    s32 sp12C;
    s32 sp128;
    s32 var_s2;
    BattleAiScoredMove sp74[4];
    u8 sp5C;
    u8 temp_fp;
    u8 var_s0;
    BattleAiMonState* temp_s7;
    s32 var_v0;
    UNUSED s32 pad;

    sp134 = 0;
    sp135 = 0;
    sp12C = 0x80000002;

    for (i = 0; i < arg0->trainerCount; i++) {
        sp13E = (i) ? arg0->broughtCounts[0] : 0;
        sp5C = arg0->broughtCounts[i] + sp13E;

        for (j = sp13E; j < sp5C; j++) {
            temp_s7 = &arg0->mons[j];
            arg0->activeSlot = j;
            temp_s3 = &temp_s7->runtime;
            arg3[j] = 0;

            if (arg2 != NULL) {
                for (k = 0; k < arg1->totalPicked; k++) {
                    tmp = arg2[k];
                    arg1->activeSlot = tmp;
                    if (temp_s7 == sAiFoeMon) {
                        var_s2 = var_s0 = 1;
                    } else {
                        for (var_s0 = 0; var_s0 < 4 && temp_s3->moves[var_s0] != 0; var_s0++) {}

                        var_s2 = var_s0;
                        if (var_s0 == 0) {
                            temp_s3->moves[0] = 0xA5;
                            var_s2 = var_s0 = 1;
                        }
                    }

                    BattleAI_BuildMoveCandidateScores(temp_s7, &arg1->mons[tmp], 0, 0, var_s0, sp74);
                    BattleAI_ApplyTypeResistance(arg0, arg1, var_s0, sp74, 0);

                    var_v0 = 0;
                    for (m = 0; m < var_s2; m++) {
                        var_v0 += sp74[m].score;
                    }
                    var_v0 /= var_s2;
                    arg3[j] += var_v0;
                }
            } else {
                for (k = 0; k < arg1->trainerCount; k++) {
                    var_v1_2 = (k) ? arg1->broughtCounts[0] : 0;
                    temp_fp = arg1->broughtCounts[k] + var_v1_2;

                    for (tmp = var_v1_2; tmp < temp_fp; tmp++) {
                        arg1->activeSlot = tmp;
                        if (temp_s7 == sAiFoeMon) {
                            var_s2 = var_s0 = 1;
                        } else {
                            for (var_s0 = 0; var_s0 < 4 && temp_s3->moves[var_s0] != 0; var_s0++) {}

                            var_s2 = var_s0;
                            if (var_s0 == 0) {
                                temp_s3->moves[0] = 0xA5;
                                var_s2 = var_s0 = 1;
                            }
                        }

                        BattleAI_BuildMoveCandidateScores(temp_s7, &arg1->mons[tmp], 0, 0, var_s0, sp74);
                        BattleAI_ApplyTypeResistance(arg0, arg1, var_s0, sp74, 0);

                        var_v0 = 0;
                        for (m = 0; m < var_s2; m++) {
                            var_v0 += sp74[m].score;
                        }

                        var_v0 /= var_s2;
                        arg3[j] += var_v0;
                    }
                }
            }

            if ((sp12C < arg3[j]) || ((sp12C == arg3[j]) && (BattleAI_RandomBelowInclusive(1) != 0))) {
                sp128 = sp12C;
                sp12C = arg3[j];
                sp134 = sp135;
                sp135 = j;
            } else if ((sp128 < arg3[j]) || ((sp128 == arg3[j]) && (BattleAI_RandomBelowInclusive(1) != 0))) {
                sp128 = arg3[j];
                sp134 = j;
            }
        }
    }

    if ((sAiDifficulty->flags & 0x100000) && (BattleAI_RandomBelowInclusive(1) != 0)) {
        arg0->unk_11 = sp134;
    } else {
        arg0->unk_11 = sp135;
    }
    return 1;
}

typedef struct unk_func_8437F85C_sp74 {
    /* 0x00 */ s32 unk_00[6];
} unk_func_8437F85C_sp74; // size >= 0x20

s32 BattleAI_InsertRankedCandidateGroup(BattleAiTeamState* arg0, s32* arg1, s32 arg2, unk_func_8437F85C_arg3* arg3,
                                        u8* arg4, u8 arg5, u8 arg6) {
    u8 i;
    u8 j;
    u8 k;
    u8 var_fp;
    u8 sp93;
    s32 pad[1];
    unk_func_8437F85C_sp74 sp74;
    s32 pad2[3];
    unk_func_8437F85C_arg3 sp5C;

    sp93 = 0;
    i = 0;
    var_fp = 0;

    do {
        if ((arg1[i] < arg2) || ((arg2 == arg1[i]) && (BattleAI_RandomBelowInclusive(1) != 0))) {
            if (BattleAI_IsCandidateEligible(arg0, arg4, arg5, arg6) != 0) {

                if (i < 7) {
                    for (j = 0; j < 7 - i; j++) {
                        sp74.unk_00[j] = arg1[i + j];
                    }
                }

                if (i < 7) {
                    // clang-format off
                    for (j = 0; j < 7 - i; j++) { arg1[i + j + 1] = sp74.unk_00[j]; }
                    // clang-format on
                }

                if (i < 7) {
                    for (j = 0; j < 7 - i; j++) {
                        for (k = 0; k < 3; k++) {
                            sp5C.unk_00[j][k] = arg3->unk_00[(i + j)][k];
                        }
                    }
                }

                if (i < 7) {
                    for (j = 0; j < 7 - i; j++) {
                        for (k = 0; k < 3; k++) {
                            arg3->unk_00[(i + j + 1)][k] = sp5C.unk_00[j][k];
                        }
                    }
                }

                arg1[i] = arg2;

                for (k = 0; k < 3; k++) {
                    arg3->unk_00[i][k] = arg4[k];
                }

                sp93 = 1;
                var_fp = 1;
            }
        }
        i++;
    } while (i < 8 && var_fp != 1);

    return sp93;
}

void BattleAI_SelectRandomFallbackOrder(BattleAiTeamState* arg0, u8* arg1, s32 arg2) {
    u8 i;
    u8 j;
    s32 var_s2;

    do {
        for (i = 0; i < arg0->totalPicked; i++) {
            do {
                var_s2 = 1;
                arg1[i] = BattleAI_RandomBelowInclusive(arg0->totalBrought - 1);

                for (j = 0; j < i; j++) {
                    if ((i != j) && (arg1[i] == arg1[j])) {
                        var_s2 = 0;
                    }
                }
            } while (var_s2 == 0);
        }
    } while (BattleAI_MeetsHpBudgetConstraint(arg0, arg1, arg0->totalPicked, arg2) == 0);
}

s32 BattleAI_SelectRandomUsableCandidate(BattleAiTeamState* arg0) {
    s32 var_v1;

    if ((arg0->mons[arg0->activeSlot].runtime.displayHp > 0) && (BattleAI_HasExactlyOneUsableCandidate(arg0) != 0)) {
        return 0;
    }

    do {
        var_v1 = BattleAI_RandomBelowInclusive(arg0->totalPicked - 1);
#if defined(VERSION_US_REV2) || (defined(VERSION_PAL_LATE) && !defined(VERSION_DE))
        if (arg0->trainerCount == 2 && (arg0->pickedCounts[0] - 1) < var_v1) {
            var_v1 = BattleAI_RandomBelowInclusive(arg0->pickedCounts[1] - 1) + arg0->broughtCounts[0];
        }
#else
        if (arg0->pickedCounts[0] < var_v1) {
            var_v1 += arg0->broughtCounts[0];
        }
#endif
    } while (arg0->mons[var_v1].runtime.displayHp <= 0 || var_v1 == arg0->activeSlot);

    return var_v1;
}

s32 BattleAI_SelectRandomUsableMoveSlot(BattleMonRuntime* arg0) {
    u8 i;
    u8 var_a1;
    s32 var_a2;
    s32 var_a3;

    var_a2 = 0;
    var_a3 = 0;
    var_a1 = 0;

    for (i = 0; i < 4; i++) {
        if (arg0->moves[i] != 0) {
            var_a1++;
            if (arg0->pp[i] > 0) {
                var_a3 = 1;
            }
        }
    }

    if (var_a3 != 0) {
        do {
            var_a2 = BattleAI_RandomBelowInclusive(var_a1 - 1);
        } while (arg0->moves[var_a2] == 0 || arg0->pp[var_a2] <= 0);
    }
    return var_a2;
}

s32 BattleAI_SelectTeamOrder(BattleAiTeamState* arg0, u8* arg1, s32* arg2, u8 arg3) {
    u8 i;
    u8 j;
    u8 k;
    u8 l;
    u8 m;
    u8 spBA;
    u8 var_a3;
    u8 var_s2;
    u8 temp_v0_2;
    u8 var_a0_3;
    s32 var_a1;
    unsigned int temp_l;
    // The loop below and BattleAI_InsertRankedCandidateGroup use 8 entries, but only 6 fit in the
    // target's frame. The last two overlap the unused stack homes of var_a1 and temp_l.
    s32 sp94[6];
    u8 sp90[3];
    u8 sp78[0x18];
    u8 spBF;
    u8 sp76;
    s32 var_s0;

    sp76 = 0;

    for (i = 0; i < arg0->trainerCount; i++) {
        if (i) {
            spBA = arg0->pickedCounts[0];
            // Empty blocks. Their count changes the weight of the webs that span them, which decides
            // the s7/s8 assignment of arg0 and &sp90.
            if (1) {}
            if (1) {}
            if (1) {}
            if (1) {}
            if (1) {}
            if (1) {}
            if (1) {}
            if (1) {}
        } else {
            spBA = 0;
        }

        if (i) {
            var_a3 = arg0->broughtCounts[0];
        } else {
            var_a3 = 0;
        }

        for (j = 0; j < 8; j++) {
            sp94[j] = 0x80000002;
        }

        temp_l = arg0->pickedCounts[i];
        // Copy so the line below reads m: the else branch's (s32)var_a3 then becomes a separate web,
        // numbered after (s32)m, which orders that loop's preheader.
        m = var_a3;
        if ((s32)temp_l < arg0->broughtCounts[i]) {
            if (temp_l == 3) {
                // Discarded read. It leaves i's live range one register short at the j-loop guard, so
                // IDO ends i's register range before the guard and stores i to its stack home earlier.
                if (arg1) {}
                var_s2 = 0;
                temp_v0_2 = arg0->broughtCounts[i] + m;
                // Block boundary before the loop; it moves temp_v0_2 - 1 to the target's spill slot.
                if (1) {}

                for (j = var_a3; j < temp_v0_2 - 2; j++) {
                    for (k = j + 1; k < temp_v0_2 - 1; k++) {
                        for (l = k + 1; l < temp_v0_2; l++) {
                            var_s0 = arg2[j] + arg2[k] + arg2[l];

                            sp90[0] = j;
                            sp90[1] = k;
                            sp90[2] = l;

                            if ((sAiDifficulty->flags & 0x800) &&
                                (BattleAI_GroupSharesTypeWeakness(arg0, sp90, 3) != 0)) {
                                var_s0 -= fabsf(var_s0) * 0.2;
                            }

                            if (BattleAI_InsertRankedCandidateGroup(arg0, sp94, var_s0, sp78, sp90, 3, arg3) != 0) {
                                sp76 = 1;
                                var_s2++;
                                if (var_s2 >= 9) {
                                    var_s2 = 8;
                                }
                            }
                        }
                    }
                }

                for (j = 0; j < var_s2; j++) {
                    for (k = 0; k < 3; k++) {}
                }

                if (var_s2 > 0) {
                    var_a0_3 = 1;
                    var_a1 = var_s2;
                    // Discarded read; it only steers register allocation.
                    if (sAiDifficulty->flags) {}
                    if (sAiDifficulty->flags & 0x10000) {
                        var_a0_3 = 2;
                    }

                    if (sAiDifficulty->flags & 0x20000) {
                        var_a0_3 *= 4;
                    }

                    // k is dead; setting it in both arms keeps the unconditional branch after the then arm.
                    if (var_a0_3 < var_s2) {
                        var_a1 = var_a0_3;
                        k = 1;
                    } else {
                        k = 0;
                    }
                    if (k) {}

                    spBF = BattleAI_RandomBelowInclusive(var_a1 - 1);
                    _bcopy(&sp78[spBF * 3], &arg1[spBA], 3);
                } else {
                    BattleAI_SelectRandomFallbackOrder(arg0, arg1, arg3);
                    sp76 = 1;
                }
                continue;
            }
        } else {
            for (m = 0; m < arg0->broughtCounts[i]; m++) {
                arg1[m + spBA] = m + var_a3;
                // No-op pair; it only steers register allocation.
                m++;
                m--;
            }
            sp76 = 1;
        }
    }

    return sp76;
}

s32 BattleAI_SelectLeadFromScoredGroup(BattleAiTeamState* arg0, BattleAiTeamState* arg1, u8* arg2, u8* arg3,
                                       s32* arg4) {
    u8 i;
    u8 j;
    u8 var_s1;
    u8 sp13C;
    u8 sp13B;
    u8 sp13A;
    BattleMonRuntime* temp_v0;
    BattleAiMonState* temp_s6;
    u8 sp12F;
    UNUSED u8 sp12E;
    u8 sp12D;
    UNUSED u8 sp12C;
    u16 sp12A;
    s32 sp124;
    s32 sp120;
    BattleAiMonState* temp_s7;
    BattleAiScoredMove sp6C[4];
    s32 var_s0_2;
    s32 var_s2;
    s32 var_v0;
    UNUSED s32 pad;

    sp12A = 0;
    sp120 = 0x80000002;
    sp124 = 0x80000002;

    for (i = 0; i < arg0->totalPicked; i++) {
        if (sp124 < arg4[arg2[i]]) {
            sp13C = i;
            sp124 = arg4[arg2[i]];
        }

        if (sp12A < arg0->mons[arg2[i]].runtime.modifiedSpeed) {
            sp13B = i;
            sp12A = arg0->mons[arg2[i]].runtime.modifiedSpeed;
        }

        if (arg3 != NULL) {
            arg0->activeSlot = arg2[i];
            temp_s6 = &arg0->mons[arg2[i]];
            arg1->activeSlot = *arg3;

            temp_s7 = &arg1->mons[*arg3];
            temp_v0 = &temp_s6->runtime;

            for (var_s1 = 0; var_s1 < 4 && temp_v0->moves[var_s1] != 0; var_s1++) {}

            if (var_s1) {
                BattleAI_BuildMoveCandidateScores(temp_s6, temp_s7, 0, 0, var_s1, sp6C);
                BattleAI_ApplyTypeResistance(arg0, arg1, var_s1, sp6C, 0);

                var_v0 = 0;
                for (j = 0; j < var_s1; j++) {
                    var_v0 += sp6C[j].score;
                }

                var_v0 /= var_s1;
                if (sp120 < var_v0) {
                    sp13A = i;
                    sp120 = var_v0;
                }
            }
        }
    }

    var_s2 = 0x80000002;
    sp12F = 0;

    for (i = 0; i < arg0->totalPicked; i++) {
        var_s0_2 = 0;
        if (sp13C == i) {
            if (sAiDifficulty->flags & 0x40000) {
                var_s0_2 = -0x3E7;
            } else {
                var_s0_2 = 0xC;
            }
        }

        if (sp13B == i) {
            var_s0_2 += 7;
        }

        var_s0_2 += BattleAI_FindHeuristicMove(&arg0->mons[arg2[i]], &arg0->mons[arg2[i]], 0, &sp12D) * 0xA;
        if ((arg3 != NULL) && (sp13A == i)) {
            var_s0_2 += 0x23;
        }

        if (var_s2 < var_s0_2) {
            sp12F = i;
            var_s2 = var_s0_2;
        }
    }

    if (!(sAiDifficulty->flags & 0x80000)) {
        sp12F = BattleAI_RandomBelowInclusive(arg0->totalPicked - 1);
    }

    if ((sp12F < 0) || (sp12F >= arg0->totalPicked)) {
        sp12F = 0;
    }

    i = *arg2;
    *arg2 = arg2[sp12F];
    arg2[sp12F] = i;
    return 1;
}

s32 BattleAI_TryBuildScoredOrder(BattleAiTeamState* arg0, BattleAiTeamState* arg1, u8* arg2, u8* arg3, s32 arg4) {
    s32 sp20[12];

    bzero(&sp20, 0x30);

    if (BattleAI_ScoreAllTeamCandidates(arg0, arg1, arg3, &sp20) == 0) {
        return 0;
    }

    if (BattleAI_SelectTeamOrder(arg0, arg2, &sp20, arg4) == 0) {
        return 0;
    }

    if (BattleAI_SelectLeadFromScoredGroup(arg0, arg1, arg2, arg3, &sp20) == 0) {
        return 0;
    }
    return 1;
}

void BattleAI_UpdateTeamAdvantageBias(void) {
    s32 i;
    s32 j;
    s32 temp_t1;
    u8 var_v0;
    u8 var_v1;
    s32 var_t0;

    var_v0 = 0;
    var_v1 = 0;

    for (i = 0; i < sAiOwnTeam->trainerCount; i++) {
        if (i != 0) {
            var_t0 = sAiOwnTeam->broughtCounts[0];
        } else {
            var_t0 = 0;
        }
        temp_t1 = sAiOwnTeam->pickedCounts[i] + var_t0;

        for (j = var_t0; j < temp_t1; j++) {
            if (sAiOwnTeam->mons[j].runtime.displayHp > 0) {
                var_v1++;
            }
        }
    }

    for (i = 0; i < sAiFoeTeam->trainerCount; i++) {
        if (i != 0) {
            var_t0 = sAiFoeTeam->broughtCounts[0];
        } else {
            var_t0 = 0;
        }
        temp_t1 = sAiFoeTeam->pickedCounts[i] + var_t0;

        for (j = var_t0; j < temp_t1; j++) {
            if (sAiFoeTeam->mons[j].runtime.displayHp > 0) {
                var_v0++;
            }
        }
    }

    if (var_v1 >= (var_v0 * 2)) {
        sAiOwnTeam->advantage = 0;
        sAiFoeTeam->advantage = 2;
    } else if (var_v0 >= (var_v1 * 2)) {
        sAiOwnTeam->advantage = 2;
        sAiFoeTeam->advantage = 0;
    } else {
        sAiFoeTeam->advantage = 1;
        sAiOwnTeam->advantage = sAiFoeTeam->advantage;
    }
}

u8 BattleAI_SelectBestSwitchCandidateIndex(BattleAiTeamState* arg0, BattleAiTeamState* arg1) {
    u8 i;
    u8 j;
    u8 k;
    u8 l;
    UNUSED u8 sp8D;
    UNUSED u8 sp8D1;
    UNUSED u8 sp8D2;
    u8 sp90;
    u8 sp8F;
    u8 sp8E;
    BattleAiMonState* temp_s0;
    BattleAiMonState* temp_s1;
    f32 temp_fs0;
    f32 var_fs1;
    s32 var_s4;
    s32 var_s5;
    u8 var_a0;
    u8 var_a1;
    u8 var_a2;
    UNUSED s32 pad;

    sp8F = 0;
    var_fs1 = -3.4028235e38f;

    for (i = 0; i < arg0->trainerCount; i++) {
        var_a1 = i ? arg0->broughtCounts[0] : 0;

        if (arg0->pickedCounts[i] == arg0->revealedCounts[i]) {
            var_a0 = arg0->pickedCounts[i];
        } else {
            var_a0 = arg0->broughtCounts[i];
        }

        for (j = var_a1; j < var_a0 + var_a1; j++) {
            var_s4 = 0;
            var_s5 = 0;
            if ((arg0->mons[j].runtime.displayHp > 0) && (!(arg0->mons[j].runtime.pendingStatusCondition & 0x20) ||
                                                          (BattleAI_HasExactlyOneUsableCandidate(arg0) != 0))) {
                for (k = 0; k < arg1->trainerCount; k++) {
                    if (k) {
                        var_a2 = arg1->broughtCounts[0];
                    } else {
                        var_a2 = 0;
                    }

                    if (arg1->pickedCounts[k] == arg1->revealedCounts[k]) {
                        sp90 = arg1->pickedCounts[k];
                    } else {
                        sp90 = arg1->broughtCounts[k];
                    }

                    for (l = var_a2; l < sp90 + var_a2; l++) {
                        temp_s0 = &arg0->mons[j];
                        temp_s1 = &arg1->mons[l];
                        if (arg1->mons[l].runtime.displayHp > 0) {
                            var_s5 += BattleAI_ScoreAllCandidateMovesRatioToCurrentHp(temp_s0, temp_s1, &sp8E, 0xA);
                            var_s4 += BattleAI_ScoreAllCandidateMovesRatioToCurrentHp(temp_s1, temp_s0, &sp8E, 0xA);
                        }
                    }

                    temp_fs0 = (f32)(var_s5 - var_s4) / sp90;
                    if ((var_fs1 < temp_fs0) || ((temp_fs0 == var_fs1) && (BattleAI_RandomBelowInclusive(1) != 0))) {
                        var_fs1 = temp_fs0;
                        sp8F = i;
                    }
                }
            }
        }
    }

    return sp8F;
}

u8 BattleAI_SelectBestAttackTargetIndex(BattleAiMonState* arg0, s32* arg1, s32* arg2, BattleAiTeamState* arg3, u8 arg4,
                                        s32 arg5) {
    u8 i;
    u8 j;
    BattleMonRuntime* temp_s5;
    BattleMonRuntime* ptr;
    s32 temp_v0_2;
    s32 var_a0;
    s32 sp70 = 0x80000002;
    u8 sp6F = 0;
    u8 sp6E = 0;
    u8 sp6D = 0xFF;
    u8 temp_v1_2;
    u16 var_s1;
    s32 var_s1_2;
    u16 var_s3;
    u8 var_a1;
    UNUSED s32 pad;

    *arg2 = 0;
    *arg1 = 0;

    for (i = 0; i < arg3->trainerCount; i++) {
        var_a1 = (i) ? arg3->broughtCounts[0] : 0;

        if (arg3->pickedCounts[i] == arg3->revealedCounts[i]) {
            var_a0 = arg3->pickedCounts[i];
        } else {
            var_a0 = arg3->broughtCounts[i];
        }
        temp_v1_2 = var_a1 + (0, var_a0);

        for (j = var_a1; j < temp_v1_2; j++) {
            if ((j != arg3->activeSlot) && (arg3->mons[j].runtime.displayHp > 0)) {
                temp_s5 = &arg0->runtime;
                ptr = &arg3->mons[j].runtime;

                if ((arg5 != 0) && (sAiFoeSwitchPredicted == 0)) {
                    var_s3 = BattleAI_ScoreMove(temp_s5, &arg3->mons[j].runtime, arg4);
                } else {
                    var_s3 = 0;
                }
                sp6E = arg4;

                if (temp_s5->modifiedSpeed < ptr->modifiedSpeed) {
                    // clang-format off
                    if (var_s3 < ptr->displayHp) { var_s1 = BattleAI_ScoreAllCandidateMoves(&arg3->mons[j], arg0, &sp6F, 4); } else { var_s1 = 0; }
                    // clang-format on

                    if (var_s1 < temp_s5->displayHp) {
                        var_s3 += BattleAI_ScoreAllCandidateMoves(arg0, &arg3->mons[j], &sp6E, 4);
                    }
                } else {
                    var_s3 += BattleAI_ScoreAllCandidateMoves(arg0, &arg3->mons[j], &sp6E, 4);
                    if (var_s3 < ptr->displayHp) {
                        var_s1 = BattleAI_ScoreAllCandidateMoves(&arg3->mons[j], arg0, &sp6F, 4);
                    } else {
                        var_s1 = 0;
                    }
                }

                if (ptr->pendingStatusCondition & 7) {
                    var_s1 = 0;
                }

                if (ptr->pendingStatusCondition & 0x20) {
                    var_s1 = 0;
                    if ((gMoveData[arg4 - 1].effect != 4) && (gMoveData[arg4 - 1].effect != 0x22)) {
                        var_s3 = ptr->displayHp;
                    }
                }

                var_s1_2 = BattleAI_ScaleSignedRatio(var_s1, temp_s5->displayHp);
                temp_v0_2 = BattleAI_ScaleSignedRatio(var_s3, ptr->displayHp);

                if (temp_v0_2 == 0xFF) {
                    var_s1_2 = 0;
                }

                if ((!(ptr->pendingStatusCondition & 0x20) || (gMoveData[arg4 - 1].effect == 4) ||
                     (gMoveData[arg4 - 1].effect == 0x22)) &&
                    ((sp70 < (var_s1_2 - temp_v0_2)) ||
                     ((sp70 == (var_s1_2 - temp_v0_2)) && (BattleAI_RandomBelowInclusive(1) != 0)))) {
                    sp70 = var_s1_2 - temp_v0_2;
                    *arg1 = var_s1_2;
                    *arg2 = temp_v0_2;
                    sp6D = j;
                }
            }
        }
    }

    return sp6D;
}

s32 BattleAI_ScoreSwitchUrgencyFromThreatMove(BattleAiMonState* arg0, BattleAiMonState* arg1, u8 arg2) {
    u8 sp2F;
    u16 temp_v0;
    BattleMonRuntime* sp20 = &arg0->runtime;
    BattleMonRuntime* sp1C = &arg1->runtime;

    if (BattleAI_FindHeuristicMove(arg0, arg0, 0, &sp2F) != 0) {
        if ((BattleAI_ScoreMove(sp20, sp1C, sp2F) != 0) && (sp1C->modifiedSpeed < sp20->modifiedSpeed)) {
            temp_v0 = BattleAI_ScoreMove(sp1C, sp20, arg2);

            if (sp20->displayHp < temp_v0) {
                return 0x99;
            }

            if (sp20->displayHp < (temp_v0 * 2)) {
                return 0x99;
            }
        }
    }
    return 0;
}

s32 BattleAI_ComputeAttackTargetScore(BattleAiCandidateScores* arg0) {
    s32 idx = arg0->bestMove;
    BattleAiScoredMove* temp_s0 = &arg0->moves[idx];
    s32 temp_v0 = sAiDifficulty->unk_0A * 0x11;
    s32 temp_s1 = sAiDifficulty->unk_0B * 0x14;
    s32 var_a0;
    s32 sp40 = temp_s0->damageRatio * temp_v0;
    s32 sp3C = temp_s0->unk_10 * temp_v0;
    s32 sp38 = temp_s0->unk_04 * temp_s0->unk_24;
    s32 sp34 = BattleAI_ScaleSignedRatio(temp_s0->foeDamage, sAiOwnRuntime->maxHp) * temp_s1;
    s32 sp30 = BattleAI_ScaleSignedRatio(temp_s0->unk_16, sAiOwnRuntime->maxHp) * temp_s1;
    s32 sp2C = BattleAI_ScaleSignedRatio(temp_s0->unk_1A, sAiOwnRuntime->maxHp) * temp_s1;
    s32 temp_v0_2 = BattleAI_ScaleSignedRatio(temp_s0->unk_1E, sAiOwnRuntime->maxHp);
    s32 temp_ft4;

    temp_ft4 = (((((sp40 + sp2C + sp38) * (temp_s0->accuracy / 255.0f)) + sp3C) -
                 (sp34 * (temp_s0->foeBestMoveAccuracy / 255.0f))) -
                sp30) -
               ((temp_v0_2 * temp_s1) * (temp_s0->unk_08 / 255.0f));
    if (temp_ft4 >= 0) {
        var_a0 = temp_ft4;
    } else {
        var_a0 = -temp_ft4;
    }

    return ((var_a0 * (sAiDifficulty->unk_07 - 0x80)) / 500) + (0, temp_ft4);
}

s32 BattleAI_ScoreAttackOption(BattleAiMonState* arg0, BattleAiMonState* arg1, BattleAiTeamState* arg2, u8* arg3,
                               s32* arg4, s32* arg5, s32* arg6, s32* arg7, s32* arg8) {
    s32 sp44 = 0;
    u8 sp43;
    UNUSED s32 pad[2];

    if (arg1->runtime.displayHp > 0) {
        *arg5 = BattleAI_ScoreAllCandidateMovesRatioToCurrentHp(arg0, arg1, &sp43, 4);
        if (sAiFoeSwitchPredicted != 0) {
            *arg6 = 0;
        } else {
            *arg6 = BattleAI_ScoreAllCandidateMovesRatioToMaxHp(arg1, arg0, &sp43, 0xB);
        }

        if (arg0->runtime.modifiedSpeed >= arg1->runtime.modifiedSpeed) {
            if (*arg5 >= 0xFF) {
                *arg6 = 0;
            }
        } else if (*arg6 >= 0xFF) {
            *arg5 = 0;
        }
    }

    *arg3 = BattleAI_SelectBestAttackTargetIndex(arg1, arg7, arg8, arg2, sp43, arg0->runtime.displayHp != 0);
    if (*arg3 == 0xFF) {
        *arg3 = 0;
        *arg4 = 1;
        return 0;
    }

    if ((*arg6 != 0) && (*arg8 == 0) && (*arg7 != 0)) {
        sp44 = 0x34;
    }

    if ((*arg5 == 0) && (*arg7 != 0) && !(arg1->runtime.pendingStatusCondition & 0x27)) {
        sp44 += 0x80;
    }

    if ((*arg5 - *arg6) < ((*arg7 - *arg8) - sAiDifficulty->unk_07)) {
        sp44 += 0x99;
    }

    if (IsByteInArray(*arg3, arg2->revealedSlots, arg2->totalRevealed) == 0) {
        sp44 /= 2;
    }
    return sp44;
}

s32 BattleAI_ScoreAttackOptionDoubles(BattleAiMonState* arg0, BattleAiMonState* arg1, BattleAiTeamState* arg2, u8* arg3,
                                      BattleAiCandidateScores* arg4) {
    u8 i;
    u8 j;
    s32 sp40;
    u8 temp_s4;
    s32 var_s2;
    s32 var_v1_2;
    u8 var_v1;

    sp40 = 0;
    var_s2 = 0x80000002;

    for (i = 0; i < arg2->trainerCount; i++) {
        var_v1 = (i) ? arg2->broughtCounts[0] : 0;
        temp_s4 = arg2->pickedCounts[i] + var_v1;

        for (j = var_v1; j < temp_s4; j++) {
            if ((arg2->mons[j].runtime.displayHp > 0) && (j != arg2->activeSlot)) {
                if ((var_s2 < arg4[j].bestScore) ||
                    ((var_s2 == arg4[j].bestScore) && (BattleAI_RandomBelowInclusive(1) != 0))) {
                    var_s2 = arg4[j].bestScore;
                    *arg3 = j;
                }
            }
        }
    }

    if (arg0->runtime.displayHp > 0) {
        var_v1_2 = BattleAI_ComputeAttackTargetScore(&arg4[arg0->teamSlot]);
    } else {
        var_v1_2 = 0x80000002;
    }

    if (var_v1_2 < var_s2) {
        sp40 = 0x99;
    }
    return sp40;
}

u8 BattleAI_ScoreAttackVsSwitch(BattleAiMonState* arg0, BattleAiMonState* arg1, BattleAiTeamState* arg2,
                                BattleAiTeamState* arg3, u8* arg4, BattleAiCandidateScores* arg5) {
    s32 sp6C;
    UNUSED u8 sp6B;
    UNUSED u8 sp6A;
    u8 sp69;
    UNUSED u8 sp68;
    s32 sp64;
    s32 sp60;
    s32 sp5C;
    s32 sp58;
    BattleMonRuntime* sp40 = &arg0->runtime;
    BattleMonRuntime* sp3C = &arg1->runtime;
    s32 sp4C;

    sp4C = 0;
    sp58 = 0;
    sp5C = 0;
    sp60 = 0;
    sp64 = 0;
    sp6C = 0;

    if ((BattleAI_HasExactlyOneUsableCandidate(arg2) != 0) && (sp40->displayHp > 0)) {
        *arg4 = 0;
        return 0;
    }

    if ((sp40->immobilizedReason & 0x52) || (sp40->volatileStatusFlags & 0x28)) {
        *arg4 = 0;
        return 0;
    }

    if (sAiDifficulty->flags & 0x80) {
        if (sp3C->displayHp == 0) {
            if (sp40->displayHp == 0) {
                *arg4 = BattleAI_SelectBestSwitchCandidateIndex(arg2, arg3);
            } else {
                sp4C = 1;
            }
        } else {
            if ((sAiDifficulty->flags & 0x400000) && (arg5 != NULL)) {
                sp6C = BattleAI_ScoreAttackOptionDoubles(arg0, arg1, arg2, arg4, arg5);
            } else {
                sp6C = BattleAI_ScoreAttackOption(arg0, arg1, arg2, arg4, &sp4C, &sp64, &sp60, &sp5C, &sp58);
            }

            if ((sp40->pendingStatusCondition & 0x20) && (sp58 != 0)) {
                sp6C += BattleAI_ScoreCategorySetLowPP(arg0, arg1) * 0x64;
                sp6C += 0x1A;
            } else {
                if ((BattleAI_ScaleSignedRatio(sp40->displayHp, sp40->maxHp) < sAiDifficulty->unk_08) &&
                    (!(sAiDifficulty->flags & 0x400000) ||
                     ((arg5 != NULL) && (arg5[*arg4].moves[arg5[*arg4].bestMove].unk_1E == 0)))) {
                    if (sAiDifficulty->flags & 0x200) {
                        sp4C = 1;
                    } else if (sAiDifficulty->unk_08 < BattleAI_ScaleSignedRatio(arg2->mons[*arg4].runtime.displayHp,
                                                                                 arg2->mons[*arg4].runtime.maxHp)) {
                        sp6C += 0x64;
                    }
                }

                if ((sp3C->immobilizedReason & 0x20) && (sp40->modifiedSpeed < sp3C->modifiedSpeed)) {
                    sp6C += 0x80;
                } else {
                    if ((sAiDifficulty->flags & 0x400000) && (arg5 != NULL)) {
                        if (arg5[arg0->teamSlot].moves[arg5[arg0->teamSlot].bestMove].damageRatio >= 0xFB) {
                            sp6C -= 0xFF;
                        }
                    } else if (sp64 >= 0xFA) {
                        sp6C -= 0xFF;
                    }

                    if (sp40->immobilizedReason & 1) {
                        sp6C = (sp6C - (((4 - sp40->effectTurnsLeft) / 2) * 0x4D)) - 0x4D;
                    }
                }

                if (sp40->pendingStatusCondition & 7) {
                    sp6C += BattleAI_ClassifyMoveAvailability(arg0, arg1, 0x8A) * 0x34;
                }

                if (sp40->uniqueStatusFlags & 1) {
                    sp6C += sp40->toxicCounter * 0x4D;
                    if (sp40->volatileStatusFlags & 0x80) {
                        sp6C *= 2;
                    }
                }

                sp6C -= sp40->statChanges[0] * 4;
                sp6C += 0x1C;
                sp6C -= sp40->statChanges[1] * 4;
                sp6C += 0x1C;
                sp6C -= sp40->statChanges[2] * 4;
                sp6C += 0x1C;
                sp6C -= sp40->statChanges[3] * 4;
                sp6C += 0x1C;
                sp6C -= sp40->statChanges[4] * 0x1A;
                sp6C += 0xB6;
                sp6C -= sp40->statChanges[5] * 0x1A;
                sp6C += 0xB6;

                if (sp40->uniqueStatusFlags & 4) {
                    sp6C -= 0x34;
                }

                if (sp40->uniqueStatusFlags & 2) {
                    sp6C -= 0x34;
                }

                if (sp40->volatileStatusFlags & 0x40) {
                    sp6C -= 0x4D;
                }

                if (!(sAiDifficulty->flags & 0x400000) && (sp60 < sp58)) {
                    sp6C -= BattleAI_ScoreSwitchUrgencyFromThreatMove(arg0, arg1, sp69);
                }
            }
        }

        sp6C += sAiDifficulty->unk_05;
        sp6C -= 0x7F;
    } else {
        *arg4 = BattleAI_SelectRandomUsableCandidate(arg2);
        sp6C = 0x3F;
    }

    if ((arg2->mons[*arg4].runtime.displayHp == 0) || (*arg4 < 0) || (*arg4 >= arg2->totalPicked)) {
        *arg4 = BattleAI_SelectRandomUsableCandidate(arg2);
    }

    if (!(sAiDifficulty->flags & 0x40)) {
        sp6C = 0;
    }

    if (sp4C != 0) {
        sp6C = 0;
    }

    if ((sp6C >= 0x100) || (sp40->displayHp == 0)) {
        sp6C = 0xFF;
    }

    if (sp6C < 0) {
        sp6C = 0;
    }
    return sp6C;
}

u16 BattleAI_ApplyStatStageModifier(u16* arg0, u16 arg1, u8 arg2) {
    *arg0 = (arg1 * sStatStageMultipliers[arg2 - 1].multiplier) / sStatStageMultipliers[arg2 - 1].divisor;

    if (*arg0 == 0) {
        *arg0 = 1;
    }

    if (*arg0 >= 0x3E8) {
        *arg0 = 0x3E7;
    }
    return *arg0;
}

void BattleAI_SimulateStatBoostGuess(BattleMonRuntime* arg0, BattleMonRuntime* arg1, u8 arg2, u8 arg3) {
    u16 tmp;

    if (gMoveData[arg2 - 1].power != 0) {
        if (gMoveData[arg2 - 1].type < 0xA) {
            if (arg3) {
                tmp = arg1->unmodifiedAttack - BattleAI_RandomBelowInclusive(6);
                tmp += 3;
                arg0->unmodifiedAttack = tmp;
                if (tmp <= 0) {
                    arg0->unmodifiedAttack = 1;
                }

                if (arg0->pendingStatusCondition & 0x10) {
                    arg0->modifiedAttack = arg0->unmodifiedAttack >> 1;
                } else {
                    arg0->modifiedAttack = arg0->unmodifiedAttack;
                }
                BattleAI_ApplyStatStageModifier(&arg0->modifiedAttack, arg0->modifiedAttack, arg0->statChanges[0]);
            } else {
                tmp = arg1->unmodifiedDefense - BattleAI_RandomBelowInclusive(6);
                tmp += 3;
                arg0->unmodifiedDefense = tmp;
                if (tmp <= 0) {
                    arg0->unmodifiedDefense = 1;
                }
                BattleAI_ApplyStatStageModifier(&arg0->modifiedDefense, arg0->unmodifiedDefense, arg0->statChanges[1]);
            }
        } else {
            tmp = arg1->unmodifiedSpecial - BattleAI_RandomBelowInclusive(6);
            tmp += 3;
            arg0->unmodifiedSpecial = tmp;
            if (tmp <= 0) {
                arg0->unmodifiedSpecial = 1;
            }
            BattleAI_ApplyStatStageModifier(&arg0->modifiedSpecial, arg0->unmodifiedSpecial, arg0->statChanges[3]);
        }
    }
}

void BattleAI_BuildAllCandidateMoveScores(BattleAiCandidateScores* arg0) {
    u8 i;
    u8 sp5E;
    u8 j;
    BattleMonRuntime* temp_a0;
    BattleAiMonState* temp_s1;

    if (sAiOwnRuntime->displayHp > 0) {
        BattleAI_ScoreAllCandidateMoves(sAiFoeMon, sAiOwnMon, &sp5E, 0xB);
    }

    for (i = 0; i < sAiOwnTeam->totalPicked; i++) {
        temp_s1 = &sAiOwnTeam->mons[i];
        temp_a0 = &temp_s1->runtime;

        if (temp_a0->displayHp > 0) {
            for (j = 0; j < 4 && temp_a0->moves[j] != 0; j++) {}

            arg0[i].moveCount = j;
            BattleAI_BuildMoveCandidateScores(
                temp_s1, sAiFoeMon, i != sAiOwnMon->teamSlot && sAiOwnRuntime->displayHp > 0, sp5E, j, arg0[i].moves);
        }
    }
}

void BattleAI_RefineAllCandidateMoveScores(BattleAiCandidateScores* arg0) {
    u8 i;
    u8 j;
    u8 sp4D;
    BattleAiCandidateScores* temp_s1;

    sp4D = sAiOwnTeam->activeSlot;

    for (i = 0; i < sAiOwnTeam->totalPicked; i++) {
        sAiOwnTeam->activeSlot = i;

        temp_s1 = &arg0[i];
        temp_s1->bestScore = 0x80000002;

        if (sAiOwnTeam->mons[i].runtime.displayHp > 0) {
            BattleAI_ApplyTypeResistance(sAiOwnTeam, sAiFoeTeam, temp_s1->moveCount, temp_s1->moves, 1);

            for (j = 0; j < temp_s1->moveCount; j++) {
                if (temp_s1->bestScore < temp_s1->moves[j].score) {
                    temp_s1->bestScore = temp_s1->moves[j].score;
                    temp_s1->bestMove = j;
                }
            }
        }
    }

    sAiOwnTeam->activeSlot = sp4D;
}

u8 BattleAI_DecideFinalAction(BattleAiCandidateScores* arg0) {
    UNUSED u8 pad;
    u8 sp3E = 0;
    s32 sp38;
    UNUSED s32 pad2[2];
    u8 sp2F = 0;

    if (sAiOwnRuntime->displayHp > 0) {
        sp2F = BattleAI_SelectBestScoredMove(sAiOwnMon, sAiFoeMon, arg0[sAiOwnMon->teamSlot].moveCount,
                                             arg0[sAiOwnMon->teamSlot].moves);
    }

    if ((BattleAI_HasExactlyOneUsableCandidate(sAiOwnTeam) != 0) && (sAiOwnRuntime->displayHp > 0)) {
        return sp2F;
    }

    sp38 = BattleAI_ScoreAttackVsSwitch(sAiOwnMon, sAiFoeMon, sAiOwnTeam, sAiFoeTeam, &sp3E, arg0);
    sAiDecisions[sAiDecisionIndex].switchChance = sp38;
    sAiDecisions[sAiDecisionIndex].switchTarget = sp3E;

    if ((BattleAI_RandomBelowInclusive(0xFE) < sp38) && (sp3E != sAiOwnTeam->activeSlot)) {
        return sp3E + 4;
    }
    return sp2F;
}

s32 BattleAI_DecideAction(void) {
    BattleAiCandidateScores sp18[6];

    BattleAI_BuildAllCandidateMoveScores(sp18);
    BattleAI_RefineAllCandidateMoveScores(sp18);
    return BattleAI_DecideFinalAction(sp18);
}

s32 BattleAI_ResolveTiedActionChoice(s32 arg0) {
    u8 i;
    u8 sp5E;
    s32 max = 0xFF;
    s32 temp_a0;
    s32 temp_v1;
    s32 sp4C;
    s32 var_a0;
    s32 var_fp;
    s32 var_s0;
    s32 var_s2;
    s32 var_s6;
    s32 var_v0;
    s32 var_v0_2;

    var_v0 = 0xF999999B;
    var_s2 = 0x80000002;
    var_fp = BattleAI_SelectRandomUsableMoveSlot(sAiOwnRuntime);
    BattleAI_SelectRandomUsableCandidate(sAiOwnTeam);

    if (sAiDecisions[0].switchTarget == sAiDecisions[1].switchTarget) {
        var_v0_2 = sAiDecisions[1].switchChance * arg0;
        var_s6 = max - arg0;
        var_a0 = sAiDecisions[0].switchChance * var_s6;
        sp5E = sAiDecisions[0].switchTarget;
    } else {
        var_v0_2 = sAiDecisions[1].switchChance * arg0;
        var_s6 = max - arg0;
        var_a0 = sAiDecisions[0].switchChance * var_s6;
        if (var_v0_2 < var_a0) {
            sp5E = sAiDecisions[0].switchTarget;
        } else {
            sp5E = sAiDecisions[1].switchTarget;
        }
    }

    if (var_v0_2 < var_a0) {
        sp4C = var_a0;
    } else {
        sp4C = var_v0_2;
    }

    for (i = 0; i < sAiDecisions[0].moveCount; i++) {
        temp_v1 = sAiDecisions[1].moveScores[i];
        temp_a0 = sAiDecisions[0].moveScores[i];
        if ((temp_v1 + temp_a0) < var_v0) {
            var_s0 = -0x06666666;
        } else {
            var_s0 = (temp_v1 * ((f32)arg0 / 255.0)) + (temp_a0 * ((f32)var_s6 / 255.0));
        }

#if defined(VERSION_JP)
        if ((var_s2 < var_s0) || ((var_s0 == var_s2) && (BattleAI_RandomBelowInclusive(1) != 0))) {
#else
        if ((sAiOwnRuntime->pp[i] > 0) &&
            ((var_s2 < var_s0) || ((var_s0 == var_s2) && (BattleAI_RandomBelowInclusive(1) != 0)))) {
#endif
            var_s2 = var_s0;
            var_fp = i;
        }
    }

    if ((BattleAI_RandomBelowInclusive(0xFE) < ((sp4C / 255) & 0xFFFF)) || (sAiOwnRuntime->displayHp == 0)) {
        return sp5E + 4;
    }
    return var_fp;
}

s32 BattleAI_MatchesLastMoveCategory(u8 arg0, u8 arg1) {
    UNUSED s32 pad;
    MoveData* sp18;

    if (sLastRandomMove[arg0] == 0) {
        return 0;
    }

    sp18 = &gMoveData[sLastRandomMove[arg0] - 1];

    if (arg1 == sLastRandomMove[arg0]) {
        return 1;
    }

    if ((IsByteInArray(gMoveData[arg1 - 1].effect, D_8438B0D8, 0x1A) != 0) &&
        (IsByteInArray(sp18->effect, D_8438B0D8, 0x1A) != 0)) {
        return 1;
    }
    return 0;
}

s32 BattleAI_IsDiscouragedRepeatCategory(u8 arg0, u8 arg1) {
    if (sLastRandomMove[arg0] == 0) {
        return 0;
    }

    if (IsByteInArray(gMoveData[arg1 - 1].effect, D_8438B0F4, 2) != 0) {
        return 1;
    }
    return 0;
}

s32 BattleAI_IsBannedRandomMove(u8 arg0) {
    if (IsByteInArray(arg0, D_8438B0BC, 5) != 0) {
        return 1;
    }
    return 0;
}

s32 BattleAI_IsRestrictedRandomMove(u8 arg0) {
    if ((IsByteInArray(arg0, D_8438B0C4, 0x11) != 0) && (BattleAI_RandomBelowInclusive(0xF) != 0)) {
        return 1;
    }
    return 0;
}

s32 BattleAI_IsMoveExcludedForSpecies(BattleMonRuntime* arg0, s32 arg1, u8 arg2, u8 arg3) {
    u8 i;

    for (i = 0; i < 4; i++) {
        if (arg3 == gSpeciesData[arg1 - 1].startingMoves[i]) {
            return 0;
        }

        if ((sPlayerTagTeam[arg2]->firstPartner != 0) &&
            (arg3 == gSpeciesData[sPlayerTagTeam[arg2]->firstPartner - 1].startingMoves[i])) {
            return 0;
        }

        if ((sPlayerTagTeam[arg2]->secondPartner != 0) &&
            (arg3 == gSpeciesData[sPlayerTagTeam[arg2]->secondPartner - 1].startingMoves[i])) {
            return 0;
        }
    }

    for (i = 1; i < 0x38; i++) {
        if ((BattleAI_IsTypeMatchupAllowed(arg1, i) != 0) && (arg3 == D_8438AFB4[i - 1])) {
            return 0;
        }
    }

    for (i = 0; sAiLearnsets[arg2].levels[i] != 0 && arg0->level >= sAiLearnsets[arg2].levels[i]; i++) {
        if (arg3 == sAiLearnsets[arg2].moves[i]) {
            return 0;
        }
    }

    return 1;
}

s32 BattleAI_IsMoveIneffective(BattleMonRuntime* arg0, BattleMonRuntime* arg1, u8 arg2) {
    s32 sp24 = 0;
    MoveData* sp1C = &gMoveData[arg2 - 1];

    if (gMoveData[arg2 - 1].power != 0) {
        if (Battle_GetTypeEffectiveness(gMoveData[arg2 - 1].type, arg1) < 1.0) {
            return 1;
        }
    }

    switch (sp1C->effect) {
        case 0x0:
            if ((arg2 == 0x62) && (arg1->immobilizedReason & 0x40)) {
                sp24 = 1;
            }
            break;

        case 0x1:
        case 0x20:
            if ((arg1->volatileStatusFlags & 0x10) || (arg1->pendingStatusCondition != 0)) {
                sp24 = 1;
            }
            break;

        case 0x2:
        case 0x21:
        case 0x42:
        case 0x4D:
            if ((arg1->pendingStatusCondition != 0) || (arg1->types[0] == 3) || (arg1->types[1] == 3) || (arg1->volatileStatusFlags & 0x10)) {
                sp24 = 1;
            }
            break;

        case 0x4:
        case 0x22:
            if (arg1->pendingStatusCondition & 0x20) {
                return 1;
            }
#if defined(VERSION_JP)
            // fallthrough: the Japanese version is missing this break
#else
            break;
#endif

        case 0x43:
            if ((arg1->pendingStatusCondition != 0) || (arg1->volatileStatusFlags & 0x10) ||
                ((sp1C->type == 0x17) && ((arg1->types[0] == 4) || (arg1->types[1] == 4)))) {
                sp24 = 1;
            }
            break;

        case 0x7:
            if (arg1->immobilizedReason & 0x40) {
                sp24 = 1;
            }
            break;

        case 0x8:
            if (!(arg1->pendingStatusCondition & 7)) {
                return 1;
            }
            break;

        case 0x9:
            if (arg1->lastMove == 0) {
                sp24 = 1;
            }
            break;

        case 0x31:
            if ((arg1->immobilizedReason & 0x80) || (arg1->volatileStatusFlags & 0x10)) {
                sp24 = 1;
            }
            break;

        case 0x38:
            if (arg0->displayHp == arg0->maxHp) {
                sp24 = 1;
            }
            break;

        case 0x39:
            if (arg1->id == 0x84) {
                sp24 = 1;
            }
            break;

        case 0x4F:
            if (arg0->displayHp < (arg0->maxHp >> 2)) {
                sp24 = 1;
            }
            break;
    }

    if ((sp1C->power == 0) && (sp24 != 0)) {
        return 1;
    }
    return 0;
}

void BattleAI_SyncTeamStateFromRuntime(void) {
    u8 i;
    u8 j;
    u8 k;
    s32 var_a2;
    s32 temp_v1_5;
    u8 var_v0;
    u8 var_v1;
    BattleMonRuntime* temp_s2;
    BattleMonRuntime* temp_s0;
    BattleAiSideState* var_s3;

    for (i = 0; i < 2; i++) {
        temp_s2 = &sActivePokemon[i]->state.runtime;
        if (sActivePokemon[i]->state.ownerTeamMemberIndex != 0) {
            var_s3 = &gBattleAI_ActivePokemon[i];
            var_v1 = var_s3->broughtCounts[0];
        } else {
            var_s3 = &gBattleAI_ActivePokemon[i];
            var_v1 = 0;
        }

        var_s3->activeSlot = sActivePokemon[i]->state.rosterIndex + var_v1;
        temp_s0 = &var_s3->mons[var_s3->activeSlot].runtime;

        temp_s0->displayHp = temp_s2->displayHp;
        temp_s0->maxHp = temp_s2->maxHp;
        temp_s0->pendingStatusCondition = temp_s2->pendingStatusCondition;
        temp_s0->types[0] = temp_s2->types[0];
        temp_s0->types[1] = temp_s2->types[1];
        temp_s0->immobilizedReason = temp_s2->immobilizedReason;
        temp_s0->volatileStatusFlags = temp_s2->volatileStatusFlags;
        temp_s0->uniqueStatusFlags = temp_s2->uniqueStatusFlags;
        temp_s0->effectTurnsLeft = temp_s2->effectTurnsLeft;
        temp_s0->confusionTurnsLeft = temp_s2->confusionTurnsLeft;
        temp_s0->toxicCounter = temp_s2->toxicCounter;
        temp_s0->disabledMoveState = temp_s2->disabledMoveState;
        temp_s0->effectCounter = temp_s2->effectCounter;
        temp_s0->disabledMove = temp_s2->disabledMove;
        temp_s0->lastMove = temp_s2->lastMove;
        temp_s0->substituteHp = temp_s2->substituteHp;

        _bcopy(temp_s2->moves, temp_s0->moves, 4);
        _bcopy(temp_s2->statChanges, temp_s0->statChanges, 6);

        if ((temp_s2->uniqueStatusFlags & 8) && (temp_s2->usedMove == 0x90)) {
            gBattleAI_ActivePokemon[1 - i].mons[gBattleAI_ActivePokemon[1 - i].activeSlot].knownMoves = 15;

            temp_s0->modifiedAttack = temp_s2->modifiedAttack;
            temp_s0->modifiedDefense = temp_s2->modifiedDefense;
            temp_s0->modifiedSpeed = temp_s2->modifiedSpeed;
            temp_s0->modifiedSpecial = temp_s2->modifiedSpecial;
            temp_s0->unmodifiedAttack = temp_s2->unmodifiedAttack;
            temp_s0->unmodifiedDefense = temp_s2->unmodifiedDefense;
            temp_s0->unmodifiedSpeed = temp_s2->unmodifiedSpeed;
            temp_s0->unmodifiedSpecial = temp_s2->unmodifiedSpecial;
        } else if (sAiDifficulty->flags & 8) {
            temp_s0->modifiedAttack = (temp_s0->pendingStatusCondition & 0x10) ? temp_s0->unmodifiedAttack >> 1 : temp_s0->unmodifiedAttack;

            if (temp_s0->modifiedAttack == 0) {
                temp_s0->modifiedAttack++;
            }

            temp_s0->modifiedSpeed = (temp_s0->pendingStatusCondition & 0x40) ? temp_s0->unmodifiedSpeed >> 2 : temp_s0->unmodifiedSpeed;

            if (temp_s0->modifiedSpeed == 0) {
                temp_s0->modifiedSpeed++;
            }

            BattleAI_ApplyStatStageModifier(&temp_s0->modifiedAttack, temp_s0->modifiedAttack, temp_s0->statChanges[0]);
            BattleAI_ApplyStatStageModifier(&temp_s0->modifiedDefense, temp_s0->unmodifiedDefense, temp_s0->statChanges[1]);
            BattleAI_ApplyStatStageModifier(&temp_s0->modifiedSpeed, temp_s0->modifiedSpeed, temp_s0->statChanges[2]);
            BattleAI_ApplyStatStageModifier(&temp_s0->modifiedSpecial, temp_s0->unmodifiedSpecial, temp_s0->statChanges[3]);
        }

        if (i == gBattleAI_ActivePokemon[0].aiSide) {
            for (j = 0; j < 4; j++) {
                temp_s0->pp[j] = temp_s2->pp[j] & 0x3F;
            }
        }

        for (j = 0; j < gBattleAI_ActivePokemon[i].totalPicked; j++) {
            temp_s0 = &gBattleAI_ActivePokemon[i].mons[j].runtime;
            temp_s0->displayHp = sActivePokemon[i]->teamRoster->pokemonPicked[j].hp;

            if ((temp_s0->displayHp > 0) && (gBattleAI_ActivePokemon[i].activeSlot != j)) {
                BattleAI_ResetTeamState(&gBattleAI_ActivePokemon[i].mons[j]);
                temp_s0->modifiedAttack = temp_s0->unmodifiedAttack;
                temp_s0->modifiedDefense = temp_s0->unmodifiedDefense;
                temp_s0->modifiedSpeed = temp_s0->unmodifiedSpeed;
                temp_s0->modifiedSpecial = temp_s0->unmodifiedSpecial;

                if (sAiDifficulty->flags & 8) {
                    temp_s0->modifiedAttack = (temp_s0->pendingStatusCondition & 0x10) ? temp_s0->unmodifiedAttack >> 2 : temp_s0->unmodifiedAttack;

                    if (temp_s0->modifiedAttack == 0) {
                        temp_s0->modifiedAttack++;
                    }

                    temp_s0->modifiedSpeed = (temp_s0->pendingStatusCondition & 0x40) ? temp_s0->unmodifiedSpeed >> 2 : temp_s0->unmodifiedSpeed;

                    if (temp_s0->modifiedSpeed == 0) {
                        temp_s0->modifiedSpeed++;
                    }
                }
            }
        }
    }

    if (sAiFoeTeam->totalRevealed < sAiFoeTeam->totalPicked) {
        var_a2 = 0;
        for (i = 0; i < sAiFoeTeam->totalRevealed; i++) {
            if (sAiFoeTeam->activeSlot == sAiFoeTeam->revealedSlots[i]) {
                var_a2 = 1;
            }
        }

        if (var_a2 == 0) {
            sAiFoeTeam->revealedSlots[sAiFoeTeam->totalRevealed] = sAiFoeTeam->activeSlot;
            if (sAiFoeTeam->activeSlot < sAiFoeTeam->broughtCounts[0]) {
                sAiFoeTeam->revealedCounts[0]++;
            } else {
                sAiFoeTeam->revealedCounts[1]++;
            }
            sAiFoeTeam->totalRevealed++;
        }
    }

    for (i = 0; i < sAiFoeTeam->trainerCount; i++) {
        if (i) {
            var_v0 = sAiFoeTeam->broughtCounts[0];
        } else {
            var_v0 = 0;
        }

        for (j = 0; j < sAiFoeTeam->pickedCounts[i]; j++) {
            temp_v1_5 = j + var_v0;
            var_a2 = 1;
            sAiFoeTeam->mons[temp_v1_5].runtime.displayHp = sActivePokemon[1 - gBattleAI_ActivePokemon[0].aiSide]
                                                                ->sessionTeams->tagTeamMember[i]
                                                                ->pokemonPicked[j]
                                                                .hp;
            if (sAiFoeTeam->mons[temp_v1_5].runtime.displayHp == 0) {
                var_a2 = 0;
                for (k = 0; k < sAiFoeTeam->totalRevealed; k++) {
                    if (temp_v1_5 == sAiFoeTeam->revealedSlots[k]) {
                        var_a2 = 1;
                    }
                }
            }

            if (var_a2 == 0) {
                sAiFoeTeam->revealedSlots[sAiFoeTeam->totalRevealed] = temp_v1_5;
                if (temp_v1_5 < sAiFoeTeam->broughtCounts[0]) {
                    sAiFoeTeam->revealedCounts[0]++;
                } else {
                    sAiFoeTeam->revealedCounts[1]++;
                }
                sAiFoeTeam->totalRevealed++;
            }
        }
    }
}

/* Choose which brought Pokemon the COM picks and in what order, writing slots to arg4. */
s32 BattleAI_ChooseBattleOrder(TeamRoster* arg0, TeamRoster* arg1, TeamRoster* ai_roster, s32 ai_difficulty, u8* arg4,
                               s32 rule_category, s32 arg6) {
    u8 i;
    u8 j;
    u8 sp40[4];
    u8 sp38[8];

    if (ai_difficulty < 0xFF) {
        BattleAI_LoadConfiguration(ai_difficulty, &sAiConfig);
    }
    bzero(gBattleAI_ActivePokemon, sizeof(gBattleAI_ActivePokemon) + 2); //!bug: Clears two bytes beyond the array.
    gBattleAI_ActivePokemon->aiSide = 1;
    BattleAI_SeedRandomState(0x35);

    for (i = 0; i < 6; i++) {
        arg4[i] = i;
    }

    BattleAI_InitializeOrderCandidates(arg0, arg1, ai_roster, gBattleAI_ActivePokemon, rule_category);

    sAiOwnTeam = &gBattleAI_ActivePokemon[gBattleAI_ActivePokemon->aiSide].trainerCount;
    sAiFoeTeam = &gBattleAI_ActivePokemon[1 - gBattleAI_ActivePokemon->aiSide].trainerCount;
    sAiOwnTeam->difficulty = ai_difficulty;
    sAiOwnTeam->advantage = 1;
    sAiOwnTeam->revealedCounts[0] = sAiOwnTeam->totalRevealed = sAiOwnTeam->totalPicked;

    for (i = 0; i < sAiOwnTeam->totalRevealed; i++) {
        if (!sAiFoeTeam) {}

        sAiOwnTeam->revealedSlots[i] = i;
    }

    if (sAiFoeTeam->totalPicked == sAiFoeTeam->totalBrought) {
        for (i = 0; i < sAiFoeTeam->totalPicked; i++) {
            sAiFoeTeam->revealedSlots[i] = i;
        }
        sAiFoeTeam->totalRevealed = sAiFoeTeam->totalPicked;
        sAiFoeTeam->revealedCounts[0] = sAiFoeTeam->pickedCounts[0];
        sAiFoeTeam->revealedCounts[1] = sAiFoeTeam->pickedCounts[1];
    } else {
        sAiFoeTeam->totalRevealed = 0;
    }

    sAiDifficulty = &sAiConfig.byAdvantage[1];

    BattleAI_InitTeamContext(arg0, arg1, &gBattleAI_ActivePokemon->trainerCount, gBattleAI_ActivePokemon->aiSide);
    BattleAI_InitTeamContext(ai_roster, NULL, &gBattleAI_ActivePokemon[1].trainerCount,
                             1 - gBattleAI_ActivePokemon->aiSide);
    BattleAI_AppendTrainerTeamSpecies(arg0);
    BattleAI_AppendTrainerTeamSpecies(arg1);
    BattleAI_AppendTrainerTeamSpecies(ai_roster);

    if (sAiDifficulty->flags & 0x100) {
        if (sAiDifficulty->flags & 1) {
            if (BattleAI_TryBuildScoredOrder(sAiFoeTeam, sAiOwnTeam, sp38, NULL, rule_category) == 0) {
                return 0;
            }

            if (BattleAI_TryBuildScoredOrder(sAiOwnTeam, sAiFoeTeam, sp40, sp38, rule_category) == 0) {
                return 0;
            }

            if ((BattleAI_RandomBelowInclusive(1) != 0) && (sAiDifficulty->flags & 2)) {
                if (0) {}

                if (BattleAI_TryBuildScoredOrder(sAiFoeTeam, sAiOwnTeam, sp38, sp40, rule_category) == 0) {
                    return 0;
                }

                if (BattleAI_TryBuildScoredOrder(sAiOwnTeam, sAiFoeTeam, sp40, sp38, rule_category) == 0) {
                    return 0;
                }
            }
        } else {
            for (i = 0; i < sAiFoeTeam->totalPicked; i++) {
                sp38[i] = i;
            }

            if (BattleAI_TryBuildScoredOrder(sAiOwnTeam, sAiFoeTeam, sp40, NULL, rule_category) == 0) {
                return 0;
            }
        }
    } else {
        BattleAI_SelectRandomFallbackOrder(sAiOwnTeam, &sp40, rule_category);
    }

    for (i = 0; i < sAiOwnTeam->totalPicked; i++) {
        if ((sp40[i] < 0) || ((sAiOwnTeam->totalBrought - 1) < sp40[i])) {
            for (j = 0; j < 6; j++) {
                arg4[j] = j;
            }
            return 0;
        } else {
            arg4[i] = sp40[i];
            gBattleAI_ActivePokemon[gBattleAI_ActivePokemon->aiSide].revealedSlots[i] = i;
        }
    }

    return 1;
}

/*
 * Note the moves both sides use this turn and correct the foe's estimated Speed by who goes first.
 * arg2: 0 when the COM goes first, 1 when the foe does, 2 when a switch takes the turn (Battle_StartTurn).
 */
void BattleAI_RecordUsedMove(UNUSED s32 arg0, UNUSED s32 arg1, s32 arg2) {
    u8 i;

    sAiOwnMon->lastUsedMove = sActivePokemon[gBattleAI_ActivePokemon->aiSide]->state.runtime.usedMove;
    sAiFoeMon->lastUsedMove = sActivePokemon[1 - gBattleAI_ActivePokemon->aiSide]->state.runtime.usedMove;

    for (i = 0; i < 4; i++) {
        if (sAiFoeMon->lastUsedMove == sAiFoeRuntime->moves[i]) {
            sAiFoeMon->knownMoves |= 1 << i;
            sAiFoeRuntime->pp[i]--;
            if (sAiFoeRuntime->pp[i] < 0) {
                sAiFoeRuntime->pp[i] = 0;
            }
        }
    }

    if (sAiFoeMon->lastUsedMove == 0xA5) {
        for (i = 0; i < 4; i++) {
            sAiFoeRuntime->pp[i] = 0;
        }
    }

    if (((arg2 == 0) || (arg2 == 1)) && !(sAiFoeRuntime->volatileStatusFlags & 0x20)) {
        BattleAI_UpdateRememberedMoveCandidate(sAiFoeMon, sAiOwnTeam->activeSlot);
    } else {
        sAiOwnMon->lastUsedMove = 0;
        sAiFoeMon->lastUsedMove = sAiOwnMon->lastUsedMove;
    }

    for (i = 0; i < 4; i++) {
        if (sAiOwnMon->lastUsedMove == sAiOwnRuntime->moves[i]) {
            sAiOwnMon->knownMoves |= 1 << i;
        }
    }

    if (sAiDifficulty->flags & 0x400) {
        BattleAI_SimulateStatBoostGuess(sAiFoeRuntime,
                                        &sActivePokemon[1 - gBattleAI_ActivePokemon->aiSide]->state.runtime,
                                        sAiFoeMon->lastUsedMove, 1);
        BattleAI_SimulateStatBoostGuess(sAiFoeRuntime,
                                        &sActivePokemon[1 - gBattleAI_ActivePokemon->aiSide]->state.runtime,
                                        sAiOwnMon->lastUsedMove, 0);
    }

    if ((arg2 == 0) && (sAiDifficulty->flags & 8)) {
        if ((sAiOwnRuntime->modifiedSpeed < sAiFoeRuntime->modifiedSpeed) && (sAiOwnMon->lastUsedMove != 0x62) &&
            (sAiFoeMon->lastUsedMove != 0x44)) {
            sAiFoeRuntime->modifiedSpeed = sAiOwnRuntime->modifiedSpeed - 1;
            if (sAiFoeRuntime->pendingStatusCondition & 0x40) {
                sAiFoeRuntime->unmodifiedSpeed = sAiFoeRuntime->modifiedSpeed * 4;
            } else {
                sAiFoeRuntime->unmodifiedSpeed = sAiFoeRuntime->modifiedSpeed;
            }
            sAiFoeRuntime->unmodifiedSpeed =
                (sAiFoeRuntime->unmodifiedSpeed * sStatStageMultipliers[sAiFoeRuntime->statChanges[2] - 1].divisor) /
                sStatStageMultipliers[sAiFoeRuntime->statChanges[2] - 1].multiplier;
        }
    }

    if ((arg2 == 1) && (sAiDifficulty->flags & 8)) {
        if ((sAiFoeRuntime->modifiedSpeed < sAiOwnRuntime->modifiedSpeed) && (sAiFoeMon->lastUsedMove != 0x62) &&
            (sAiOwnMon->lastUsedMove != 0x44)) {
            sAiFoeRuntime->modifiedSpeed = sAiOwnRuntime->modifiedSpeed + 1;
            if (sAiFoeRuntime->pendingStatusCondition & 0x40) {
                sAiFoeRuntime->unmodifiedSpeed = sAiFoeRuntime->modifiedSpeed * 4;
            } else {
                sAiFoeRuntime->unmodifiedSpeed = sAiFoeRuntime->modifiedSpeed;
            }
            sAiFoeRuntime->unmodifiedSpeed =
                (sAiFoeRuntime->unmodifiedSpeed * sStatStageMultipliers[sAiFoeRuntime->statChanges[2] - 1].divisor) /
                sStatStageMultipliers[sAiFoeRuntime->statChanges[2] - 1].multiplier;
        }
    }

    for (i = 0; i < 2; i++) {
        if (sActivePokemon[i]->state.runtime.usedMove == 0x44) {
            gBattleAI_ActivePokemon[i].mons[gBattleAI_ActivePokemon[i].activeSlot].unk_03 = 2;
        }
    }
}

/* Choose the COM's action: a move slot from 0 to 3, or 4 plus the slot of the Pokemon to switch to. */
s32 BattleAI_ChooseAction(UNUSED s32 arg0) {
    s32 sp44;
    u8 var_v1;
    u8 sp42;
    u8 sp41;
    u8 sp40;
    u8 sp3F;
    TeamRoster* temp_v0;
    TeamRoster* temp_v00;
    TeamRoster* sp30;

    if (gBattleAI_ActivePokemon[0].unk_001 == 0) {
        temp_v0 = sActivePokemon[0]->sessionTeams->tagTeamMember[0];
        sp30 = sActivePokemon[1]->sessionTeams->tagTeamMember[0];
        if (sActivePokemon[0]->sessionTeams->tagTeamSize == 2) {
            temp_v00 = sActivePokemon[0]->sessionTeams->tagTeamMember[1];
            BattleAI_InitTeamContext(temp_v0, temp_v00, sAiFoeTeam, 1);
        } else {
            BattleAI_InitTeamContext(temp_v0, NULL, sAiFoeTeam, 1);
        }
        BattleAI_InitTeamContext(sp30, NULL, sAiOwnTeam, 0);
        gBattleAI_ActivePokemon[0].unk_001 = 2;
    }

    if (sAiFoeSwitchPredicted != 0) {
        if (sActivePokemon[0]->state.ownerTeamMemberIndex != 0) {
            var_v1 = gBattleAI_ActivePokemon[0].broughtCounts[0];
        } else {
            var_v1 = 0;
        }

        if (sAiFoeTeam->activeSlot != (sActivePokemon[0]->state.rosterIndex + var_v1)) {
            sAiWrongSwitchPredictions += 1;
            goto label1;
        }
    }
    sAiWrongSwitchPredictions = 0;

label1:
    BattleAI_SyncTeamStateFromRuntime();
    sAiOwnMon = &sAiOwnTeam->mons[sAiOwnTeam->activeSlot];
    sAiFoeMon = &sAiFoeTeam->mons[sAiFoeTeam->activeSlot];
    sAiOwnRuntime = &sAiOwnMon->runtime;
    sAiFoeRuntime = &sAiFoeMon->runtime;
    BattleAI_UpdateTeamAdvantageBias();
    sAiDifficulty = &sAiConfig.byAdvantage[sAiOwnTeam->advantage];
    bzero(sAiDecisions, sizeof(AIDecisionScratch) * 2);
    sAiDecisionIndex = 0;

    if (sAiDifficulty->flags & 0x400000) {
        sp44 = BattleAI_DecideAction();
    } else {
        sAiDecisions[sAiDecisionIndex].switchChance =
            BattleAI_ScoreAttackVsSwitch(sAiOwnMon, sAiFoeMon, sAiOwnTeam, sAiFoeTeam, &sp3F, 0);
        sAiDecisions[sAiDecisionIndex].switchTarget = sp3F;
        if (BattleAI_RandomBelowInclusive(0xFE) < sAiDecisions[sAiDecisionIndex].switchChance) {
            sp44 = sAiDecisions[sAiDecisionIndex].switchTarget + 4;
        } else {
            sp44 = BattleAI_ChooseMoveForCandidate();
        }
    }

    sAiFoeSwitchPredicted = 0;
    if ((sAiFoeRuntime->displayHp != 0) && (sAiDifficulty->flags & 4)) {
        if ((sAiDifficulty->unk_08 + 0x33) <
            BattleAI_ScaleSignedRatio(sAiOwnRuntime->displayHp, sAiOwnRuntime->maxHp)) {
            sp42 = BattleAI_ScoreAttackVsSwitch(sAiFoeMon, sAiOwnMon, sAiFoeTeam, sAiOwnTeam, &sp40, 0) >>
                   sAiWrongSwitchPredictions;
            if (BattleAI_RandomBelowInclusive(0xFE) < sp42) {
                sAiFoeTeam->activeSlot = sp40;
                sAiFoeMon = &sAiFoeTeam->mons[sp40];
                sAiFoeRuntime = &sAiFoeMon->runtime;
                sAiFoeSwitchPredicted = 1;
                sAiDecisionIndex++;
                if (sAiDifficulty->flags & 0x400000) {
                    sp44 = BattleAI_DecideAction();
                } else {
                    // clang-format off
                    sp41 = BattleAI_ScoreAttackVsSwitch(sAiOwnMon, sAiFoeMon, sAiOwnTeam, sAiFoeTeam, &sp3F, 0); sAiDecisions[sAiDecisionIndex].switchChance = sp41;
                    // clang-format on
                    sAiDecisions[sAiDecisionIndex].switchTarget = sp3F;

                    if (BattleAI_RandomBelowInclusive(0xFE) < sp41) {
                        sp44 = sAiDecisions[sAiDecisionIndex].switchTarget + 4;
                    } else {
                        sp44 = BattleAI_ChooseMoveForCandidate();
                    }
                }
            }
        }
    }

    if ((sAiDifficulty->flags & 0x01000000) && (sAiDecisionIndex != 0) &&
        (!(sAiDifficulty->flags & 0x200000) || (sAiOwnMon->unk_04 == 1))) {
        sp44 = BattleAI_ResolveTiedActionChoice(sp42);
    }

    sAiOwnMon->unk_04 = 1;
    if (((sAiOwnRuntime->displayHp == 0) && (sp44 < 4)) || ((sAiOwnTeam->totalPicked + 3) < sp44)) {
        sp44 = BattleAI_SelectRandomUsableCandidate(sAiOwnTeam) + 4;
    }

#if defined(VERSION_JP)
    if ((sp44 >= 0) && ((sp44 >= 4) || (sAiOwnRuntime->moves[sp44] != 0))) {
#else
    if ((sp44 >= 0) && ((sp44 >= 4) || ((sAiOwnRuntime->moves[sp44] != 0) && (sAiOwnRuntime->pp[sp44] != 0)))) {
#endif
        if ((sAiOwnRuntime->displayHp != 0) && (sp44 >= 4)) {
            if (BattleAI_HasExactlyOneUsableCandidate(sAiOwnTeam) != 0) {
                goto block_44;
            }
        }
    } else {
    block_44:
        sp44 = BattleAI_SelectRandomUsableMoveSlot(sAiOwnRuntime);
    }
    return sp44;
}

void BattleAI_InitTrainerRecords(void) {
    u8 i;
    u8 temp_a0;

    for (i = 0; i < 2; i++) {
        sLastRandomMove[i] = 0;
        temp_a0 = sActivePokemon[i]->state.runtime.id;
        sAiLearnsetSpecies[i] = temp_a0;
        Battle_DmaLoadLevelUpLearnset(temp_a0, &sAiLearnsets[i]);
    }
}

s32 BattleAI_ResolveRandomMove(s32 arg0, s32 arg1) {
    BattleMonRuntime* temp_s4 = &sActivePokemon[arg0]->state.runtime;
    BattleMonRuntime* temp_s6 = &sActivePokemon[1 - arg0]->state.runtime;
    s32 var_s2 = 0;
    u8 var_s0;
    u8 var_s3;

    if ((arg1 > 0) && (arg1 < 0xA6)) {
        return arg1;
    }

    if (temp_s4->uniqueStatusFlags & 8) {
        var_s3 = sActivePokemon[arg0]->state.transformedIntoSpecies;
    } else {
        var_s3 = temp_s4->id;
    }

    while (true) {
        if (BattleAI_RandomBelowInclusive(7) != 0) {
            var_s0 = BattleAI_RandomBelowInclusive(0xA3) + 1;
        } else {
            var_s0 = D_8438AFEC[var_s3 - 1];
        }

        var_s2++;
        if (var_s2 >= 0x12D) {
            var_s0 = 0xA5;
            break;
        }

        if (var_s0) {}

        if (!BattleAI_MatchesLastMoveCategory(arg0, var_s0) && !BattleAI_IsDiscouragedRepeatCategory(arg0, var_s0) &&
            !BattleAI_IsBannedRandomMove(var_s0) && !BattleAI_IsRestrictedRandomMove(var_s0) &&
            !BattleAI_IsMoveExcludedForSpecies(temp_s4, var_s3, arg0, var_s0) &&
            !BattleAI_IsMoveIneffective(temp_s4, temp_s6, var_s0)) {
            break;
        }
    }

    sLastRandomMove[arg0] = var_s0;
    return var_s0;
}
