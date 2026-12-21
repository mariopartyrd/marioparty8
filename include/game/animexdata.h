#ifndef _GAME_ANIMEXDATA_H
#define _GAME_ANIMEXDATA_H

#include <revolution.h>
#include "game/animdata.h"

#define ANIMEX_MAGIC 'ANIM'

#define ANIMEX_OBJ_ROOT 0
#define ANIMEX_OBJ_XFORM 2
#define ANIMEX_OBJ_IMAGE 3

#define ANIMEX_TRACK_POS 0
#define ANIMEX_TRACK_ROT 1
#define ANIMEX_TRACK_SCALE 2
#define ANIMEX_TRACK_COLOR 3

#define ANIMEX_CHANNEL_X 4
#define ANIMEX_CHANNEL_Y 5
#define ANIMEX_CHANNEL_Z 6
#define ANIMEX_CHANNEL_R 7
#define ANIMEX_CHANNEL_G 8
#define ANIMEX_CHANNEL_B 9
#define ANIMEX_CHANNEL_A 10

#define ANIMEX_CURVE_STEP 11
#define ANIMEX_CURVE_LINEAR 12
#define ANIMEX_CURVE_BEZIER 13
#define ANIMEX_CURVE_SPLINE 14

typedef struct AnimExObj_s ANIMEX_OBJ;

struct AnimExObj_s {
	s16 type; //0x00
	u16 childNum; //0x02
	ANIMEX_OBJ **children; //0x04
};

typedef struct AnimExXForm_s {
	ANIMEX_OBJ obj; //0x00
	Vec scale; //0x08
	Vec rot; //0x14
	Vec pos; //0x20
	Vec unk2C[2]; //0x2C
} ANIMEX_XFORM;

typedef struct AnimExImage_s {
	ANIMEX_OBJ obj; //0x00
	char *name; //0x08
	Vec vtx[4]; //0x0C
	HuVec2f st[4]; //0x3C
	float color[4]; //0x5C
	ANIMBMP *bmp; //0x6C
} ANIMEX_IMAGE;

typedef struct AnimExKey_s {
	u32 type; //0x00
	u32 time; //0x04
	float data[4]; //0x08
} ANIMEX_KEY;

typedef struct AnimExTrack_s {
	s16 type; //0x00
	u16 target; //0x02
	u16 param; //0x04
	u16 channel; //0x06
	s32 keyNum; //0x08
	ANIMEX_KEY *key; //0x0C
} ANIMEX_TRACK;

typedef struct AnimExData_s {
	u32 magic; //0x00
	s32 unk04;
	s32 frameCnt; //0x08
	s32 useCnt; //0x0C
	s32 rootObjCnt; //0x10
	s32 type1ObjCnt; //0x14
	s32 xformObjCnt; //0x18
	s32 imageObjCnt; //0x1C
	s32 trackCnt; //0x20
	s32 keyCnt; //0x24
	s32 bmpCnt; //0x28
	s32 objPtrCnt; //0x2C
	s32 bankCnt; //0x30
	s32 strCnt; //0x34
	ANIMEX_OBJ *rootObj; //0x38
	ANIMEX_OBJ *type1Obj; //0x3C
	ANIMEX_XFORM *xformObj; //0x40
	ANIMEX_IMAGE *imageObj; //0x44
	ANIMEX_TRACK *track; //0x48
	ANIMEX_KEY *key; //0x4C
	ANIMBMP *bmp; //0x50
	ANIMEX_OBJ **objPtr; //0x54
	s32 *bankStartTime; //0x58
	char *strTab; //0x5C
} ANIMEX_DATA;

#endif