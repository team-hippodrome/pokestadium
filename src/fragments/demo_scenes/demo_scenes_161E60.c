#include "demo_scenes.h"
#include "src/geo_render.h"
#include "src/model_animation.h"
#include "src/model_animation_events.h"
#include "src/geo_layout.h"
#include "src/display_object_textures.h"
#include "src/model_renderer.h"
#include "src/graphics_textures.h"
#include "src/input.h"
#include "src/ui_graphics.h"
#include "src/save_data.h"
#include "src/text_system.h"
#include "src/jpeg_stream.h"
#include "src/audio_sfx.h"
#include "src/audio_loop_point.h"
#include "src/cry.h"
#include "src/gfx_buffer.h"
#include "src/gfx_rect.h"
#include "src/matrix.h"
#include "src/controller.h"
#include "src/math_util.h"
#include "src/memory.h"
#include "src/stage_loader.h"
#include "src/fragments/minigame_actor_framework/minigame_actor_framework.h"
#include "src/gb_save.h"

extern u8 D_30074E0[];
extern u8 D_30092E0[];
extern u8 D_300B6E0[];
extern u8 D_300B980[];
extern u8 D_300BAD0[];
extern u8 D_300BED0[];
extern u8 D_300C2D0[];

s32 Completion_LightAngleCallbackA(s32, GraphNode*);
s32 Completion_LightAngleCallbackB(s32, GraphNode*);

typedef struct GiftModelPlacement {
    /* 0x00 */ f32 scaleThousandths;
    /* 0x04 */ f32 unk_04;
    /* 0x08 */ f32 offsetY;
    /* 0x0C */ f32 offsetZ;
} GiftModelPlacement; // size = 0x10

typedef struct TextureAnimFrame {
    /* 0x00 */ u8* texture;
    /* 0x04 */ s16 duration;
} TextureAnimFrame; // size = 0x8

typedef struct CompletionBanner {
    /* 0x00 */ s32 pokemonX;
    /* 0x04 */ s32 pokemonY;
    /* 0x08 */ s32 presentX;
    /* 0x0C */ s32 presentY;
    /* 0x10 */ char unk10[0x8];
    /* 0x18 */ s32 colorStep;
    /* 0x1C */ GfxTileParams colors;
} CompletionBanner; // size = 0x4C

typedef struct CompletionScene {
    /* 0x000 */ unk_D_86002F30* anchorModel;
    /* 0x004 */ unk_D_86002F30* giftModel;
    /* 0x008 */ DisplayObject anchorObject;
    /* 0x170 */ DisplayObject giftObject;
    /* 0x2D8 */ s32 oakIsHolding;
    /* 0x2DC */ s32 sceneStep;
    /* 0x2E0 */ char unk2E0[0x4];
    /* 0x2E4 */ s32 stepTimer;
    /* 0x2E8 */ s32 oakHeldSpecies;
    /* 0x2EC */ s32 giftSpecies;
    /* 0x2F0 */ s32 acceptGift;
    /* 0x2F4 */ f32 giftScale;
    /* 0x2F8 */ char unk2F8[0x4];
    /* 0x2FC */ f32 giftOffsetY;
    /* 0x300 */ f32 giftOffsetZ;
    /* 0x304 */ s32 idleCueTimer;
    /* 0x308 */ s32 idleCueActive;
} CompletionScene; // size = 0x30C

typedef struct CompletionDialog {
    /* 0x00 */ s32 state;
    /* 0x04 */ s32 charIndex;
    /* 0x08 */ s32 width;
    /* 0x0C */ s32 height;
    /* 0x10 */ s32 unk_10;
    /* 0x14 */ s16 centerY;
    /* 0x16 */ s16 left;
    /* 0x18 */ s16 awaitingA;
    /* 0x1A */ s16 promptFrameTimer;
    /* 0x1C */ s16 promptFrame;
} CompletionDialog; // size = 0x20

// 4x128 RGBA16 sky gradient for the flying group, light blue at the top to blue at the bottom.
// #CEFFFF to #527BFF
u32 sDioramaSkyGradientTex[] = {
    0xCFFFCFFF, 0xCFFFCFFF, 0xCFFFCFFF, 0xCFFFCFFF, 0xCFFFCFFF, 0xCFFFCFFF, 0xCFFFCFFF, 0xCFFFCFFF, 0xC7FFC7FF,
    0xC7FFC7FF, 0xC7FFC7FF, 0xC7FFC7FF, 0xC7FFC7FF, 0xC7FFC7FF, 0xC7FFC7FF, 0xC7FFC7FF, 0xC7FFC7FF, 0xC7FFC7FF,
    0xC7FFC7FF, 0xC7FFC7FF, 0xC7FFC7FF, 0xC7FFC7FF, 0xC7FFC7FF, 0xC7FFC7FF, 0xC7FFC7FF, 0xC7FFC7FF, 0xC7FFC7FF,
    0xC7BFC7FF, 0xC7FFC7FF, 0xC7FFC7FF, 0xBFFFBFFF, 0xBFFFBFFF, 0xBFBFC7BF, 0xBFBFBFBF, 0xBFBFBFBF, 0xBFBFBFBF,
    0xBFBFBFBF, 0xBFBFBFBF, 0xBFBFBFBF, 0xBFBFBFBF, 0xBFBFBFBF, 0xBFBFBFBF, 0xBFBFBFBF, 0xBF7FBFBF, 0xBFBFBFBF,
    0xBFBFBFBF, 0xBF7FBF7F, 0xBF7FBF7F, 0xB77FB77F, 0xB77FB77F, 0xB77FB77F, 0xB77FB77F, 0xB77FB77F, 0xB77FB77F,
    0xB77FB77F, 0xB77FB77F, 0xB77FB77F, 0xB77FB77F, 0xB77FB77F, 0xB77FB77F, 0xB73FAF3F, 0xB73FAF3F, 0xB73FAF3F,
    0xAF3FB73F, 0xAF3FAF3F, 0xAF3FAF3F, 0xAF3FAF3F, 0xAF3FAF3F, 0xAF3FAF3F, 0xAEFFAF3F, 0xAF3FAF3F, 0xAF3FAF3F,
    0xAF3FAF3F, 0xAF3FAF3F, 0xAEFFAEFF, 0xAEFFAEFF, 0xAEFFAEFF, 0xAF3FAEFF, 0xA6FFA6FF, 0xA6FFA6FF, 0xA6FFA6FF,
    0xA6FFA6FF, 0xA6FFA6BF, 0xA6FFA6FF, 0xA6FFA6BF, 0xA6FFA6FF, 0xA6BFA6BF, 0xA6BFA6BF, 0xA6BF9EBF, 0xA6BF9EBF,
    0xA6BFA6BF, 0xA6BFA6BF, 0x9EBF9EBF, 0x9EBF9EBF, 0x9EBF9EBF, 0x9EBF9EBF, 0x9EBF9EBF, 0x9EBF9EBF, 0x9EBF9EBF,
    0x9E7F9E7F, 0x9E7F9E7F, 0x9E7F9E7F, 0x9E7F9E7F, 0x9E7F9E7F, 0x9E7F9E7F, 0x9E7F9E7F, 0x9E7F9E7F, 0x9E7F9E7F,
    0x967F963F, 0x967F9E3F, 0x967F967F, 0x967F967F, 0x963F963F, 0x963F963F, 0x963F963F, 0x963F963F, 0x963F963F,
    0x963F963F, 0x963F963F, 0x963F963F, 0x963F8E3F, 0x963F8E3F, 0x8E3F8E3F, 0x8E3F8E3F, 0x8E3F963F, 0x8E3F963F,
    0x8DFF8DFF, 0x8DFF8DFF, 0x8DFF8DFF, 0x8DFF8DFF, 0x8DFF8DFF, 0x8DFF8DFF, 0x8DFF8DFF, 0x8DFF8DFF, 0x8DFF8DFF,
    0x8DFF8DFF, 0x8DFF8DBF, 0x8DFF8DBF, 0x8DFF8DFF, 0x8DFF8DFF, 0x85BF85BF, 0x8DBF85BF, 0x85BF85BF, 0x85BF85BF,
    0x85BF85BF, 0x85BF85BF, 0x85BF85BF, 0x85BF85BF, 0x85BF85BF, 0x85BF85BF, 0x85BF7DBF, 0x85BF7DBF, 0x85BF85BF,
    0x85BF85BF, 0x7D7F7DBF, 0x7D7F7DBF, 0x7D7F7D7F, 0x7D7F7D7F, 0x7D7F7D7F, 0x7D7F7D7F, 0x7D7F7D7F, 0x7D7F7D7F,
    0x7D7F7D7F, 0x7D3F7D7F, 0x7D7F7D7F, 0x7D3F7D7F, 0x7D3F7D3F, 0x7D3F7D3F, 0x753F7D3F, 0x7D3F7D3F, 0x753F753F,
    0x753F753F, 0x753F753F, 0x753F753F, 0x753F753F, 0x753F753F, 0x753F753F, 0x753F753F, 0x753F753F, 0x74FF74FF,
    0x74FF753F, 0x74FF74FF, 0x74FF74FF, 0x74FF74FF, 0x6CFF6CFF, 0x6CFF6CFF, 0x6CFF6CFF, 0x6CFF6CFF, 0x6CFF6CFF,
    0x6CFF6CFF, 0x6CFF6CFF, 0x6CFF6CFF, 0x6CBF6CBF, 0x6CBF6CBF, 0x6CBF6CBF, 0x6CBF6CBF, 0x6CBF6CBF, 0x6CBF6CBF,
    0x6CBF6CBF, 0x64BF64BF, 0x64BF6CBF, 0x64BF64BF, 0x64BF64BF, 0x64BF64BF, 0x64BF64BF, 0x64BF64BF, 0x647F647F,
    0x647F647F, 0x647F647F, 0x647F647F, 0x647F647F, 0x647F647F, 0x647F647F, 0x647F647F, 0x647F647F, 0x647F647F,
    0x5C7F5C7F, 0x5C3F5C7F, 0x5C7F5C7F, 0x5C3F5C7F, 0x5C3F5C3F, 0x5C3F5C7F, 0x5C3F5C3F, 0x5C3F5C7F, 0x5C3F5C3F,
    0x5C3F5C3F, 0x5C3F5C3F, 0x5C3F5C3F, 0x5C3F5C3F, 0x5C3F5C3F, 0x5C3F5C3F, 0x5C3F5C3F, 0x5C3F5C3F, 0x5C3F5C3F,
    0x5C3F5C3F, 0x5C3F5C3F, 0x543F543F, 0x53FF543F, 0x543F543F, 0x543F543F, 0x53FF53FF, 0x53FF53FF, 0x53FF53FF,
    0x53FF53FF, 0x53FF53FF, 0x53FF53FF, 0x53FF53FF, 0x53FF53FF, 0x53FF53FF, 0x53FF53FF, 0x53FF53FF, 0x53FF53FF,
    0x53FF53FF, 0x53FF53FF, 0x53FF53FF, 0x53FF53FF,
};
// Camera keyframes for groups 0-3 of the boot diorama.
// The first two camera moves are slower in JP.
#ifdef VERSION_JP
#define DIORAMA_SHOT0_SPEED 4.0f
#define DIORAMA_SHOT1_SPEED 3.0f
#else
#define DIORAMA_SHOT0_SPEED 4.400000095367432f
#define DIORAMA_SHOT1_SPEED 3.299999952316284f
#endif

DioramaAnimData sDioramaAnimData[] = {
    {
        0,
        16384,
        0,
        -5824,
        3640,
        240.00001525878906f,
        175.0f,
        0,
        -16384,
        0,
        0,
        0,
        0.0f,
        85.0f,
        DIORAMA_SHOT0_SPEED,
        0.0f,
        255.0f,
    },
    {
        0,
        -16384,
        0,
        -6370,
        -3640,
        175.0f,
        155.0f,
        0,
        16384,
        0,
        0,
        0,
        0.0f,
        60.000003814697266f,
        DIORAMA_SHOT1_SPEED,
        0.0f,
        255.0f,
    },
    {
        0,
        0,
        0,
        3276,
        0,
        875.0f,
        325.0f,
        0,
        0,
        0,
        3276,
        0,
        875.0f,
        325.0f,
        20.0f,
        0.0f,
        255.0f,
    },
    {
        0,
        0,
        0,
        -3276,
        0,
        875.0f,
        325.0f,
        0,
        0,
        0,
        -3276,
        0,
        875.0f,
        325.0f,
        20.0f,
        0.0f,
        255.0f,
    },
    {
        0,
        0,
        0,
        0,
        0,
        0.0f,
        325.0f,
        0,
        0,
        0,
        0,
        0,
        0.0f,
        325.0f,
        0.0f,
        0.0f,
        255.0f,
    },
};
// Camera focus and light settings for groups 0-4. Group 3 (water) has a blue light tint
// (#9B9BFF) that rotates 1820 (0x71C) per frame.
DioramaPresetData sDioramaPresetData[] = {
    {
        { 0.0f, 60.0f, 0.0f },
        -12743,
        3640,
        0x00FF,
        0x00FF,
        0x00FF,
        0x0032,
        0,
        0,
    },
    {
        { 0.0f, 60.0f, 0.0f },
        -12743,
        -3640,
        0x00FF,
        0x00FF,
        0x00FF,
        0x0032,
        0,
        0,
    },
    {
        { 0.0f, 60.0f, 0.0f },
        10922,
        5461,
        0x00FF,
        0x00FF,
        0x00FF,
        0x001E,
        0,
        0,
    },
    {
        { 0.0f, 60.0f, 0.0f },
        0,
        0,
        0x009B,
        0x009B,
        0x00FF,
        0x0032,
        1820,
        1820,
    },
    {
        { 0.0f, 60.0f, 0.0f },
        7281,
        7281,
        0x00FF,
        0x00FF,
        0x00FF,
        0x0032,
        0,
        0,
    },
};
// Group 0: Blastoise, Rhydon, Kangaskhan, Machoke. Model 152 (0x98) ends each list.
static DioramaObjectDef sDioramaObjDefGroundGroupA[] = {
    { { 240.0f, 0.0f, 0.0f }, 9, 2, 0, 0 },    { { 160.0f, 0.0f, 0.0f }, 112, 2, 0, 0 },
    { { 80.0f, 0.0f, 0.0f }, 115, 2, 0, 0 },   { { 10.0f, 0.0f, 10.0f }, 67, 2, 0, 0 },
    { { -140.0f, 0.0f, 0.0f }, 152, 2, 0, 0 },
};
// Group 1: Nidoking, Sandslash, Scyther, Kabutops.
static DioramaObjectDef sDioramaObjDefGroundGroupB[] = {
    { { -10.0f, 0.0f, 10.0f }, 34, 2, 0, 0 },     { { -60.0f, 0.0f, 20.0f }, 28, 2, 0, 0 },
    { { -120.0f, 10.0f, -30.0f }, 123, 2, 0, 0 }, { { -180.0f, 0.0f, 0.0f }, 141, 2, 0, 0 },
    { { -140.0f, 0.0f, 0.0f }, 152, 2, 0, 0 },
};
// Group 2, over the clouds: Pidgeot, Fearow, Aerodactyl, Charizard.
static DioramaObjectDef sDioramaObjDefFlyingGroup[] = {
    { { 0.0f, -100.0f, -750.0f }, 18, 2, 0, 0 },  { { -35.0f, 40.0f, -350.0f }, 22, 2, 0, 0 },
    { { 78.0f, -50.0f, -150.0f }, 142, 2, 0, 0 }, { { -18.0f, -30.0f, 450.0f }, 6, 2, 10, 0 },
    { { -140.0f, 0.0f, 0.0f }, 152, 2, 0, 0 },
};
// Group 3, over the water: Seaking, Dewgong, Goldeen, Tentacruel.
static DioramaObjectDef sDioramaObjDefWaterGroup[] = {
    { { 0.0f, 30.0f, -900.0f }, 119, 2, 0, 0 },   { { 15.0f, 10.0f, -250.0f }, 87, 2, 0, 0 },
    { { -38.0f, 20.0f, -550.0f }, 118, 2, 0, 0 }, { { 18.0f, 30.0f, 150.0f }, 73, 2, 0, 0 },
    { { -140.0f, 0.0f, 0.0f }, 152, 2, 0, 0 },
};
// Group 4, the finale: a single model 0xD7 played with its event track.
static DioramaObjectDef sDioramaObjDefFinaleGroup[] = {
    {
        { 0.0f, 0.0f, 0.0f },
        0xD7,
        0,
        0x0000,
        0x0000,
    },
    {
        { -140.0f, 0.0f, 0.0f },
        0x98,
        2,
        0x0000,
        0x0000,
    },
    {
        { 0.0f, 0.0f, 0.0f },
        0x00,
        0,
        0x0000,
        0x0000,
    },
};

static s32 pad_D_86B0C4BC[3] = { 0, 0, 0 };

DioramaObjectDef* sDioramaObjectDefs[] = {
    sDioramaObjDefGroundGroupA,          sDioramaObjDefGroundGroupB,           sDioramaObjDefFlyingGroup,
    sDioramaObjDefWaterGroup, sDioramaObjDefFinaleGroup, NULL,
};

// 32x32 IA16 cloud texture for the layer under the flying group.
static u32 sDioramaCloudTexture[] = {
    0xE4FFE4FF, 0xE4FFE4FF, 0xE4FFE4FF, 0xE4FFE4FF, 0xE4FFE4FF, 0xE4FFE4FF, 0xE4FFE4FF, 0xE4FFE4FF, 0xE4FFE4FF,
    0xE6FFEEFF, 0xF8FEFFFB, 0xFFD3FB4D, 0xF309E701, 0xD405C12D, 0xBAA1C5E9, 0xD7F9E2FF, 0xE4FFE4FF, 0xE4FFE4FF,
    0xE5FFE5FF, 0xE5FFE4FF, 0xE4FFE4FF, 0xE4FFE4FF, 0xE4FFE4FF, 0xE4FFE4FF, 0xE5FFE6FF, 0xEAFFF2FF, 0xFCFFFFFC,
    0xFFDBFC62, 0xF214E409, 0xD114BE45, 0xB8A9C5ED, 0xD8FBE2FF, 0xE4FFE6FF, 0xEAFFEEFF, 0xF1FFF2FF, 0xEFFFEBFF,
    0xE7FFE5FF, 0xE5FFE5FF, 0xE4FFE4FF, 0xE5FFE7FF, 0xEAFFEFFF, 0xF3FFF9FF, 0xFFFFFFFC, 0xFFDAFF7A, 0xF336E227,
    0xCD3CBB71, 0xB9B8C7EF, 0xDAFFE3FF, 0xE6FFEDFF, 0xF8FFFFFF, 0xFFFFFFFF, 0xFDFFF6FF, 0xF2FFEFFF, 0xEFFFEDFF,
    0xE8FFE4FF, 0xE6FFEDFF, 0xF4FFFAFF, 0xFCFFFFFF, 0xFFFEFFFF, 0xFFCFFF89, 0xF155DE4B, 0xC963BA93, 0xBBCACAF4,
    0xDBFFE4FF, 0xEBFFFBFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFEFFF8FF, 0xF7FFF8FF, 0xF9FFF4FF, 0xEAFFE5FF, 0xE9FFF6FF,
    0xFDFFFEFF, 0xFFFFFFFF, 0xFFFEFFE9, 0xFFB9FB90, 0xEC72D96D, 0xC685BBAF, 0xBFDCCDFB, 0xDDFFE4FF, 0xF6FFFFFF,
    0xFFFFFFEF, 0xFFCAFEC4, 0xF3D5F0EE, 0xF2FFF5FF, 0xF5FFEFFF, 0xE6FFE3FF, 0xEDFFF9FF, 0xFEFFFEFF, 0xFEFFFFFF,
    0xFFFFFFD1, 0xFFA4F58D, 0xE781D787, 0xC7A1BFC9, 0xC6EFD3FD, 0xDFFFE4FF, 0xFFFFFFFF, 0xFFF9FFB7, 0xFF9BF09E,
    0xE8B3E6CB, 0xE9DEEAEE, 0xE9FAE5FF, 0xE1FFE3FF, 0xECFFF6FF, 0xFCFFFDFF, 0xFDFFFCFF, 0xFFFAFFC6, 0xFB9AF086,
    0xE685DA91, 0xCEB1C9D9, 0xCFF7DAFF, 0xE4FFE9FF, 0xFFFFFFFC, 0xFFCAFF93, 0xF57FE889, 0xE39BE0B4, 0xDFCDDEDE,
    0xDEEFDEFF, 0xDEFFE2FF, 0xE8FFEFFF, 0xF3FFF5FF, 0xF4FFF6FF, 0xFBFFFCC8, 0xF79AEE80, 0xE77BE086, 0xD9A7D6D2,
    0xDBF7E6FD, 0xEFFFF4FF, 0xFFFDFFDA, 0xFFA0FF79, 0xED71E478, 0xDF89D9A1, 0xD6C2D5DE, 0xD8F2DBFF, 0xDEFFE2FF,
    0xE4FFE7FF, 0xE7FFE8FF, 0xEAFFF0FF, 0xF6FEF8D6, 0xF4A3EE81, 0xE973E674, 0xE38AE1B3, 0xE6E2F0FA, 0xFBFDFFFF,
    0xFFD6FFB0, 0xFF84F16B, 0xE367DA6F, 0xD37FCC9C, 0xC8C2CAE7, 0xD2FFD9FF, 0xDEFFDFFF, 0xDFFFDEFF, 0xDDFFDFFF,
    0xE3FFEAFF, 0xF1FFF4ED, 0xF0B6EB8F, 0xE875E86A, 0xE66DE488, 0xE8AFF1D1, 0xFDE3FFEB, 0xFDA6FF8F, 0xF577E06B,
    0xD073C481, 0xBC98BAB6, 0xBBDEC2FF, 0xCDFFD9FF, 0xDEFFDDFF, 0xDAFFD8FF, 0xD7FFD8FF, 0xDEFFE5FF, 0xEBFFEEFE,
    0xEBD5E6A9, 0xE389E273, 0xDF6ADD75, 0xDF87E995, 0xF599FC9B, 0xF56DF46F, 0xE473CD7E, 0xBA94B8B5, 0xBBD7C1F7,
    0xC7FFD0FF, 0xD9FFE2FF, 0xE3FFDEFF, 0xD8FFD4FF, 0xD3FFD7FF, 0xE1FFE8FF, 0xEBFFEBFF, 0xE7FFE2D3, 0xDDAFD992,
    0xD784D67C, 0xD972E266, 0xEC58F14F, 0xEF40E957, 0xD673BF95, 0xB7BDBBE9, 0xC6FADBFF, 0xECFFF2FF, 0xF2FFF4FF,
    0xEFFFE4FF, 0xDBFFD5FF, 0xD5FFE1FF, 0xF1FFF6FF, 0xF2FFF0FF, 0xEDFFE4FE, 0xDAE4D5C7, 0xD7AEDA8E, 0xDE6DE44F,
    0xEA36EC2E, 0xEC2BE34A, 0xD075BBA9, 0xB8D9C3F6, 0xE2FFF8FF, 0xFEFFFEFF, 0xFEFFFFFF, 0xF9FFEAFF, 0xDDFFD8FF,
    0xDAFFEAFF, 0xFBFFFEFF, 0xFAFFF8FF, 0xF8FFEEFF, 0xDFFFDBFB, 0xDFD6E4A7, 0xE872EB47, 0xEC2AEB20, 0xE925E044,
    0xD174C3AD, 0xC5E2D8FA, 0xF3FEFEFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFBF7EAFC, 0xDDFFD8FF, 0xDCFFEAFF, 0xFAFFFEFF,
    0xFCFFFCFF, 0xFDFFF5FF, 0xEAFFE4FF, 0xE7F7ECC4, 0xF084F04A, 0xEE26EB18, 0xE722E13B, 0xD867D1A4, 0xD4DEE5F8,
    0xF6FEFEFF, 0xFFFFFFFF, 0xFFFAFFDC, 0xF8CDE7DC, 0xDCFED7FF, 0xD9FFE5FF, 0xF6FFFDFF, 0xFCFFFDFF, 0xFDFFFAFF,
    0xF4FFECFF, 0xECFFEFE7, 0xF3A2F45C, 0xF02EEB1B, 0xE421E12C, 0xDB4CD880, 0xDCC2E9F1, 0xF6FDFFFB, 0xFFF3FFE2,
    0xFFBAFF99, 0xF191E2AD, 0xD7E4D3FE, 0xD4FFDFFF, 0xEEFFF6FF, 0xFCFFFFFF, 0xFFFFFEFF, 0xFCFFF5FF, 0xF2FFF4FC,
    0xF7D2F885, 0xF24AEA2C, 0xE21FDF1B, 0xDA30D85C, 0xDD9CE8D0, 0xF7E1FFDD, 0xFFBBFF8E, 0xFF63F644, 0xE842DA6F,
    0xD1BCCEFA, 0xD1FFDAFF, 0xE9FFF5FF, 0xFCFFFFFF, 0xFFFFFFFF, 0xFEFFFBFF, 0xFAFFF8FF, 0xFCEEFCAB, 0xF471E748,
    0xDE1CDD10, 0xDA1DDA43, 0xDF7EE8AC, 0xF3B7FBA5, 0xFF79FC44, 0xF61FEC10, 0xE00ED336, 0xCBA0CAF4, 0xD1FEDEFF,
    0xEEFFF8FF, 0xFDFFFEFF, 0xFFFFFFFF, 0xFDFFFEFF, 0xFDFFF9FF, 0xFBFEFCBE, 0xF487E656, 0xDB20D916, 0xD625D647,
    0xDA76E295, 0xEB9BF184, 0xF358F127, 0xEC0BE404, 0xD908CD32, 0xC59FC8F4, 0xD5FEE7FF, 0xF8FFFFFF, 0xFFFFFFFF,
    0xFFFFFDFC, 0xFCFCFBFF, 0xFAFFF6FF, 0xF9FFFBD4, 0xF692E85C, 0xDA29D62A, 0xD041CE69, 0xD18BD89B, 0xE099E581,
    0xE85AE62D, 0xE310DD0D, 0xD220C75D, 0xC1BDC8F8, 0xDBFFF1FF, 0xFFFFFFFF, 0xFFFBFFE5, 0xFFD9FFD4, 0xFEE9FBF9,
    0xF8FFF7FE, 0xFBFEFFDF, 0xFD92EC56, 0xDD31D342, 0xC867C496, 0xC8B2CFB9, 0xD6B1DA9B, 0xDD78DD50, 0xDB33D437,
    0xCA5EC09F, 0xBFEACBFD, 0xE2FFF8FF, 0xFFFFFFE0, 0xFFBCFF95, 0xFF6BFF57, 0xFF71FDAE, 0xFBDEFDF6, 0xFFF3FFBA,
    0xFF6AF43F, 0xDD38CE5C, 0xC08FBCC7, 0xC1E7C9E7, 0xCFDBD3C6, 0xD6A9D68B, 0xD378CC83, 0xC2A7BCDB, 0xC0FED1FF,
    0xE7FFFCFF, 0xFFECFFBB, 0xFF8DFD50, 0xF817F708, 0xF619F750, 0xFA85FF9B, 0xFF9BFF69, 0xFF2FF826, 0xD842C677,
    0xBAB1BBEC, 0xC4FECDFE, 0xD1FBD4F5, 0xD6E2D3CC, 0xCDC1C5C9, 0xBEE2BDFF, 0xC5FFD6FF, 0xE9FFF8FF, 0xFCE3FAB2,
    0xF57EEF34, 0xEB05EA00, 0xEC04ED25, 0xF039F63C, 0xFD42FF25, 0xFD10F21A, 0xCC57BB93, 0xB7CDBDF9, 0xCBFFD5FF,
    0xDAFFDEFF, 0xDEFFD8FC, 0xCEF6C5FD, 0xC0FFC2FF, 0xCCFFDAFF, 0xE7FFEEFF, 0xEFF4EDC3, 0xEA8BE642, 0xE30AE201,
    0xE307E314, 0xE30EE60B, 0xEA15EC0C, 0xE908E421, 0xBD7AB7B7, 0xB7E8C2FE, 0xD3FFDEFF, 0xE5FFEAFF, 0xE9FFE0FF,
    0xD4FFCAFF, 0xC7FFCBFF, 0xD2FFDBFF, 0xE2FFE5FF, 0xE4FFE4EF, 0xE3B9E176, 0xDF35DE1A, 0xDD17DB0D, 0xD906D906,
    0xD913D715, 0xD415D23C, 0xB7B1B7DF, 0xBAF9CBFF, 0xDBFFE5FF, 0xEDFFF3FF, 0xF2FFE8FF, 0xD9FFD0FF, 0xCEFFD2FF,
    0xD7FFDCFF, 0xDFFFE0FF, 0xE0FFE1FF, 0xE2F1E2B8, 0xE07FDD54, 0xDC2ADA0F, 0xD70ED318, 0xD031CA44, 0xC347C170,
    0xBEE6BDFA, 0xC7FED6FF, 0xE1FFEAFF, 0xF2FFF7FF, 0xF5FFE8FF, 0xD8FFD1FF, 0xD2FFD7FF, 0xDCFFE0FF, 0xE0FFE0FF,
    0xE2FFE4FF, 0xE7FFE9F1, 0xE7BAE382, 0xE047DD29, 0xD72AD143, 0xCA6BC185, 0xB99ABAB7, 0xCEFCCFFF, 0xD6FFDDFF,
    0xE4FFE9FF, 0xEFFFF2FF, 0xEEFFDFFF, 0xD1FFCCFF, 0xD2FFDAFF, 0xE1FFE3FF, 0xE3FFE3FF, 0xE5FFE9FF, 0xEEFFF1FF,
    0xF1D8ED96, 0xE851E22F, 0xD830CD57, 0xC48DBCB3, 0xB7CFBDE8, 0xDCFFDDFF, 0xE0FFE2FF, 0xE4FFE4FF, 0xE5FFE3FF,
    0xDEFFD3FF, 0xC9FFC9FF, 0xD3FFDDFF, 0xE3FFE4FF, 0xE4FFE4FF, 0xE6FFEBFF, 0xF2FFF8FC, 0xF9DFF589, 0xEE36E416,
    0xD61BC953, 0xC099BBC7, 0xBCE5C6F8, 0xE3FFE4FF, 0xE4FFE4FF, 0xE4FFE2FF, 0xDEFFDAFF, 0xD5FFCDFF, 0xC8FFCCFF,
    0xD8FFE1FF, 0xE4FFE4FF, 0xE4FFE4FF, 0xE6FFECFF, 0xF4FFFBFC, 0xFDDBF970, 0xF120E50B, 0xD713C84B, 0xBF9DBED3,
    0xC4EFCFFC, 0xE4FFE4FF, 0xE4FFE4FF, 0xE4FFE3FF, 0xE2FFE1FF, 0xDFFFD9FF, 0xD4FFD7FF, 0xDEFFE4FF, 0xE4FFE4FF,
    0xE4FFE4FF, 0xE5FFECFF, 0xF6FEFDFB, 0xFFDCFC6C, 0xF11DE50A, 0xD611C849, 0xC2A3C5DD, 0xCDF7D9FE,
};

static unk_D_86002F34_018 sDioramaCloudTextureInfo = {
    0x03, unk_D_86002F34_018_GFX_TYPE_2, 32, 32, 0x0400, sDioramaCloudTexture,
};

static Gfx sDioramaCloudTextureSetupDL[] = {
    gsDPSetTile(G_IM_FMT_IA, G_IM_SIZ_16b, 0, 0x0000, G_TX_LOADTILE, 0, G_TX_MIRROR | G_TX_WRAP, 5, G_TX_NOLOD,
                G_TX_MIRROR | G_TX_WRAP, 5, G_TX_NOLOD),
    gsDPLoadSync(),
    gsDPLoadBlock(G_TX_LOADTILE, 0, 0, 1023, 256),
    gsDPPipeSync(),
    gsDPSetTile(G_IM_FMT_IA, G_IM_SIZ_16b, 8, 0x0000, G_TX_RENDERTILE, 0, G_TX_MIRROR | G_TX_WRAP, 5, G_TX_NOLOD,
                G_TX_MIRROR | G_TX_WRAP, 5, G_TX_NOLOD),
    gsDPSetTileSize(G_TX_RENDERTILE, 0, 0, 0x007C, 0x007C),
    gsSPEndDisplayList(),
};
static Vtx sDioramaCloudVertices[] = {
    VTX(-3000, -9000, 0, 1024, -2048, 0xFF, 0xFF, 0xFF, 0xFF),
    VTX(-3000, -3000, 0, 1024, -1024, 0xFF, 0xFF, 0xFF, 0xFF),
    VTX(-9000, -3000, 0, 0, -1024, 0xFF, 0xFF, 0xFF, 0xFF),
    VTX(-9000, -9000, 0, 0, -2048, 0xFF, 0xFF, 0xFF, 0xFF),
    VTX(-3000, 3000, 0, 1024, 0, 0xFF, 0xFF, 0xFF, 0xFF),
    VTX(-9000, 3000, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF),
    VTX(-3000, 9000, 0, 1024, 1024, 0xFF, 0xFF, 0xFF, 0xFF),
    VTX(-9000, 9000, 0, 0, 1024, 0xFF, 0xFF, 0xFF, 0xFF),
    VTX(3000, 3000, 0, 2048, 0, 0xFF, 0xFF, 0xFF, 0xFF),
    VTX(9000, 3000, 0, 3072, 0, 0xFF, 0xFF, 0xFF, 0xFF),
    VTX(9000, 9000, 0, 3072, 1024, 0xFF, 0xFF, 0xFF, 0xFF),
    VTX(3000, 9000, 0, 2048, 1024, 0xFF, 0xFF, 0xFF, 0xFF),
    VTX(3000, -3000, 0, 2048, -1024, 0xFF, 0xFF, 0xFF, 0xFF),
    VTX(9000, -3000, 0, 3072, -1024, 0xFF, 0xFF, 0xFF, 0xFF),
    VTX(3000, -9000, 0, 2048, -2048, 0xFF, 0xFF, 0xFF, 0xFF),
    VTX(9000, -9000, 0, 3072, -2048, 0xFF, 0xFF, 0xFF, 0xFF),
};
static Gfx sDioramaCloudDrawDL[] = {
    gsSPClearGeometryMode(G_LIGHTING),
    gsDPSetCombineLERP(TEXEL1, TEXEL0, ENV_ALPHA, TEXEL0, TEXEL1, TEXEL0, ENVIRONMENT, TEXEL0, COMBINED, 0, SHADE, 0,
                       COMBINED, 0, PRIMITIVE, 0),
    gsDPSetEnvColor(255, 255, 255, 125),
    gsDPSetFogColor(191, 248, 255, 255),
    gsSPFogPosition(995, 1000),
    gsSPVertex(sDioramaCloudVertices, 16, 0),
    gsSPSetGeometryMode(G_CULL_BACK | G_FOG),
    gsSP2Triangles(0, 1, 2, 0, 0, 2, 3, 0),
    gsSP2Triangles(1, 4, 5, 0, 1, 5, 2, 0),
    gsSP2Triangles(4, 6, 7, 0, 4, 7, 5, 0),
    gsSP2Triangles(8, 9, 10, 0, 8, 10, 11, 0),
    gsSP2Triangles(8, 12, 13, 0, 8, 13, 9, 0),
    gsSP2Triangles(12, 14, 15, 0, 12, 15, 13, 0),
    gsSP2Triangles(6, 4, 8, 0, 6, 8, 11, 0),
    gsSP2Triangles(4, 1, 12, 0, 4, 12, 8, 0),
    gsSP2Triangles(1, 0, 14, 0, 1, 14, 12, 0),
    gsSPSetGeometryMode(G_FOG | G_LIGHTING),
    gsSPEndDisplayList(),
};
static u8 sDioramaTileAttr0[] = {
    0x00, 0x03, 0x00, 0x02, 0x00, 0x20, 0x00, 0x20, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x05, 0x00, 0x05, 0x00, 0x0F, 0x00, 0x0F,
};
static u8 sDioramaTileAttr1[] = {
    0x00, 0x03, 0x00, 0x02, 0x00, 0x20, 0x00, 0x20, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x05, 0x00, 0x05, 0x00, 0x00, 0x00, 0x00,
};
static u8 sDioramaTileMisc0[] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF, 0xFC, 0x00, 0x01, 0x00, 0x00,
};
static u8 sDioramaTileMisc1[] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF, 0xFC, 0x00, 0x01, 0x00, 0x00,
};
static u8* sDioramaTileAttrTable0[] = {
    sDioramaCloudTexture, sDioramaTileAttr0, sDioramaTileMisc0, NULL, NULL, NULL, NULL, NULL,
};
static u8* sDioramaTileAttrTable1[] = {
    sDioramaCloudTexture, sDioramaTileAttr1, sDioramaTileMisc1, NULL, NULL, NULL, NULL, NULL,
};
static unk_D_86002F34_000_014 sDioramaCloudTileAttrSet = {
    sDioramaTileAttrTable0,
    sDioramaTileAttrTable1,
};

static u32 sDioramaCloudMeshLayout[] = {
    0x09000000,
    0x05000000,
    0x09000000,
    0x05000000,
    0x09000000,
    0x05000000,
    0x13000005,
    0x03E303E8,
    0x2309FFFF,
    (u32)sDioramaCloudTextureSetupDL,
    0x0000FFFF,
    0xFFFFFFFF,
    0x22050000,
    0x00000000,
    0x08000000,
    0x810001D0,
    (u32)&sDioramaCloudTileAttrSet,
    0x22050000,
    (u32)sDioramaCloudDrawDL,
    0x06000000,
    0x06000000,
    0x06000000,
    0x04000000,
};

u32 sDioramaCloudLayerLayout[] = {
    0x17000001,
    0x00000010,
    &sDioramaCloudTextureInfo,
    0x00000000,
    sDioramaCloudVertices,
    0x05000000,
    0x1C000000,
    0x00008000,
    0x00008000,
    0x00008000,
    0x05000000,
    0x03000000,
    sDioramaCloudMeshLayout,
    0x06000000,
    0x06000000,
    0x01000000,
    0x00000000,
};

// 32x32 RGBA16 water surface texture for the water group.
static u32 sDioramaWaterTexture[] = {
    0x322B3AB3, 0x63B77C77, 0x5B73322F, 0x21ED21ED, 0x21EB21AB, 0x21A919A9, 0x19A921A9, 0x19A51963, 0x29E93A71,
    0x42F16BF1, 0x84735B2B, 0x3A2729E5, 0x2161215F, 0x21A52A2D, 0x29E7191B, 0x191B29E1, 0x32335B79, 0x747963B7,
    0x2A2F116D, 0x19AD21AD, 0x21AB1167, 0x112508E3, 0x09231123, 0x08DF08DD, 0x196729ED, 0x3A29636B, 0x63AD4269,
    0x29A51963, 0x19631121, 0x11211963, 0x1965111F, 0x10DB2165, 0x5BB96BF9, 0x53773273, 0x19B119AF, 0x19AD19A9,
    0x19671967, 0x08E108DF, 0x08DD08DB, 0x089B08DF, 0x19A929EB, 0x5B718475, 0x743563B5, 0x4AF13A6D, 0x29EB21A9,
    0x21A921A7, 0x29E721A5, 0x19633A6F, 0x743963B9, 0x53773275, 0x117121F1, 0x116908E3, 0x111F111D, 0x00990899,
    0x191D10DB, 0x08DB1965, 0x29EB5B71, 0x953B8CBB, 0x6BF95BB7, 0x4B353A6F, 0x21EB1967, 0x196929ED, 0x4AF15331,
    0x42B163F9, 0x74395379, 0x53795379, 0x327319AF, 0x112708DF, 0x08DD08DB, 0x00570055, 0x089910DB, 0x11232A2B,
    0x533384B9, 0x84BB5BB9, 0x4AF73AB3, 0x29ED19A7, 0x19671125, 0x11231125, 0x29ED5B75, 0x6C397C7B, 0x5B773235,
    0x3A754AF7, 0x53773AB5, 0x19AD1125, 0x08DF10DD, 0x08DB0099, 0x08DD1121, 0x21E93AAF, 0x63B57439, 0x53393AB7,
    0x327329ED, 0x19691167, 0x11251123, 0x11231125, 0x11693271, 0x63B77439, 0x3AB521F3, 0x21F321F3, 0x327542F5,
    0x3AB321AD, 0x19671965, 0x19651165, 0x196519A7, 0x29EB3AAF, 0x74377439, 0x42B742F7, 0x42F73273, 0x19AF1169,
    0x11271167, 0x11671127, 0x19AB21AD, 0x3A715B75, 0x29EF19B1, 0x19B319B1, 0x19B12A33, 0x32733273, 0x21EF19AD,
    0x196B19AB, 0x19AB19AB, 0x3AB18CB7, 0xB5FB63B7, 0x3AB75379, 0x533942B7, 0x21F3116D, 0x112919AD, 0x21AD1969,
    0x21AB1969, 0x19A93A6F, 0x21A9116D, 0x19AF116F, 0x19AF21F1, 0x2A333273, 0x3AB33AB1, 0x3A7142B1, 0x4AF163B3,
    0x94F9C67D, 0xBE3B5373, 0x19B13275, 0x4AF742B7, 0x327719B1, 0x21F12A33, 0x2A3119A9, 0x196508DF, 0x08E121A5,
    0x2163116B, 0x116D196D, 0x19AD19AF, 0x19AF21F1, 0x32714AF3, 0x63B58CB7, 0xA579BE3B, 0xCE7DCEBD, 0x9D773A6F,
    0x116D116F, 0x21F53277, 0x3AB72A35, 0x327742F7, 0x32731969, 0x111F08DB, 0x08D9195D, 0x19610925, 0x11271967,
    0x196919AB, 0x196D19AD, 0x19AD29ED, 0x326F4AF1, 0x6BF58CB7, 0x9D79ADB9, 0x5B7119A9, 0x196B19AF, 0x19B12A37,
    0x42F94AF9, 0x53395337, 0x2A311167, 0x08DB10D5, 0x0895191B, 0x191908DB, 0x111D1121, 0x19251967, 0x19651965,
    0x11651167, 0x196719A9, 0x21EB2A2D, 0x3A6F5331, 0x2A291167, 0x196B21AF, 0x197121F5, 0x42F963FB, 0x6C3B5337,
    0x21F11167, 0x08DB10D7, 0x08951919, 0x191710D9, 0x111D10DF, 0x11211123, 0x1121111F, 0x10DD08DD, 0x08DF1123,
    0x11251167, 0x196919AB, 0x21A91967, 0x1169116D, 0x116F19B5, 0x3AB76BFB, 0x7C7B5B79, 0x327519AB, 0x1123111F,
    0x111F215B, 0x19170893, 0x08DB1121, 0x11251125, 0x11231121, 0x112108DB, 0x08950897, 0x08DD0923, 0x112519A9,
    0x21AB21AB, 0x0927112B, 0x19AF19B3, 0x2A7763BB, 0x84BB5377, 0x327521EF, 0x21ED1167, 0x1965219F, 0x19590891,
    0x08D7111F, 0x11231121, 0x111F1121, 0x112308D9, 0x088F088D, 0x10D108D7, 0x08DB1165, 0x21AB21AB, 0x11270927,
    0x116D116F, 0x2A355BB9, 0x743B42F5, 0x2A3321F1, 0x21AD1923, 0x191F215F, 0x19590893, 0x08D910DD, 0x111D10DB,
    0x111D10DB, 0x08D90891, 0x088D088B, 0x088B088D, 0x089108D9, 0x19A721A9, 0x11651125, 0x0927092B, 0x21F55379,
    0x5B773233, 0x21F119AF, 0x1969111F, 0x10D9195B, 0x191908D7, 0x10D910DB, 0x111B1121, 0x19651967, 0x1965111B,
    0x10D510D1, 0x08D3088F, 0x088F0893, 0x111B1961, 0x19631165, 0x196919AD, 0x2A354B39, 0x42F521F1, 0x21F119AD,
    0x1969111F, 0x10D91919, 0x191910D9, 0x10DB1121, 0x196B21F3, 0x21F319B3, 0x21F52235, 0x29EF21EB, 0x1967111F,
    0x10D910D7, 0x10D9111F, 0x11631125, 0x116921F1, 0x42F75377, 0x327119AF, 0x21F119AD, 0x19AD21A7, 0x08DB1919,
    0x191D10DB, 0x196721EF, 0x21F52A77, 0x32773277, 0x32772A77, 0x3AB74AF5, 0x323121AB, 0x1163111D, 0x111D1123,
    0x1127116B, 0x21F14B37, 0x6BF94AF5, 0x21EF19AF, 0x2A3342B3, 0x3A7142F3, 0x322B2161, 0x322D19AD, 0x21F32A37,
    0x3AF95B79, 0x5B7942F9, 0x327721F5, 0x3A7563B7, 0x6BF74AF5, 0x21EB1123, 0x11211967, 0x21EF3AB3, 0x63B984BB,
    0x63B72A31, 0x19AD19B1, 0x2A3342B5, 0x533563F9, 0x7C795B73, 0x5BB72A75, 0x3AB7537B, 0x6C3B6BFB, 0x53393279,
    0x21F721F5, 0x21F342B5, 0x6C397439, 0x53752A2B, 0x116321A9, 0x4B357CBB, 0x953B6C39, 0x3AB319AD, 0x116B19AD,
    0x19AF21F1, 0x2A333AB5, 0x63B98479, 0x6BF75335, 0x4B375379, 0x5BB95B79, 0x42F92A37, 0x21F521F5, 0x19F32A33,
    0x4AF763F9, 0x63F94AF3, 0x19653AAF, 0x8CFB9D7D, 0x74393AB5, 0x21AD1169, 0x08E308E1, 0x09251127, 0x19AD19B1,
    0x3AB363B5, 0x3A6B42AF, 0x42F33AB5, 0x3AB74B39, 0x42F93277, 0x21F719B3, 0x19B32233, 0x3AB75377, 0x6BF76BF7,
    0x53317437, 0x84BB5377, 0x327321ED, 0x092508DF, 0x00990057, 0x009908DF, 0x116719AD, 0x42AF4AEF, 0x21A31965,
    0x19AB29EF, 0x2A332A35, 0x32773277, 0x2A7721F5, 0x21F53AB7, 0x42F742B5, 0x5B7584B9, 0x8CF984BB, 0x5B772231,
    0x19AB1123, 0x089908D7, 0x10D50851, 0x109310D7, 0x111F21E9, 0x3A6B3227, 0x219F1121, 0x112319A9, 0x19AB19AD,
    0x19AF21F1, 0x32753AB7, 0x3AB74AF9, 0x3AB521F3, 0x322F73F3, 0x94F96BF9, 0x327519AD, 0x1167111F, 0x08D70891,
    0x10CF088D, 0x088D10D3, 0x195D3225, 0x322529E1, 0x2159111D, 0x111D1121, 0x11231167, 0x196921AD, 0x29F13275,
    0x3AB73275, 0x21F119B1, 0x116B4AED, 0x9D396BF9, 0x327519AF, 0x196710DD, 0x08950851, 0x004B0007, 0x084910D3,
    0x3A2142A7, 0x219F215B, 0x19150893, 0x089510DB, 0x19611967, 0x196B19B1, 0x2A333AB5, 0x3AB321EF, 0x19AD19AD,
    0x09253229, 0xADBB84BB, 0x42F721F1, 0x11690921, 0x08990895, 0x004F088F, 0x088F31D9, 0x5B273A63, 0x191B2159,
    0x19170051, 0x0895111D, 0x11211967, 0x19AF21F1, 0x3AB34B35, 0x2A2F196B, 0x19690925, 0x092329E9, 0xA579ADBD,
    0x63F93275, 0x19AF19AB, 0x1965111F, 0x111D191B, 0x29DD6367, 0x6BAD29DF, 0x10D72117, 0x191910D9, 0x10DD1121,
    0x08E31969, 0x21AD3271, 0x53333A6F, 0x19691127, 0x11231123, 0x11652A2B, 0x6BF5A57B, 0x7CBB42F5, 0x21F119AD,
    0x11691125, 0x21A552E9, 0x7C6F8CB3, 0x53291959, 0x10D52159, 0x195B111F, 0x11251167, 0x19AB29EF, 0x32714AF1,
    0x42AF21AB, 0x112708E3, 0x08E11123, 0x112321AB, 0x3A716BF5, 0x8CFB63B7, 0x21EF116D, 0x19AB3229, 0x532D8473,
    0x9D377C73, 0x3A27191D, 0x10D71919, 0x191B1123, 0x19AD19AF, 0x2A314AF3, 0x533342B1, 0x21AB1169, 0x11271125,
    0x11251167, 0x11251969, 0x21ED3A71, 0x63B77C79, 0x327121AB, 0x3A6B532D, 0x636F6371, 0x63B35B73, 0x322D191F,
    0x10D71919, 0x29E129ED, 0x32334AF5, 0x6BF763B3, 0x42AF29ED, 0x21AD21AB, 0x196721A7, 0x19A921A9, 0x21E929EB,
    0x29EB3A71, 0x4B357439, 0x6BF7532F, 0x532B4AA9, 0x3A273229, 0x326F3AB3, 0x2A2B195D, 0x1919299D,
};
static unk_D_86002F34_018 sDioramaWaterTextureInfo = {
    0x00, unk_D_86002F34_018_GFX_TYPE_2, 32, 32, 0x0400, sDioramaWaterTexture,
};
static Gfx sDioramaWaterTextureSetupDL[] = {
    gsDPSetTile(G_IM_FMT_RGBA, G_IM_SIZ_16b, 0, 0x0000, G_TX_LOADTILE, 0, G_TX_MIRROR | G_TX_WRAP, 5, G_TX_NOLOD,
                G_TX_MIRROR | G_TX_WRAP, 5, G_TX_NOLOD),
    gsDPLoadSync(),
    gsDPLoadBlock(G_TX_LOADTILE, 0, 0, 1023, 256),
    gsDPPipeSync(),
    gsDPSetTile(G_IM_FMT_RGBA, G_IM_SIZ_16b, 8, 0x0000, G_TX_RENDERTILE, 0, G_TX_MIRROR | G_TX_WRAP, 5, G_TX_NOLOD,
                G_TX_MIRROR | G_TX_WRAP, 5, G_TX_NOLOD),
    gsDPSetTileSize(G_TX_RENDERTILE, 0, 0, 0x007C, 0x007C),
    gsSPEndDisplayList(),
};
static Vtx sDioramaWaterVertices[] = {
    VTX(-18000, 0, 9000, 0, 4710, 0xFF, 0xFF, 0xFF, 0xFF),    VTX(-18000, 0, 3000, 0, 3482, 0xFF, 0xFF, 0xFF, 0xFF),
    VTX(-6000, 0, 3000, 2458, 3482, 0xFF, 0xFF, 0xFF, 0xFF),  VTX(-6000, 0, 9000, 2458, 4710, 0xFF, 0xFF, 0xFF, 0xFF),
    VTX(-18000, 0, -3000, 0, 2253, 0xFF, 0xFF, 0xFF, 0xFF),   VTX(-6000, 0, -3000, 2458, 2253, 0xFF, 0xFF, 0xFF, 0xFF),
    VTX(-18000, 0, -9000, 0, 1024, 0xFF, 0xFF, 0xFF, 0xFF),   VTX(-6000, 0, -9000, 2458, 1024, 0xFF, 0xFF, 0xFF, 0xFF),
    VTX(6000, 0, -9000, 4915, 1024, 0xFF, 0xFF, 0xFF, 0xFF),  VTX(18000, 0, -9000, 7373, 1024, 0xFF, 0xFF, 0xFF, 0xFF),
    VTX(18000, 0, -3000, 7373, 2253, 0xFF, 0xFF, 0xFF, 0xFF), VTX(6000, 0, -3000, 4915, 2253, 0xFF, 0xFF, 0xFF, 0xFF),
    VTX(18000, 0, 3000, 7373, 3482, 0xFF, 0xFF, 0xFF, 0xFF),  VTX(6000, 0, 3000, 4915, 3482, 0xFF, 0xFF, 0xFF, 0xFF),
    VTX(18000, 0, 9000, 7373, 4710, 0xFF, 0xFF, 0xFF, 0xFF),  VTX(6000, 0, 9000, 4915, 4710, 0xFF, 0xFF, 0xFF, 0xFF),
};
static Gfx sDioramaWaterDrawDL[] = {
    gsSPClearGeometryMode(G_LIGHTING),
    gsDPSetCombineLERP(TEXEL1, TEXEL0, ENV_ALPHA, TEXEL0, TEXEL1, TEXEL0, ENVIRONMENT, TEXEL0, COMBINED, 0, SHADE, 0,
                       COMBINED, 0, PRIMITIVE, 0),
    gsDPSetEnvColor(255, 255, 255, 115),
    gsDPSetFogColor(0, 0, 0, 255),
    gsSPFogPosition(987, 1000),
    gsSPVertex(sDioramaWaterVertices, 16, 0),
    gsSPSetGeometryMode(G_CULL_BACK),
    gsSP2Triangles(0, 1, 2, 0, 0, 2, 3, 0),
    gsSP2Triangles(1, 4, 5, 0, 1, 5, 2, 0),
    gsSP2Triangles(4, 6, 7, 0, 4, 7, 5, 0),
    gsSP2Triangles(8, 9, 10, 0, 8, 10, 11, 0),
    gsSP2Triangles(10, 12, 13, 0, 10, 13, 11, 0),
    gsSP2Triangles(12, 14, 15, 0, 12, 15, 13, 0),
    gsSP2Triangles(8, 11, 5, 0, 8, 5, 7, 0),
    gsSP2Triangles(11, 13, 2, 0, 11, 2, 5, 0),
    gsSP2Triangles(13, 15, 3, 0, 13, 3, 2, 0),
    gsSPSetGeometryMode(G_LIGHTING),
    gsSPEndDisplayList(),
};
static u8 sDioramaTileAttr2[] = {
    0x00, 0x00, 0x00, 0x02, 0x00, 0x20, 0x00, 0x20, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x05, 0x00, 0x05, 0x00, 0x00, 0x00, 0x00,
};
static u8 sDioramaTileAttr3[] = {
    0x00, 0x00, 0x00, 0x02, 0x00, 0x20, 0x00, 0x20, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x05, 0x00, 0x05, 0x00, 0x0F, 0x00, 0x0F,
};
static u8 sDioramaTileMisc2[] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x05, 0x00, 0x01, 0x00, 0x00,
};
static u8 sDioramaTileMisc3[] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x01, 0x00, 0x00,
};
static u8* sDioramaTileAttrTable2[] = {
    sDioramaWaterTexture, sDioramaTileAttr2, sDioramaTileMisc2, NULL, NULL, NULL, NULL, NULL,
};
static u8* sDioramaTileAttrTable3[] = {
    sDioramaWaterTexture, sDioramaTileAttr3, sDioramaTileMisc3, NULL, NULL, NULL, NULL, NULL,
};
static unk_D_86002F34_000_014 sDioramaWaterTileAttrSet = {
    sDioramaTileAttrTable2,
    sDioramaTileAttrTable3,
};
static u32 sDioramaWaterMeshLayout[] = {
    0x09000000,
    0x05000000,
    0x09000000,
    0x05000000,
    0x09000000,
    0x05000000,
    0x13000005,
    0x03E303E8,
    0x2306FFFF,
    sDioramaWaterTextureSetupDL,
    0x0000FFFF,
    0xFFFFFFFF,
    0x22010000,
    0x00000000,
    0x08000000,
    0x810001D0,
    &sDioramaWaterTileAttrSet,
    0x22010000,
    sDioramaWaterDrawDL,
    0x06000000,
    0x06000000,
    0x06000000,
    0x04000000,
};
u32 sDioramaWaterLayerLayout[] = {
    0x17000001,
    0x00000010,
    &sDioramaWaterTextureInfo,
    0x00000000,
    sDioramaWaterVertices,
    0x05000000,
    0x1C000000,
    0x00008000,
    0x00008000,
    0x00008000,
    0x05000000,
    0x03000000,
    sDioramaWaterMeshLayout,
    0x06000000,
    0x06000000,
    0x01000000,
    0x00000000,
};
// Banner gradient colors: start, middle and end colors, each with the per-frame step used to reach it.
static GfxTileParams sCompletionBannerColors[] = {
    { {
          0x00FF,
          0x00FF,
          0x0000,
          0x0000,
          0x0000,
          0x00B4,
          0x00FF,
          0x00FF,
          0x00FF,
          0x00FF,
          0x0000,
          0x00FF,
      },
      {
          0x0000,
          0x0000,
          0x0000,
          0x0000,
          0x0000,
          0x0000,
          0x0000,
          0x0000,
          0x0000,
          0x0000,
          0x0000,
          0x0000,
      } },
    { {
          0x00FF,
          0x00FF,
          0x00FF,
          0x0000,
          0x00FF,
          0x00FF,
          0x00FF,
          0x00FF,
          0x00FF,
          0x00FF,
          0x00FF,
          0x00FF,
      },
      {
          0x0000,
          0x0000,
          0x0033,
          0x0000,
          0x0033,
          0x000F,
          0x0000,
          0x0000,
          0x0000,
          0x0000,
          0x0033,
          0x0000,
      } },
    { {
          0x00FF,
          0x00FF,
          0x0000,
          0x0000,
          0x0000,
          0x00B4,
          0x00FF,
          0x00FF,
          0x00FF,
          0x00FF,
          0x0000,
          0x00FF,
      },
      {
          0x0000,
          0x0000,
          0x0011,
          0x0000,
          0x0011,
          0x0005,
          0x0000,
          0x0000,
          0x0000,
          0x0000,
          0x0011,
          0x0000,
      } },
};

#ifdef VERSION_JP
// "Congratulations! For beating your rival, here is a present: %s."
static char sGiftTextYouWon[] = "おめでとう！ライバルに\nかったキミに%sを\nプレゼントだ。";
// "For entering all 151 in the Hall of Fame, you get the Amnesia Psyduck!"
static char sGiftTextAmnesiaPsyduck[] = "１５１ぴき でんどういり\n がんばった キミには\n ドわすれコダックだ！";
// "You received %s!"
static char sGiftTextReceived[] = "%sをもらった！";
// "Go to the lab right away and pick it up from Prof. Oak."
static char sGiftTextGoToLab[] = "すぐにけんきゅうじょに\nいってオーキドはかせから\nうけとってね。";
// "But Prof. Oak is already holding one Pokemon for you."
static char sGiftTextOakAlreadyHolding[] = "でも、オーキドはかせは\nすでに１ぴきあずかって\nくれています。";
// "The professor can only hold one Pokemon for you."
static char sGiftTextOakHoldsOnlyOne[] = "はかせがポケモンをあず\nかってくれるのは１ぴき\nだけです。";
// "Release the earlier %s and take the new %s?"
static char sGiftTextReleasePrompt[] = "まえの%sをにが\nしてこんどの%sを\nもらいますか？";
// "You released %s and received %s!"
static char sGiftTextReleasedAndGot[] = "%sをにがして\n%sをもらった！";
// "You gave up on %s."
static char sGiftTextGaveUp[] = "%sをあきらめた。";

// Format strings used by the present dialog.
static char* sGiftMsgYouWon = sGiftTextYouWon;
static char* sGiftMsgReceived = sGiftTextReceived;
static char* sGiftMsgGoToLab = sGiftTextGoToLab;
static char* sGiftMsgYouWonOakHolding = sGiftTextYouWon;
static char* sGiftMsgOakAlreadyHolding = sGiftTextOakAlreadyHolding;
static char* sGiftMsgOakHoldsOnlyOne = sGiftTextOakHoldsOnlyOne;
static char* sGiftMsgReleasePrompt = sGiftTextReleasePrompt;
static char* sGiftMsgReleasedAndGot = sGiftTextReleasedAndGot;
static char* sGiftMsgGoToLabAfterSwap = sGiftTextGoToLab;
static char* sGiftMsgGaveUp = sGiftTextGaveUp;
#else
// Message IDs in string table 0x1E used by the present dialog.
static u32 sGiftMsgYouWon = 0x95;
static u32 sGiftMsgReceived = 0x97;
static u32 sGiftMsgGoToLab = 0x98;
static u32 sGiftMsgYouWonOakHolding = 0x95;
static u32 sGiftMsgOakAlreadyHolding = 0x99;
static u32 sGiftMsgOakHoldsOnlyOne = 0x9A;
static u32 sGiftMsgReleasePrompt = 0x9B;
static u32 sGiftMsgReleasedAndGot = 0x9C;
static u32 sGiftMsgGoToLabAfterSwap = 0x98;
static u32 sGiftMsgGaveUp = 0x9D;

#endif

// Frames (texture, duration) of the animated A-button icon.
static TextureAnimFrame sCompletionAButtonFrames[] = {
    { D_300BAD0, 14 }, { D_300BED0, 2 }, { D_300C2D0, 6 }, { D_300BED0, 2 }, { NULL, 0 },
};

// Present species: Bulbasaur, Charmander, Squirtle, Hitmonlee, Hitmonchan, Eevee, Omanyte,
// Kabuto (random after Gym Leader Castle), and Psyduck (after the Hall of Fame).
static u8 sCompletionGiftSpecies[] = {
    0x01, 0x04, 0x07, 0x6A, 0x6B, 0x85, 0x8A, 0x8C, 0x36,
};

// Scale (in thousandths) and offset of each present species on model 0xD3.
static GiftModelPlacement sCompletionGiftPlacement[] = {
    { 1270.0f, 0.0f, 27.0f, 0.0f },
    { 1783.0f, 0.0f, 27.0f, 0.0f },
    { 2120.0f, 0.0f, 25.799999237060547f, 0.0f },
    { 723.0f, 0.0f, 26.200000762939453f, 0.0f },
    { 900.0f, 0.0f, 26.5f, 0.0f },
    { 2600.0f, 0.0f, 26.299999237060547f, 0.0f },
    { 2290.0f, 0.0f, 25.899999618530273f, -10.0f },
    { 1900.0f, 0.0f, 26.399999618530273f, 0.0f },
    { 1200.0f, 0.0f, 27.0f, 0.0f },
};

static u32 sCompletionGeoLayout[] = {
    0x0C00FFFF, 0x05000000,
    0x0B00001E, 0x00000000,
    0x014000F0, 0x0000000F,
    0x00000000, 0x00000000,
    0x05000000, 0x0D000000,
    0x05000000, 0x14000000,
    0x002D0019, 0xFFFFFF28,
    0x08000000, Completion_LightAngleCallbackA,
    0x00000000, 0x14000000,
    0x002D0019, 0x80808028,
    0x08000000, Completion_LightAngleCallbackB,
    0x00000000, 0x16646464,
    0x0F000003, 0x05000000,
    0x0A000000, &D_800AC840,
    0x06000000, 0x06000000,
    0x06000000, 0x06000000,
    0x01000000,
};

static GraphNode* sCompletionRootNode;
static CameraNode* sCompletionCamera;
static s16 sCompletionCameraRotationX;
static s16 sCompletionCameraRotationY;
static f32 sCompletionCameraDistance;
#ifndef VERSION_JP
// JP builds its messages from literal strings and species names, so it loads no string tables.
static char** sBattleMessagesTable;
static char** sPokemonNameTable;
#endif
static CompletionBanner* sCompletionBanner;
static CompletionScene* sCompletionScene;
static CompletionDialog* sCompletionDialog;
// The gift species' PokemonBattleCues, loaded as one 0xBC0-byte block into these two arrays.
// sGiftBattleCues[0xA51] is the idle event track; sGiftBattleCuesTail[0] is the animation
// played when the Pokémon is received.
static u8 sGiftBattleCues[0xA60];
static u8 sGiftBattleCuesTail[0x180];
// Full text of the current message, and the part revealed so far.
static s8 sCompletionDialogText[0x100];
static s8 sCompletionDialogRevealed[0x100];
// Index into sCompletionGiftSpecies and sCompletionGiftPlacement.
static s32 sGiftIndex;

/**
 * Geo callback that points the first light 0x2000 away from the camera direction so the
 * lighting follows the camera.
 */
s32 Completion_LightAngleCallbackA(s32 arg0, GraphNode* arg1) {
    unk_D_86002F34_alt18* ptr = (unk_D_86002F34_alt18*)arg1;
    f32 sp28;
    s16 sp26;
    s16 sp24;

    if (arg0 == 2) {
        Vec3f_CalculateDistanceAngles(&D_8006F088->view.targetPosition, &D_8006F088->view.eyePosition, &sp28, &sp26,
                                      &sp24);
        ptr->unk_1C = sp26 + 0x2000;
        ptr->unk_1E = sp24 - 0x2000;
    }
    return 0;
}

/**
 * Geo callback that points the second light relative to the camera direction.
 */
s32 Completion_LightAngleCallbackB(s32 arg0, GraphNode* arg1) {
    unk_D_86002F34_alt18* ptr = (unk_D_86002F34_alt18*)arg1;
    f32 sp28;
    s16 sp26;
    s16 sp24;

    if (arg0 == 2) {
        Vec3f_CalculateDistanceAngles(&D_8006F088->view.targetPosition, &D_8006F088->view.eyePosition, &sp28, &sp26,
                                      &sp24);
        ptr->unk_1C = -0x2000 - sp26;
        ptr->unk_1E = sp24 + 0x6000;
    }
    return 0;
}

/**
 * Chooses the Pokémon given as the present. After the Hall of Fame (mode 0x1A) it is always
 * Psyduck (index 8); otherwise one of the eight entries 0-7 of sCompletionGiftSpecies is picked
 * at random. Also reads whether PROF. OAK already holds a Pokémon for the player.
 */
void Completion_SelectGiftPokemon(void) {
    s32 temp_s0 = osGetCount() & 0xFF;
    s32 var_v0;

    sCompletionScene->acceptGift = 0;
    Save_EnsureBankLoaded(2);
    var_v0 = Save_GetSelectedPokemonId() & 0xFF;

    sCompletionScene->oakHeldSpecies = var_v0;

    if (var_v0 == 0) {
        sCompletionScene->oakIsHolding = 0;
    } else {
        sCompletionScene->oakIsHolding = 1;
    }

    while (temp_s0-- > 0) {
        MathUtil_Random_ZeroOne();
    }

    if (gSessionContext.mode == 0x1A) {
        sGiftIndex = 8;
        sCompletionScene->giftSpecies = sCompletionGiftSpecies[sGiftIndex];
    } else {
        sGiftIndex = MathUtil_Random_ZeroOne() * 8.0f;
        if (sGiftIndex >= 8) {
            sGiftIndex = 1;
        }
        sCompletionScene->giftSpecies = sCompletionGiftSpecies[sGiftIndex];
    }
}

/**
 * Loads the anchor model 0xD3 (probably the present box) and the gift Pokémon's model, scales and offsets the gift
 * for its species, and loads the gift species' battle cues (for its idle event track and the
 * animation played when it is received). Also sets up the podium actors.
 */
void Completion_LoadModels(void) {
    u8* temp_a1;

    main_pool_push_state('MONS');

    ModelRenderer_AttachDisplayObject(&sCompletionScene->anchorObject);
    PokeIcon_OpenModelArchives();

    sCompletionScene->anchorModel = Model_LoadByArchiveIndex(0xD3);
    sCompletionScene->anchorObject.effectSlot = 0xFF;

    Model_InitDisplayObject(&sCompletionScene->anchorObject, 0, 0xD3, sCompletionScene->anchorModel->nodes[0]);
    ModelAnim_SetAnimation(&sCompletionScene->anchorObject, 0);
    ModelRenderer_AttachDisplayObject(&sCompletionScene->giftObject);
    PokeIcon_OpenModelArchives();

    sCompletionScene->giftModel = Model_LoadByArchiveIndex(sCompletionScene->giftSpecies);
    sCompletionScene->giftObject.effectSlot = 0;
    Model_InitDisplayObject(&sCompletionScene->giftObject, 0, sCompletionScene->giftSpecies, sCompletionScene->giftModel->nodes[0]);
    ModelAnim_SetAnimation(&sCompletionScene->giftObject, 0);
    sCompletionScene->giftObject.node.renderFlags &= ~0x40;

    sCompletionScene->giftObject.scale.x = sCompletionScene->giftScale = sCompletionGiftPlacement[sGiftIndex].scaleThousandths / 1000.0f;
    sCompletionScene->giftObject.scale.y = sCompletionScene->giftScale = sCompletionGiftPlacement[sGiftIndex].scaleThousandths / 1000.0f;
    sCompletionScene->giftObject.scale.z = sCompletionScene->giftScale = sCompletionGiftPlacement[sGiftIndex].scaleThousandths / 1000.0f;

    sCompletionScene->giftOffsetY = sCompletionGiftPlacement[sGiftIndex].offsetY;
    sCompletionScene->giftOffsetZ = sCompletionGiftPlacement[sGiftIndex].offsetZ;
    sCompletionScene->giftObject.position.y = -100.0f;
    sCompletionScene->anchorObject.node.renderFlags &= ~0x20;
    sCompletionScene->giftObject.node.flags &= ~1;

    temp_a1 = _70D3A0_ROM_START + (D_80075BD0[sCompletionScene->giftSpecies - 1] & 0xFFFFFF);
    Dma_WriteChunks(sGiftBattleCues, temp_a1, temp_a1 + 0xBC0, 0);
    sCompletionScene->idleCueActive = 0;
    miniRankingActorsInit();
}

/**
 * Starts the scene at step 0.
 */
void Completion_ResetSceneStep(void) {
    sCompletionScene->sceneStep = 0;
}

/**
 * Sets the dialog to its idle state (0xB) with no A prompt.
 */
void Completion_ResetDialogToIdle(void) {
    sCompletionDialog->state = 0xB;
    sCompletionDialog->awaitingA = 0;
}

/**
 * Places the gift Pokémon on anchor point 1 of model 0xD3, plus the species offset.
 */
void Completion_PositionGiftModel(void) {
    Vec3f sp1C;

    if (GeoRender_FindAnchorPosition(&sCompletionScene->anchorObject, 1, &sp1C) != NULL) {
        sCompletionScene->giftObject.position.x = sp1C.x;
        sCompletionScene->giftObject.position.y = sCompletionScene->giftOffsetY + sp1C.y;
        sCompletionScene->giftObject.position.z = sCompletionScene->giftOffsetZ + sp1C.z;
    }
}

/**
 * Sets the banner's starting colors and its off-screen starting positions.
 */
void Completion_InitPresentBanner(void) {
    sCompletionBanner->colors.unk_00.unk_00 = sCompletionBannerColors[0].unk_00.unk_00;
    sCompletionBanner->colors.unk_00.unk_02 = sCompletionBannerColors[0].unk_00.unk_02;
    sCompletionBanner->colors.unk_00.unk_04 = sCompletionBannerColors[0].unk_00.unk_04;
    sCompletionBanner->colors.unk_00.unk_06 = sCompletionBannerColors[0].unk_00.unk_06;
    sCompletionBanner->colors.unk_00.unk_08 = sCompletionBannerColors[0].unk_00.unk_08;
    sCompletionBanner->colors.unk_00.unk_0A = sCompletionBannerColors[0].unk_00.unk_0A;
    sCompletionBanner->colors.unk_00.unk_0C = sCompletionBannerColors[0].unk_00.unk_0C;
    sCompletionBanner->colors.unk_00.unk_0E = sCompletionBannerColors[0].unk_00.unk_0E;
    sCompletionBanner->colors.unk_00.unk_10 = sCompletionBannerColors[0].unk_00.unk_10;
    sCompletionBanner->colors.unk_00.unk_12 = sCompletionBannerColors[0].unk_00.unk_12;
    sCompletionBanner->colors.unk_00.unk_14 = sCompletionBannerColors[0].unk_00.unk_14;
    sCompletionBanner->colors.unk_00.unk_16 = sCompletionBannerColors[0].unk_00.unk_16;

    sCompletionBanner->pokemonX = 0x50;
    sCompletionBanner->pokemonY = -0x32;
    sCompletionBanner->presentX = 0x40;
    sCompletionBanner->presentY = 0xF2;
    sCompletionBanner->colorStep = 0;
}

/**
 * Sets up the scene camera.
 */
void Completion_InitCamera(void) {
    sCompletionCamera = (CameraNode*)sCompletionRootNode->children;
    sCompletionCameraRotationX = 0;
    sCompletionCameraRotationY = 0;
    sCompletionCameraDistance = 120.0f;

    Vec3f_SetComponentsDuplicate(&sCompletionCamera->view.targetPosition, 0.0f, 132.5f, -225.0f);
    Camera_ComputeEyeFromAngles(&sCompletionCamera->view.targetPosition, &sCompletionCamera->view.eyePosition, sCompletionCameraDistance, sCompletionCameraRotationX,
                                sCompletionCameraRotationY);

    sCompletionCamera->perspective.nearPlane = 10.0f;
    sCompletionCamera->perspective.farPlane = 6400.0f;
    sCompletionCamera->perspective.verticalFieldOfView = 41.5f;
}

/**
 * Copies the next character of sCompletionDialogText into the revealed text (two bytes for
 * a two-byte character). Returns 1 when the whole text is shown; on the last character it also
 * turns on the A prompt.
 */
s32 Completion_RevealNextDialogChar(void) {
    if (sCompletionDialogText[sCompletionDialog->charIndex] == 0) {
        return 1;
    }

    if ((sCompletionDialogText[sCompletionDialog->charIndex] == 0xA) || (sCompletionDialogText[sCompletionDialog->charIndex] == 0x20)) {
        sCompletionDialogRevealed[sCompletionDialog->charIndex] = sCompletionDialogText[sCompletionDialog->charIndex];
        sCompletionDialog->charIndex++;
    }

    if ((sCompletionDialogText[sCompletionDialog->charIndex] >= 0x21) && (sCompletionDialogText[sCompletionDialog->charIndex] < 0x40)) {
        sCompletionDialogRevealed[sCompletionDialog->charIndex] = sCompletionDialogText[sCompletionDialog->charIndex];
        sCompletionDialog->charIndex++;
    } else {
        if ((sCompletionDialogText[sCompletionDialog->charIndex] == 0xA) || (sCompletionDialogText[sCompletionDialog->charIndex] == 0x20)) {
            sCompletionDialogRevealed[sCompletionDialog->charIndex] = sCompletionDialogText[sCompletionDialog->charIndex];
            sCompletionDialog->charIndex++;
        }
        sCompletionDialogRevealed[sCompletionDialog->charIndex] = sCompletionDialogText[sCompletionDialog->charIndex];
        sCompletionDialogRevealed[sCompletionDialog->charIndex + 1] = sCompletionDialogText[sCompletionDialog->charIndex + 1];
#ifdef VERSION_JP
        sCompletionDialog->charIndex += 2;
#else
        sCompletionDialog->charIndex++;
#endif
    }

    sCompletionDialog->awaitingA = 0;
    if (sCompletionDialogText[sCompletionDialog->charIndex] == 0) {
        sCompletionDialog->awaitingA = 1;
        sCompletionDialog->promptFrame = 0;
        sCompletionDialog->promptFrameTimer = sCompletionAButtonFrames[sCompletionDialog->promptFrame].duration;
    }

    return 0;
}

/**
 * Draws the "Receive <Pokémon>?" prompt with YES and NO and the pointing-hand cursor next to
 * the selected answer.
 */
void Completion_DrawReceivePrompt(s16 arg0, s16 arg1) {
#ifdef VERSION_JP
    // JP glyphs are 8 pixels wide and each one is two bytes, so this centers the prompt.
    u32 temp = (strlen(D_8006FF00[sCompletionScene->giftSpecies - 1].name) / 2) * 8 + 0x10;

    Font_BeginTranslucentTextRendering();
    Font_SetActive(2, 0);
    Font_SetLineHeight(0x10);
    // "Receive %s."
    Font_Printf(0xA0 - temp, arg1 + 5, "%sをもらう。", D_8006FF00[sCompletionScene->giftSpecies - 1].name);
    // "Yes" (temp now holds the answer row)
    Font_Printf(arg0 + 0x28, temp = arg1 + 0x19, "はい");
    // "No"
    Font_Printf(arg0 + 0x69, temp, "いいえ");
    Font_EndTexturedTextRendering();

    gSPDisplayList(gDisplayListHead++, gUiMaskedTextureDL);

    if (sCompletionScene->acceptGift == 1) {
        Gfx_DrawTextureRgba16Ia8(arg0 + 0x14, temp, 0x18, 0xE, D_300B6E0, D_300B980, 0x18, 0x100000);
    } else {
        Gfx_DrawTextureRgba16Ia8(arg0 + 0x55, temp, 0x18, 0xE, D_300B6E0, D_300B980, 0x18, 0x100000);
    }
#else
    Font_BeginTranslucentTextRendering();
    Font_SetActive(2, 0);
    Font_SetLineHeight(0x10);
    Text_SetStringToken(0x1F, Text_GetString(NULL, 0, sPokemonNameTable, sCompletionScene->giftSpecies - 1));
    Text_GetString(sCompletionDialogText, 0xFF, sBattleMessagesTable, 0xA5);
    Font_Printf((arg0 - (Font_MeasureTextExtent(2, 0, sCompletionDialogText) / 2)) + 0x5A, arg1 + 5, sCompletionDialogText);
    Font_Printf(arg0 + 0x28, arg1 + 0x19, Text_GetString(NULL, 0, sBattleMessagesTable, 0xA2));
    Font_Printf(arg0 + 0x69, arg1 + 0x19, Text_GetString(NULL, 0, sBattleMessagesTable, 0xA3));
    Font_EndTexturedTextRendering();

    gSPDisplayList(gDisplayListHead++, gUiMaskedTextureDL);

    if (sCompletionScene->acceptGift == 1) {
        Gfx_DrawTextureRgba16Ia8(arg0 + 0x14, arg1 + 0x19, 0x18, 0xE, D_300B6E0, D_300B980, 0x18, 0x100000);
    } else {
        Gfx_DrawTextureRgba16Ia8(arg0 + 0x55, arg1 + 0x19, 0x18, 0xE, D_300B6E0, D_300B980, 0x18, 0x100000);
    }
#endif

    gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);
}

/**
 * Draws the part of the dialog text revealed so far.
 */
void Completion_DrawRevealedDialogText(s16 arg0, s16 arg1) {
    Font_BeginTranslucentTextRendering();
    Font_SetActive(2, 0);
    Font_SetLineHeight(0x10);
    Font_Printf(arg0 + 0x10, arg1 + 5, "%s", sCompletionDialogRevealed);
    Font_EndTexturedTextRendering();
}

/**
 * Clears the revealed dialog text so the next message starts from its first character.
 */
void Completion_ResetDialogText(void) {
    s32 i;

    sCompletionDialog->unk_10 = 0;
    sCompletionDialog->charIndex = 0;

    // clang-format off
    for (i = 0; i < 255; i++) { sCompletionDialogRevealed[i] = 0; }
    // clang-format on
}

/**
 * Draws the dialog box frame and its border.
 */
void Completion_DrawDialogBox(void) {
    FirstClearBonus_DrawDialogFrame(sCompletionDialog->left, sCompletionDialog->centerY - (sCompletionDialog->height / 2),
                                    sCompletionDialog->width, sCompletionDialog->height, 0x14, 0x14, 0xB4, 0x80);
    UI_DrawAlphaQuad(sCompletionDialog->left - 2, (sCompletionDialog->centerY - (sCompletionDialog->height / 2)) - 2,
                     sCompletionDialog->width + 4, sCompletionDialog->height + 4, 0);
}

/**
 * Runs the present dialog when PROF. OAK is not holding a Pokémon: "You just won <Pokémon>"
 * (or the AMNESIA PSYDUCK message after the Hall of Fame), "Received <Pokémon>!", then the
 * reminder to visit PROF. OAK's LAB. The gift is accepted automatically.
 */
void Completion_UpdateGiftDialog(void) {
    s32 i;
    s32 temp_v0;

    switch (sCompletionDialog->state) {
        case 0:
            if (gSessionContext.mode == 0x1A) {
#ifdef VERSION_JP
                sprintf(sCompletionDialogText, sGiftTextAmnesiaPsyduck);
            } else {
                sprintf(sCompletionDialogText, sGiftMsgYouWon, D_8006FF00[sCompletionScene->giftSpecies - 1].name);
            }
#else
                sprintf(sCompletionDialogText, Text_GetString(NULL, 0, sBattleMessagesTable, 0x96));
            } else {
                Text_SetStringToken(0x1F, Text_GetString(NULL, 0, sPokemonNameTable, sCompletionScene->giftSpecies - 1));
                Text_GetString(sCompletionDialogText, 0xFF, sBattleMessagesTable, sGiftMsgYouWon);
            }
#endif

            sCompletionDialog->charIndex = 0;
            sCompletionDialog->width = 0xB4;
            sCompletionDialog->height = 0xA;
            sCompletionDialog->left = 0x46;
            sCompletionDialog->centerY = 0xC8;

            // clang-format off
            for (i = 0; i < 255; i++) { sCompletionDialogRevealed[i] = 0; }
            // clang-format on

            Completion_DrawDialogBox();
            sCompletionDialog->state++;
            break;

        case 1:
            temp_v0 = Math_StepToS32(sCompletionDialog->height, 0x37, 0xA, 0xA);
            sCompletionDialog->height = temp_v0;
            if (temp_v0 == 0x37) {
                sCompletionDialog->state++;
            }
            Completion_DrawDialogBox();
            sCompletionDialog->unk_10 = 0;
            break;

        case 2:
            Completion_DrawDialogBox();
            Completion_DrawRevealedDialogText(sCompletionDialog->left, sCompletionDialog->centerY - (sCompletionDialog->height / 2));
            if (Completion_RevealNextDialogChar() != 0) {
                if (sCompletionDialog->awaitingA == 0) {
                    sCompletionDialog->unk_10 = 0;
                    sCompletionDialog->charIndex = 0;

                    // clang-format off
                    for (i = 0; i < 255; i++) { sCompletionDialogRevealed[i] = 0; }
                    // clang-format on

#ifdef VERSION_JP
                    sprintf(sCompletionDialogText, sGiftMsgReceived, D_8006FF00[sCompletionScene->giftSpecies - 1].name);
#else
                    Text_SetStringToken(0x1F, Text_GetString(NULL, 0, sPokemonNameTable, sCompletionScene->giftSpecies - 1));
                    Text_GetString(sCompletionDialogText, 0xFF, sBattleMessagesTable, sGiftMsgReceived);
#endif
                    sCompletionDialog->state++;
                }
            }
            break;

        case 3:
            Completion_DrawDialogBox();
            Completion_DrawRevealedDialogText(sCompletionDialog->left, sCompletionDialog->centerY - (sCompletionDialog->height / 2));
            if ((Completion_RevealNextDialogChar() != 0) && (sCompletionDialog->awaitingA == 0)) {
                sCompletionScene->acceptGift = 1;
                sCompletionDialog->unk_10 = 0;
                sCompletionDialog->charIndex = 0;

                // clang-format off
                for (i = 0; i < 255; i++) { sCompletionDialogRevealed[i] = 0; }
                // clang-format on

#ifdef VERSION_JP
                sprintf(sCompletionDialogText, sGiftMsgGoToLab);
#else
                sprintf(sCompletionDialogText, Text_GetString(NULL, 0, sBattleMessagesTable, sGiftMsgGoToLab));
#endif
                Cry_Play(sCompletionScene->giftSpecies, 2);
                ModelAnim_SetAnimation(&sCompletionScene->giftObject, *sGiftBattleCuesTail);
                sCompletionDialog->state++;
            }
            break;

        case 4:
            Completion_DrawDialogBox();
            Completion_DrawRevealedDialogText(sCompletionDialog->left, sCompletionDialog->centerY - (sCompletionDialog->height / 2));
            if ((Completion_RevealNextDialogChar() != 0) && (sCompletionDialog->awaitingA == 0)) {
                sCompletionDialog->state = 0xC;
            }
            break;

        case 12:
            Completion_DrawDialogBox();
            Completion_DrawRevealedDialogText(sCompletionDialog->left, sCompletionDialog->centerY - (sCompletionDialog->height / 2));
            break;
    }
}

/**
 * Runs the present dialog when PROF. OAK already holds a Pokémon: explains that he can only hold
 * one and asks whether to release the held Pokémon for the new one (state 0xD shows the YES/NO
 * prompt, handled by Completion_HandleAcceptDeclineInput).
 */
void Completion_UpdateGiftDialogOakHolding(void) {
    s32 i;
    s32 temp_v0;

    switch (sCompletionDialog->state) {
        case 0:
            if (gSessionContext.mode == 0x1A) {
#ifdef VERSION_JP
                sprintf(sCompletionDialogText, sGiftTextAmnesiaPsyduck);
            } else {
                sprintf(sCompletionDialogText, sGiftMsgYouWonOakHolding, D_8006FF00[sCompletionScene->giftSpecies - 1].name);
            }
#else
                sprintf(sCompletionDialogText, Text_GetString(NULL, 0, sBattleMessagesTable, 0x96));
            } else {
                Text_SetStringToken(0x1F, Text_GetString(NULL, 0, sPokemonNameTable, sCompletionScene->giftSpecies - 1));
                Text_GetString(sCompletionDialogText, 0xFF, sBattleMessagesTable, sGiftMsgYouWonOakHolding);
            }
#endif
            sCompletionDialog->charIndex = 0;
            sCompletionDialog->width = 0xB4;
            sCompletionDialog->height = 0xA;
            sCompletionDialog->left = 0x46;
            sCompletionDialog->centerY = 0xC8;

            // clang-format off
            for (i = 0; i < 255; i++) { sCompletionDialogRevealed[i] = 0; }
            // clang-format on

            Completion_DrawDialogBox();
            sCompletionDialog->state++;
            break;

        case 1:
            temp_v0 = Math_StepToS32(sCompletionDialog->height, 0x37, 0xA, 0xA);
            sCompletionDialog->height = temp_v0;
            if (temp_v0 == 0x37) {
                sCompletionDialog->state++;
            }
            Completion_DrawDialogBox();
            sCompletionDialog->unk_10 = 0;
            break;

        case 2:
            Completion_DrawDialogBox();
            Completion_DrawRevealedDialogText(sCompletionDialog->left, sCompletionDialog->centerY - (sCompletionDialog->height / 2));
            if (Completion_RevealNextDialogChar() != 0) {
                if (sCompletionDialog->awaitingA == 0) {
                    sCompletionDialog->unk_10 = 0;
                    sCompletionDialog->charIndex = 0;

                    // clang-format off
                    for (i = 0; i < 255; i++) { sCompletionDialogRevealed[i] = 0; }
                    // clang-format on

#ifdef VERSION_JP
                    sprintf(sCompletionDialogText, sGiftMsgOakAlreadyHolding);
#else
                    sprintf(sCompletionDialogText, Text_GetString(NULL, 0, sBattleMessagesTable, sGiftMsgOakAlreadyHolding));
#endif
                    sCompletionDialog->state++;
                }
            }
            break;

        case 3:
            Completion_DrawDialogBox();
            Completion_DrawRevealedDialogText(sCompletionDialog->left, sCompletionDialog->centerY - (sCompletionDialog->height / 2));
            if (Completion_RevealNextDialogChar() != 0) {
                if (sCompletionDialog->awaitingA == 0) {
                    sCompletionDialog->unk_10 = 0;
                    sCompletionDialog->charIndex = 0;

                    // clang-format off
                    for (i = 0; i < 255; i++) { sCompletionDialogRevealed[i] = 0; }
                    // clang-format on

#ifdef VERSION_JP
                    sprintf(sCompletionDialogText, sGiftMsgOakHoldsOnlyOne);
#else
                    sprintf(sCompletionDialogText, Text_GetString(NULL, 0, sBattleMessagesTable, sGiftMsgOakHoldsOnlyOne));
#endif
                    sCompletionDialog->state++;
                }
            }
            break;

        case 4:
            Completion_DrawDialogBox();
            Completion_DrawRevealedDialogText(sCompletionDialog->left, sCompletionDialog->centerY - (sCompletionDialog->height / 2));
            if (Completion_RevealNextDialogChar() != 0) {
                if (sCompletionDialog->awaitingA == 0) {
                    sCompletionDialog->unk_10 = 0;
                    sCompletionDialog->charIndex = 0;

                    // clang-format off
                    for (i = 0; i < 255; i++) { sCompletionDialogRevealed[i] = 0; }
                    // clang-format on

#ifdef VERSION_JP
                    sprintf(sCompletionDialogText, sGiftMsgReleasePrompt, D_8006FF00[sCompletionScene->oakHeldSpecies - 1].name,
                            D_8006FF00[sCompletionScene->giftSpecies - 1].name);
#else
                    Text_SetStringToken(0x20, Text_GetString(NULL, 0, sPokemonNameTable, sCompletionScene->oakHeldSpecies - 1));
                    Text_SetStringToken(0x1F, Text_GetString(NULL, 0, sPokemonNameTable, sCompletionScene->giftSpecies - 1));
                    Text_GetString(sCompletionDialogText, 0xFF, sBattleMessagesTable, sGiftMsgReleasePrompt);
#endif
                    sCompletionDialog->state++;
                }
            }
            break;

        case 5:
            Completion_DrawDialogBox();
            Completion_DrawRevealedDialogText(sCompletionDialog->left, sCompletionDialog->centerY - (sCompletionDialog->height / 2));
            if (Completion_RevealNextDialogChar() != 0) {
                if (sCompletionDialog->awaitingA == 0) {
                    sCompletionDialog->unk_10 = 0;
                    sCompletionDialog->charIndex = 0;

                    // clang-format off
                    for (i = 0; i < 255; i++) { sCompletionDialogRevealed[i] = 0; }
                    // clang-format on

                    sCompletionDialog->state = 0xD;
                }
            }
            break;

        case 6:
            Completion_DrawDialogBox();
            Completion_DrawRevealedDialogText(sCompletionDialog->left, sCompletionDialog->centerY - (sCompletionDialog->height / 2));
            if (Completion_RevealNextDialogChar() != 0) {
                if (sCompletionDialog->awaitingA == 0) {
                    sCompletionDialog->unk_10 = 0;
                    sCompletionDialog->charIndex = 0;

                    // clang-format off
                    for (i = 0; i < 255; i++) { sCompletionDialogRevealed[i] = 0; }
                    // clang-format on

#ifdef VERSION_JP
                    sprintf(sCompletionDialogText, sGiftMsgGoToLabAfterSwap);
#else
                    sprintf(sCompletionDialogText, Text_GetString(NULL, 0, sBattleMessagesTable, sGiftMsgGoToLabAfterSwap));
#endif
                    sCompletionDialog->state++;
                }
            }
            break;

        case 7:
            Completion_DrawDialogBox();
            Completion_DrawRevealedDialogText(sCompletionDialog->left, sCompletionDialog->centerY - (sCompletionDialog->height / 2));
            if ((Completion_RevealNextDialogChar() != 0) && (sCompletionDialog->awaitingA == 0)) {
                sCompletionDialog->state = 0xC;
            }
            break;

        case 13:
            sCompletionDialog->awaitingA = 0;
            Completion_DrawDialogBox();
            Completion_DrawReceivePrompt(sCompletionDialog->left, sCompletionDialog->centerY - (sCompletionDialog->height / 2));
            break;

        case 12:
            Completion_DrawDialogBox();
            Completion_DrawRevealedDialogText(sCompletionDialog->left, sCompletionDialog->centerY - (sCompletionDialog->height / 2));
            break;
    }
}

/**
 * Draws the "POKéMON" and "PRESENT" banner textures with their gradient colors.
 */
void Completion_DrawPresentBanner(void) {
    UI_DrawSplitGradientPanel(D_30074E0, sCompletionBanner->pokemonX, sCompletionBanner->pokemonY, 0x50, 0x30, 0xA0, 0x30, 0, 0, 0x50,
                              0x30, 0x4F, 0, &sCompletionBanner->colors, 0);
    UI_DrawSplitGradientPanel(D_30074E0, sCompletionBanner->pokemonX + 0x50, sCompletionBanner->pokemonY, 0x50, 0x30, 0xA0, 0x30, 0x50, 0,
                              0xA0, 0x30, 0x9F, 0x50, &sCompletionBanner->colors, 0);
    UI_DrawSplitGradientPanel(D_30092E0, sCompletionBanner->presentX, sCompletionBanner->presentY, 0x40, 0x30, 0xC0, 0x30, 0, 0, 0x40,
                              0x30, 0x3F, 0, &sCompletionBanner->colors, 1);
    UI_DrawSplitGradientPanel(D_30092E0, sCompletionBanner->presentX + 0x40, sCompletionBanner->presentY, 0x40, 0x30, 0xC0, 0x30, 0x40, 0,
                              0x80, 0x30, 0x7F, 0x40, &sCompletionBanner->colors, 1);
    UI_DrawSplitGradientPanel(D_30092E0, sCompletionBanner->presentX + 0x80, sCompletionBanner->presentY, 0x40, 0x30, 0xC0, 0x30, 0x80, 0,
                              0xC0, 0x30, 0xBF, 0x80, &sCompletionBanner->colors, 1);
}

/**
 * Steps the banner colors toward the next entry of sCompletionBannerColors. Returns 1 after
 * the second color change finishes.
 */
s32 Completion_AnimatePresentBannerColor(void) {
    sCompletionBanner->colors.unk_00.unk_00 =
        Math_StepToS32(sCompletionBanner->colors.unk_00.unk_00, sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_00.unk_00,
                       sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_18.unk_00,
                       sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_18.unk_00);
    sCompletionBanner->colors.unk_00.unk_02 =
        Math_StepToS32(sCompletionBanner->colors.unk_00.unk_02, sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_00.unk_02,
                       sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_18.unk_02,
                       sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_18.unk_02);
    sCompletionBanner->colors.unk_00.unk_04 =
        Math_StepToS32(sCompletionBanner->colors.unk_00.unk_04, sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_00.unk_04,
                       sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_18.unk_04,
                       sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_18.unk_04);
    sCompletionBanner->colors.unk_00.unk_06 =
        Math_StepToS32(sCompletionBanner->colors.unk_00.unk_06, sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_00.unk_06,
                       sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_18.unk_06,
                       sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_18.unk_06);
    sCompletionBanner->colors.unk_00.unk_08 =
        Math_StepToS32(sCompletionBanner->colors.unk_00.unk_08, sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_00.unk_08,
                       sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_18.unk_08,
                       sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_18.unk_08);
    sCompletionBanner->colors.unk_00.unk_0A =
        Math_StepToS32(sCompletionBanner->colors.unk_00.unk_0A, sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_00.unk_0A,
                       sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_18.unk_0A,
                       sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_18.unk_0A);
    sCompletionBanner->colors.unk_00.unk_0C =
        Math_StepToS32(sCompletionBanner->colors.unk_00.unk_0C, sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_00.unk_0C,
                       sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_18.unk_0C,
                       sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_18.unk_0C);
    sCompletionBanner->colors.unk_00.unk_0E =
        Math_StepToS32(sCompletionBanner->colors.unk_00.unk_0E, sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_00.unk_0E,
                       sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_18.unk_0E,
                       sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_18.unk_0E);
    sCompletionBanner->colors.unk_00.unk_10 =
        Math_StepToS32(sCompletionBanner->colors.unk_00.unk_10, sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_00.unk_10,
                       sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_18.unk_10,
                       sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_18.unk_10);

    if ((sCompletionBanner->colors.unk_00.unk_00 == sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_00.unk_00) &&
        (sCompletionBanner->colors.unk_00.unk_02 == sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_00.unk_02) &&
        (sCompletionBanner->colors.unk_00.unk_04 == sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_00.unk_04) &&
        (sCompletionBanner->colors.unk_00.unk_06 == sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_00.unk_06) &&
        (sCompletionBanner->colors.unk_00.unk_08 == sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_00.unk_08) &&
        (sCompletionBanner->colors.unk_00.unk_0A == sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_00.unk_0A) &&
        (sCompletionBanner->colors.unk_00.unk_0C == sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_00.unk_0C) &&
        (sCompletionBanner->colors.unk_00.unk_0E == sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_00.unk_0E) &&
        (sCompletionBanner->colors.unk_00.unk_10 == sCompletionBannerColors[sCompletionBanner->colorStep + 1].unk_00.unk_10)) {
        sCompletionBanner->colorStep++;
        if (sCompletionBanner->colorStep == 2) {
            return 1;
        }
    }

    return 0;
}

/**
 * While the dialog waits for A, draws the animated A-button icon in the corner of the box.
 */
Gfx* Completion_DrawAButtonPrompt(void) {
    if (sCompletionDialog->awaitingA == 1) {
        if (!sCompletionDialog->promptFrameTimer--) {
            sCompletionDialog->promptFrame++;
            if (sCompletionAButtonFrames[sCompletionDialog->promptFrame].texture == 0) {
                sCompletionDialog->promptFrame = 0;
            }
            sCompletionDialog->promptFrameTimer = sCompletionAButtonFrames[sCompletionDialog->promptFrame].duration;
        }

        gSPDisplayList(gDisplayListHead++, gUiEnvTintTextureDL);

        Gfx_DrawTextureRgba32(sCompletionDialog->left + 0x9E, sCompletionDialog->centerY + 9, 0x10, 0x10,
                              sCompletionAButtonFrames[sCompletionDialog->promptFrame].texture, 0x10, 0);

        gSPDisplayList(gDisplayListHead++, gUiRestoreTextureDL);
    }
}

/**
 * Slides the "POKéMON" banner down and the "PRESENT" banner up into place. Returns 1 when both
 * are in place.
 */
s32 Completion_SlidePresentBannerIn(void) {
    if (sCompletionBanner->pokemonY == 0) {
        Audio_StartMusicTrack(0x3A);
    }

    sCompletionBanner->pokemonY = Math_StepToS32(sCompletionBanner->pokemonY, 0x3E, 0x19, 0x19);
    sCompletionBanner->presentY = Math_StepToS32(sCompletionBanner->presentY, 0x82, 0x19, 0x19);

    if ((sCompletionBanner->pokemonY == 0x3E) && (sCompletionBanner->presentY == 0x82)) {
        return 1;
    }
    return 0;
}

/**
 * Slides both banner parts off screen. Returns 1 when both are gone.
 */
s32 Completion_SlidePresentBannerOut(void) {
    sCompletionBanner->pokemonY = Math_StepToS32(sCompletionBanner->pokemonY, -0x32, 0x19, 0x19);
    sCompletionBanner->presentY = Math_StepToS32(sCompletionBanner->presentY, 0x122, 0x19, 0x19);

    if ((sCompletionBanner->pokemonY == -0x32) && (sCompletionBanner->presentY == 0x122)) {
        return 1;
    }
    return 0;
}

/**
 * Moves the camera back to the front of model 0xD3. Once the eye passes z = 85, sets render
 * flag 0x20 on model 0xD3 and shows the gift Pokémon on its anchor point. Returns 1 when the camera arrives.
 */
s32 Completion_MoveCameraToFront(void) {
    Vec3f tmp;

    tmp.x = 50.0f;
    tmp.y = 30.0f;
    tmp.z = 100.0f;

    sCompletionCamera->view.targetPosition.y =
        Math_StepToF(sCompletionCamera->view.targetPosition.y, 45.0f, tmp.x / 65.0f, tmp.x / 65.0f);
    sCompletionCamera->view.eyePosition.y = Math_StepToF(sCompletionCamera->view.eyePosition.y, 50.0f, tmp.y / 65.0f, tmp.y / 65.0f);
    sCompletionCamera->view.eyePosition.z = Math_StepToF(sCompletionCamera->view.eyePosition.z, 190.0f, tmp.z / 60.0f, tmp.z / 60.0f);

    if (sCompletionCamera->view.eyePosition.z >= 85.0f) {
        sCompletionScene->anchorObject.node.renderFlags |= 0x20;
        sCompletionScene->giftObject.node.flags |= 1;
        Completion_PositionGiftModel();
    }

    if (sCompletionCamera->view.eyePosition.z >= 190.0f) {
        return 1;
    }
    return 0;
}

/**
 * Starts the present dialog from state 0.
 */
void Completion_StartGiftDialog(void) {
    sCompletionDialog->state = 0;
}

/**
 * Puts the dialog back in its idle state and clears the revealed text.
 */
void Completion_AbortDialogToIdle(void) {
    s32 i;

    sCompletionDialog->state = 0xB;

    // clang-format off
    for (i = 0; i < 255; i++) { sCompletionDialogRevealed[i] = 0; }
    // clang-format on
}

/**
 * Handles the YES/NO prompt: left/right selects, A confirms. YES releases the held Pokémon and
 * plays the gift's cry and receive animation; NO shows "Gave up on <Pokémon>" and plays the
 * animation of model 0xD3 backward.
 */
void Completion_HandleAcceptDeclineInput(void) {
    if (sCompletionDialog->state == 0xD) {
        if (gPlayer1Controller->buttonPressed & 0x200) {
            sCompletionScene->acceptGift = 1;
        }

        if (gPlayer1Controller->buttonPressed & 0x100) {
            sCompletionScene->acceptGift = 0;
        }

        if ((gPlayer1Controller->buttonPressed & 0x200) || (gPlayer1Controller->buttonPressed & 0x100)) {
            Audio_PlaySoundEffectById(SFX_MENU_SCROLL);
        }

        if ((gPlayer1Controller->buttonPressed & 0x8000) && (sCompletionScene->acceptGift == 1)) {
            Audio_PlaySoundEffectById(SFX_MENU_CONFIRM);
            sCompletionDialog->state = 6;
            Completion_ResetDialogText();
#ifdef VERSION_JP
            sprintf(sCompletionDialogText, sGiftMsgReleasedAndGot,
                    D_8006FF00[sCompletionScene->oakHeldSpecies - 1].name,
                    D_8006FF00[sCompletionScene->giftSpecies - 1].name);
#else
            Text_SetStringToken(0x20, Text_GetString(NULL, 0, sPokemonNameTable, sCompletionScene->oakHeldSpecies - 1));
            Text_SetStringToken(0x1F, Text_GetString(NULL, 0, sPokemonNameTable, sCompletionScene->giftSpecies - 1));
            Text_GetString(sCompletionDialogText, 0xFF, sBattleMessagesTable, sGiftMsgReleasedAndGot);
#endif
            ModelAnim_SetAnimation(&sCompletionScene->giftObject, *sGiftBattleCuesTail);
            Cry_Play(sCompletionScene->giftSpecies, 2);
        }

        if ((gPlayer1Controller->buttonPressed & 0x8000) && (sCompletionScene->acceptGift == 0)) {
            Audio_PlaySoundEffectById(SFX_MENU_BACK);
            sCompletionDialog->state = 7;
            Completion_ResetDialogText();
#ifdef VERSION_JP
            sprintf(sCompletionDialogText, sGiftMsgGaveUp, D_8006FF00[sCompletionScene->giftSpecies - 1].name);
#else
            Text_SetStringToken(0x1F, Text_GetString(NULL, 0, sPokemonNameTable, sCompletionScene->giftSpecies - 1));
            Text_GetString(sCompletionDialogText, 0xFF, sBattleMessagesTable, sGiftMsgGaveUp);
#endif
            ModelAnim_SetSpeed(&sCompletionScene->anchorObject, -1);
        }
    }
}

/**
 * Clears the A prompt when A is pressed so the next message can start.
 */
void Completion_HandleContinuePrompt(void) {
    if ((sCompletionDialog->awaitingA == 1) && (gPlayer1Controller->buttonPressed & 0x8000)) {
        sCompletionDialog->awaitingA = 0;
        Audio_PlaySoundEffectById(SFX_MENU_SCROLL);
    }
}

/**
 * Every 60 frames, plays the gift Pokémon's idle event track from its battle cues, then stops it
 * when it reaches the end.
 */
void Completion_UpdateIdleCueTrack(void) {
    sCompletionScene->idleCueTimer++;
    if (((sCompletionScene->idleCueTimer % 60) == 0) && (sCompletionScene->idleCueActive == 0) && (sGiftBattleCues[2641] != 0xFF)) {
        ModelAnim_ClearEventTrack(&sCompletionScene->giftObject);
        ModelAnim_SetEventTrack(&sCompletionScene->giftObject, sGiftBattleCues[2641]);
        sCompletionScene->idleCueActive = 1;
    } else if ((sCompletionScene->idleCueActive == 1) && (ModelAnim_IsEventTrackNearEnd(&sCompletionScene->giftObject) == 1)) {
        sCompletionScene->idleCueActive = 0;
        ModelAnim_SetEventFrame(&sCompletionScene->giftObject, 0);
        ModelAnim_SetEventTrack(&sCompletionScene->giftObject, -1);
    }
}

/**
 * Returns the gift Pokémon to animation 0 when its current animation ends.
 */
void Completion_LoopGiftIdleAnimation(void) {
    if (ModelAnim_IsAnimationDone(&sCompletionScene->giftObject) == 1) {
        ModelAnim_SetFrame(&sCompletionScene->giftObject, 0);
        ModelAnim_SetAnimation(&sCompletionScene->giftObject, 0);
    }
}

/**
 * While the animation of model 0xD3 plays backward, moves it back one frame until it reaches frame 0.
 */
void Completion_StepAnchorRewind(void) {
    if (((s32)sCompletionScene->anchorObject.transformAnim.speedFixed >> 0x10) == -1) {
        if ((sCompletionScene->anchorObject.transformAnim.frameFixed >> 0x10) > 0) {
            sCompletionScene->anchorObject.transformAnim.frameFixed += 0xFFFF0000;
        }
    }
}

/**
 * Reads the controllers for this frame.
 */
void Completion_ReadControllerInput(void) {
    Cont_StartReadInputs();
    Cont_ReadInputs();
    Input_ResetRepeatState();
}

/**
 * Updates the present scene for one frame and returns 1 when it should end.
 *
 * Steps: 0 slide the banner in (music 0x3A), 1 change its colors, 2 hold 20 frames, 3 slide it
 * out, 4 show the three podium actors, 5 move the camera to model 0xD3, 6 wait for its animation,
 * 7 start the dialog (music 0x13), 8 run the dialog until it ends, 9 short wait.
 */
s32 Completion_UpdateSceneSteps(void) {
    if (sCompletionScene->sceneStep >= 7) {
        Completion_HandleContinuePrompt();
        Completion_UpdateIdleCueTrack();
        Completion_LoopGiftIdleAnimation();
    }

    switch (sCompletionScene->sceneStep) {
        case 0:
            if (Completion_SlidePresentBannerIn() != 0) {
                sCompletionScene->sceneStep++;
            }
            break;

        case 1:
            if (Completion_AnimatePresentBannerColor() != 0) {
                sCompletionScene->stepTimer = 0;
                sCompletionScene->sceneStep++;
            }
            break;

        case 2:
            if (sCompletionScene->stepTimer++ == 0x14) {
                sCompletionScene->stepTimer = 0;
                sCompletionScene->sceneStep++;
            }
            break;

        case 3:
            if (Completion_SlidePresentBannerOut() != 0) {
                sCompletionScene->sceneStep++;
            }
            break;

        case 4:
            if (sCompletionScene->stepTimer++ >= 0x1E) {
                Vec3f_SetComponentsDuplicate(&sCompletionCamera->view.targetPosition, 0.0f, 90.0f, 0.0f);
                Vec3f_SetComponentsDuplicate(&sCompletionCamera->view.eyePosition, 0.0f, 80.0f, 90.0f);

                if (sCompletionScene->stepTimer == 0x1F) {
                    miniRankingActorSetup1st(0.2f, 0.0f, 125.0f, -235.0f, 0x7D2, 0, 0);
                }

                if (sCompletionScene->stepTimer == 0x3C) {
                    miniRankingActorSetup2nd(0.2f, 100.0f, 125.0f, -235.0f, 0x7D2, -0xE38, 0);
                }

                if (sCompletionScene->stepTimer == 0x5A) {
                    miniRankingActorSetup3rd(0.2f, -100.0f, 125.0f, -235.0f, 0x7D2, 0xE38, 0);
                }
            }

            if (sCompletionScene->stepTimer == 0x78) {
                sCompletionScene->stepTimer = 0;
                sCompletionScene->sceneStep++;
            }
            break;

        case 5:
            if (Completion_MoveCameraToFront() != 0) {
                sCompletionScene->sceneStep++;
            }
            break;

        case 6:
            Completion_PositionGiftModel();
            if (ModelAnim_IsAnimationDone(&sCompletionScene->anchorObject) != 0) {
                sCompletionScene->stepTimer = 0;
                sCompletionScene->sceneStep++;
            }
            break;

        case 7:
            Completion_StartGiftDialog();
            Audio_StartMusicTrack(0x13);
            sCompletionScene->sceneStep++;
            break;

        case 8:
            Completion_StepAnchorRewind();
            Completion_PositionGiftModel();
            Completion_HandleAcceptDeclineInput();
            if (sCompletionDialog->state == 0xC) {
                sCompletionScene->sceneStep++;
            }
            break;

        case 9:
            Completion_StepAnchorRewind();
            Completion_PositionGiftModel();
            if (sCompletionScene->stepTimer++ == 2) {
                return 1;
            }
            break;
    }

    return 0;
}

/**
 * Updates and draws the dialog for the current case, then draws the banner and A prompt.
 */
void Completion_DrawDialog(void) {
    if (sCompletionScene->oakIsHolding == 1) {
        Completion_UpdateGiftDialogOakHolding();
    } else {
        Completion_UpdateGiftDialog();
    }
    Completion_DrawPresentBanner();
    Completion_DrawAButtonPrompt();
}

/**
 * Draws one frame of the present scene.
 */
void Completion_RenderFrame(UNUSED s32 arg0) {
    BgStage_DrawFrame();
    GfxImage_FillCurrent(&gDisplayListHead, 1);
    GeoRender_AdvanceFrameCounter();
    Geo_RenderRootNode(sCompletionRootNode);
    Completion_DrawDialog();
    BgStage_AdvanceFrame();
}

/**
 * Fades the scene in over 16 frames.
 */
void Completion_FadeIn(void) {
    s32 i;

    StageFade_StartFromOpaque(0x10);

    for (i = 0; i < 16; i++) {
        Completion_ReadControllerInput();
        Completion_RenderFrame(0);
    }
}

/**
 * Main loop of the present scene.
 */
void Completion_RunLoop(void) {
    s32 var_s0 = 1;

    while (var_s0 != 0) {
        Completion_ReadControllerInput();
        miniRankingActorsUpdate();

        if (Completion_UpdateSceneSteps() != 0) {
            var_s0 = 0;
        }

        Completion_RenderFrame(1);
    }
}

/**
 * Fades out over 10 frames, then, if the gift was accepted, saves it as the Pokémon PROF. OAK
 * holds. The high bit stores gSessionContext.inRound2 (always 1 for the Hall of Fame Psyduck,
 * which also sets options field 0x1F).
 */
void Completion_FadeOutAndSave(void) {
    s32 i;

    StageFade_StartFromTransparent(0xA);
    for (i = 0; i < 10; i++) {
        Completion_ReadControllerInput();
        Completion_StepAnchorRewind();
        Completion_PositionGiftModel();
        Completion_RenderFrame(2);
    }

    if (sCompletionScene->acceptGift == 1) {
        if (gSessionContext.mode == 0x1A) {
            Save_SetSelectedPokemonId(sCompletionScene->giftSpecies, 1);
            Save_SetOptionsField1F(1);
        } else {
            Save_SetSelectedPokemonId(sCompletionScene->giftSpecies, gSessionContext.inRound2);
        }
        Save_CommitTypedRecord(0x14, 0);
        Save_FlushBank(2);
    }
}

/**
 * Builds the scene graph and allocates and sets up the present scene state.
 */
void Completion_InitScene(void) {
    MemoryBlock* sp1C;

    sp1C = MainPool_AllocState(main_pool_get_available(), 0);
    sCompletionRootNode = process_geo_layout(sp1C, &sCompletionGeoLayout);
    MainPool_FinalizeAllocation(sp1C);
    ModelRenderer_InitDisplayRoots();

    sCompletionDialog = main_pool_alloc(0x20, 0);
    bzero(sCompletionDialog, 0x20);

    sCompletionScene = main_pool_alloc(0x30C, 0);
    bzero(sCompletionScene, 0x30C);

    sCompletionBanner = main_pool_alloc(0x4C, 0);
    bzero(sCompletionBanner, 0x4C);

    Completion_SelectGiftPokemon();
    Completion_LoadModels();
    Completion_InitCamera();
    Completion_ResetSceneStep();
    Completion_ResetDialogToIdle();
    Completion_InitPresentBanner();
}

/**
 * Shows the Pokémon present scene after clearing Gym Leader Castle (mode 21) or the Hall of Fame
 * (mode 26): the "POKéMON PRESENT" banner, model 0xD3 (probably a present box) revealing the
 * gift Pokémon, and the
 * dialog that sends it to PROF. OAK's LAB.
 */
s32 Stage_ShowCompletionScene(void) {
    StageContext* sp24;

    main_pool_push_state('DEMO');

    Gfx_InitDisplayListBuffers(0x10000, 0);
    sp24 = StageContext_Allocate(0, 1, 3, 1, 2, 1);
    Font_Init(2, 0);

    ASSET_LOAD(D_1000000, common_menu1_ui, 0);
    ASSET_LOAD(D_2000000, common_menu2_ui, 0);
    ASSET_LOAD(D_3000000, cup_clear_ui, 0);

    FRAGMENT_LOAD(FRAGMENT_MODEL_CALLBACK_LIBRARY);
    Fragment_Load((((u32)D_8D000000 & 0x0FF00000) >> 0x14) - 0x10, _5C7A70_ROM_START, _5C7A70_ROM_END);

#ifndef VERSION_JP
    Text_InitStringTables();

    sBattleMessagesTable = Text_GetStringTable(0x1E);
    sPokemonNameTable = Text_GetStringTable(0x24);
#endif

    Completion_InitScene();
    StageContext_Activate(sp24);
    Completion_FadeIn();
    Completion_RunLoop();
    Completion_FadeOutAndSave();
    StageContext_Deactivate();
    Font_Free();
    Gfx_FreeDisplayListBuffers();
    main_pool_pop_state('DEMO');

    return 0;
}
