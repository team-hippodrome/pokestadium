#ifndef _48C60_H_
#define _48C60_H_

#include "global.h"

s32 PlayMoveSoundEffect(UNUSED s32 side_index, u32 move_id, u32 species, u32 sound_kind);
void Audio_FadeStoredSound(void);

// Defined in src/audio_stored_fade.c.
extern u8 D_80078A20[16];

#endif // _48C60_H_
