#ifndef _3D140_H_
#define _3D140_H_

#include "global.h"

typedef struct CachedMoveData {
    /* 0x00 */ u8 moveId;
    /* 0x01 */ u8 effect;
    /* 0x02 */ u8 power;
    /* 0x03 */ u8 type;
    /* 0x04 */ u8 accuracy;
    /* 0x05 */ u8 pp;
} CachedMoveData; // size = 0x6

typedef struct BattleMonRuntime {
    /* 0x00 */ u8 unk_00;
    /* 0x01 */ u8 unk_01;
    /* 0x02 */ char unk02[0x2];
    /* 0x04 */ u8 unk_04;
    /* 0x05 */ u8 unk_05;
    /* 0x06 */ char unk06[0x5];
    /* 0x0B */ u8 id;
    /* 0x0C */ u16 displayHp;
    /* 0x0E */ u16 statusHp; // HP after poison or burn damage; copied to displayHp when it is shown.
    /* 0x10 */ u16 seedHp;   // HP after Leech Seed; copied to displayHp when it is shown.
    /* 0x12 */ u16 currentHp;
    /* 0x14 */ u8 unk_14;
    /* 0x15 */ u8 pendingStatusCondition;
    /* 0x16 */ u8 restTurnsLeft[6]; // Per team slot: turns of sleep left from Rest (BattleEffect_Heal).
    /* 0x1C */ u8 types[2];
    /* 0x1E */ u8 unk_1E;
    /* 0x1F */ u8 moves[4];
    /* 0x23 */ char unk23[0x1];
    /* 0x24 */ u16 dvs;  // Packed as in BattleMon; copied by Transform.
    /* 0x26 */ u8 level; // Used by damage calculation.
    /* 0x28 */ u16 maxHp;
    /* 0x2A */ u16 modifiedAttack;
    /* 0x2C */ u16 modifiedDefense;
    /* 0x2E */ u16 modifiedSpeed;
    /* 0x30 */ u16 modifiedSpecial;
    /* 0x32 */ u8 pp[4];
    /* 0x36 */ u16 unk_36;
    /* 0x38 */ u16 unmodifiedAttack;
    /* 0x3A */ u16 unmodifiedDefense;
    /* 0x3C */ u16 unmodifiedSpeed;
    /* 0x3E */ u16 unmodifiedSpecial;
    /* 0x40 */ char unk40[0x4];
    /* 0x44 */ CachedMoveData moveCache;
    /* 0x4A */ u8 unk_4A;
    /* 0x4B */ u8 unk_4B;
    /* 0x4C */ u8 immobilizedReason;
    /* 0x4D */ u8 volatileStatusFlags;
    /* 0x4E */ u8 uniqueStatusFlags;
    /* 0x4F */ u8 effectTurnsLeft; // Shared by Bide, Thrash, trapping and multi-hit.
    /* 0x50 */ u8 confusionTurnsLeft;
    /* 0x51 */ u8 toxicCounter; // Also used by Leech Seed while Toxic is active.
    /* 0x52 */ u8 disabledMoveState; // High nibble: slot + 1; low nibble: turns left.
    /* 0x53 */ u8 unk_53;
    /* 0x54 */ u16 effectCounter; // Bide damage accumulator or total multi-hit count.
    /* 0x56 */ u8 scaleResize;
    /* 0x57 */ u8 disabledMove;
    /* 0x58 */ u8 lastMove;
    /* 0x59 */ u8 substituteHp;
    /* 0x5A */ u8 usedMove;
    /* 0x5B */ u8 critFlagTaken;  // sBattleCritFlag of the last hit taken: 1 critical hit, 2 one-hit KO.
    /* 0x5C */ u8 statChanges[8]; // Six named stages, then two unnamed entries; 7 = neutral.
} BattleMonRuntime; // size = 0x64

typedef struct amConfig {
    /* 0x00 */ u32 outputRate;
    /* 0x04 */ u32 framesPerField;
    /* 0x08 */ u32 maxACMDSize;
} amConfig; // size = 0xC

extern s32 mus_active_fade_handle;
extern f32 mus_fade_start_volume;
extern u8 mus_fade_target_volume;
extern f32 mus_fade_step_rate;
extern f32 D_80077DD4;
extern f32 D_80077DD8;
extern f32 D_80077DDC;
extern f32 D_80077DE0;
extern u8 mus_sound_effect_blocked;

extern BattleMonRuntime* D_800FCB18[4];

void amCreateAudioMgr(ALSynConfig*, amConfig*, u32, s32, s32);
OSTask* Audio_CreateFrameTask(OSTask*);
void __clearAudioDMA(void);
void Cry_PlayFromPokedex(s32);
void func_8003D32C(void);
s32 Cry_IsPlaying(void);
s32 Audio_SetEnabled(s32);
void Audio_SetVoiceEnabled(s32);
void Audio_SetChannelGroupCounts(u8, u8, u8, u8);
void Audio_ConfigureChannelGroups(u8, u8, u8, u8);
void Audio_SelectModeMusic(u32 arg0, u32 arg1);
void AudioFrameUpdate(s32 arg0);
void ProcessAudioInfo(s32, BattleMonRuntime*);
void RemovePlayer(u32);
void PlayerDefeated(u32);
void Audio_QueuePendingSoundId(u32 arg0);
void ProcessAudioCommandQueue(s32);
void HandleMoveEvent(BattleMonRuntime* arg0, s32 arg1, s32 arg2, s32 arg3);
void QueuePlayerDefeatMessage(s32);
void Audio_StartBattleMusicSequence(void);
void Audio_StartResultMusicSequence(void);
void Audio_UpdateBattleAudioFrame(void);
void func_80041A98(void);
void Audio_RemoveLastQueuedSequenceId(void);
void Audio_QueueSequenceId(u32 arg0);
void Audio_SwapSoundCandidates(u8* arg0, u8* arg1);
u16 Audio_FilterRecentSoundId(u16 arg0);
void Audio_RecordRecentSoundId(u16 arg0);
void Audio_RemoveRecentSoundAt(u16 arg0);
u32 Audio_SelectSoundAvoidingRecent(u16* arg0);
void Audio_QueueSoundAvoidingRecent(u16* arg0);

// Defined in src/3D140_2.c.
extern s32 D_80078388;
extern u8 D_80078400;

#endif // _3D140_H_
