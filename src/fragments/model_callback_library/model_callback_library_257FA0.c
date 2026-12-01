#include "model_callback_library.h"
#include "src/gfx_buffer.h"
#include "src/geo_render.h"
#include "src/battle_hud.h"

/**
 * Multiplies the modelview matrix by a rotation around the X axis, using angle
 * D_800AF788[effectSlot & 3] of the current display object.
 */
void DisplayList_BuildRotationMatrixSegmentAlt2(Gfx* gfx) {
    Mtx* mtx;
    u8 angle;

    angle = D_8006F09C->effectSlot & 3;
    mtx = (Mtx*)Gfx_AllocDisplayList(0x40);
    guRotate(mtx, D_800AF788[angle], 1.0f, 0.0f, 0.0f);
    gSPMatrix(gfx++, mtx, G_MTX_NOPUSH | G_MTX_MUL | G_MTX_MODELVIEW);
    gSPEndDisplayList(gfx++);
}

/**
 * Geo callback (jump-table slot 0x178). Builds
 * DisplayList_BuildRotationMatrixSegmentAlt2 on the build pass. Only non-species models reference it.
 */
void DisplayList_InitRotationMatrixSegmentAlt2(s32 arg0, unk_func_80011B94* display_node) {
    Gfx* gfx;

    if (arg0 == 2) {
        gfx = (Gfx*)Gfx_AllocDisplayList(0x50);
        display_node->gfx = gfx;
        DisplayList_BuildRotationMatrixSegmentAlt2(gfx);
    }
}
