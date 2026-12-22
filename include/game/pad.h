#ifndef GAME_PAD_H
#define GAME_PAD_H

#include <revolution.h>
#include <humath.h>

#define HUPAD_MAX 4
#define HUPAD_STATUS_MAX 10

typedef void (*HUPAD_INIT_HOOK)(void);

void HuPadInit(HUPAD_INIT_HOOK hook);
void HuPadRead(void);
u16 HuPadDStkGet(s16 padNo);
s32 fn_8000A1D4(void);
void HuPadRumbleSet(s16 pad, s16 maxTime, s16 offTime, s16 onTime);
void HuPadRumbleStop(s16 pad);
void HuPadRumbleAllStop(void);
u32 HuPadRumbleGet(void);

s16 HuPadStatGet(s16 pad);

void HuWPadInit(void);
void HuWPadDataRead(void);
void HuWPadRumbleSet(s16 pad, s16 maxTime, s16 offTime, s16 onTime);
void HuWPadRumbleStop(s16 pad);
void HuWPadRumbleAllStop(void);
void HuWPadRumbleExec(s16 padNo);
s8 HuWPadErrGet(s16 padNo);
u8 HuWPadBatteryLevelGet(s16 padNo);
BOOL HuWPadAccelGet(s16 padNo, HuVecF *acc, f32 *acc_value, f32 *acc_speed);
BOOL HuWPadFSAccelGet(s16 padNo, HuVecF *acc, f32 *acc_value, f32 *acc_speed);
s16 HuWPadPosGet(s16 padNo, HuVec2f *pos, HuVec2f *vec, f32 *speed);
s32 HuWPadHoriGet(s16 padNo, HuVec2f *horizon, HuVec2f *hori_vec, f32 *hori_speed);
s16 HuWPadDistGet(s16 padNo, f32 *dist, f32 *dist_vec, f32 *dist_speed);
void HuWPadPosParamSet(s16 padNo, f32 play_radius, f32 sensitivity);
void HuWPadPosParamSetAll(f32 play_radius, f32 sensitivity);
void HuWPadHoriParamSet(s16 padNo, f32 play_radius, f32 sensitivity);
void HuWPadHoriParamSetAll(f32 play_radius, f32 sensitivity);
void HuWPadDistParamSet(s16 padNo, f32 play_radius, f32 sensitivity);
void HuWPadDistParamSetAll(f32 play_radius, f32 sensitivity);
void HuWPadAccParamSet(s16 padNo, f32 play_radius, f32 sensitivity);
void HuWPadAccParamSetAll(f32 play_radius, f32 sensitivity);

void HuWPadParamSet(s16 ovl);
void HuWPadDPDEnableSet(s16 padNo, BOOL enable);
void HuWPadBtnMaskSet(int playerMask, int btnMask);
s32 HuWPadVCounterGet(void);

extern KPADStatus HuWPadStatus[HUPAD_MAX][HUPAD_STATUS_MAX];
extern float HuPadTrigRf[HUPAD_MAX];
extern float HuPadTrigLf[HUPAD_MAX];
extern float HuPadSubStkYf[HUPAD_MAX];
extern float HuPadSubStkXf[HUPAD_MAX];
extern float HuPadStkYf[HUPAD_MAX];
extern float HuPadStkYfOld[HUPAD_MAX];
extern float HuPadStkXf[HUPAD_MAX];
extern float HuPadStkXfOld[HUPAD_MAX];

extern u16 HuGcPadBtn[HUPAD_MAX];
extern u16 HuGcPadBtnDown[HUPAD_MAX];
extern u16 HuPadBtn[HUPAD_MAX];
extern u16 HuPadBtnDown[HUPAD_MAX];
extern u16 HuPadBtnRep[HUPAD_MAX];
extern s8 HuPadStkX[HUPAD_MAX];
extern s8 HuPadStkY[HUPAD_MAX];
extern s8 HuPadSubStkX[HUPAD_MAX];
extern s8 HuPadSubStkY[HUPAD_MAX];
extern u8 HuPadTrigL[HUPAD_MAX];
extern u8 HuPadTrigR[HUPAD_MAX];
extern u8 HuPadDStk[HUPAD_MAX];
extern u8 HuPadDStkOld[HUPAD_MAX];
extern u8 HuPadDStkDown[HUPAD_MAX];
extern s8 HuPadErr[HUPAD_MAX];
extern u16 HuWPadBtn[HUPAD_MAX];
extern u16 HuWPadBtnDown[HUPAD_MAX];
extern u16 HuWPadBtnRel[HUPAD_MAX];
extern u16 HuWPadBtnRep[HUPAD_MAX];
extern u16 HuWPadDStkRel[HUPAD_MAX];
extern u16 HuWPadDStkDown[HUPAD_MAX];
extern u16 HuWPadDStk[HUPAD_MAX];
extern u16 HuWPadDStkRep[HUPAD_MAX];
extern s8 HuWPadFSStkY[HUPAD_MAX];
extern s8 HuWPadFSStkX[HUPAD_MAX];

#endif