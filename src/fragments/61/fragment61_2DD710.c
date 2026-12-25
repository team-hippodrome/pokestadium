#include "fragments/rental_team_selection/rental_team_selection.h"
#include "src/poke_icon.h"
#include "src/graphics_textures.h"
#include "src/pokemon_stats.h"
#include "src/save_data.h"
#include "src/audio_sfx.h"
#include "src/hal_libc.h"

#if defined(VERSION_JP)
static char* sTeamSizeTexts[] = {
    "１ぴきで", "２ひきで", "３びきで", "４ひきで", "５ひきで", "６ぴきで",
};
#endif

s16 D_842115B0[] = { 0x78, 0xFC, 0x180, 0x78, 0xFC, 0x180 };
s16 D_842115BC[] = {
    4, 4, 4, 0x30, 0x30, 0x30,
};

void Rental_DrawTeamSlotFrame(s16 arg0, s16 arg1, s32 arg2) {
    if (arg2 & 0x80000000) {
        TeamSelection_DrawColoredFrame(arg0, arg1, 0x84, 0x2C, 0x64, 0x64, 0xC8, 0xFF);
    } else {
        TeamSelection_DrawColoredFrame(arg0, arg1, 0x84, 0x2C, 0x3C, 0x3C, 0xA0, 0xFF);
    }
}

void Rental_DrawTeamTrayFrame(RentalTeamTray* arg0, s16 arg1, s16 arg2) {
    s16 i;

    TeamSelection_DrawCornerFrame(arg1, arg2, 0x208, 0x60);
    if (((gSessionContext.ruleCategory == 0) || (gSessionContext.ruleCategory == 8)) && (arg0->startEnabled != 0) &&
        (arg0->pokemonCount > 0) && (arg0->pokemonCount < 6)) {
        TeamSelection_DrawColoredFrame(arg1 + 4, arg2 + 4, 0x74, 0x58, 0, 0, 0, 0xFF);

        gSPDisplayList(gDisplayListHead++, gUiEnvTintTextureDL);

#if defined(VERSION_JP)
        Gfx_DrawTextureRgba16(arg1 + 0x34, arg2 + 0x32, 0x14, 0x14, D_20068E0, 0x14, 0);
#else
        Gfx_DrawTextureRgba16(arg1 + 0x32, arg2 + 0x32, 0x14, 0x14, D_20068E0, 0x14, 0);
#endif

        gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);
    } else {
        TeamSelection_DrawColoredFrame(arg1 + 4, arg2 + 4, 0x74, 0x58, 0x64, 0x64, 0xC8, 0xFF);
    }

    for (i = 0; i < 6; i++) {
        s16 tmp1 = D_842115B0[i] + arg1;
        s16 tmp2 = D_842115BC[i] + arg2;

        Rental_DrawTeamSlotFrame(tmp1, tmp2, arg0->slots[i].raw);
    }
}

void Rental_DrawTeamCursor(RentalTeamTray* arg0) {
    s16 temp_s0 = arg0->x + (arg0->column * 0x84) + 0x78;
    s16 temp_a1 = arg0->y + (arg0->row * 0x2C) + 4;

    if (arg0->state == RENTAL_TRAY_CURSOR_ROW) {
        if (arg0->slideTick > 0) {
            temp_a1 = ((temp_a1 + ((arg0->slideTick * 0x2C) / 4)) - 0x2C);
        } else {
            temp_a1 = (temp_a1 + ((arg0->slideTick * 0x2C) / 4) + 0x2C);
        }
        TeamSelection_DrawAnimatedGoldCorners(temp_s0, temp_a1, 0x84, 0x2C);
    } else if (arg0->state == RENTAL_TRAY_CURSOR_COLUMN) {
        if (arg0->slideTick > 0) {
            temp_s0 = ((temp_s0 + ((arg0->slideTick * 0x84) / 4)) - 0x84);
        } else {
            temp_s0 = (temp_s0 + ((arg0->slideTick * 0x84) / 4) + 0x84);
        }
        TeamSelection_DrawAnimatedGoldCorners(temp_s0, temp_a1, 0x84, 0x2C);
    } else if (arg0->state == RENTAL_TRAY_GRID) {
        TeamSelection_DrawAnimatedGoldCorners(temp_s0, temp_a1, 0x84, 0x2C);
    }
}

void Rental_DrawTeamTray(RentalTeamTray* arg0, s32 arg1) {
#if !defined(VERSION_JP)
    char* temp_v0_10;
    char* temp_v0_4;
    char* temp_v0_5;
    char* temp_v0_6;
    char* temp_v0_7;
    char* temp_v0_8;
#endif
    s32 i;
    s16 sp42;
    s16 sp40;
#if !defined(VERSION_JP)
    char* temp_v0_9;
#endif

    if ((arg0->state != RENTAL_TRAY_NOT_YET_IN) && (arg0->state != RENTAL_TRAY_HIDDEN) && ((arg1 != 0) || (arg0->redrawFrames != 0))) {
        Rental_DrawTeamTrayFrame(arg0, arg0->x, arg0->y);

        gSPDisplayList(gDisplayListHead++, gUiEnvTintTextureDL);

        for (i = 0; i < 6; i++) {
            if (arg0->slots[i].unk_004.species.id != 0) {
                s16 tmp1 = D_842115B0[i] + arg0->x + 2;
                s16 tmp2 = D_842115BC[i] + arg0->y + 2;

                Gfx_DrawTextureRgba16(tmp1, tmp2, 0x28, 0x28, arg0->slots[i].unk_058, 0x28, 0);
            }
        }

        gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);

        Font_BeginTranslucentTextRendering();

#if defined(VERSION_JP)
        if (((gSessionContext.ruleCategory == 0) || (gSessionContext.ruleCategory == 8)) && (arg0->startEnabled != 0) &&
            (arg0->pokemonCount > 0) && (arg0->pokemonCount < 6)) {
            Font_SetActive(8, -3);
            Font_Printf(arg0->x + 27, arg0->y + 8, sTeamSizeTexts[arg0->pokemonCount - 1]);
            if (arg0->registerTeam == 0) {
                Font_Printf(arg0->x + 20, arg0->y + 0x1C, "エントリー");
            } else {
                Font_Printf(arg0->x + 10, arg0->y + 0x1C, "とうろくする");
            }
            Font_SetActive(4, -3);
            Font_Printf(arg0->x + 16, arg0->y + 0x46, "スタートボタン");
        } else {
            Font_SetActive(4, 0);
            if (arg0->registerTeam == 0) {
                Font_Printf(arg0->x + 25, arg0->y + 9, "エントリー");
            } else {
                Font_Printf(arg0->x + 10, arg0->y + 9, "とうろくする");
            }
            Font_Printf(arg0->x + 25, arg0->y + 0x1A, "ポケモン");
            Font_SetActive(8, 0);
            Font_Printf(arg0->x + 12, arg0->y + 0x2F, arg0->trainerName);
            Font_SetActive(4, -4);
            Font_Printf(arg0->x + 12, arg0->y + 0x46, "ID %05d", arg0->trainerId);
        }
#else
        if (((gSessionContext.ruleCategory == 0) || (gSessionContext.ruleCategory == 8)) && (arg0->startEnabled != 0) &&
            (arg0->pokemonCount > 0) && (arg0->pokemonCount < 6)) {
            Font_SetActive(8, 0);
            temp_v0_4 = TeamSelection_GetLabelText(arg0->pokemonCount + 0x2A);
            Font_Printf((arg0->x - (Font_MeasureTextExtent(8, 0, temp_v0_4) / 2)) + 0x3C, arg0->y + 8,
                        temp_v0_4);
            if (arg0->registerTeam == 0) {
                temp_v0_5 = TeamSelection_GetLabelText(0x31);
                Font_Printf((arg0->x - (Font_MeasureTextExtent(8, 0, temp_v0_5) / 2)) + 0x3C,
                            arg0->y + 0x1C, temp_v0_5);
            } else {
                temp_v0_6 = TeamSelection_GetLabelText(0x32);
                Font_Printf((arg0->x - (Font_MeasureTextExtent(8, 0, temp_v0_6) / 2)) + 0x3C,
                            arg0->y + 0x1C, temp_v0_6);
            }
            Font_SetActive(4, 0);
            temp_v0_7 = TeamSelection_GetLabelText(0x33);
            Font_Printf((arg0->x - (Font_MeasureTextExtent(4, 0, temp_v0_7) / 2)) + 0x3C, arg0->y + 0x46,
                        temp_v0_7);
        } else {
            Font_SetActive(4, 0);
            if (arg0->registerTeam == 0) {
                temp_v0_8 = TeamSelection_GetLabelText(0x34);
                Font_Printf((arg0->x - (Font_MeasureTextExtent(4, 0, temp_v0_8) / 2)) + 0x3C, arg0->y + 9,
                            temp_v0_8);
            } else {
                temp_v0_9 = TeamSelection_GetLabelText(0x35);
                Font_Printf((arg0->x - (Font_MeasureTextExtent(4, 0, temp_v0_9) / 2)) + 0x3C, arg0->y + 9,
                            temp_v0_9);
            }
            temp_v0_10 = TeamSelection_GetLabelText(0x36);
            Font_Printf((arg0->x - (Font_MeasureTextExtent(4, 0, temp_v0_10) / 2)) + 0x3C, arg0->y + 0x1A,
                        temp_v0_10);
            Font_SetActive(8, 0);
            Font_Printf((arg0->x - (Font_MeasureTextExtent(8, 0, arg0->trainerName) / 2)) + 0x3C,
                        arg0->y + 0x2F, arg0->trainerName);
            Font_SetActive(4, 0);
            Font_Printf((arg0->x - (Font_MeasureTextExtent(4, 0, "ID  00000") / 2)) + 0x3C,
                        arg0->y + 0x46, "ID  %05d", arg0->trainerId);
        }
#endif
        Font_SetActive(4, 0);

        for (i = 0; i < 6; i++) {
            if (arg0->slots[i].unk_004.species.id != 0) {
                s16 tmp1 = D_842115B0[i] + arg0->x + 0x2C;
                s16 tmp2 = D_842115BC[i] + arg0->y + 5;

                Font_Printf(tmp1, tmp2, arg0->slots[i].unk_004.nickname);
            }
        }

        Font_SetActive(4, LETTER_SPACING(-4));

        for (i = 0; i < 6; i++) {
            if (arg0->slots[i].unk_004.species.id != 0) {
                sp42 = D_842115B0[i] + arg0->x + 0x2C;
                sp40 = D_842115BC[i] + arg0->y + 0x17;
#if defined(VERSION_JP)
                Font_Printf(sp42, sp40, "L%d", arg0->slots[i].unk_004.level);
#else
                Font_Printf(sp42, sp40, "%s %d", TeamSelection_GetInstructionText(0x15),
                            arg0->slots[i].unk_004.level);
#endif
            }
        }

        Font_EndTexturedTextRendering();
        Rental_DrawTeamCursor(arg0);

        if (arg0->redrawFrames > 0) {
            arg0->redrawFrames--;
        }
    }
}

void Rental_ClearTeamSlot(RentalTeamTray* arg0) {
    s16 temp_v0 = arg0->column + (arg0->row * 3);

    if (arg0->slots[temp_v0].unk_004.species.id != 0) {
        arg0->slots[temp_v0].unk_004.species.id = 0;
        arg0->slots[temp_v0].raw = 0;
        arg0->pokemonCount -= 1;
    }
}

void Rental_BeginSlotReplace(RentalTeamTray* arg0) {
    s16 sp1E = arg0->column + (arg0->row * 3);

    if (Rental_CarouselResumeInput(arg0->carousel) != 0) {
        if (arg0->slots[sp1E].unk_004.species.id != 0) {
            arg0->slots[sp1E].unk_004.species.id = 0;
            arg0->slots[sp1E].raw = 0;
            arg0->pokemonCount--;
        }
        arg0->slots[sp1E].raw |= 0x80000000;
        arg0->startEnabled = 1;
        arg0->state = RENTAL_TRAY_PICKING;
    }
}

s32 Rental_SaveTeamToDeck(RentalTeamTray* arg0) {
    s16 i;
    s16 temp_v0;
    s32 var_s0 = 0;
    DeckHandle* temp_s3;

    temp_v0 = Deck_FindFirstFreeTeamSlot();
    if (temp_v0 < REGISTERED_TEAM_SLOTS) {
        temp_s3 = Deck_OpenAndSetName(0x10, 0, temp_v0, arg0->trainerName, arg0->trainerName, arg0->trainerId);

        for (i = 0; i < arg0->pokemonCount; i++) {
            Deck_WriteEntries(&arg0->slots[i].unk_004.species.id, 1, temp_s3);
        }

        Deck_CloseAndFlush(temp_s3);
        Save_FlushDirtyBanks();
        var_s0 = 1;
    }
    return var_s0;
}

s32 Rental_CheckTeamLevelCap(RentalTeamTray* arg0) {
    UNUSED s32 pad;
    s32 temp_v1;
    s16 i;
    s16 sp8[3];

    for (i = 0; i < 3; i++) {
        sp8[i] = 0x3E7;
    }

    for (i = 0; i < arg0->pokemonCount; i++) {
        temp_v1 = arg0->slots[i].unk_004.level;
        if (sp8[2] >= temp_v1) {
            sp8[2] = temp_v1;
        }

        if (sp8[1] >= temp_v1) {
            sp8[2] = sp8[1];
            sp8[1] = temp_v1;
        }

        if (sp8[0] >= temp_v1) {
            sp8[1] = sp8[0];
            sp8[0] = temp_v1;
        }
    }

    switch (gSessionContext.ruleCategory) {
        default:
            temp_v1 = 0;
            break;

        case LEVEL_CAP_CUP:
            temp_v1 = (s16)(sp8[0] + sp8[1] + sp8[2]);
            temp_v1 = temp_v1 >= 0x9C;
            break;

        case 4:
            temp_v1 = (s16)(sp8[0] + sp8[1] + sp8[2]);
            temp_v1 = temp_v1 >= 0x51;
            break;

        case 5:
            temp_v1 = (s16)(sp8[0] + sp8[1] + sp8[2]);
            temp_v1 = temp_v1 >= 0x33;
            break;
    }
    return temp_v1;
}

void Rental_TeamTrayHide(RentalTeamTray* arg0) {
    arg0->x = arg0->homeX + 0x280;
    arg0->y = arg0->homeY;
}

void Rental_TeamTrayShow(RentalTeamTray* arg0) {
    arg0->x = arg0->homeX;
    arg0->y = arg0->homeY;
}

void Rental_OpenSlotAssignmentDialog(RentalTeamTray* a0) {
    RentalTeamTray* arg0 = a0;
    s16 temp_v0;
    s16 temp_v1;
    s16 tmp;

    TeamSelection_RulePrompt_BeginClose(1);
    if (TeamSelection_RulePrompt_TryFinish(1) >= 0) {
        tmp = a0->column + a0->row * 3;

        temp_v0 = a0->homeX + (a0->column * 0x84) + 0x74;
        temp_v1 = a0->homeY + (a0->row * 0x2C);

        arg0->slots[tmp].raw |= 0x80000000;
        TeamSelection_Preview_StartFull(a0->preview, a0->controllerIndex, 0x30, 0xEC, temp_v0, temp_v1, &a0->slots[tmp],
                                        2);
        a0->state = RENTAL_TRAY_SLOT_CARD;
    }
    a0->x = a0->homeX;
    a0->y = a0->homeY;
    a0->redrawFrames = 2;
}

void Rental_ResolveSlotPick(RentalTeamTray* arg0) {
    s16 sp26 = arg0->column + (arg0->row * 3);
    s32 temp_v0 = TeamSelection_Preview_GetSelectionState(arg0->preview);

    if (temp_v0 == 1) {
        Rental_CarouselResumeInput(arg0->carousel);
        arg0->startEnabled = 0;
        arg0->state = RENTAL_TRAY_PICKING;
    } else if (temp_v0 == 2) {
        arg0->slots[sp26].raw &= ~0x80000000;
        TeamSelection_RulePrompt_Open(1, NULL);
        arg0->stateTimer = 0;
        arg0->state = RENTAL_TRAY_GRID;
    }
    arg0->x = arg0->homeX;
    arg0->y = arg0->homeY;
}

void Rental_TeamTraySlideIn(RentalTeamTray* arg0) {
    arg0->stateTimer++;
    if (arg0->stateTimer <= 0) {
        arg0->x = arg0->homeX + 0x280;
        arg0->redrawFrames = 2;
    } else if (arg0->stateTimer == 0xA) {
        arg0->stateTimer = 0;
        arg0->x = arg0->homeX;
        if (arg0->pokemonCount == arg0->targetCount) {
            arg0->redrawFrames = 2;
            arg0->state = RENTAL_TRAY_CONFIRM;
        } else {
            // clang-format off
            *(s8*)&arg0->state = RENTAL_TRAY_OPEN_SLOT; arg0->redrawFrames = 2;
            // clang-format on
        }
    } else {
        arg0->x = (arg0->homeX - (arg0->stateTimer << 6)) + 0x280;
        arg0->redrawFrames = 2;
    }
    arg0->y = arg0->homeY;
}

void Rental_TeamTraySlideOut(RentalTeamTray* arg0) {
    arg0->stateTimer++;
    if (arg0->stateTimer == 0xA) {
        arg0->state = RENTAL_TRAY_HIDDEN;
        arg0->stateTimer = 0;
        arg0->x = arg0->homeX + 0x280;
    } else {
        arg0->x = arg0->homeX - (arg0->stateTimer << 6);
    }
    arg0->y = arg0->homeY;
    arg0->redrawFrames = 2;
}

void Rental_BeginSlotReplacement(RentalTeamTray* arg0) {
    Rental_BeginSlotReplace(arg0);
    arg0->x = arg0->homeX;
    arg0->y = arg0->homeY;
    arg0->redrawFrames = 2;
}

void Rental_TeamCursorLeft(RentalTeamTray* arg0) {
    if (arg0->column > 0) {
        arg0->column--;
        arg0->slideTick = -1;
        arg0->slideLength = -4;
        arg0->state = RENTAL_TRAY_CURSOR_COLUMN;
        Audio_PlaySoundEffectById(SFX_MENU_SCROLL);
    }
}

void Rental_TeamCursorRight(RentalTeamTray* arg0) {
    if (arg0->column < 2) {
        arg0->column++;
        arg0->slideTick = 1;
        arg0->slideLength = 4;
        arg0->state = RENTAL_TRAY_CURSOR_COLUMN;
        Audio_PlaySoundEffectById(SFX_MENU_SCROLL);
    }
}

void Rental_TeamCursorUp(RentalTeamTray* arg0) {
    if (arg0->row > 0) {
        arg0->row--;
        arg0->slideTick = -1;
        arg0->slideLength = -4;
        arg0->state = RENTAL_TRAY_CURSOR_ROW;
        Audio_PlaySoundEffectById(SFX_MENU_SCROLL);
    }
}

void Rental_TeamCursorDown(RentalTeamTray* arg0) {
    if (arg0->row <= 0) {
        arg0->row++;
        arg0->slideTick = 1;
        arg0->slideLength = 4;
        arg0->state = RENTAL_TRAY_CURSOR_ROW;
        Audio_PlaySoundEffectById(SFX_MENU_SCROLL);
    }
}

void Rental_TeamGridHandleInput(RentalTeamTray* arg0) {
    Controller* cont = &gControllers[arg0->controllerIndex];

    if (arg0->stateTimer < 8) {
        arg0->stateTimer++;
    } else if (BTN_IS_PRESSED(cont, BTN_A)) {
        s32 temp_v0 = arg0->column + (arg0->row * 3);

        if (arg0->slots[temp_v0].unk_004.species.id != 0) {
            Audio_PlaySoundEffectById(SFX_MENU_CONFIRM);
            arg0->state = RENTAL_TRAY_OPEN_SLOT_CARD;
        }
    } else if (BTN_IS_PRESSED(cont, BTN_B)) {
        Audio_PlaySoundEffectById(SFX_MENU_BACK);
        arg0->state = RENTAL_TRAY_CLOSE_PROMPT;
    } else if (BTN_IS_PRESSED(cont, BTN_DUP)) {
        Rental_TeamCursorUp(arg0);
    } else if (BTN_IS_PRESSED(cont, BTN_DDOWN)) {
        Rental_TeamCursorDown(arg0);
    } else if (BTN_IS_PRESSED(cont, BTN_DRIGHT)) {
        Rental_TeamCursorRight(arg0);
    } else if (BTN_IS_PRESSED(cont, BTN_DLEFT)) {
        Rental_TeamCursorLeft(arg0);
    }

    arg0->x = arg0->homeX;
    arg0->y = arg0->homeY;
    arg0->redrawFrames = 2;
}

void Rental_ConfirmTeam(RentalTeamTray* arg0) {
    TeamSelection_RulePrompt_BeginClose(1);
    if (TeamSelection_RulePrompt_TryFinish(1) >= 0) {
        if (Rental_CheckTeamLevelCap(arg0) != 0) {
            arg0->state = RENTAL_TRAY_LEVEL_CAP;
        } else if (arg0->registerTeam == 0) {
            arg0->state = RENTAL_TRAY_CONFIRM;
        } else {
            arg0->state = RENTAL_TRAY_CONFIRM_REGISTER;
        }
    }
    arg0->redrawFrames = 2;
}

void Rental_HandleTeamConfirmation(RentalTeamTray* arg0) {
    Controller* cont = &gControllers[arg0->controllerIndex];
    s16 i;

    TeamSelection_RulePrompt_Open(0, cont);

    switch (TeamSelection_RulePrompt_TryFinish(0)) {
        case 0:
            i = arg0->pokemonCount;
            if (i == 6) {
                i--;
            }
            arg0->column = i % 3;
            arg0->row = i / 3;
            arg0->targetCount = 6;
            arg0->state = RENTAL_TRAY_OPEN_SLOT;
            break;

        case 1:
            Rental_CarouselAcknowledgeAssign(arg0->carousel);
            arg0->stateTimer = 0;
            arg0->state = RENTAL_TRAY_SLIDE_OUT;
            break;

        case 2:
            if (Rental_SaveTeamToDeck(arg0) != 0) {
                arg0->state = RENTAL_TRAY_SAVED;
            } else {
                arg0->state = RENTAL_TRAY_SAVE_FAILED;
            }
            break;

        case 3:
            TeamSelection_RulePrompt_Open(1, NULL);
            arg0->column = 0;
            arg0->row = 0;
            arg0->stateTimer = 0;
            arg0->state = RENTAL_TRAY_GRID;
            break;

        case 4:
            for (i = 0; i < 6; i++) {
                arg0->slots[i].raw = 0;
                arg0->slots[i].unk_004.species.id = 0;
            }

            Rental_CarouselRequestRedraw(arg0->carousel);

            arg0->pokemonCount = 0;
            arg0->column = 0;
            arg0->row = 0;
            arg0->targetCount = 6;
            arg0->state = RENTAL_TRAY_OPEN_SLOT;
            break;
    }
    arg0->x = arg0->homeX;
    arg0->y = arg0->homeY;
}

void Rental_HandleRegisteredTeamConfirmation(RentalTeamTray* arg0) {
    Controller* cont = &gControllers[arg0->controllerIndex];
    s16 i;

    TeamSelection_RulePrompt_Open(0xA, cont);
    switch (TeamSelection_RulePrompt_TryFinish(0xA)) {
        case 0:
            i = arg0->pokemonCount;
            if (i == 6) {
                i--;
            }
            arg0->column = i % 3;
            arg0->row = i / 3;
            arg0->targetCount = 6;
            arg0->state = RENTAL_TRAY_OPEN_SLOT;
            break;

        case 1:
            Rental_CarouselAcknowledgeAssign(arg0->carousel);
            RegistrationManager_Initialize(arg0->unk_4D48, arg0->trainerId, arg0->trainerName, arg0->slots);
            arg0->state = RENTAL_TRAY_PICKING;
            break;

        case 2:
            TeamSelection_RulePrompt_Open(1, NULL);
            arg0->column = 0;
            arg0->row = 0;
            arg0->stateTimer = 0;
            arg0->state = RENTAL_TRAY_GRID;
            break;

        case 3:
            for (i = 0; i < 6; i++) {
                arg0->slots[i].raw = 0;
                arg0->slots[i].unk_004.species.id = 0;
            }

            Rental_CarouselRequestRedraw(arg0->carousel);

            arg0->pokemonCount = 0;
            arg0->column = 0;
            arg0->row = 0;
            arg0->targetCount = 6;
            arg0->state = RENTAL_TRAY_OPEN_SLOT;
            break;
    }

    arg0->x = arg0->homeX;
    arg0->y = arg0->homeY;
}

void Rental_HandleLevelCapWarning(RentalTeamTray* arg0) {
    UNUSED s16 pad;
    s16 sp1C = 0xD;
    s32 temp_v0_2;
    Controller* cont = &gControllers[arg0->controllerIndex];

    switch (gSessionContext.ruleCategory) {
        case LEVEL_CAP_CUP:
            break;

        case 4:
            sp1C = 0xE;
            break;

        case 5:
            sp1C = 0xF;
            break;
    }

    TeamSelection_RulePrompt_Open(sp1C, cont);

    temp_v0_2 = TeamSelection_RulePrompt_TryFinish(sp1C);
    if (temp_v0_2 != -1) {
        if (temp_v0_2 == 0) {
            arg0->column = 2;
            arg0->row = 1;
            arg0->targetCount = 6;
            arg0->state = RENTAL_TRAY_OPEN_SLOT;
        } else {
            TeamSelection_RulePrompt_Open(1, NULL);
            arg0->column = 0;
            arg0->row = 0;
            arg0->stateTimer = 0;
            arg0->state = RENTAL_TRAY_GRID;
        }
    }

    arg0->x = arg0->homeX;
    arg0->y = arg0->homeY;
}

void Rental_HandleTeamSaveResult(RentalTeamTray* arg0) {
    Controller* cont = &gControllers[arg0->controllerIndex];

    TeamSelection_RulePrompt_Open(2, cont);
    if (TeamSelection_RulePrompt_TryFinish(2) >= 0) {
        Rental_CarouselAcknowledgeAssign(arg0->carousel);
        arg0->stateTimer = 0;
        arg0->state = RENTAL_TRAY_SLIDE_OUT;
    }
}

void Rental_HandleTeamCancel(RentalTeamTray* arg0) {
    Controller* cont = &gControllers[arg0->controllerIndex];

    TeamSelection_RulePrompt_Open(3, cont);
    if (TeamSelection_RulePrompt_TryFinish(3) >= 0) {
        arg0->state = RENTAL_TRAY_CONFIRM;
    }
}

void Rental_TeamTraySlideTick(RentalTeamTray* arg0) {
    if (arg0->slideLength > 0) {
        arg0->slideTick++;
        if (arg0->slideTick >= arg0->slideLength) {
            arg0->state = RENTAL_TRAY_GRID;
        }
    } else {
        arg0->slideTick--;
        if (arg0->slideLength >= arg0->slideTick) {
            arg0->state = RENTAL_TRAY_GRID;
        }
    }
    arg0->x = arg0->homeX;
    arg0->y = arg0->homeY;
    arg0->redrawFrames = 2;
}

s32 Rental_TeamSlotsUpdate(RentalTeamTray* arg0) {
    s32 sp1C = 0;

    switch (arg0->state) {
        case RENTAL_TRAY_HIDDEN:
            Rental_TeamTrayHide(arg0);
            break;

        case RENTAL_TRAY_NOT_YET_IN:
            Rental_TeamTrayHide(arg0);
            break;

        case RENTAL_TRAY_PICKING:
            Rental_TeamTrayShow(arg0);
            break;

        case RENTAL_TRAY_OPEN_SLOT:
            Rental_BeginSlotReplacement(arg0);
            break;

        case RENTAL_TRAY_SLIDE_IN:
            Rental_TeamTraySlideIn(arg0);
            sp1C = 1;
            break;

        case RENTAL_TRAY_SLIDE_OUT:
            Rental_TeamTraySlideOut(arg0);
            sp1C = 1;
            break;

        case RENTAL_TRAY_SLOT_CARD:
            Rental_ResolveSlotPick(arg0);
            break;

        case RENTAL_TRAY_CONFIRM:
            Rental_HandleTeamConfirmation(arg0);
            break;

        case RENTAL_TRAY_GRID:
            Rental_TeamGridHandleInput(arg0);
            break;

        case RENTAL_TRAY_SAVED:
            Rental_HandleTeamSaveResult(arg0);
            break;

        case RENTAL_TRAY_SAVE_FAILED:
            Rental_HandleTeamCancel(arg0);
            break;

        case RENTAL_TRAY_OPEN_SLOT_CARD:
            Rental_OpenSlotAssignmentDialog(arg0);
            break;

        case RENTAL_TRAY_CURSOR_COLUMN:
            Rental_TeamTraySlideTick(arg0);
            break;

        case RENTAL_TRAY_CURSOR_ROW:
            Rental_TeamTraySlideTick(arg0);
            break;

        case RENTAL_TRAY_CONFIRM_REGISTER:
            Rental_HandleRegisteredTeamConfirmation(arg0);
            break;

        case RENTAL_TRAY_LEVEL_CAP:
            Rental_HandleLevelCapWarning(arg0);
            break;

        case RENTAL_TRAY_CLOSE_PROMPT:
            Rental_ConfirmTeam(arg0);
            break;
    }
    return sp1C;
}

s32 Rental_InitTeamTray(RentalTeamTray* arg0, RentalCarouselState* arg1, unk_D_8423D3A8* arg2, unk_D_84229EB0* arg3,
                        s16 arg4, u16 arg5, char* arg6, s16 arg7, s16 arg8, s16 arg9) {
    s32 i;

    arg0->registerTeam = arg4;
    arg0->state = RENTAL_TRAY_NOT_YET_IN;
    arg0->controllerIndex = arg9;
    arg0->startEnabled = 0;
    arg0->pokemonCount = 0;
    arg0->targetCount = 6;
    arg0->stateTimer = 0;
    arg0->column = 0;
    arg0->row = 0;
    arg0->homeX = arg7;
    arg0->homeY = arg8;
    arg0->x = arg7 + 0x280;
    arg0->y = arg8;
    arg0->trainerId = arg5;

    arg0->carousel = arg1;
    arg0->preview = arg2;
    arg0->unk_4D48 = arg3;

    for (i = 0; i < 6; i++) {
        arg0->slots[i].raw = 0;
        arg0->slots[i].unk_004.species.id = 0;
    }

    HAL_Strcpy(arg0->trainerName, arg6);
    return 1;
}

s32 Rental_TeamTrayOpen(RentalTeamTray* arg0, s16 arg1) {
    if (arg0->state != RENTAL_TRAY_NOT_YET_IN) {
        return 0;
    }
    arg0->state = RENTAL_TRAY_SLIDE_IN;
    arg0->stateTimer = -arg1;
    return 1;
}

s32 Rental_TeamTrayResume(RentalTeamTray* arg0) {
    if (arg0->state != RENTAL_TRAY_PICKING) {
        return 0;
    }
    arg0->state = RENTAL_TRAY_SLIDE_OUT;
    arg0->stateTimer = 0;
    return 1;
}

s32 Rental_ResetTeamSlots(RentalTeamTray* arg0) {
    s16 i;

    if (arg0->state != RENTAL_TRAY_PICKING) {
        return 0;
    }

    for (i = 0; i < 6; i++) {
        arg0->slots[i].raw = 0;
        arg0->slots[i].unk_004.species.id = 0;
    }

    Rental_CarouselRequestRedraw(arg0->carousel);
    arg0->pokemonCount = 0;
    arg0->targetCount = 6;
    arg0->column = 0;
    arg0->row = 0;
    arg0->state = RENTAL_TRAY_OPEN_SLOT;
    return 1;
}

s32 Rental_RemoveHighlightedSlot(RentalTeamTray* arg0) {
    s32 temp_v0;
    s32 temp_v1;

    temp_v1 = arg0->column + (arg0->row * 3);

    if (arg0->state == RENTAL_TRAY_PICKING) {
        if (arg0->pokemonCount == 0) {
            arg0->state = RENTAL_TRAY_SLIDE_OUT;
            arg0->stateTimer = 0;
            return -1;
        }

        arg0->slots[temp_v1].raw &= 0x7FFFFFFF;

        if (arg0->slots[temp_v1].raw == 0) {
            temp_v0 = temp_v1 - 1;
            arg0->column = temp_v0 % 3;
            arg0->row = temp_v0 / 3;
            Rental_ClearTeamSlot(arg0);
            arg0->state = RENTAL_TRAY_OPEN_SLOT;
        } else {
            TeamSelection_RulePrompt_Open(1, NULL);
            arg0->stateTimer = 0;
            arg0->state = RENTAL_TRAY_GRID;
        }
        return 1;
    }

    return 0;
}

s32 Rental_AssignMonToSlot(RentalTeamTray* arg0, unk_D_838067F0_0168_0000* arg1) {
    s32 var_v0 = arg0->column + (arg0->row * 3);

    if (arg0->state != RENTAL_TRAY_PICKING) {
        return 0;
    }

    if (arg0->slots[var_v0].unk_004.species.id == 0) {
        arg0->pokemonCount += 1;
    }

    arg0->slots[var_v0] = *arg1;

    if (arg0->pokemonCount == arg0->targetCount) {
        arg0->redrawFrames = 2;
        arg0->startEnabled = 0;
        if (Rental_CheckTeamLevelCap(arg0) != 0) {
            arg0->state = RENTAL_TRAY_LEVEL_CAP;
        } else if (arg0->registerTeam == 0) {
            arg0->state = RENTAL_TRAY_CONFIRM;
        } else {
            arg0->state = RENTAL_TRAY_CONFIRM_REGISTER;
        }
    } else {
        do {
            var_v0 = (var_v0 + 1) % 6;
        } while (arg0->slots[var_v0].unk_004.species.id != 0);
        arg0->column = var_v0 % 3;
        arg0->row = var_v0 / 3;
        arg0->state = RENTAL_TRAY_OPEN_SLOT;
    }
    return 1;
}

s32 Rental_ClearCurrentSlotSelection(RentalTeamTray* arg0) {
    s32 idx = (arg0->column + (arg0->row * 3));

    if (arg0->state != RENTAL_TRAY_PICKING) {
        return 0;
    }

    if (arg0->pokemonCount == 0) {
        return 0;
    }

    if (arg0->startEnabled == 0) {
        return 0;
    }

    if ((gSessionContext.ruleCategory != 0) && (gSessionContext.mode != 8)) {
        return 0;
    }

    arg0->redrawFrames = 2;
    arg0->startEnabled = 0;
    arg0->targetCount = arg0->pokemonCount;
    arg0->slots[idx].raw = 0;

    if (arg0->registerTeam == 0) {
        arg0->state = RENTAL_TRAY_CONFIRM;
    } else {
        arg0->state = RENTAL_TRAY_CONFIRM_REGISTER;
    }
    return 1;
}

s32 Rental_CanAddMonToTeam(RentalTeamTray* arg0, unk_D_838067F0_0168_0000* arg1) {
    s32 i;
    u8 temp_a2;
    unk_D_838067F0_0168_0000* ptr;

    ptr = &arg0->slots[0];
    temp_a2 = arg1->unk_004.species.id;

    if (arg1->unk_004.species.id == 0) {
        return 0;
    }

    for (i = 0; i < 6; i++, ptr++) {
        if ((ptr->unk_004.species.id != 0) && !(ptr->raw & 0x80000000)) {
            if (gSessionContext.ruleCategory == 0) {
                if (ptr->raw == arg1->raw) {
                    return 0;
                }
            } else if (ptr->unk_004.species.id == temp_a2) {
                return 0;
            }
        }
    }

    return 1;
}

s32 Rental_TeamContainsMon(RentalTeamTray* arg0, unk_D_838067F0_0168_0000* arg1) {
    s32 i;
    unk_D_838067F0_0168_0000* ptr;

    if (arg1->unk_004.species.id == 0) {
        return 0;
    }

    ptr = &arg0->slots[0];
    for (i = 0; i < 6; i++, ptr++) {
        if ((ptr->unk_004.species.id != 0) && !(ptr->raw & 0x80000000) && (ptr->raw == arg1->raw)) {
            return 1;
        }
    }

    return 0;
}

s32 Rental_TeamTrayIsIdle(RentalTeamTray* arg0) {
    return arg0->state == RENTAL_TRAY_HIDDEN;
}

void Rental_CopyRosterToTeam(RentalTeamTray* arg0, BattleMon* arg1, s16 arg2) {
    s32 i;

    arg0->pokemonCount = arg2;
    arg0->targetCount = arg2;

    for (i = 0; i < arg2; i++) {
        PokeIcon_LoadModelTextureForMon(arg0->slots[i].unk_058, 0, &arg1[i]);

        arg0->slots[i].unk_004 = arg1[i];

        arg0->slots[i].unk_000 = (arg1[i].rentalInfo & 0x70) >> 4;
        arg0->slots[i].unk_001 = arg1[i].rentalInfo & 0xF;
        arg0->slots[i].unk_002 = arg1[i].rentalSlot;
        arg0->slots[i].unk_003 = arg1[i].species.id;
    }
}
