#ifndef _3D140_STATE_H_
#define _3D140_STATE_H_

// Audio manager types and state shared by 3D140.c, which defines the state (PAL: 3D140_2.c
// defines part of it), and 3D140_2.c.

#include "global.h"
#include "src/libnaudio/n_libaudio_sc.h"

typedef union {
    struct {
        s16 type;
    } gen;
    struct {
        s16 type;
        struct AudioInfo* info;
    } done;
} AudioMsg; // size = 0x8

typedef struct AudioInfo {
    /* 0x00 */ s16* data;
    /* 0x04 */ s16 frameSamples;
    /* 0x08 */ AudioMsg msg;
} AudioInfo; // size = 0x10

#define NUM_ACMD_LISTS 2
#define NUM_OUTPUT_BUFFERS 2
#define MAX_MESGS 3
#define NUM_DMA_BUFFERS 48
#define SAMPLES 184

typedef struct AMAudioMgr {
    /* 0x000 */ Acmd* ACMDList[NUM_ACMD_LISTS];
    /* 0x008 */ AudioInfo* audioInfo[NUM_OUTPUT_BUFFERS];
    /* 0x010 */ char unk10[0x228];
    ///* 0x010 */ OSThread thread;
    ///* 0x1C0 */ OSMesgQueue audioFrameMsgQ;
    ///* 0x1D8 */ OSMesg audioFrameMsgBuf[MAX_MESGS];
    ///* 0x1E0 */ OSMesgQueue audioReplyMsgQ;
    ///* 0x1F8 */ OSMesg audioReplyMsgBuf[MAX_MESGS];
    /* 0x238 */ ALGlobals g;
} AMAudioMgr; // size = 0x288

typedef struct AMDMABuffer {
    /* 0x00 */ ALLink node;
    /* 0x08 */ u32 startAddr;
    /* 0x0C */ u32 lastFrame;
    /* 0x10 */ char* ptr;
} AMDMABuffer; // size = 0x14

typedef struct AMDMAState {
    /* 0x00 */ u8 initialized;
    /* 0x04 */ AMDMABuffer* firstUsed;
    /* 0x08 */ AMDMABuffer* firstFree;
} AMDMAState; // size = 0xC

typedef struct unk_D_800FCB48 {
    /* 0x00 */ u16 unk_00[16];
    /* 0x20 */ s32 unk_20;
    /* 0x24 */ s32 unk_24;
    /* 0x28 */ u16 unk_28[16];
    /* 0x48 */ s32 unk_48;
    /* 0x4C */ s32 unk_4C;
    /* 0x50 */ u16 unk_50[16];
    /* 0x70 */ s32 unk_70;
    /* 0x74 */ s32 unk_74;
    /* 0x78 */ u32 unk_78;
    /* 0x7C */ u32 unk_7C;
    /* 0x80 */ s32 unk_80;
} unk_D_800FCB48; // size = 0x84

typedef struct unk_D_80078548 {
    /* 0x00 */ u8 unk_00;
    /* 0x01 */ u8 unk_01;
} unk_D_80078548;

// .data
// global

extern u8 D_800780B3[]; // needs addressing
extern u16 D_80078410[1][9];
extern u16 D_80078446[1][9];
extern u16 D_800784EA[1][9];

// .rodata

extern f32 D_8007CB80;
extern f32 D_8007CB84;
extern f32 D_8007CB88;
extern f32 D_8007CB8C;
extern f32 D_8007CB90;

// .bss
extern s32 D_800FC820;
extern s8 D_800FC824;
extern u8 D_800FC825;
extern s32 D_800FC828;
extern AMAudioMgr __am;
extern AMDMAState dmaState;
extern s32 minFrameSize;
extern u32 frameSize;
extern s32 maxFrameSize;
extern s32 maxRSPCmds;
extern s32 D_800FCAD4;
extern s32 D_800FCAD8;
extern OSMesgQueue audDMAMessageQ;
extern AMDMABuffer* dmaBuffs;
extern OSIoMesg* audDMAIOMesgBuf;
extern OSMesg* audDMAMessageBuf;
extern u32 dmaBufferLen;
extern OSPiHandle* D_800FCB08[]; // 1 entry on PAL, 4 elsewhere
// s32 D_800FCB0C[3];
extern BattleMonRuntime* D_800FCB18[4];
extern u32 D_800FCB28[2];
extern u8 D_800FCB30[2];
extern u8 D_800FCB38[2][8];
extern unk_D_800FCB48 D_800FCB48[2];
extern s32 D_800FCC50[20];
extern s8 D_800FCCA0;
extern s8 D_800FCCA1;
extern u8 D_800FCCA2;
extern u32 D_800FCCA4;
extern s32 D_800FCCA8;
extern u8 D_800FCCAC;
extern u8 D_800FCCAD;
extern u8 D_800FCCAE;
extern u8 D_800FCCAF;
extern u8 D_800FCCB0;
extern u8 D_800FCCB1;
extern u8 D_800FCCB2;
extern u8 D_800FCCB3;
extern u8 D_800FCCB4;
extern u8 D_800FCCB5;
extern u8 D_800FCCB6;
extern u8 D_800FCCB7;
extern u8 D_800FCCB8[2];
extern u8 D_800FCCBA[2];
extern u8 D_800FCCBC[2];
extern u8 D_800FCCBE[2];
extern u8 D_800FCCC0[2];
extern u8 D_800FCCC2[2];
extern u8 D_800FCCC4[2];
extern u8 D_800FCCC6[2];
extern u8 D_800FCCC8[2];
extern u8 D_800FCCCA[2];
extern u8 D_800FCCCC[2];
extern u8 D_800FCCCE[2];
extern u8 D_800FCCD0[2];
extern u8 D_800FCCD2[2];
extern u8 D_800FCCD4[2];
extern u8 D_800FCCD6[2];
extern s8 D_800FCCD8[0x18];
extern u32 D_800FCCF0[10];
extern u8 D_800FCD18[0x28];

#endif // _3D140_STATE_H_
