#include "fragments/rental_team_selection/rental_team_selection.h"
#include "src/poke_icon.h"
#include "src/graphics_textures.h"
#include "src/ui_graphics.h"
#include "src/pokemon_stats.h"
#include "src/text_system.h"
#include "src/audio_sfx.h"
#include "src/gfx_rect.h"

// One tab per carousel source: the party, each GB box, then the rental Pokémon.
#if defined(VERSION_JP)
#define BOX_TABS_X_OFFSET 40
#define BOX_TAB_START 16
#define BOX_TAB_WIDTH 48
#else
#define BOX_TABS_X_OFFSET 44
#define BOX_TAB_START 8
#define BOX_TAB_WIDTH 36
#endif
#define BOX_TAB_X(i) (BOX_TAB_START + ((i) * BOX_TAB_WIDTH))
#define BOX_TAB_CURSOR_WIDTH (BOX_TAB_WIDTH + 8)

void Rental_DrawBoxTabFrame(s16 arg0, s16 arg1, s16 arg2) {
    gSPDisplayList(gDisplayListHead++, gUiEnvTintTextureDL);
    gDPSetEnvColor(gDisplayListHead++, 0, 0, 0, 255);

    Gfx_DrawTextureI4(arg0, arg1, 0x10, 0x1C, D_20007C0, 0x10, 0);
    Gfx_DrawTextureI4((arg0 + arg2) - 0x10, arg1, 0x10, 0x1C, D_20008A0, 0x10, 0);
    Gfx_DrawTexturedRectClipped(arg0 + 0x10, arg1, arg2 - 0x20, 0x1C, 0, 0, 0, 0x400, 0);

    gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);
}

void Rental_DrawBoxTab(s16 arg0, s16 arg1, u8* arg2, s16 arg3) {
    if (arg3 == 0) {
        gDPSetEnvColor(gDisplayListHead++, 255, 255, 255, 150);
    } else {
        gDPSetEnvColor(gDisplayListHead++, 255, 255, 255, 255);
    }
    Gfx_DrawTextureRgba16(arg0, arg1, BOX_TAB_WIDTH, 0x14, arg2, BOX_TAB_WIDTH, 0);
}

void Rental_DrawBoxTabs(RentalCarouselState* arg0) {
    s16 temp_s0 = arg0->x - BOX_TABS_X_OFFSET;
    s16 sp3C = arg0->y - 0x20;

    Rental_DrawBoxTabFrame(temp_s0, sp3C, (BOX_TAB_START * 2) + (RENTAL_SOURCE_COUNT * BOX_TAB_WIDTH));

    gSPDisplayList(gDisplayListHead++, gUiEnvTintTextureDL);

    Rental_DrawBoxTab(temp_s0 + BOX_TAB_X(0), sp3C + 4, D_2001A20, arg0->sourceEntries[0].unk_00);
    Rental_DrawBoxTab(temp_s0 + BOX_TAB_X(1), sp3C + 4, D_2002560, arg0->sourceEntries[1].unk_00);
    Rental_DrawBoxTab(temp_s0 + BOX_TAB_X(2), sp3C + 4, D_2002B00, arg0->sourceEntries[2].unk_00);
    Rental_DrawBoxTab(temp_s0 + BOX_TAB_X(3), sp3C + 4, D_20030A0, arg0->sourceEntries[3].unk_00);
    Rental_DrawBoxTab(temp_s0 + BOX_TAB_X(4), sp3C + 4, D_2003640, arg0->sourceEntries[4].unk_00);
    Rental_DrawBoxTab(temp_s0 + BOX_TAB_X(5), sp3C + 4, D_2003BE0, arg0->sourceEntries[5].unk_00);
    Rental_DrawBoxTab(temp_s0 + BOX_TAB_X(6), sp3C + 4, D_2004180, arg0->sourceEntries[6].unk_00);
    Rental_DrawBoxTab(temp_s0 + BOX_TAB_X(7), sp3C + 4, D_2004720, arg0->sourceEntries[7].unk_00);
    Rental_DrawBoxTab(temp_s0 + BOX_TAB_X(8), sp3C + 4, D_2004CC0, arg0->sourceEntries[8].unk_00);
#if !defined(VERSION_JP)
    Rental_DrawBoxTab(temp_s0 + BOX_TAB_X(9), sp3C + 4, D_2005260, arg0->sourceEntries[9].unk_00);
    Rental_DrawBoxTab(temp_s0 + BOX_TAB_X(10), sp3C + 4, D_2005800, arg0->sourceEntries[10].unk_00);
    Rental_DrawBoxTab(temp_s0 + BOX_TAB_X(11), sp3C + 4, D_2005DA0, arg0->sourceEntries[11].unk_00);
    Rental_DrawBoxTab(temp_s0 + BOX_TAB_X(12), sp3C + 4, D_2006340, arg0->sourceEntries[12].unk_00);
#endif
    Rental_DrawBoxTab(temp_s0 + BOX_TAB_X(RENTAL_SOURCE_RENTALS), sp3C + 4, D_2001FC0, 0x97);

    if (arg0->state != RENTAL_CAROUSEL_BOX_SLIDE) {
        Gfx_DrawTextureRgba16(temp_s0 + (arg0->source * BOX_TAB_WIDTH) + (BOX_TAB_START - 4), sp3C,
                              BOX_TAB_CURSOR_WIDTH, 0xE, D_2001080, BOX_TAB_CURSOR_WIDTH, 0);
        Gfx_DrawTextureRgba16(temp_s0 + (arg0->source * BOX_TAB_WIDTH) + (BOX_TAB_START - 4), sp3C + 0xE,
                              BOX_TAB_CURSOR_WIDTH, 0xE, D_2001550, BOX_TAB_CURSOR_WIDTH, 0);
    }

    gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);
}

s32 Rental_CountAvailableBoxes(RentalCarouselState* arg0) {
    s16 i;
    s16 var_v1 = 1;

    for (i = 0; i < RENTAL_SOURCE_RENTALS; i++) {
        if (arg0->sourceEntries[i].unk_00 != 0) {
            var_v1++;
        }
    }

    return var_v1;
}

s32 Rental_GetBoxNameColorIndex(unk_D_838067F0_0168* arg0) {
    s32 ret;

    switch (arg0->unk_2692) {
        case 0:
            ret = 0;
            break;

        case RENTAL_SOURCE_RENTALS:
            ret = 2;
            break;

        default:
            ret = 1;
            break;
    }

    return ret;
}

void Rental_DrawBoxNameBanner(s16 arg0, s16 arg1, unk_D_838067F0_0168* arg2) {
    static Color_RGB8 D_842115D0[] = {
        { 0xB4, 0x3C, 0x3C },
        { 0xBE, 0x96, 0x32 },
        { 0xAA, 0x3C, 0x96 },
    };
    static Color_RGB8 D_842115DC[] = {
        { 0x3C, 0x14, 0x14 },
        { 0x46, 0x32, 0x1E },
        { 0x50, 0x28, 0x3C },
    };

#if !defined(VERSION_JP)
    char sp58[256];
    char* sp54;
#endif
    s32 temp_v0;

    temp_v0 = Rental_GetBoxNameColorIndex(arg2);

    gSPDisplayList(gDisplayListHead++, D_8006F558);

    gDPSetEnvColor(gDisplayListHead++, D_842115D0[temp_v0].r, D_842115D0[temp_v0].g, D_842115D0[temp_v0].b, 255);
    gDPSetPrimColor(gDisplayListHead++, 0, 0, D_842115DC[temp_v0].r, D_842115DC[temp_v0].g, D_842115DC[temp_v0].b, 255);

    Gfx_DrawTextureIa8(arg0, arg1, 8, 0x1C, D_2000980, 8, 0);
    Gfx_DrawTextureIa8(arg0 + 0x184, arg1, 8, 0x1C, D_2000A60, 8, 0);
    Gfx_DrawTexturedRectClipped(arg0 + 8, arg1, 0x17C, 0x1C, 0, 0, 0, 0x400, 0);

    gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);

    Font_BeginTranslucentTextRendering();
    Font_SetActive(8, 0);

#if defined(VERSION_JP)
    switch (arg2->unk_2692) {
        case 0:
            Font_Printf(arg0 + 78, arg1 + 4, "てもちのつかえるポケモン");
            break;

        case RENTAL_SOURCE_RENTALS:
            Font_Printf(arg0 + 118, arg1 + 4, "レンタルポケモン");
            break;

        default:
            Font_Printf(arg0 + 38, arg1 + 4, "GBボックス%dのつかえるポケモン", arg2->unk_2692);
            break;
    }
#else
    switch (arg2->unk_2692) {
        case 0:
            sp54 = TeamSelection_GetLabelText(0x12);
            break;

        case RENTAL_SOURCE_RENTALS:
            sp54 = TeamSelection_GetLabelText(0x13);
            break;

        default:
            Text_SetNumberToken(1, arg2->unk_2692);
            sp54 = TeamSelection_FormatText(sp58, 0x100, 0x14);
            break;
    }

    Font_Printf((arg0 - (Font_MeasureTextExtent(8, 0, sp54) / 2)) + 0xC6, arg1 + 4, sp54);
#endif
    Font_EndTexturedTextRendering();
}

void Rental_DrawCarouselScrollbar(s16 arg0, s16 arg1, RentalCarouselState* arg2) {
    static s16 D_842115E8 = 0;

    s16 sp5E;
    s16 temp_a3;
    s16 var_v1;

    temp_a3 = arg2->firstRow + arg2->row;

    if (arg2->source < RENTAL_SOURCE_RENTALS) {
        var_v1 = ((arg2->sourceEntries[arg2->source].unk_00 + 2) / 3);
    } else {
        var_v1 = ((arg2->rentalRoster->count + 2) / 3);
    }

    if (var_v1 < 4) {
        var_v1 = 4;
    }

    if ((arg2->state == RENTAL_CAROUSEL_ROW_SCROLL) || (arg2->state == RENTAL_CAROUSEL_CURSOR_ROW)) {
        if (arg2->slideTick > 0) {
            sp5E = ((((temp_a3 * 4) + arg2->slideTick) * 0x98) - 0x260) / ((var_v1 * 4) - 4);
        } else {
            sp5E = ((((temp_a3 * 4) + arg2->slideTick) * 0x98) + 0x260) / ((var_v1 * 4) - 4);
        }
    } else {
        sp5E = (temp_a3 * 0x98) / (var_v1 - 1);
    }

    gSPDisplayList(gDisplayListHead++, D_8006F470);

    Gfx_FillRectRgb(arg0, arg1, 0x18, 0xCC, 0x3C, 0x3C, 0xA0);

    gSPDisplayList(gDisplayListHead++, D_8006F558);

    gDPSetEnvColor(gDisplayListHead++, 130, 130, 220, 255);
    gDPSetPrimColor(gDisplayListHead++, 0, 0, 60, 60, 150, 255);

    Gfx_DrawTextureIa8(arg0 + 4, arg1 + 0x20, 0x10, 8, D_200A200, 0x10, 0);
    Gfx_DrawTextureIa8(arg0 + 4, arg1 + 0xC0, 0x10, 8, D_200A280, 0x10, 0);
    Gfx_DrawTexturedRectClipped(arg0 + 4, arg1 + 0x28, 0x10, 0x98, 0, 0, 0x400, 0, 0);

    gSPDisplayList(gDisplayListHead++, gUiEnvTintTextureDL);

    if (D_842115E8 < 4) {
        Gfx_DrawTextureRgba16(arg0, arg1 + sp5E + 0x1C, 0x18, 0x18, D_200A300, 0x18, 0);
    } else {
        Gfx_DrawTextureRgba16(arg0, arg1 + sp5E + 0x1C, 0x18, 0x18, D_200A780, 0x18, 0);
    }

    gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);

    if (arg2->state == RENTAL_CAROUSEL_INPUT) {
        D_842115E8 = (D_842115E8 + 1) % 8;
    }
}

void Rental_DrawBoxMonRow(RentalCarouselState* arg0, s16 arg1, s16 arg2, unk_D_838067F0_0168* arg3) {
    s32 i;

    for (i = 0; i < 3; i++) {
        if ((arg3->unk_0000[i].unk_004.species.id != 0) &&
            (Rental_CanAddMonToTeam(arg0->teamTray, &arg3->unk_0000[i & 0xFFFFFFFF]) != 0)) {
            TeamSelection_DrawColoredFrame(arg1 + i * 0x84, arg2, 0x84, 0x2C, 0x64, 0x64, 0xC8, 0xFF);
        } else {
            TeamSelection_DrawColoredFrame(arg1 + i * 0x84, arg2, 0x84, 0x2C, 0x3C, 0x3C, 0xA0, 0xFF);
        }
    }

    gSPDisplayList(gDisplayListHead++, gUiEnvTintTextureDL);

    for (i = 0; i < 3; i++) {
        if (arg3->unk_0000[i].unk_004.species.id != 0) {
            Gfx_DrawTextureRgba16(arg1 + (i * 0x84) + 2, arg2 + 2, 0x28, 0x28, arg3->unk_0000[i].unk_058, 0x28, 0);
        }
    }

    gDPSetCombineLERP(gDisplayListHead++, ENVIRONMENT, PRIMITIVE, TEXEL0, PRIMITIVE, TEXEL0, 0, ENVIRONMENT, 0,
                      ENVIRONMENT, PRIMITIVE, TEXEL0, PRIMITIVE, TEXEL0, 0, ENVIRONMENT, 0);
    gDPSetEnvColor(gDisplayListHead++, 140, 220, 240, 255);
    gDPSetPrimColor(gDisplayListHead++, 0, 0, 40, 100, 220, 255);

    for (i = 0; i < 3; i++) {
        if (Rental_TeamContainsMon(arg0->teamTray, &arg3->unk_0000[i & 0xFFFFFFFF]) != 0) {
            Gfx_DrawTextureIa8(arg1 + (i * 0x84) + 0x2E, arg2 + 0xB, 0x48, 0x1C, D_200AC00, 0x48, 0);
        }
    }

    gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);

    Font_BeginTranslucentTextRendering();

    for (i = 0; i < 3; i++) {
        if ((arg3->unk_0000[i].unk_004.species.id != 0) &&
            (Rental_TeamContainsMon(arg0->teamTray, &arg3->unk_0000[i & 0xFFFFFFFF]) == 0)) {
            if (Rental_CanAddMonToTeam(arg0->teamTray, &arg3->unk_0000[i & 0xFFFFFFFF]) != 0) {
                Gfx_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
            } else {
                Gfx_SetEnvColor(0x32, 0x32, 0xC8, 0x80);
            }
            Font_SetActive(4, 0);
            Font_Printf(arg1 + (i * 0x84) + 0x2C, arg2 + 5, arg3->unk_0000[i].unk_004.nickname);
#if defined(VERSION_JP)
            Font_SetActive(4, -4);
            Font_Printf(arg1 + (i * 0x84) + 0x2C, arg2 + 0x17, "L%d", arg3->unk_0000[i].unk_004.level);
#else
            Font_SetActive(4, 0);
            Font_Printf(arg1 + (i * 0x84) + 0x2C, arg2 + 0x17, "%s%d", TeamSelection_GetInstructionText(0x15),
                        arg3->unk_0000[i].unk_004.level);
#endif
        }
    }

    Font_EndTexturedTextRendering();
}

void Rental_CarouselDraw(RentalCarouselState* arg0, s32 arg1) {
    unk_D_838067F0_0168* var_s1_2;
    s16 i;
    s16 spB0;
    s16 temp_s3_3;
    s16 temp_s7;

    spB0 = arg0->x;
    temp_s7 = arg0->y;

    if ((arg0->state != RENTAL_CAROUSEL_NOT_YET_IN) && (arg0->state != RENTAL_CAROUSEL_HIDDEN) && ((arg1 != 0) || (arg0->redrawFrames != 0))) {
        Rental_DrawBoxTabs(arg0);

        TeamSelection_DrawCornerFrame(spB0, temp_s7, 0x1B4, 0xD4);
        Rental_DrawCarouselScrollbar(spB0 + 4, temp_s7 + 4, arg0);

        gSPDisplayList(gDisplayListHead++, gUiEnvTintTextureDL);

        if (Rental_CountAvailableBoxes(arg0) >= 2) {
            Gfx_DrawTextureRgba16(spB0 - 0x32, temp_s7 + 0x52, 0x30, 0x18, D_2007E00, 0x30, 0);
            Gfx_DrawTextureRgba16(spB0 - 0x32, temp_s7 + 0x6A, 0x30, 0x18, D_2008700, 0x30, 0);
            Gfx_DrawTextureRgba16(spB0 + 0x1BA, temp_s7 + 0x52, 0x30, 0x18, D_2009000, 0x30, 0);
            Gfx_DrawTextureRgba16(spB0 + 0x1BA, temp_s7 + 0x6A, 0x30, 0x18, D_2009900, 0x30, 0);
        }

        gSPDisplayList(gDisplayListHead++, D_8006F470);

        Gfx_FillRectRgb(spB0 + 0x1C, temp_s7 + 4, 8, 0xCC, 0x32, 0x32, 0x32);

        gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);

        if (arg0->state == RENTAL_CAROUSEL_BOX_SLIDE) {
            s16 sp9E = spB0 - ((arg0->slideTick * 0x194) / 8);
            s16 tmp3 = (((arg0->slideLength > 0) ? 0x194 : -0x194) + sp9E);
            s32 pad;

            Gfx_SetScissorRect(&gDisplayListHead, spB0 + 0x24, temp_s7 + 4, 0x18C, 0xCC);
            Rental_DrawBoxNameBanner(sp9E + 0x24, temp_s7 + 4, arg0->topRow->unk_268C);
            Rental_DrawBoxNameBanner(tmp3 + 0x24, temp_s7 + 4, arg0->topRow);

            gSPDisplayList(gDisplayListHead++, gUiEnvTintTextureDL);
            gDPLoadTextureBlock(gDisplayListHead++, D_2000C40, G_IM_FMT_RGBA, G_IM_SIZ_16b, 8, 4, 0,
                                G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK,
                                G_TX_NOLOD, G_TX_NOLOD);

            Gfx_DrawTexturedRectClipped(sp9E + 0x1B0, temp_s7 + 4, 8, 0xCC, 0, 0, 0x400, 0, 0);
            Gfx_DrawTexturedRectClipped(tmp3 + 0x1B0, temp_s7 + 4, 8, 0xCC, 0, 0, 0x400, 0, 0);

            gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);

            var_s1_2 = arg0->topRow;
            for (i = 0; i < 4; i++) {
                Rental_DrawBoxMonRow(arg0, tmp3 + 0x24, temp_s7 + (i * 0x2C) + 0x20, var_s1_2);
                var_s1_2 = var_s1_2->unk_2688;
            }

            for (i = 0; i < 4; i++) {
                Rental_DrawBoxMonRow(arg0, sp9E + 0x24, temp_s7 + (i * 0x2C) + 0x20, var_s1_2);
                var_s1_2 = var_s1_2->unk_2688;
            }

            Gfx_SetScissorRect(&gDisplayListHead, 0, 0, 0x280, 0x1E0);
        } else if (arg0->state == RENTAL_CAROUSEL_ROW_SCROLL) {
            temp_s3_3 = temp_s7 - ((arg0->slideTick * 0x2C) / 4);
            Rental_DrawBoxNameBanner(spB0 + 0x24, temp_s7 + 4, arg0->topRow);
            Gfx_SetScissorRect(&gDisplayListHead, spB0 + 0x24, temp_s7 + 0x20, 0x18C, 0xB0);
            if (arg0->slideLength > 0) {
                var_s1_2 = arg0->topRow->unk_268C;
                for (i = 0; i < 5; i++) {
                    Rental_DrawBoxMonRow(arg0, spB0 + 0x24, temp_s3_3 + (i * 0x2C) + 0x20, var_s1_2);
                    var_s1_2 = var_s1_2->unk_2688;
                }
            } else {
                var_s1_2 = arg0->topRow;
                for (i = 0; i < 5; i++) {
                    Rental_DrawBoxMonRow(arg0, spB0 + 0x24, (temp_s3_3 + (i * 0x2C)) - 0xC, var_s1_2);
                    var_s1_2 = var_s1_2->unk_2688;
                }
            }
            Gfx_SetScissorRect(&gDisplayListHead, 0, 0, 0x280, 0x1E0);
        } else {
            Rental_DrawBoxNameBanner(spB0 + 0x24, temp_s7 + 4, arg0->topRow);
            var_s1_2 = arg0->topRow;

            for (i = 0; i < 4; i++) {
                Rental_DrawBoxMonRow(arg0, spB0 + 0x24, temp_s7 + (i * 0x2C) + 0x20, var_s1_2);
                var_s1_2 = var_s1_2->unk_2688;
            }
        }

        if (arg0->state == RENTAL_CAROUSEL_CURSOR_ROW) {
            s16 tmp1 = (arg0->column * 0x84) + 0x24;
            s16 tmp2 = (arg0->row * 0x2C) + 0x20;

            if (arg0->slideTick > 0) {
                tmp2 = ((tmp2 + ((arg0->slideTick * 0x2C) / 4)) - 0x2C);
            } else {
                tmp2 = (tmp2 + ((arg0->slideTick * 0x2C) / 4) + 0x2C);
            }
            TeamSelection_DrawAnimatedGoldCorners(spB0 + tmp1, temp_s7 + tmp2, 0x84, 0x2C);
        } else if (arg0->state == RENTAL_CAROUSEL_CURSOR_COLUMN) {
            s16 tmp1 = (arg0->column * 0x84) + 0x24;
            s16 tmp2 = (arg0->row * 0x2C) + 0x20;

            if (arg0->slideTick > 0) {
                tmp1 = ((tmp1 + ((arg0->slideTick * 0x84) / 4)) - 0x84);
            } else {
                tmp1 = (tmp1 + ((arg0->slideTick * 0x84) / 4) + 0x84);
            }
            TeamSelection_DrawAnimatedGoldCorners(spB0 + tmp1, temp_s7 + tmp2, 0x84, 0x2C);
        } else if ((arg0->state == RENTAL_CAROUSEL_INPUT) || (arg0->state == RENTAL_CAROUSEL_ROW_SCROLL)) {
            s16 tmp1 = (arg0->column * 0x84) + 0x24;
            s16 tmp2 = (arg0->row * 0x2C) + 0x20;

            TeamSelection_DrawAnimatedGoldCorners(spB0 + tmp1, temp_s7 + tmp2, 0x84, 0x2C);
        }

        if (arg0->redrawFrames > 0) {
            arg0->redrawFrames--;
        }
    }
}

void func_84209CEC(void) {
}

unk_D_838067F0_0168* Rental_GetPage(unk_D_838067F0_0168* arg0, s32 arg1) {
    while (arg1-- > 0) {
        arg0 = arg0->unk_2688;
    }

    return arg0;
}

void Rental_MarkMatchingPlayerPikachu(RentalCarouselState* arg0, BattleMon* arg1) {
    GbSavePlayerIdentity sp38;
    GbSavePlayerIdentity sp28;

    if ((arg0->gbPort < 4) && (GbSave_GetPortGame(arg0->gbPort) == 7) && (arg1->species.id == 0x19)) {
        GbSave_CopyPlayerIdentity(arg0->gbPort, &sp28);
#if defined(VERSION_JP)
        _bcopy(arg1->unk_3D, sp38.unk_02, 3);
        _bcopy(arg1->unk_4D, sp38.unk_02 + 3, 3);
        sp38.unk_00 = arg1->otId;
        if (*(u64*)&sp38 == *(u64*)&sp28) {
            arg1->rentalInfo |= 0x80;
        }
#else
        _bcopy(arg1->unk_46, sp38.unk_02, 11);
        sp38.unk_00 = arg1->otId;
        if (GbSave_PlayerIdentityMatches((u16*)&sp38, &sp28) != 0) {
            arg1->rentalInfo |= 0x80;
        }
#endif
    }
}

s32 Rental_FillPageFromRoster(RentalCarouselState* arg0, unk_D_838067F0_0168* arg1, s32 arg2, RentalRoster* arg3) {
    s16 i;
    s16 j;
    s16 var_s3;
    unk_D_838067F0_003C* temp_s5;
    DeckHandle* var_v0;

    arg1->unk_2690 = arg0->gbPort;
    arg1->unk_2692 = arg0->source;
    var_s3 = 0;

    for (i = 0; i < 3; i++) {
        arg1->unk_0000[i].unk_004.species.id = 0;
        arg1->unk_0000[i].raw = 0;
    }

    if (arg0->source < RENTAL_SOURCE_RENTALS) {
        temp_s5 = &arg0->sourceEntries[arg0->source];

        if (arg0->gbPort < 4) {
            if (arg0->source == 0) {
                var_v0 = Deck_Open(0x20, arg0->gbPort, 0, 0);
            } else {
                var_v0 = Deck_Open(0x21, arg0->gbPort, arg0->source - 1, 0);
            }

            if (var_v0 != NULL) {
                i = arg2 * 3;
                for (j = 0; j < 3; j++) {
                    if (i < temp_s5->unk_00) {
                        if (Deck_SetCursor(var_v0, temp_s5->unk_02[i++]) != 0) {
                            var_s3 += Deck_ReadEntries(&arg1->unk_0000[j].unk_004.species.id, 1, var_v0);
                        }
                    }
                }
                Deck_CloseAndFlush(var_v0);
            }
        }
    } else if (arg3 != NULL) {
        i = arg2 * 3;
        for (j = 0; j < 3; j++) {
            if (i < arg3->count) {
                _bcopy(&arg3->pokemon[i++], &arg1->unk_0000[var_s3].unk_004, sizeof(arg3->pokemon[0]));
                Pokemon_SetDisplayNameFromOt(&arg1->unk_0000[var_s3++].unk_004);
            }
        }
    }

    for (i = 0; i < var_s3; i++) {
        PokeIcon_LoadModelTextureForMon(arg1->unk_0000[i].unk_058, 0, &arg1->unk_0000[i].unk_004);

        arg1->unk_0000[i].unk_000 = arg0->gbPort;
        arg1->unk_0000[i].unk_001 = arg0->source;
        arg1->unk_0000[i].unk_002 = (arg2 * 3) + i;
        arg1->unk_0000[i].unk_003 = arg1->unk_0000[i].unk_004.species.id;

        arg1->unk_0000[i].unk_004.rentalSlot = (arg2 * 3) + i;
        arg1->unk_0000[i].unk_004.rentalInfo = (arg0->gbPort * 0x10) | arg0->source;

        Rental_MarkMatchingPlayerPikachu(arg0, &arg1->unk_0000[i].unk_004);
    }

    return var_s3;
}

void Rental_CarouselHiddenTick(RentalCarouselState* arg0) {
    arg0->x = arg0->homeX;
    arg0->y = arg0->homeY + 0x1E0;
}

void Rental_CarouselSettledTick(RentalCarouselState* arg0) {
    arg0->x = arg0->homeX;
    arg0->y = arg0->homeY;
    if (arg0->pendingState != 0) {
        arg0->state = arg0->pendingState;
        arg0->pendingState = 0;
    }
}

void Rental_CarouselConfirmDialogTick(RentalCarouselState* arg0) {
    unk_D_838067F0_0168* sp2C;
    s32 temp_v0;

    sp2C = Rental_GetPage(arg0->topRow, arg0->row);
    temp_v0 = TeamSelection_Preview_GetSelectionState(arg0->preview);

    if (temp_v0 == 1) {
        if (Rental_AssignMonToSlot(arg0->teamTray, &sp2C->unk_0000[arg0->column]) != 0) {
            arg0->redrawFrames = 2;
            arg0->state = RENTAL_CAROUSEL_SETTLED;
        }
    } else if ((s16)temp_v0 == 2) {
        arg0->state = RENTAL_CAROUSEL_INPUT;
    }

    arg0->x = arg0->homeX;
    arg0->y = arg0->homeY;
}

void Rental_CarouselSlideInTick(RentalCarouselState* arg0) {
    arg0->stateTimer++;
    if (arg0->stateTimer <= 0) {
        arg0->y = arg0->homeY + 0x1E0;
    } else if (arg0->stateTimer == 0xA) {
        arg0->state = RENTAL_CAROUSEL_SETTLED;
        arg0->stateTimer = 0;
        arg0->y = arg0->homeY;
    } else {
        arg0->y = (arg0->homeY - (arg0->stateTimer * 0x30)) + 0x1E0;
    }
    arg0->x = arg0->homeX;
    arg0->redrawFrames = 2;
}

void Rental_CarouselSlideOutTick(RentalCarouselState* arg0) {
    arg0->stateTimer++;
    if (arg0->stateTimer == 0xA) {
        arg0->state = RENTAL_CAROUSEL_HIDDEN;
        arg0->stateTimer = 0;
        arg0->y = arg0->homeY + 0x1E0;
    } else {
        arg0->y = arg0->homeY + (arg0->stateTimer * 0x30);
    }
    arg0->x = arg0->homeX;
    arg0->redrawFrames = 2;
}

void Rental_CarouselConfirmMon(RentalCarouselState* arg0) {
    unk_D_838067F0_0168* sp3C = Rental_GetPage(arg0->topRow, arg0->row);
    s32 var_t1;
    s16 tmp1;
    s16 tmp2;

    if (Rental_CanAddMonToTeam(arg0->teamTray, &sp3C->unk_0000[arg0->column]) != 0) {
        if (arg0->registerTeam == 0) {
            var_t1 = 1;
        } else {
            var_t1 = 3;
        }

        tmp1 = arg0->homeX + (arg0->column * 0x84) + 0x20;
        tmp2 = arg0->homeY + (arg0->row * 0x2C) + 0x1C;
        tmp1 = TeamSelection_Preview_StartFull(arg0->preview, arg0->controllerIndex, 0x30, 0xEC, tmp1, tmp2,
                                               &sp3C->unk_0000[arg0->column], var_t1);

        if (tmp1 != 0) {
            Audio_PlaySoundEffectById(SFX_MENU_CONFIRM);
            arg0->state = RENTAL_CAROUSEL_CARD;
        }
    } else {
        Audio_PlaySoundEffectById(SFX_MENU_ERROR);
    }
}

void Rental_CarouselCursorUp(RentalCarouselState* arg0) {
    if (arg0->repeatTimer == 0) {
        if (arg0->row != 0) {
            arg0->row--;
            arg0->slideTick = -1;
            arg0->slideLength = -4;
            arg0->state = RENTAL_CAROUSEL_CURSOR_ROW;
            Audio_PlaySoundEffectById(SFX_MENU_SCROLL);
        } else if ((arg0->firstRow > 0) && (Rental_FillPageFromRoster(arg0, arg0->topRow->unk_268C,
                                                                       arg0->firstRow - 1, arg0->rentalRoster) != 0)) {
            arg0->firstRow--;
            arg0->topRow = arg0->topRow->unk_268C;
            arg0->slideTick = -1;
            arg0->slideLength = -4;
            arg0->state = RENTAL_CAROUSEL_ROW_SCROLL;
            Audio_PlaySoundEffectById(SFX_MENU_SCROLL);
        }

        arg0->repeatTimer = arg0->repeatDelay;
        arg0->repeatDelay = 2;
    }
}

void Rental_CarouselCursorDown(RentalCarouselState* arg0) {
    if (arg0->repeatTimer == 0) {
        if (arg0->row != 3) {
            arg0->row++;
            arg0->slideTick = 1;
            arg0->slideLength = 4;
            arg0->state = RENTAL_CAROUSEL_CURSOR_ROW;
            Audio_PlaySoundEffectById(SFX_MENU_SCROLL);
        } else if (Rental_FillPageFromRoster(arg0, Rental_GetPage(arg0->topRow, 4), arg0->firstRow + 4,
                                             arg0->rentalRoster) != 0) {
            arg0->firstRow++;
            arg0->topRow = arg0->topRow->unk_2688;
            arg0->slideTick = 1;
            arg0->slideLength = 4;
            arg0->state = RENTAL_CAROUSEL_ROW_SCROLL;
            Audio_PlaySoundEffectById(SFX_MENU_SCROLL);
        }
        arg0->repeatTimer = arg0->repeatDelay;
        arg0->repeatDelay = 2;
    }
}

void Rental_CarouselCursorLeft(RentalCarouselState* arg0) {
    if (arg0->repeatTimer == 0) {
        if (arg0->column > 0) {
            arg0->column--;
            arg0->slideTick = -1;
            arg0->slideLength = -4;
            arg0->state = RENTAL_CAROUSEL_CURSOR_COLUMN;
            Audio_PlaySoundEffectById(SFX_MENU_SCROLL);
        }
        arg0->repeatTimer = arg0->repeatDelay;
        arg0->repeatDelay = 2;
    }
}

void Rental_CarouselCursorRight(RentalCarouselState* arg0) {
    if (arg0->repeatTimer == 0) {
        if (arg0->column < 2) {
            arg0->column++;
            arg0->slideTick = 1;
            arg0->slideLength = 4;
            arg0->state = RENTAL_CAROUSEL_CURSOR_COLUMN;
            Audio_PlaySoundEffectById(SFX_MENU_SCROLL);
        }
        arg0->repeatTimer = arg0->repeatDelay;
        arg0->repeatDelay = 2;
    }
}

void Rental_CarouselNextBox(RentalCarouselState* arg0) {
    s16 var_s0;
    s16 i;
    unk_D_838067F0_0168* var_s1;

    var_s0 = (arg0->source + 1) % RENTAL_SOURCE_COUNT;
    while ((var_s0 < RENTAL_SOURCE_RENTALS) && (arg0->sourceEntries[var_s0].unk_00 == 0)) {
        var_s0 = (var_s0 + 1) % RENTAL_SOURCE_COUNT;
    }

    if (var_s0 != arg0->source) {
        Audio_PlaySoundEffectById(SFX_PAGE_CHANGE);
        arg0->source = var_s0;
        arg0->topRow = Rental_GetPage(arg0->topRow, 4);
        arg0->firstRow = 0;

        var_s1 = arg0->topRow;
        for (i = 0; i < 4; i++) {
            Rental_FillPageFromRoster(arg0, var_s1, arg0->firstRow + i, arg0->rentalRoster);
            var_s1 = var_s1->unk_2688;
        }

        arg0->slideTick = 0;
        arg0->slideLength = 8;
        arg0->state = RENTAL_CAROUSEL_BOX_SLIDE;
    }
}

void Rental_CarouselPrevBox(RentalCarouselState* arg0) {
    s16 var_s0;
    s16 i;
    unk_D_838067F0_0168* var_s1;

    var_s0 = (arg0->source + RENTAL_SOURCE_RENTALS) % RENTAL_SOURCE_COUNT;
    while ((var_s0 < RENTAL_SOURCE_RENTALS) && (arg0->sourceEntries[var_s0].unk_00 == 0)) {
        var_s0 = (var_s0 + RENTAL_SOURCE_RENTALS) % RENTAL_SOURCE_COUNT;
    }

    if (var_s0 != arg0->source) {
        Audio_PlaySoundEffectById(SFX_PAGE_CHANGE);
        arg0->source = var_s0;
        arg0->topRow = Rental_GetPage(arg0->topRow, 4);
        arg0->firstRow = 0;

        var_s1 = arg0->topRow;
        for (i = 0; i < 4; i++) {
            Rental_FillPageFromRoster(arg0, var_s1, arg0->firstRow + i, arg0->rentalRoster);
            var_s1 = var_s1->unk_2688;
        }

        arg0->slideTick = 0;
        arg0->slideLength = -8;
        arg0->state = RENTAL_CAROUSEL_BOX_SLIDE;
    }
}

void Rental_CarouselCancel(RentalCarouselState* arg0) {
    s32 temp_v0 = Rental_RemoveHighlightedSlot(arg0->teamTray);

    if (temp_v0 != -1) {
        if (temp_v0 == 1) {
            arg0->redrawFrames = 2;
            arg0->state = RENTAL_CAROUSEL_SETTLED;
            Audio_PlaySoundEffectById(SFX_MENU_BACK);
        }
    } else {
        arg0->redrawFrames = 2;
        arg0->stateTimer = 0;
        arg0->state = RENTAL_CAROUSEL_SLIDE_OUT;
        Audio_PlaySoundEffectById(SFX_MENU_BACK);
    }
}

void Rental_CarouselStartPressed(RentalCarouselState* arg0) {
    if (Rental_ClearCurrentSlotSelection(arg0->teamTray) != 0) {
        arg0->redrawFrames = 2;
        arg0->state = RENTAL_CAROUSEL_SETTLED;
        Audio_PlaySoundEffectById(SFX_MENU_CONFIRM);
    }
}

void Rental_CarouselHandleInput(RentalCarouselState* arg0) {
    Controller* cont = &gControllers[arg0->controllerIndex];

    if (BTN_IS_PRESSED(cont, BTN_A)) {
        Rental_CarouselConfirmMon(arg0);
    } else if (BTN_IS_PRESSED(cont, BTN_B)) {
        Rental_CarouselCancel(arg0);
    } else if (BTN_IS_PRESSED(cont, BTN_START)) {
        Rental_CarouselStartPressed(arg0);
    } else if (BTN_IS_PRESSED(cont, BTN_R)) {
        Rental_CarouselNextBox(arg0);
    } else if (BTN_IS_PRESSED(cont, BTN_L)) {
        Rental_CarouselPrevBox(arg0);
    } else if (BTN_IS_DOWN(cont, BTN_DLEFT)) {
        Rental_CarouselCursorLeft(arg0);
    } else if (BTN_IS_DOWN(cont, BTN_DRIGHT)) {
        Rental_CarouselCursorRight(arg0);
    } else if (BTN_IS_DOWN(cont, BTN_DUP)) {
        Rental_CarouselCursorUp(arg0);
    } else if (BTN_IS_DOWN(cont, BTN_DDOWN)) {
        Rental_CarouselCursorDown(arg0);
    } else {
        arg0->repeatDelay = 8;
        arg0->repeatTimer = 0;
    }

    arg0->x = arg0->homeX;
    arg0->y = arg0->homeY;
    arg0->redrawFrames = 2;
}

void Rental_CarouselScrollTick(RentalCarouselState* arg0) {
    if (arg0->slideLength > 0) {
        arg0->slideTick++;
        if (arg0->slideTick >= arg0->slideLength) {
            arg0->state = RENTAL_CAROUSEL_INPUT;
        }
    } else {
        arg0->slideTick--;
        if (arg0->slideLength >= arg0->slideTick) {
            arg0->state = RENTAL_CAROUSEL_INPUT;
        }
    }
    arg0->x = arg0->homeX;
    arg0->y = arg0->homeY;
    arg0->redrawFrames = 2;
}

s32 Rental_MonHasLegalMoveset(BattleMon* arg0) {
    s32 i;
    s32 var_v1 = 1;

    for (i = 0; i < 4; i++) {
        if (arg0->moves[i] == 0) {
            break;
        }

        if (arg0->moves[i] >= 0xA6) {
            var_v1 = 0;
        }
    }

    return var_v1;
}

s32 Rental_MonMeetsCategoryFilter(BattleMon* arg0, s16 arg1, s16 arg2, s16 arg3) {
    s32 sp1C = 0;

    if ((arg0->species.id > 0) && (arg0->species.id < 0x98)) {
        if ((Rental_MonHasLegalMoveset(arg0) != 0) && (D_8006FEE8[arg0->species.id][8] & arg3)) {
            if ((arg0->level >= arg1) && (arg2 >= arg0->level)) {
                sp1C = 1;
            }
        }
    }
    return sp1C;
}

s32 Rental_BuildBoxFilterIndex(RentalCarouselState* arg0, s16 arg1, s16 arg2) {
    unk_D_838067F0_003C* ptr = &arg0->sourceEntries[arg1];
    BattleMon sp50;
    s32 var_s0;
    s16 var_s2;
#if !defined(VERSION_JP)
    unk_D_838067F0_003C* temp_v0;
#endif
    DeckHandle* var_v0;

    ptr->unk_00 = 0;
    var_s2 = 0;

    if (arg0->gbPort < 4) {
        if (arg1 == 0) {
            var_v0 = Deck_Open(0x20, arg0->gbPort, 0, 0);
        } else {
            var_v0 = Deck_Open(0x21, arg0->gbPort, arg1 - 1, 0);
        }

        if (var_v0 != NULL) {
            while (Deck_ReadEntries((u8*)&sp50, 1, var_v0) == 1) {
                switch (arg2) {
                    case 0:
                        var_s0 = Rental_MonMeetsCategoryFilter(&sp50, 1, 0x64, 0x20);
                        break;

                    case 1:
                        var_s0 = Rental_MonMeetsCategoryFilter(&sp50, 0x32, 0x37, 1);
                        break;

#if defined(VERSION_JP)
                    case 2:
                        var_s0 = Rental_MonMeetsCategoryFilter(&sp50, 1, 0x1E, 2);
                        break;

                    case 3:
                        var_s0 = Rental_MonMeetsCategoryFilter(&sp50, 1, 0x32, 4);
                        break;
#else
                    case 2:
                        var_s0 = Rental_MonMeetsCategoryFilter(&sp50, 0x32, 0x37, 1);
                        break;

                    case 3:
                        var_s0 = Rental_MonMeetsCategoryFilter(&sp50, 0x32, 0x37, 1);
                        break;
#endif
                    case 4:
                        var_s0 = Rental_MonMeetsCategoryFilter(&sp50, 0x19, 0x1E, 8);
                        break;

                    case 5:
                        var_s0 = Rental_MonMeetsCategoryFilter(&sp50, 0xF, 0x14, 0x10);
                        break;

                    case 6:
                        var_s0 = Rental_MonMeetsCategoryFilter(&sp50, 1, 0x64, 0x20);
                        break;

                    case 7:
                        var_s0 = Rental_MonMeetsCategoryFilter(&sp50, 1, 0x64, 0x20);
                        break;

                    case 8:
                        var_s0 = Rental_MonMeetsCategoryFilter(&sp50, 1, 0x64, 0x20);
                        break;
                }

                if (var_s0 != 0) {
#if defined(VERSION_JP)
                    ptr->unk_02[ptr->unk_00] = var_s2;
                    ptr->unk_00 += 1;
#else
                    temp_v0 = ptr;
                    temp_v0->unk_02[temp_v0->unk_00] = var_s2;
                    temp_v0->unk_00 += 1;
#endif
                }

                var_s2++;
            }
            Deck_CloseAndFlush(var_v0);
        }
    }
    return ptr->unk_00;
}

s32 Rental_PrimeCarousel(RentalCarouselState* arg0, RentalTeamTray* arg1, unk_D_8423D3A8* arg2, s16 arg3, s16 arg4,
                         s16 arg5, s16 arg6, s16 arg7, RentalRoster* arg8) {
    s16 i;

    arg0->registerTeam = arg3;
    arg0->state = RENTAL_CAROUSEL_NOT_YET_IN;
    arg0->pendingState = 0;
    arg0->controllerIndex = arg6;
    arg0->gbPort = arg7;
    arg0->source = RENTAL_SOURCE_RENTALS;
    arg0->firstRow = 0;
    arg0->repeatTimer = 0;
    arg0->repeatDelay = 8;
    arg0->stateTimer = 0;
    arg0->column = 0;
    arg0->row = 0;
    arg0->y = arg5 + 0x1E0;
    arg0->homeX = arg4;
    arg0->x = arg4;
    arg0->homeY = arg5;
    arg0->rentalRoster = arg8;
    arg0->teamTray = arg1;
    arg0->preview = arg2;
    arg0->topRow = &arg0->rows[0];

    for (i = 0; i < 8; i++) {
        arg0->rows[i].unk_2688 = &arg0->rows[(i + 1) & 7];
        arg0->rows[i].unk_268C = &arg0->rows[(i - 1) & 7];
    }

    for (i = SAVE_BOX_COUNT; i >= 0; i--) {
        if (Rental_BuildBoxFilterIndex(arg0, i, gSessionContext.ruleCategory) > 0) {
            arg0->source = i;
        }
    }

    for (i = 0; i < 4; i++) {
        Rental_FillPageFromRoster(arg0, &arg0->rows[i], i, arg0->rentalRoster);
    }

    return 2;
}

s32 Rental_CarouselTick(RentalCarouselState* arg0) {
    s32 sp1C = 0;

    if (arg0->repeatTimer > 0) {
        arg0->repeatTimer--;
    }

    switch (arg0->state) {
        case RENTAL_CAROUSEL_NOT_YET_IN:
            Rental_CarouselHiddenTick(arg0);
            break;

        case RENTAL_CAROUSEL_HIDDEN:
            Rental_CarouselHiddenTick(arg0);
            break;

        case RENTAL_CAROUSEL_SETTLED:
            Rental_CarouselSettledTick(arg0);
            break;

        case RENTAL_CAROUSEL_INPUT:
            Rental_CarouselHandleInput(arg0);
            break;

        case RENTAL_CAROUSEL_BOX_SLIDE:
            Rental_CarouselScrollTick(arg0);
            break;

        case RENTAL_CAROUSEL_ROW_SCROLL:
            Rental_CarouselScrollTick(arg0);
            break;

        case RENTAL_CAROUSEL_CURSOR_COLUMN:
            Rental_CarouselScrollTick(arg0);
            break;

        case RENTAL_CAROUSEL_CURSOR_ROW:
            Rental_CarouselScrollTick(arg0);
            break;

        case RENTAL_CAROUSEL_SLIDE_IN:
            Rental_CarouselSlideInTick(arg0);
            sp1C = 1;
            break;

        case RENTAL_CAROUSEL_SLIDE_OUT:
            Rental_CarouselSlideOutTick(arg0);
            sp1C = 1;
            break;

        case RENTAL_CAROUSEL_CARD:
            Rental_CarouselConfirmDialogTick(arg0);
            break;
    }
    return sp1C;
}

s32 Rental_CarouselOpen(RentalCarouselState* arg0, s16 arg1) {
    if (arg0->state != RENTAL_CAROUSEL_NOT_YET_IN) {
        return 0;
    }
    arg0->state = RENTAL_CAROUSEL_SLIDE_IN;
    arg0->stateTimer = -arg1;
    return 1;
}

s32 Rental_CarouselResumeAfterAssign(RentalCarouselState* arg0) {
    if (arg0->state != RENTAL_CAROUSEL_HIDDEN) {
        return 0;
    }
    arg0->state = RENTAL_CAROUSEL_SLIDE_IN;
    arg0->stateTimer = 0;
    return 1;
}

s32 Rental_CarouselAcknowledgeAssign(RentalCarouselState* arg0) {
    if (arg0->state != RENTAL_CAROUSEL_SETTLED) {
        return 0;
    }
    arg0->pendingState = RENTAL_CAROUSEL_SLIDE_OUT;
    arg0->stateTimer = 0;
    return 1;
}

void Rental_CarouselRequestRedraw(RentalCarouselState* arg0) {
    arg0->redrawFrames = 2;
}

void Rental_CarouselSkipToSelectableMon(RentalCarouselState* arg0) {
    s32 i;

    for (i = 0; i < 12; i++) {
        if (Rental_CanAddMonToTeam(arg0->teamTray,
                                   &Rental_GetPage(arg0->topRow, arg0->row)->unk_0000[arg0->column]) != 0) {
            break;
        }

        arg0->column++;
        if (arg0->column == 3) {
            arg0->column = 0;
            arg0->row = (arg0->row + 1) & 3;
        }
    }
}

s32 Rental_CarouselResumeInput(RentalCarouselState* arg0) {
    if (arg0->state == RENTAL_CAROUSEL_SETTLED) {
        Rental_CarouselSkipToSelectableMon(arg0);
        arg0->pendingState = RENTAL_CAROUSEL_INPUT;
        return 1;
    }
    return 0;
}

s32 Rental_CarouselIsIdle(RentalCarouselState* arg0) {
    return arg0->state == RENTAL_CAROUSEL_HIDDEN;
}
