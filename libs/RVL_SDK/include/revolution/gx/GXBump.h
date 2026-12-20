#ifndef GXBUMP_H
#define GXBUMP_H

#ifdef __cplusplus
extern "C" {
#endif

#include "revolution/gx/GXEnum.h"
#include "revolution/types.h"

extern void GXSetNumIndStages(u8);
extern void GXSetIndTexOrder(GXIndTexStageID, GXTexCoordID, GXTexMapID);

extern void GXSetIndTexMtx(GXIndTexMtxID, const f32[2][3], s8);

extern void GXSetTevIndWarp(GXTevStageID, GXIndTexStageID, GXBool, GXBool, GXIndTexMtxID);

void GXSetTevIndTile (GXTevStageID tev_stage, GXIndTexStageID ind_stage,
			     u16 tilesize_s, u16 tilesize_t, 
			     u16 tilespacing_s, u16 tilespacing_t, 
			     GXIndTexFormat format, GXIndTexMtxID matrix_sel,
			     GXIndTexBiasSel bias_sel, GXIndTexAlphaSel alpha_sel);

extern void GXSetTevIndirect(GXTevStageID, GXIndTexStageID, GXIndTexFormat, GXIndTexBiasSel, GXIndTexMtxID, GXIndTexWrap, GXIndTexWrap, GXBool,
                             GXBool, GXIndTexAlphaSel);

extern void GXSetIndTexCoordScale(GXIndTexStageID, GXIndTexScale, GXIndTexScale);

void GXSetTevDirect(GXTevStageID);

void __GXSetIndirectMask(u32);
void __GXFlushTextureState();

#ifdef __cplusplus
}
#endif

#endif  // GXBUMP_H
