#ifndef _FRAGMENT50_H_
#define _FRAGMENT50_H_

#include "global.h"

// Carousel ring-buffer slot pairing a species ID with its loaded 3D Pokemon model and DisplayObject.
typedef struct HallOfFameStatueSlot {
    /* 0x000 */ s32 speciesId;
    /* 0x004 */ ModelLoadResult* loadedModel;
    /* 0x008 */ DisplayObject displayObj;
} HallOfFameStatueSlot; // size = 0x170

// Per-species statue pose entry (scale, frozen animation frame, and pedestal-relative XYZ offset).
typedef struct HallOfFameModelPose {
    /* 0x00 */ f32 scale;
    /* 0x04 */ u16 animFrame;
    /* 0x06 */ u16 pad_06;
    /* 0x08 */ f32 offsetX;
    /* 0x0C */ f32 offsetY;
    /* 0x10 */ f32 offsetZ;
} HallOfFameModelPose; // size = 0x14

#if !defined(VERSION_JP)
extern char** gVictoryPokemonNames;
#endif

void HallOfFame_CheckAll151Inducted(void);
s32 HallOfFame_StringsEqual(s8* arg0, s8* arg1);
s32 HallOfFame_IsCurrentSpeciesRental(void);
Gfx* HallOfFame_DrawInfoFrameBorder(Gfx* arg0);
s32 HallOfFame_HasSpeciesRecord(s32 arg0);
s32 HallOfFame_UpdateSpotlightKeyLight(s32 arg0, unk_D_86002F34_alt18* arg1);
s32 HallOfFame_UpdateAmbientFillLight(s32 arg0, unk_D_86002F34_alt18* arg1);
void func_82600C00(void);
void func_82600C08(void);
void HallOfFame_InitCamera(void);
void func_82600CFC(void);
void HallOfFame_PollInput(void);
void HallOfFame_DrawGridSpeciesIcon(s32 arg0, s32 arg1, f32 arg2, s32 arg3);
void HallOfFame_DrawSpeciesGrid(void);
void HallOfFame_DrawOverlay(void);
void HallOfFame_DrawFrame(void);
void HallOfFame_InitStatueModel(s16 arg0);
void HallOfFame_SpawnCarouselSlot(s16 arg0);
void func_82602570(void);
void HallOfFame_ClearCarouselSlot(s16 arg0);
void HallOfFame_RequestStatueModelLoad(s16 arg0);
void HallOfFame_LoadCenterStatueVariant(s16 arg0);
void HallOfFame_ShiftCarouselPropsX(f32 arg0);
void HallOfFame_SetBackgroundPosX(f32 arg0);
void func_826028CC(void);
void HallOfFame_UpdateCenterStatueTransform(void);
void HallOfFame_ShowInfoOverlay(void);
void HallOfFame_ShowSpeciesGrid(void);
void HallOfFame_HideSpeciesGrid(void);
void HallOfFame_HideOverlays(void);
void HallOfFame_OnBeginScroll(s32 arg0);
s32 HallOfFame_HandleBrowseInput(s16* arg0);
s32 HallOfFame_IdleLoop(void);
s32 HallOfFame_ScrollPrevSlow(void);
s32 HallOfFame_ScrollNextSlow(void);
s32 HallOfFame_ScrollPrevFast(void);
s32 HallOfFame_ScrollNextFast(void);
s32 HallOfFame_WaitModelLoad(void);
void HallOfFame_RunGallery(void);
void HallOfFame_SpawnPedestal(s32 arg0, f32 arg1);
void HallOfFame_InitGallery(void);
s32 HallOfFame_Main(s32 arg0, s32 arg1);

#endif // _FRAGMENT50_H_
