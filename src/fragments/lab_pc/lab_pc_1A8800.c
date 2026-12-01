#include "lab_pc.h"
#include "src/graphics_textures.h"
#include "src/input.h"
#include "src/game_state.h"
#include "src/table_view.h"
#include "src/text_system.h"
#include "src/gb_save.h"
#include "src/audio_sfx.h"
#include "src/memmap.h"
#include "src/memory.h"
#include "src/stage_loader.h"

#if defined(VERSION_JP)
// Defined after LabPC_BuildMenuGridWidget, so that its string comes first in .rodata.
static Color_RGBA8 D_88217BF8;
static Color_RGBA8 D_88217C04;
static Color_RGBA8 D_88217C08;
static char* sPcMenuItems[4];
static Color_RGBA8 D_88217C0C;
static char* sPcMenuDescriptions[4];
#else
static char** sIdLabelText;
static char** sPcMenuText;

static u16 D_88217BF0[4] = { 6, 7, 8, 9 };
static Color_RGBA8 D_88217BF8 = { 0xA0, 0x96, 0x64, 0xFF };
static u16 D_88217BFC[4] = { 2, 3, 4, 5 };
static Color_RGBA8 D_88217C04 = { 0x64, 0x96, 0xB4, 0xFF };
static Color_RGBA8 D_88217C08 = { 0x3C, 0x64, 0x78, 0xFF };
static Color_RGBA8 D_88217C0C = { 0xA0, 0x96, 0x64, 0xFF };
#endif

#if defined(VERSION_JP)
void LabPC_BuildMenuTitleLabel(unk_func_88503298* arg0, s32 arg1, s32 arg2, MemoryPool* arg3) {
    UNUSED s32 pad[4];
    unk_func_885012A4* temp_s0;

    ((func885007CC)Memmap_GetFragmentVaddr(WidgetTree_InitWidget))(&arg0->unk_00, sizeof(unk_func_88503298));
    arg0->unk_00.unk_10.unk_00 = arg1;
    arg0->unk_00.unk_10.unk_02 = arg2;

    arg0->unk_2C = mem_pool_alloc(arg3, sizeof(WidgetAnimatedPanel));
    ((func88502274)Memmap_GetFragmentVaddr(WidgetTree_InitAnimatedPanel))(arg0->unk_2C, 0, 0, 0x19C, 0x68);
    arg0->unk_2C->unk_00.unk_28 |= 0x200;
    arg0->unk_2C->unk_00.unk_28 |= 0x400;
    arg0->unk_2C->unk_00.unk_28 &= ~1;
    ((func8850068C)Memmap_GetFragmentVaddr(WidgetTree_AppendChild))(&arg0->unk_00.unk_00, &arg0->unk_2C->unk_00.unk_00);

    temp_s0 = mem_pool_alloc(arg3, sizeof(unk_func_885012A4));
    ((func885012A4)Memmap_GetFragmentVaddr(WidgetTree_InitSolidColor))(temp_s0, 0, 0, 0x19C, 0x68, D_88217BF8);
    ((func8850068C)Memmap_GetFragmentVaddr(WidgetTree_AppendChild))(&arg0->unk_2C->unk_00.unk_00, &temp_s0->unk_00.unk_00);

    arg0->unk_30 = mem_pool_alloc(arg3, sizeof(unk_func_8850878C));
    ((func8850878C)Memmap_GetFragmentVaddr(WidgetTree_InitTextLabel))(arg0->unk_30, 8, 8, 0, 0x10);
    arg0->unk_30->unk_38 = -2;
    arg0->unk_30->unk_3C = 0x20;
    ((func8850068C)Memmap_GetFragmentVaddr(WidgetTree_AppendChild))(&temp_s0->unk_00.unk_00, &arg0->unk_30->unk_00.unk_00);
}
#else
void LabPC_BuildMenuTitleLabel(unk_func_88503298* arg0, s32 arg1, s32 arg2, MemoryPool* arg3) {
    s32 i;
    s32 temp_v0;
    s32 var_s1;
    unk_func_885012A4* temp_s0;

    var_s1 = 0;
    for (i = 0; i < 4; i++) {
        temp_v0 = Font_MeasureTextExtent(0x10, 0, Text_GetString(NULL, 0, sPcMenuText, D_88217BF0[i]));
        if (var_s1 < temp_v0) {
            var_s1 = temp_v0;
        }
    }
    var_s1 += 0x10;

    ((func885007CC)Memmap_GetFragmentVaddr(WidgetTree_InitWidget))(&arg0->unk_00, sizeof(unk_func_88503298));
    arg0->unk_00.unk_10.unk_00 = ((0x280 - var_s1) / 2) - arg1;
    arg0->unk_00.unk_10.unk_02 = arg2;

    arg0->unk_2C = mem_pool_alloc(arg3, sizeof(WidgetAnimatedPanel));
    ((func88502274)Memmap_GetFragmentVaddr(WidgetTree_InitAnimatedPanel))(arg0->unk_2C, 0, 0, var_s1, 0x68);
    arg0->unk_2C->unk_00.unk_28 |= 0x200;
    arg0->unk_2C->unk_00.unk_28 |= 0x400;
    arg0->unk_2C->unk_00.unk_28 &= ~1;
    ((func8850068C)Memmap_GetFragmentVaddr(WidgetTree_AppendChild))(&arg0->unk_00.unk_00, &arg0->unk_2C->unk_00.unk_00);

    temp_s0 = mem_pool_alloc(arg3, sizeof(unk_func_885012A4));
    ((func885012A4)Memmap_GetFragmentVaddr(WidgetTree_InitSolidColor))(temp_s0, 0, 0, var_s1, 0x68, D_88217BF8);
    ((func8850068C)Memmap_GetFragmentVaddr(WidgetTree_AppendChild))(&arg0->unk_2C->unk_00.unk_00, &temp_s0->unk_00.unk_00);

    arg0->unk_30 = mem_pool_alloc(arg3, sizeof(unk_func_8850878C));
    ((func8850878C)Memmap_GetFragmentVaddr(WidgetTree_InitTextLabel))(arg0->unk_30, 8, 8, 0, 0x10);
    arg0->unk_30->unk_3C = 0x20;
    ((func8850068C)Memmap_GetFragmentVaddr(WidgetTree_AppendChild))(&temp_s0->unk_00.unk_00, &arg0->unk_30->unk_00.unk_00);
}
#endif

void LabPC_MenuTitleLabel_SetText(unk_func_88503298* arg0, s8* arg1) {
    arg0->unk_30->unk_40 = arg1;
}

#if defined(VERSION_JP)
void LabPC_BuildMenuGridWidget(unk_func_88200FA0_030* arg0, s32 arg1, s32 arg2, s32 arg3, WidgetNode* arg4,
                               MemoryPool* arg5) {
    UNUSED s32 pad[4];
    unk_func_8850B254* sp6C;
    unk_func_8850878C* temp_s1;
    unk_func_885012A4* temp_s0_2;
    unk_func_88503298* temp_s0_3;

    if ((arg3 <= 0) || (arg3 >= 5)) {
        arg3 = 0;
    } else {
        arg3--;
    }

    ((func885007CC)Memmap_GetFragmentVaddr(WidgetTree_InitWidget))(&arg0->unk_00, sizeof(unk_func_88200FA0_030));
    arg0->unk_00.unk_20 = LabPC_MenuGridWidget_HandleInput;
    arg0->unk_00.unk_10.unk_00 = arg1;
    arg0->unk_00.unk_10.unk_02 = arg2;

    arg0->unk_2C = mem_pool_alloc(arg5, sizeof(WidgetAnimatedPanel));
    ((func88502274)Memmap_GetFragmentVaddr(WidgetTree_InitAnimatedPanel))(arg0->unk_2C, 0, 0, 0xC0, 0xA4);
    arg0->unk_2C->unk_00.unk_28 |= 0x200;
    arg0->unk_2C->unk_00.unk_28 |= 0x400;
    arg0->unk_2C->unk_00.unk_28 &= ~1;
    ((func8850068C)Memmap_GetFragmentVaddr(WidgetTree_AppendChild))(&arg0->unk_00.unk_00, &arg0->unk_2C->unk_00.unk_00);

    sp6C = mem_pool_alloc(arg5, sizeof(unk_func_8850B254));
    ((func8850B254)Memmap_GetFragmentVaddr(WidgetTree_InitDashedBorderFrame))(sp6C, 0, 0, 0xC0, 0x18, D_88217C04,
                                                                              D_88217C08);
    ((func8850068C)Memmap_GetFragmentVaddr(WidgetTree_AppendChild))(&arg0->unk_2C->unk_00.unk_00, &sp6C->unk_00.unk_00);

    temp_s1 = mem_pool_alloc(arg5, sizeof(unk_func_8850878C));
    ((func8850878C)Memmap_GetFragmentVaddr(WidgetTree_InitTextLabel))(temp_s1, 8, 0, "えらんでください", 0x10);
    temp_s1->unk_38 = -2;
    temp_s1->unk_3C = 0x1C;
    ((func8850068C)Memmap_GetFragmentVaddr(WidgetTree_AppendChild))(&sp6C->unk_00.unk_00, &temp_s1->unk_00.unk_00);

    temp_s0_2 = mem_pool_alloc(arg5, sizeof(unk_func_885012A4));
    ((func885012A4)Memmap_GetFragmentVaddr(WidgetTree_InitSolidColor))(temp_s0_2, 0, 0x1C, 0xC0, 0x88, D_88217C0C);
    ((func8850068C)Memmap_GetFragmentVaddr(WidgetTree_AppendChild))(&arg0->unk_2C->unk_00.unk_00, &temp_s0_2->unk_00.unk_00);

    PointerList_Initialize(&arg0->unk_38, (void**)sPcMenuItems, 4, 4);

    arg0->unk_30 = mem_pool_alloc(arg5, sizeof(unk_func_88200FA0_030_030));
    ((func885060BC)Memmap_GetFragmentVaddr(WidgetTree_InitPagedGrid))(arg0->unk_30, 0, 4, LabPC_DrawMenuGridCell, 0xC0,
                                                                      0x20, 4, 1, arg5);
    ((func88506384)Memmap_GetFragmentVaddr(WidgetTree_BindPagedGridPage))(arg0->unk_30, &arg0->unk_38, arg5);
    ((func88506BFC)Memmap_GetFragmentVaddr(WidgetTree_SetPagedGridSelection))(arg0->unk_30, arg3);
    ((func8850068C)Memmap_GetFragmentVaddr(WidgetTree_AppendChild))(&temp_s0_2->unk_00.unk_00, &arg0->unk_30->unk_00.unk_00);

    arg0->unk_34 = mem_pool_alloc(arg5, sizeof(unk_func_88503298));
    LabPC_BuildMenuTitleLabel(arg0->unk_34, -0x6E, 0xB4, arg5);
    ((func8850068C)Memmap_GetFragmentVaddr(WidgetTree_AppendChild))(&arg0->unk_00.unk_00, &arg0->unk_34->unk_00.unk_00);
    LabPC_MenuGridWidget_RefreshTitle(arg0, arg3);

    temp_s0_3 = mem_pool_alloc(arg5, sizeof(unk_func_88503298));
    ((func88503298)Memmap_GetFragmentVaddr(WidgetTree_InitVisibilityGateBridge))(temp_s0_3, arg0->unk_2C, arg4);
    ((func8850068C)Memmap_GetFragmentVaddr(WidgetTree_AppendChild))(&arg0->unk_00.unk_00, &temp_s0_3->unk_00.unk_00);
}
#else
void LabPC_BuildMenuGridWidget(unk_func_88200FA0_030* arg0, s32 arg1, s32 arg2, WidgetNode* arg3, MemoryPool* arg4) {
    s32 i;
    s32 j;
    char* temp_s0;
    s32 temp_v0;
    s32 var_s2;
    unk_func_885012A4* temp_s0_2;
    unk_func_8850B254* sp6C;
    UNUSED s32 pad1[3];
    unk_func_88503298* temp_s0_3;
    unk_func_8850878C* temp_s1;

    if ((arg2 <= 0) || (arg2 >= 5)) {
        arg2 = 0;
    } else {
        arg2--;
    }

    var_s2 = Font_MeasureTextExtent(0x10, 0, Text_GetString(NULL, 0, sPcMenuText, 1));

    for (j = 0; j < 4; j++) {
        temp_v0 = Font_MeasureTextExtent(0x10, 0, Text_GetString(NULL, 0, sPcMenuText, D_88217BFC[j]));
        if (var_s2 < temp_v0) {
            var_s2 = temp_v0;
        }
    }
    var_s2 += 0x10;

    ((func885007CC)Memmap_GetFragmentVaddr(WidgetTree_InitWidget))(&arg0->unk_00, sizeof(unk_func_88200FA0_030));
    arg0->unk_00.unk_20 = LabPC_MenuGridWidget_HandleInput;
    arg0->unk_00.unk_10.unk_00 = (0x280 - var_s2) / 2;
    arg0->unk_00.unk_10.unk_02 = arg1;

    arg0->unk_2C = mem_pool_alloc(arg4, sizeof(WidgetAnimatedPanel));
    ((func88502274)Memmap_GetFragmentVaddr(WidgetTree_InitAnimatedPanel))(arg0->unk_2C, 0, 0, var_s2, 0xA4);
    arg0->unk_2C->unk_00.unk_28 |= 0x200;
    arg0->unk_2C->unk_00.unk_28 |= 0x400;
    arg0->unk_2C->unk_00.unk_28 &= ~1;
    ((func8850068C)Memmap_GetFragmentVaddr(WidgetTree_AppendChild))(&arg0->unk_00.unk_00, &arg0->unk_2C->unk_00.unk_00);

    sp6C = mem_pool_alloc(arg4, sizeof(unk_func_8850B254));
    ((func8850B254)Memmap_GetFragmentVaddr(WidgetTree_InitDashedBorderFrame))(sp6C, 0, 0, var_s2, 0x18, D_88217C04,
                                                                              D_88217C08);
    ((func8850068C)Memmap_GetFragmentVaddr(WidgetTree_AppendChild))(&arg0->unk_2C->unk_00.unk_00, &sp6C->unk_00.unk_00);

    temp_s1 = mem_pool_alloc(arg4, sizeof(unk_func_8850878C));
    temp_s0 = Text_GetString(NULL, 0, sPcMenuText, 1);
    ((func8850878C)Memmap_GetFragmentVaddr(WidgetTree_InitTextLabel))(
        temp_s1, (var_s2 - Font_MeasureTextExtent(0x10, 0, temp_s0)) / 2, 0, temp_s0, 0x10);
    temp_s1->unk_3C = 0x1C;
    ((func8850068C)Memmap_GetFragmentVaddr(WidgetTree_AppendChild))(&sp6C->unk_00.unk_00, &temp_s1->unk_00.unk_00);

    PointerList_Allocate(&arg0->unk_38, 4, arg4);

    for (i = 0; i < 4; i++) {
        PointerList_Insert(&arg0->unk_38, Text_GetString(NULL, 0, sPcMenuText, D_88217BFC[i]), i);
    }

    temp_s0_2 = mem_pool_alloc(arg4, sizeof(unk_func_885012A4));
    ((func885012A4)Memmap_GetFragmentVaddr(WidgetTree_InitSolidColor))(temp_s0_2, 0, 0x1C, var_s2, 0x88, D_88217C0C);
    ((func8850068C)Memmap_GetFragmentVaddr(WidgetTree_AppendChild))(&arg0->unk_2C->unk_00.unk_00, &temp_s0_2->unk_00.unk_00);

    arg0->unk_30 = mem_pool_alloc(arg4, sizeof(unk_func_88200FA0_030_030));
    ((func885060BC)Memmap_GetFragmentVaddr(WidgetTree_InitPagedGrid))(arg0->unk_30, 0, 4, LabPC_DrawMenuGridCell,
                                                                      var_s2, 0x20, 4, 1, arg4);
    ((func88506384)Memmap_GetFragmentVaddr(WidgetTree_BindPagedGridPage))(arg0->unk_30, &arg0->unk_38, arg4);
    ((func88506BFC)Memmap_GetFragmentVaddr(WidgetTree_SetPagedGridSelection))(arg0->unk_30, arg2);
    ((func8850068C)Memmap_GetFragmentVaddr(WidgetTree_AppendChild))(&temp_s0_2->unk_00.unk_00, &arg0->unk_30->unk_00.unk_00);

    arg0->unk_34 = mem_pool_alloc(arg4, sizeof(unk_func_88503298));
    LabPC_BuildMenuTitleLabel(arg0->unk_34, arg0->unk_00.unk_10.unk_00, 0xB4, arg4);
    ((func8850068C)Memmap_GetFragmentVaddr(WidgetTree_AppendChild))(&arg0->unk_00.unk_00, &arg0->unk_34->unk_00.unk_00);
    LabPC_MenuGridWidget_RefreshTitle(arg0, arg2);

    temp_s0_3 = mem_pool_alloc(arg4, sizeof(unk_func_88503298));
    ((func88503298)Memmap_GetFragmentVaddr(WidgetTree_InitVisibilityGateBridge))(temp_s0_3, arg0->unk_2C, arg3);
    ((func8850068C)Memmap_GetFragmentVaddr(WidgetTree_AppendChild))(&arg0->unk_00.unk_00, &temp_s0_3->unk_00.unk_00);
}
#endif

#if defined(VERSION_JP)
static Color_RGBA8 D_88217BF8 = { 0xA0, 0x96, 0x64, 0xFF };
static Color_RGBA8 D_88217C04 = { 0x64, 0x96, 0xB4, 0xFF };
static Color_RGBA8 D_88217C08 = { 0x3C, 0x64, 0x78, 0xFF };
static char* sPcMenuItems[] = { "ポケモンのせいり", "どうぐのせいり", "ボックスのせいり", "いちらん" };
static Color_RGBA8 D_88217C0C = { 0xA0, 0x96, 0x64, 0xFF };
static char* sPcMenuDescriptions[] = {
    "ポケモンを　ならべかえる。\nポケモンを　６４カセットに　うつす。\nＧＢカートリッジに　もどす。",
    "てもちのどうぐを　ならべかえる。\nどうぐを　６４カセットに　うつす。\nＧＢカートリッジに　もどす。",
    "ボックスを　ならべかえる。\nポケモンを　ボックスごと　６４に\nうつす。ＧＢカートリッジに　もどす。",
    "もっている　すべての　ポケモンを\nひょうでみながら　レベルをしらべたり\nわざを　おぼえさせたり　できる。",
};
#endif

void LabPC_MenuGridWidget_RefreshTitle(unk_func_88200FA0_030* arg0, s32 arg1) {
#if defined(VERSION_JP)
    LabPC_MenuTitleLabel_SetText(arg0->unk_34, sPcMenuDescriptions[arg1]);
#else
    LabPC_MenuTitleLabel_SetText(arg0->unk_34, Text_GetString(NULL, 0, sPcMenuText, arg1 + 6));
#endif
}

void LabPC_DrawMenuGridCell(s32 arg0, s32 arg1, char* arg2, s32 arg3) {
    static Color_RGBA8 D_88217C10 = { 0xF0, 0xF0, 0xF0, 0xFF };

    Font_BeginTranslucentTextRendering();
    Gfx_SetEnvColor(D_88217C10.r, D_88217C10.g, D_88217C10.b, D_88217C10.a);
    Font_SetActive(0x10, LETTER_SPACING(-2));
    Font_Printf(arg0 + 8, arg1 + 4, arg2);
    Font_EndTexturedTextRendering();
}

s32 LabPC_MenuGridWidget_HandleInput(unk_func_88200FA0_030* arg0, Controller* arg1) {
    s32 sp1C;

    if (arg0->unk_2C->unk_30 & 2) {
        sp1C = arg0->unk_30->unk_00.unk_20(&arg0->unk_30->unk_00, arg1);
        if ((sp1C & 1) && (sp1C & 8)) {
            LabPC_MenuGridWidget_RefreshTitle(arg0, arg0->unk_30->unk_38);
        }
    } else if (!(arg0->unk_2C->unk_00.unk_28 & 1)) {
        sp1C = 2;
    } else {
        sp1C = 1;
    }
    return sp1C;
}

void LabPC_MenuGridWidget_Open(unk_func_88200FA0_030* arg0) {
    arg0->unk_2C->unk_00.unk_28 |= 1;
    arg0->unk_34->unk_2C->unk_00.unk_28 |= 1;
}

void LabPC_MenuGridWidget_Close(unk_func_88200FA0_030* arg0) {
    arg0->unk_2C->unk_2C = 0xB;
    arg0->unk_34->unk_2C->unk_2C = 0xB;
    while (arg0->unk_2C->unk_00.unk_28 & 1) {
        Ui_SendMessageAndPollInput(NULL);
    }
}

s32 LabPC_MenuHandleInput(unk_func_88200FA0_030* arg0, Controller* arg1) {
    s32 var_s0;
    s32 var_s1 = 0;

    LabPC_MenuGridWidget_Open(arg0);

    while (var_s1 == 0) {
        Ui_SendMessageAndPollInput(NULL);
        var_s0 = LabPC_MenuGridWidget_HandleInput(arg0, arg1);
        if (!(var_s0 & 1)) {
            if (arg1->buttonPressed & 0x4000) {
                var_s0 = 0x80000003;
                var_s1 = 1;
            } else if (arg1->buttonPressed & 0x8000) {
                Audio_PlaySoundEffectById(0x1C);
                var_s0 = 1;
                var_s1 = arg0->unk_30->unk_38 + 2;
            }
        }
        ((func8850BC94)Memmap_GetFragmentVaddr(Ui_PlayInputActionSound))(var_s0);
    }
    LabPC_MenuGridWidget_Close(arg0);
    return var_s1;
}

void LabPC_BuildMenuWidget(unk_func_88200FA0* arg0, s32 arg1, s32 arg2, s32 arg3, MemoryPool* arg4) {
    static Color_RGBA8 D_88217C14 = { 0x1E, 0x50, 0x50, 0xFF };
    static Color_RGBA8 D_88217C18 = { 0x00, 0x0A, 0x0A, 0xFF };

    WidgetNode* sp4C;
    unk_func_88500EE4* sp48;
    unk_func_88509A2C* sp44;
    unk_func_88509E34* sp40;

    ((func885007CC)Memmap_GetFragmentVaddr(WidgetTree_InitWidget))(&arg0->unk_00, 0x34);
    arg0->unk_00.unk_10.unk_00 = arg1;
    arg0->unk_00.unk_10.unk_02 = arg2;

    sp4C = mem_pool_alloc(arg4, sizeof(WidgetNode));
    ((func885031E8)Memmap_GetFragmentVaddr(WidgetTree_InitVisibilityGate))(sp4C, 0, 0, 0x280, 0x1E0);
    ((func8850068C)Memmap_GetFragmentVaddr(WidgetTree_AppendChild))(&arg0->unk_00.unk_00, &sp4C->unk_00);

    sp48 = mem_pool_alloc(arg4, sizeof(unk_func_88500EE4));
    ((func88500EE4)Memmap_GetFragmentVaddr(WidgetTree_InitTintedTexture))(sp48, 0, 0, 0x280, 0x1E0, D_88223E48,
                                                                          D_88217C14, D_88217C18);
    ((func8850068C)Memmap_GetFragmentVaddr(WidgetTree_AppendChild))(&sp4C->unk_00, &sp48->unk_00.unk_00);

    arg0->unk_2C = mem_pool_alloc(arg4, sizeof(unk_func_885088F4));
    ((func885088F4)Memmap_GetFragmentVaddr(WidgetTree_InitSlideTransition))(arg0->unk_2C, 0x41, 0x15C, 0xDC);
    if (StageContext_GetFadeMode() == 0) {
        arg0->unk_2C->unk_2C = 5;
    }
    ((func8850068C)Memmap_GetFragmentVaddr(WidgetTree_AppendChild))(&sp4C->unk_00, &arg0->unk_2C->unk_00.unk_00);

    sp44 = mem_pool_alloc(arg4, sizeof(unk_func_88509A2C));
#if defined(VERSION_JP)
    ((func88509A2C)Memmap_GetFragmentVaddr(WidgetTree_InitSaveSlotLabel))(sp44, 0x38, 0x22, GbSave_GetActivePort());
#else
    ((func88509A2C)Memmap_GetFragmentVaddr(WidgetTree_InitSaveSlotLabel))(sp44, 0x38, 0x22, GbSave_GetActivePort(),
                                                                          Text_GetString(NULL, 0, sIdLabelText, 0));
#endif
    ((func8850068C)Memmap_GetFragmentVaddr(WidgetTree_AppendChild))(&arg0->unk_2C->unk_00.unk_00, &sp44->unk_00.unk_00);

    sp40 = mem_pool_alloc(arg4, sizeof(unk_func_88509E34));
    ((func88509E34)Memmap_GetFragmentVaddr(WidgetTree_InitTextMessage))(&sp40->unk_00, 0, 0,
                                                                        LABPC_TEXT(sPcMenuText, 0, "　パソコン"));
    ((func8850068C)Memmap_GetFragmentVaddr(WidgetTree_AppendChild))(&arg0->unk_2C->unk_00.unk_00, &sp40->unk_00.unk_00.unk_00);

    arg0->unk_30 = mem_pool_alloc(arg4, sizeof(unk_func_88200FA0_030));
#if defined(VERSION_JP)
    LabPC_BuildMenuGridWidget(arg0->unk_30, 0xE0, 0x78, arg3, sp4C, arg4);
#else
    LabPC_BuildMenuGridWidget(arg0->unk_30, 0x78, arg3, sp4C, arg4);
#endif
    ((func8850068C)Memmap_GetFragmentVaddr(WidgetTree_AppendChild))(&arg0->unk_00.unk_00, &arg0->unk_30->unk_00.unk_00);

    arg0->unk_00.unk_24(&arg0->unk_00, 1);
}

s32 LabPC_RunWidgetLoop(unk_func_88200FA0* arg0) {
    s32 sp34 = 0;

    while (sp34 == 0) {
        BgStage_DrawFrame();
        ((func885008C4)Memmap_GetFragmentVaddr(WidgetTree_Update))(&arg0->unk_00);
        ((func88500828)Memmap_GetFragmentVaddr(WidgetTree_Draw))(&arg0->unk_00, 0, 0);
        BgStage_AdvanceFrame();
        Ui_ReceiveMessage(&sp34);
    }
    return sp34;
}

void LabPC_MenuThreadEntry(unk_func_88200FA0* arg0) {
    s32 sp24;
    s32 i;

    while (StageContext_GetFadeMode() != 0) {
        Ui_SendMessageAndPollInput(NULL);
    }

    Input_SetRepeatController(gPlayer1Controller);

    sp24 = LabPC_MenuHandleInput(arg0->unk_30, gPlayer1Controller);
    if (sp24 == 1) {
        arg0->unk_2C->unk_2C = 9;
        StageFade_StartFromTransparent(8);

        i = 10;
        while (i-- > 0) {
            Ui_SendMessageAndPollInput(NULL);
        }
    }
    Ui_SendMessageAndPollInput(sp24);

#if !defined(VERSION_JP)
    osStopThread(NULL);
#endif
}

s32 LabPC_ShowMenu(s32 arg0, UNUSED s32 arg1) {
    MemoryPool* sp34;
    void* sp30;
    u8* sp2C;
    func_88002628_sp38* sp28;
    UNUSED s32 pad;
    s32 sp20;

    main_pool_push_state('SLTM');

    sp2C = main_pool_alloc(0x1000, 0);
    sp34 = mem_pool_try_init(0x8000, 0);

#if !defined(VERSION_JP)
    Text_InitStringTables();
    sIdLabelText = Text_GetStringTable(0x2A);
    sPcMenuText = Text_GetStringTable(1);
#endif

    sp30 = mem_pool_alloc(sp34, sizeof(unk_func_88200FA0));
    LabPC_BuildMenuWidget(sp30, 0, 0, arg0, sp34);

    sp28 = ALIGN16((u32)mem_pool_alloc(sp34, sizeof(func_88002628_sp38)));
    osCreateThread(&sp28->thread, 0x32, LabPC_MenuThreadEntry, sp30, sp2C + 0x1000, osGetThreadPri(NULL) - 1);

    Ui_InitInputMessageQueue();
    Input_SetRepeatController(gPlayer1Controller);

    osStartThread(&sp28->thread);

    StageFade_StartFromOpaque(8);
    sp20 = LabPC_RunWidgetLoop(sp30);

    osDestroyThread(&sp28->thread);

    main_pool_pop_state('SLTM');

    if (sp20 == 1) {
        FRAGMENT_LOAD_AND_CALL2(FRAGMENT_PROFESSOR_OAK_LAB, 1, 0);
        return 0;
    }

    if (sp20 == 5) {
        FRAGMENT_LOAD_AND_CALL2(FRAGMENT_LAB_PC_LIST, 1, 0);
        return 0;
    }

    return sp20 - 1;
}
