#include "game/sprex.h"
#include "game/memory.h"
#include "game/hu3d.h"
#include "game/init.h"

#include <revolution/gx.h>

#include <string.h>

#define FIXUP_PTR(ptr, base) ((ptr)=(void *)((u32)(ptr)+(u32)(base)))

static Mtx MTXBuf[64];
static s32 MTXBufIdx;

static void SprExObjDraw(HUSPRITE *sp, void *obj);
static void SprExImageDraw(HUSPRITE *sp, ANIMEX_IMAGE *image);
static void SprExTexLoad(ANIMBMP *bmp, s16 texMapId, GXTexWrapMode wrapS, GXTexWrapMode wrapT, GXTexFilter filter);
static void SprExMotionExec(HUSPRITE *sp, float time);
static float SampleAnimEx(float time, s32 num, ANIMEX_KEY *keys);
static float SampleCurve(s32 type, float t0, float t, float t1, float *p0, float *p1, float *p2, float *p3);

ANIMEX_DATA *HuSprExRead(void *data)
{
	ANIMEX_DATA *animEx;
	void *base;
	int i;
	ANIMEX_OBJ **objPtr;
	
	animEx = data;
	base = data;
	FIXUP_PTR(animEx->rootObj, base);
	FIXUP_PTR(animEx->type1Obj, base);
	FIXUP_PTR(animEx->xformObj, base);
	FIXUP_PTR(animEx->imageObj, base);
	FIXUP_PTR(animEx->track, base);
	FIXUP_PTR(animEx->key, base);
	FIXUP_PTR(animEx->bmp, base);
	FIXUP_PTR(animEx->objPtr, base);
	FIXUP_PTR(animEx->strTab, base);
	FIXUP_PTR(animEx->bankStartTime, base);
	FIXUP_PTR(animEx->rootObj->children, base);
	FIXUP_PTR(animEx->type1Obj->children, base);
	for(i=0; i<animEx->xformObjCnt; i++) {
		FIXUP_PTR(animEx->xformObj[i].obj.children, base);
	}
	for(i=0; i<animEx->imageObjCnt; i++) {
		FIXUP_PTR(animEx->imageObj[i].obj.children, base);
		FIXUP_PTR(animEx->imageObj[i].name, base);
		FIXUP_PTR(animEx->imageObj[i].bmp, base);
	}
	for(i=0; i<animEx->trackCnt; i++) {
		FIXUP_PTR(animEx->track[i].key, base);
	}
	for(i=0; i<animEx->bmpCnt; i++) {
		if(animEx->bmp[i].palData) {
			FIXUP_PTR(animEx->bmp[i].palData, base);
		}
		FIXUP_PTR(animEx->bmp[i].data, base);
	}
	for(objPtr=animEx->objPtr, i=0; i<animEx->objPtrCnt; i++, objPtr++) {
		FIXUP_PTR(*objPtr, base);
	}
	return animEx;
}

BOOL HuSprExKill(ANIMEX_DATA *data)
{
	if(--data->useCnt > 0) {
		return FALSE;
	} else {
		HuMemDirectFree(data);
		return TRUE;
	}
}

s32 HuSprExMaxTimeGet(HUSPRITE *sp, int bank)
{
	if(sp->animEx->bankCnt == 0 || bank == -1) {
		return 0;
	}
	if(sp->animEx->bankCnt <= bank) {
		return sp->animEx->frameCnt;
	} else {
		return sp->animEx->bankStartTime[bank];
	}
}

void HuSprExBankSet(HUSPRITE *sp, int bank)
{
	if(bank == -1) {
		sp->animNo = sp->bank = -1;
		sp->time = 0;
	} else {
		HuSprExBankStart(sp, bank);
		HuSprExBankNoSet(sp, bank+1);
		sp->time = HuSprExMaxTimeGet(sp, bank);
	}
}

void HuSprExBankStart(HUSPRITE *sp, int bank)
{
	if(bank >= sp->animEx->bankCnt) {
		bank = -1;
	}
	sp->animNo = bank;
	sp->time = HuSprExMaxTimeGet(sp, bank);
}

void HuSprExBankNoSet(HUSPRITE *sp, int bank)
{
	if(bank >= sp->animEx->bankCnt) {
		bank = -1;
	}
	sp->bank = bank;
}

void HuSprExBmpReplace(HUSPRITE *sp, char *bmpName, ANIMDATA *anim, s32 animBmpNo)
{
	int i;
	if(!sp->animEx) {
		return;
	}
	for(i=0; i<sp->animEx->imageObjCnt; i++) {
		if(strcmp(sp->animEx->imageObj[i].name, bmpName) == 0) {
			sp->animEx->imageObj[i].bmp = &anim->bmp[animBmpNo];
			break;
		}
	}
	if(i == sp->animEx->imageObjCnt) {
		OSReport("Error: BmpReplace Error! name not found.\n");
	}
	
}

void HuSprExDisp(HUSPRITE *sp)
{
    ANIMEX_DATA *animEx = sp->animEx;
    Vec axis = { 0.0f, 0.0f, 1.0f };
    GXColor color;
    BOOL hasVtxColor ;
    Mtx scale;
    Mtx mtx;

    GXSetScissor(sp->scissorX, sp->scissorY, sp->scissorW, sp->scissorH);
    if (sp->attr & HUSPR_ATTR_VTXCOLOR) {
        hasVtxColor = TRUE;
        GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT0, GX_DF_CLAMP, GX_AF_NONE);
        if (sp->attr & HUSPR_ATTR_VTXCOLOR_ADD) {
            GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_TEXC, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
            GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
            GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO);
            GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        } else {
            GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
        }
    } else {
        hasVtxColor = FALSE;
        GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT0, GX_DF_CLAMP, GX_AF_SPOT);
        GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
    }
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    color.r = color.g = color.b = color.a = 255;
    GXSetChanAmbColor(GX_COLOR0A0, color);
    GXSetChanMatColor(GX_COLOR0A0, color);
    GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_C0, GX_CC_CPREV, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_APREV, GX_CA_A0, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetNumChans(1);
    if (sp->attr & HUSPR_ATTR_ADDCOL) {
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_NOOP);
    } else if (sp->attr & HUSPR_ATTR_INVCOL) {
        GXSetBlendMode(GX_BM_BLEND, GX_BL_ZERO, GX_BL_INVSRCCLR, GX_LO_NOOP);
    } else {
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    }
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
    GXSetZCompLoc(GX_FALSE);
    if (sp->zRot != 0.0f) {
        MTXRotAxisDeg(mtx, &axis, sp->zRot);
        PSMTXScale(scale, sp->scale.x, sp->scale.y, 1.0f);
        PSMTXConcat(mtx, scale, scale);
    } else {
        PSMTXScale(scale, sp->scale.x, sp->scale.y, 1.0f);
    }
    mtxTransCat(scale, sp->pos.x, sp->pos.y, 0.0f);
    MTXBufIdx = 0;
    MTXCopy(scale, MTXBuf[MTXBufIdx]);
    SprExMotionExec(sp, sp->time);
    SprExObjDraw(sp, animEx->rootObj);
    if (hasVtxColor) {
        HuSprDispInit();
    }
}


static void SprExObjDraw(HUSPRITE *sp, void *obj)
{
    Mtx mtx;
    Mtx rot;
    Mtx scale;
    Mtx trans;
    ANIMEX_XFORM *node;
    ANIMEX_OBJ *base;
    s32 i;
	static const Vec axis = { 0.0f, 0.0f, 1.0f };
	
    base = obj;
    switch (base->type) {
        case ANIMEX_OBJ_XFORM:
            node = obj;
            MTXTrans(trans, node->pos.x, node->pos.y, 0.0f);
            MTXRotAxisDeg(rot, &axis, (180.0 * (node->rot.z / M_PI)));
            MTXScale(scale, node->scale.x, node->scale.y, 0.0f);
            MTXConcat(trans, rot, mtx);
            MTXConcat(mtx, scale, mtx);
            MTXConcat(MTXBuf[MTXBufIdx], mtx, mtx);
            MTXBufIdx++;
            MTXCopy(mtx, MTXBuf[MTXBufIdx]);
            break;
			
        case ANIMEX_OBJ_IMAGE:
            SprExImageDraw(sp, (ANIMEX_IMAGE *)obj);
            break;
    }
    for (i=base->childNum-1; i>=0; i--) {
        SprExObjDraw(sp, base->children[i]);
    }
    if (base->type == ANIMEX_OBJ_XFORM) {
        MTXBufIdx--;
    }
}

static void SprExImageDraw(HUSPRITE *sp, ANIMEX_IMAGE *image)
{
    ANIMEX_DATA *animEx = sp->animEx;
    Vec axis = { 0.0f, 0.0f, 1.0f };
    Mtx mtx;
    GXColor color;
    ANIMBMP *bmp;

    if ((sp->attr & HUSPR_ATTR_VTXCOLOR) || 1.0f != sp->a || sp->r != 255 || sp->g != 255 || sp->b != 255
        || 1.0f != image->color[0] || 1.0f != image->color[1] || 1.0f != image->color[2] || 1.0f != image->color[3]) {
        color.r = image->color[0] * sp->r;
        color.g = image->color[1] * sp->g;
        color.b = image->color[2] * sp->b;
        color.a = (u16)(sp->a * (255.0f * image->color[3])) >> 8;
        GXSetTevColor(GX_TEVREG0, color);
        GXSetNumTevStages(2);
    } else {
        GXSetNumTevStages(1);
    }
    MTXConcat(*sp->groupMtx, MTXBuf[MTXBufIdx], mtx);
    GXLoadPosMtxImm(mtx, GX_PNMTX0);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    bmp = image->bmp;
    SprExTexLoad(bmp, 0, sp->wrapS, sp->wrapT, (sp->attr & HUSPR_ATTR_LINEAR) ? GX_LINEAR : GX_NEAR);
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3f32(image->vtx[0].x, image->vtx[0].y, 0.0f);
    GXTexCoord2f32(image->st[0].x * sp->uvScaleX, image->st[0].y * sp->uvScaleY);
    GXPosition3f32(image->vtx[1].x, image->vtx[1].y, 0.0f);
    GXTexCoord2f32(image->st[1].x * sp->uvScaleX, image->st[1].y * sp->uvScaleY);
    GXPosition3f32(image->vtx[2].x, image->vtx[2].y, 0.0f);
    GXTexCoord2f32(image->st[2].x * sp->uvScaleX, image->st[2].y * sp->uvScaleY);
    GXPosition3f32(image->vtx[3].x, image->vtx[3].y, 0.0f);
    GXTexCoord2f32(image->st[3].x * sp->uvScaleX, image->st[3].y * sp->uvScaleY);
	GXEnd();
}

static void SprExTexLoad(ANIMBMP *bmp, s16 texMapId, GXTexWrapMode wrapS, GXTexWrapMode wrapT, GXTexFilter filter)
{
    GXTexObj texObj;
    GXTlutObj tlutObj;
    s16 sizeX = (s16)bmp->sizeX;
    s16 sizeY = (s16)bmp->sizeY;
    switch(bmp->dataFmt & ANIM_BMP_FMTMASK) {
        case ANIM_BMP_RGBA8:
            GXInitTexObj(&texObj, bmp->data, sizeX, sizeY, GX_TF_RGBA8, wrapS, wrapT, GX_FALSE);
            break;

        case ANIM_BMP_RGB5A3:
        case ANIM_BMP_RGB5A3_DUPE:
            GXInitTexObj(&texObj, bmp->data, sizeX, sizeY, GX_TF_RGB5A3, wrapS, wrapT, GX_FALSE);
            break;
			
            
        case ANIM_BMP_C8:
            GXInitTlutObj(&tlutObj, bmp->palData, GX_TL_RGB5A3, bmp->palNumU);
            GXLoadTlut(&tlutObj, texMapId);
            GXInitTexObjCI(&texObj,bmp->data, sizeX, sizeY, GX_TF_C8, wrapS, wrapT, GX_FALSE, texMapId);
            break;
            
        case ANIM_BMP_C4:
            GXInitTlutObj(&tlutObj, bmp->palData, GX_TL_RGB5A3, bmp->palNumU);
            GXLoadTlut(&tlutObj, texMapId);
            GXInitTexObjCI(&texObj,bmp->data, sizeX, sizeY, GX_TF_C4, wrapS, wrapT, GX_FALSE, texMapId);
            break;
            
        case ANIM_BMP_IA8:
            GXInitTexObj(&texObj, bmp->data, sizeX, sizeY, GX_TF_IA8, wrapS, wrapT, GX_FALSE);
            break;
            
        case ANIM_BMP_IA4:
            GXInitTexObj(&texObj, bmp->data, sizeX, sizeY, GX_TF_IA4, wrapS, wrapT, GX_FALSE);
            break;
            
        case ANIM_BMP_I8:
            GXInitTexObj(&texObj, bmp->data, sizeX, sizeY, GX_TF_I8, wrapS, wrapT, GX_FALSE);
            break;
        
        case ANIM_BMP_I4:
            GXInitTexObj(&texObj, bmp->data, sizeX, sizeY, GX_TF_I4, wrapS, wrapT, GX_FALSE);
            break;
            
        case ANIM_BMP_A8:
            GXInitTexObj(&texObj, bmp->data, sizeX, sizeY, GX_CTF_A8, wrapS, wrapT, GX_FALSE);
            break;
            
        case ANIM_BMP_CMPR:
            GXInitTexObj(&texObj, bmp->data, sizeX, sizeY, GX_TF_CMPR, wrapS, wrapT, GX_FALSE);
            break;
            
        default:
            break;
    }
    GXInitTexObjLOD(&texObj, filter, filter, 0, 0, 0, GX_FALSE, GX_FALSE, GX_ANISO_1);
    GXLoadTexObj(&texObj, texMapId);
}

void HuSprExFinish(HUSPRITE *sp)
{
    ANIMEX_DATA *animEx;
    BOOL loop;
    float start;
    float end;
    float dir;

    animEx = sp->animEx;
    if (!(sp->attr & HUSPR_ATTR_NOANIM)) {
        if (sp->animNo == -1) {
            start = 0.0f;
        } else {
            start = HuSprExMaxTimeGet(sp, sp->animNo);
        }
        if (sp->bank == -1) {
            end = animEx->frameCnt;
        } else {
            end = HuSprExMaxTimeGet(sp, sp->bank);
        }
        loop = (sp->attr & HUSPR_ATTR_LOOP) ? FALSE : TRUE;
        dir = (sp->attr & HUSPR_ATTR_REVERSE) ? -1.0f : 1.0f;
        sp->time += minimumVcount * (dir * sp->speed);
        if (sp->time < start) {
            if (loop == FALSE) {
                sp->time = start;
            } else {
                sp->time = end + (sp->time - start);
            }
        } else if (sp->time > end - sp->speed) {
            if (loop == FALSE) {
                sp->time = end;
            } else {
                sp->time = start + (sp->time - end);
            }
        }
        if (sp->time < 0.0f) {
            sp->time = 0.0f;
        }
    }
}

static void SprExMotionExec(HUSPRITE *sp, float time)
{
    ANIMEX_DATA *animEx;
    ANIMEX_TRACK *track;
    ANIMEX_XFORM *xform;
    ANIMEX_IMAGE *image;
    float *dst;
    s32 i;

    animEx = sp->animEx;
    track = animEx->track;
    for(i = 0; i < animEx->trackCnt; i++, track++) {
        if (track->type == ANIMEX_OBJ_XFORM) {
            xform = &animEx->xformObj[track->target];
            switch (track->param) {
                case ANIMEX_TRACK_POS:
                    if (track->channel == ANIMEX_CHANNEL_X) {
                        dst = &xform->pos.x;
                    } else if (track->channel == ANIMEX_CHANNEL_Y) {
                        dst = &xform->pos.y;
                    } else {
                        dst = &xform->pos.z;
                    }
                    break;
                case ANIMEX_TRACK_ROT:
                    if (track->channel == ANIMEX_CHANNEL_X) {
                        dst = &xform->rot.x;
                    } else if (track->channel == ANIMEX_CHANNEL_Y) {
                        dst = &xform->rot.y;
                    } else {
                        dst = &xform->rot.z;
                    }
                    break;
                case ANIMEX_TRACK_SCALE:
                    if (track->channel == ANIMEX_CHANNEL_X) {
                        dst = &xform->scale.x;
                    } else if (track->channel == ANIMEX_CHANNEL_Y) {
                        dst = &xform->scale.y;
                    } else {
                        dst = &xform->scale.z;
                    }
                    break;
                default:
                    dst = NULL;
                    break;
            }
            if (!dst) {
                continue;
            }
        } else if (track->type == ANIMEX_OBJ_IMAGE) {
            image = &animEx->imageObj[track->target];
            if (track->param == ANIMEX_TRACK_COLOR) {
                if (track->channel == ANIMEX_CHANNEL_R) {
                    dst = &image->color[0];
                } else if (track->channel == ANIMEX_CHANNEL_G) {
                    dst = &image->color[1];
                } else if (track->channel == ANIMEX_CHANNEL_B) {
                    dst = &image->color[2];
                } else {
                    dst = &image->color[3];
                }
                *dst = SampleAnimEx(time, track->keyNum, track->key);
                if (*dst < 0.003921569f) {
                    *dst = 0.0f;
                }
            }
            continue;
        }
        *dst = SampleAnimEx(time, track->keyNum, track->key);
    }
}

static float SampleAnimEx(float time, s32 num, ANIMEX_KEY *keys)
{
	float result;
    s32 i;
    s32 prev;
    float prevTime;
    float *p0;
    float *p1;
    float *p2;
    float *p3;

    result = 0.0f;
    for (i = 0; i < num; i++) {
        if (keys[i].time > time || i + 1 >= num) {
            prev = i - 1;
            if (prev < 0) {
                prev = 0;
            }
            if (keys[i].type != ANIMEX_CURVE_BEZIER) {
                prevTime = keys[prev].time;
                p0 = NULL;
                if ((i-2) >= 0) {
                    p0 = keys[i-2].data;
                }
                p1 = keys[prev].data;
                p2 = keys[i].data;
                p3 = NULL;
                if((i+1) < num) {
                    p3 = keys[i+1].data;
                }
                if(keys[i].time <= time) {
                    result = SampleCurve(ANIMEX_CURVE_STEP, prevTime, time, keys[i].time, p2, p2, p2, p2);
                    break;
                } else {
                    result = SampleCurve(keys[i].type, prevTime, time, keys[i].time, p0, p1, p2, p3);
                    break;
                }
            } else {
                prevTime = keys[prev].time;
                p0 = keys[prev].data;
                p1 = keys[i].data;
                p2 = &keys[i].data[2];
                if(3.0f == keys[i].data[1]) {
                    p3 = &keys[i].data[3];
                } else {
                    p3 = NULL;
                }
                if (keys[i].time <= time) {
                    result = SampleCurve(ANIMEX_CURVE_STEP, prevTime, time, keys[i].time, p0, p1, p1, p1);
                    break;
                } else {
                    result = SampleCurve(keys[i].type, prevTime, time, keys[i].time, p0, p1, p2, p3);
                    break;
                }
            }
        }
    }
    return result;
}


/* Quadratic through b, c, d (no point before b). */
static f32 CurveQuadNext(f32 p0, f32 p1, f32 p2, f32 t)
{
    f32 a;
    f32 b;
    f32 c;

    a = p2 + (p0 + -2.0f * p1);
    b = -1.0f * p2 + (-3.0f * p0 + 4.0f * p1);
    c = 2.0f * p0;
    return 0.5f * (c + (a * t * t + b * t));
}

/* Quadratic through a, b, c (no point after c). */
static f32 CurveQuadPrev(f32 p0, f32 p1, f32 p2, f32 t)
{
    f32 a;
    f32 b;
    f32 c;

    a = p2 + (p0 + -2.0f * p1);
    b = -1.0f * p0 + p2;
    c = 2.0f * p1;
    return 0.5f * (c + (a * t * t + b * t));
}

/* Catmull-Rom segment b..c with neighbours a and d. */
static f32 CurveCubic(f32 p0, f32 p1, f32 p2, f32 p3, f32 t)
{
    f32 a;
    f32 b;
    f32 c;
    f32 d;

    a = p3 + (-3.0f * p2 + (-1.0f * p0 + 3.0f * p1));
    b = -1.0f * p3 + (4.0f * p2 + (2.0f * p0 + -5.0f * p1));
    c = -1.0f * p0 + p2;
    d = 2.0f * p1;
    return 0.5f * (d + (c * t + (a * t * t * t + b * t * t)));
}

static f32 EvalSpline(f32 *a, f32 *b, f32 *c, f32 *d, f32 t)
{
    if (a == NULL) {
        if (d == NULL) {
            return b[0] + t * (c[0] - b[0]);
        }
        return CurveQuadNext(*b, *c, *d, t);
    }
    if (d == NULL) {
        return CurveQuadPrev(*a, *b, *c, t);
    }
    return CurveCubic(*a, *b, *c, *d, t);
}

static float SampleCurve(s32 type, float t0, float t, float t1, float *p0, float *p1, float *p2, float *p3)
{
	f32 result;

    if (t1 - t0 > 1e-7f) {
        t = (t - t0) / (t1 - t0);
    }
    switch (type) {
        case ANIMEX_CURVE_STEP:
			if (t >= 1.0f) {
				if (p2) {
					result = p2[0];
				} else if (p1) {
					result = p1[0];
				} else {
					result = 0.0f;
				}
			} else {
				if (p1) {
					result = p1[0];
				} else if (p2) {
					result = p2[0];
				} else {
					result = 0.0f;
				}
			}
			break;
		case ANIMEX_CURVE_LINEAR:
			if (p1 == NULL) {
				result = EvalSpline(NULL, p2, p2, NULL, t);
			} else if (p2 == NULL) {
				result = EvalSpline(NULL, p1, p1, NULL, t);
			} else {
				result = EvalSpline(NULL, p1, p2, NULL, t);
			}
			break;
		case ANIMEX_CURVE_SPLINE:
			if (p1 == NULL) {
				result = EvalSpline(p0, p2, p2, p3, t);
			} else if (p2 == NULL) {
				result = EvalSpline(p0, p1, p1, p3, t);
			} else {
				result = EvalSpline(p0, p1, p2, p3, t);
			}
			break;
		case ANIMEX_CURVE_BEZIER:
			if (!p3) {
				result = 1.0f - t;
				result = p1[0] * (t * t) + (p0[0] * (result * result) + 2.0f * p2[0] * result * t);
			} else {
				result = 1.0f - t;
				result = p1[0] * (t * t * t) + (p0[0] * (result * result * result) + 3.0f * p2[0] * (result * result) * t + 3.0f * p3[0] * result * (t * t));
			}
			break;
    }
    return result;
}