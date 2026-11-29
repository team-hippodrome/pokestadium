#ifndef _FRAGMENT1_H_
#define _FRAGMENT1_H_

#include "global.h"
#include "src/gb_tower_audio.h"

// N64 audio interface (AI) output settings, filled in by GbAudio_InitOutput.
typedef struct GbAudioOutputConfig {
    /* 0x00 */ u8 pad0[2];
    /* 0x02 */ u16 frequency;          // requested AI sample rate (48000 Hz)
    /* 0x04 */ s16 actualFrequency;    // rate returned by osAiSetFrequency
    /* 0x06 */ s16 samplesPerFrame;    // frequency / sGbAudioFrameRate, rounded up to 16 (800)
    /* 0x08 */ s16 maxSamplesPerFrame; // samplesPerFrame + 16
    /* 0x0A */ s16 minSamplesPerFrame; // samplesPerFrame - 16
    /* 0x0C */ s16 unk_0C;
    /* 0x0E */ u8 pad0E[0x2A];
} GbAudioOutputConfig; // size = 0x38

extern GbAudioOutputConfig sGbAudioOutputConfig; // gb_tower_emulator_86920.c

// Yay0 files in fragment1_misc_yay0 (retail ROM 0xADC80), named by their retail ROM address.
// Offsets from the segment rather than fixed addresses, so they follow it when an earlier
// segment changes size.
#define D_F4130 (fragment1_misc_yay0_ROM_START + 0x464B0)
#define D_F4920 (fragment1_misc_yay0_ROM_START + 0x46CA0)
#define D_F5450 (fragment1_misc_yay0_ROM_START + 0x477D0)
#define D_FDE40 (fragment1_misc_yay0_ROM_START + 0x501C0)
#define D_102BA0 (fragment1_misc_yay0_ROM_START + 0x54F20)

// End of the D_FDE40 file, the same address as D_102BA0. A linker symbol (undefined_syms.ld)
// rather than a second macro: GbEmu_InitSession uses both, and IDO computes one shared
// expression only once, which changes the function's code.
extern u8 D_102BA0_END[];

void GbEmu_Init(unk_D_800AA660*);
void GbEmu_RunFrame(unk_D_800AA660*);
void GbEmu_AudioVideoTick(unk_D_800AA664*);
s32 GbAudio_UpdateFrame(void);
void GbEmu_InitContext(unk_D_8122B2C0*);
s32 osGbSetNextBuffer(void*, s32);
void GbAudio_PlayMenuSound(s32);
u8 GbMem_ReadIoRegister(u16);
s32 GbCpu_Execute(unk_D_8122B2C0*, s32);
void GbSgb_RenderBorder(unk_D_8122B2C0*, void*);
void GbAudio_RenderMenuSounds(s32, s16*);

// Defined in src/fragments/1/fragment1_89010.c.
extern s32 D_812286EC;
extern s32 D_812286F0[];

// Defined in src/fragments/gb_tower_emulator/gb_tower_emulator_86920.c.
extern s32 D_812346D0;
extern u32 D_812346F4;
extern volatile u32 D_812346FC;
extern s16 sGbAudioBufferLengths[3];
extern s16* sGbAudioBuffers[3];
extern volatile s32 sGbAudioFrameCount;

#endif /* _FRAGMENT1_H_ */
