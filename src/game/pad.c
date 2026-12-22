#include "game/pad.h"
#include "game/object.h"
#include "game/main.h"
#include "game/home.h"
#include "game/audio.h"
#include "game/memory.h"


typedef struct KPADParamAuto_s {
	s16 ovl;
	float posPlayRadius;
	float posSensitivity;
	float horiPlayRadius;
	float horiSensitivity;
	float distPlayRadius;
	float distSensitivity;
	float accPlayRadius;
	float accSensitivity;
} KPAD_PARAM_AUTO;

typedef struct RumbleData_s {
	s16 time;
	s16 maxTime;
	s16 numRumble;
	s16 offTime;
	s16 onTime;
} RUMBLE_DATA;

typedef struct WPadWork_s {
	u8 data[50];
} WPAD_WORK;

#include "padtbl.inc"

static s32 chanTbl[HUPAD_MAX] = { WPAD_CHAN0, WPAD_CHAN1, WPAD_CHAN2, WPAD_CHAN3 };


static s32 _WPadValidStatusNum[HUPAD_MAX];
KPADStatus HuWPadStatus[HUPAD_MAX][HUPAD_STATUS_MAX];
static WPAD_WORK lbl_8020D0D8[HUPAD_MAX];
static float _WPadStkY[HUPAD_MAX];
static float _WPadStkX[HUPAD_MAX];
static int padStatErrOld[HUPAD_MAX];
static RUMBLE_DATA rumbleData[HUPAD_MAX];
float HuPadTrigRf[HUPAD_MAX];
float HuPadTrigLf[HUPAD_MAX];
float HuPadSubStkYf[HUPAD_MAX];
float HuPadSubStkXf[HUPAD_MAX];
float HuPadStkYf[HUPAD_MAX];
float HuPadStkYfOld[HUPAD_MAX];
float HuPadStkXf[HUPAD_MAX];
float HuPadStkXfOld[HUPAD_MAX];


u16 HuGcPadBtn[HUPAD_MAX];
u16 HuGcPadBtnDown[HUPAD_MAX];
u16 HuPadBtn[HUPAD_MAX];
u16 HuPadBtnDown[HUPAD_MAX];
u16 HuPadBtnRep[HUPAD_MAX];
s8 HuPadStkX[HUPAD_MAX];
s8 HuPadStkY[HUPAD_MAX];
s8 HuPadSubStkX[HUPAD_MAX];
s8 HuPadSubStkY[HUPAD_MAX];
u8 HuPadTrigL[HUPAD_MAX];
u8 HuPadTrigR[HUPAD_MAX];
u8 HuPadDStk[HUPAD_MAX];
u8 HuPadDStkRep[HUPAD_MAX];
u8 HuPadDStkDown[HUPAD_MAX];
s8 HuPadErr[HUPAD_MAX];
u16 HuWPadBtn[HUPAD_MAX];
u16 HuWPadBtnDown[HUPAD_MAX];
u16 HuWPadBtnRel[HUPAD_MAX];
u16 HuWPadBtnRep[HUPAD_MAX];
u16 HuWPadDStk[HUPAD_MAX];
u16 HuWPadDStkDown[HUPAD_MAX];
u16 HuWPadDStkRel[HUPAD_MAX];
u16 HuWPadDStkRep[HUPAD_MAX];
s8 HuWPadFSStkX[HUPAD_MAX];
s8 HuWPadFSStkY[HUPAD_MAX];
static s8 _WPadErr[HUPAD_MAX];
static u16 _WPadBtn[HUPAD_MAX];
static u16 _WPadBtnDown[HUPAD_MAX];
static u16 _WPadBtnRel[HUPAD_MAX];
static u16 _WPadBtnRep[HUPAD_MAX];
static s16 _WPadRepCnt[HUPAD_MAX];
static u16 _WPadBtnOld[HUPAD_MAX];
static u16 _WPadDStk[HUPAD_MAX];
static u16 _WPadDStkDown[HUPAD_MAX];
static u16 _WPadDStkRel[HUPAD_MAX];
static u16 _WPadDStkRep[HUPAD_MAX];
static s16 _WPadDStkRepCnt[HUPAD_MAX];
static u16 _WPadDStkRepOld[HUPAD_MAX];
static s8 _WPadFSStkX[HUPAD_MAX];
static s8 _WPadFSStkY[HUPAD_MAX];
static s8 _PadErr[HUPAD_MAX];
s8 lbl_802CDD70[HUPAD_MAX];
static s32 WPadBtnPlayerMask;
static s32 WPadBtnMask;
static HUPAD_INIT_HOOK PadInitHook;
static BOOL PadInitF;
static BOOL NeedInitF;
static s32 InitCounter;
static s16 RumbleCounter;
s32 VCounter;


static u32 GlobalCounterPrev = -1;

static void PadReadVSync(u32 retrace_count);
static void WPadInit(s16 padNo, BOOL disableMotor);

void HuPadInit(HUPAD_INIT_HOOK hook)
{
	int i;
	BOOL old;
	InitCounter = 120;
	NeedInitF = FALSE;
	PadInitF = FALSE;
	old = OSDisableInterrupts();
	VISetPostRetraceCallback(PadReadVSync);
	OSRestoreInterrupts(old);
	for(i=0; i<HUPAD_MAX; i++) {
		WPadInit(i, FALSE);
	}
	PadInitHook = hook;
}

static inline u16 GetGCPadBtn(u16 wpadBtn)
{
	u16 i;
	u16 btn = 0;
	u16 map[12][2] = {
		{ WPAD_BUTTON_UP, PAD_BUTTON_UP },
        { WPAD_BUTTON_DOWN, PAD_BUTTON_DOWN },
        { WPAD_BUTTON_LEFT, PAD_BUTTON_LEFT },
        { WPAD_BUTTON_RIGHT, PAD_BUTTON_RIGHT },
        { WPAD_BUTTON_A, PAD_BUTTON_A },
        { WPAD_BUTTON_B, PAD_BUTTON_B },
        { WPAD_BUTTON_2, PAD_BUTTON_X },
        { WPAD_BUTTON_1, PAD_BUTTON_Y },
        { WPAD_BUTTON_Z, PAD_TRIGGER_L },
        { WPAD_BUTTON_C, PAD_TRIGGER_R },
        { WPAD_BUTTON_PLUS, PAD_BUTTON_START },
        { WPAD_BUTTON_MINUS, PAD_TRIGGER_Z },
	};
	
	for (i = 0; i < 12; i++) {
        if (wpadBtn & map[i][0]) {
            btn |= map[i][1];
        }
    }
    return btn;
}

void HuPadRead(void)
{
	s16 i;
	if(InitCounter >= 0) {
		return;
	}
	if(NeedInitF) {
		PadInitF = TRUE;
		HuWPadInit();
		NeedInitF = FALSE;
		OSReport("PadInit\n");
		if(PadInitHook) {
			PadInitHook();
		}
	}
	HuWPadDataRead();
	for(i=0; i<HUPAD_MAX; i++) {
		HuPadBtn[i] = GetGCPadBtn(HuWPadBtn[i]);
		HuPadBtnDown[i] = GetGCPadBtn(HuWPadBtnDown[i]);
		HuPadBtnRep[i] = GetGCPadBtn(HuWPadBtnRep[i]);
		HuPadStkX[i] = HuWPadFSStkX[i];
		HuPadStkXfOld[i] = HuPadStkXf[i];
		HuPadStkY[i] = HuWPadFSStkY[i];
		HuPadStkYfOld[i] = HuPadStkYf[i];
		HuPadSubStkX[i] = 0;
		HuPadSubStkXf[i] = 0;
		HuPadSubStkY[i] = 0;
		HuPadSubStkYf[i] = 0;
		HuPadTrigL[i] = 0;
		HuPadTrigLf[i] = 0;
		HuPadTrigR[i] = 0;
		HuPadTrigRf[i] = 0;
		if (HuPadBtn[i] & PAD_TRIGGER_L) {
			HuPadTrigL[i] = 150;
			HuPadTrigLf[i] = 1.0f;
		}
		if (HuPadBtn[i] & PAD_TRIGGER_R) {
			HuPadTrigR[i] = 150;
			HuPadTrigRf[i] = 1.0f;
		}
		HuPadDStk[i] = GetGCPadBtn(HuWPadDStk[i]);
		HuPadDStkDown[i] = GetGCPadBtn(HuWPadDStkDown[i]);
		HuPadDStkRep[i] = GetGCPadBtn(HuWPadDStkRep[i]);
		if(_WPadErr[i] == 0) {
			HuPadErr[i] = 0;
		} else {
			HuPadErr[i] = -1;
		}
		HuGcPadBtn[i] = HuPadBtn[i];
		HuGcPadBtnDown[i] = HuPadBtnDown[i];
	}
}

u16 HuPadDStkGet(s16 padNo)
{
	return GetGCPadBtn(HuWPadDStk[padNo] & 0xF);
}

s32 fn_8000A1D4(void)
{
	return 0;
}

void HuPadRumbleSet(s16 pad, s16 maxTime, s16 offTime, s16 onTime)
{
	HuWPadRumbleSet(pad, maxTime, offTime, onTime);
}

void HuPadRumbleStop(s16 pad)
{
	HuWPadRumbleStop(pad);
}

void HuPadRumbleAllStop(void)
{
	HuWPadRumbleAllStop();
}

u32 HuPadRumbleGet(void)
{
	return PAD_CHAN0_BIT|PAD_CHAN1_BIT|PAD_CHAN2_BIT|PAD_CHAN3_BIT;
}

s16 HuPadStatGet(s16 pad)
{
	if(HuWPadErrGet(pad) == WPAD_ERR_NONE) {
		return PAD_ERR_NONE;
	} else {
		return PAD_ERR_NO_CONTROLLER;
	}
}

static void *PadMalloc(u32 size);
static u8 PadFree(void *ptr);
static void PadConnect(s32 chan, s32 result);

void HuWPadInit(void)
{
	s16 i;
	WPADRegisterAllocator(PadMalloc, PadFree);
    KPADInit();
	HuWPadParamSet(DLL_NONE);
	for(i=0; i<HUPAD_MAX; i++) {
		memset(&rumbleData[i], 0, sizeof(RUMBLE_DATA));
		_PadErr[i] = WPAD_ERR_NO_CONTROLLER;
		lbl_802CDD70[i] = -1;
		padStatErrOld[i] = 0;
		WPADSetConnectCallback(i, PadConnect);
	}
	HuWPadDataRead();
	for(i=0; i<HUPAD_MAX; i++) {
		WPADControlMotor(chanTbl[i], WPAD_MOTOR_STOP);
		HuWPadDPDEnableSet(i, FALSE);
		KPADCalibrateDPD(i);
	}
	HuAudManWPADUnk(30, 0);
	HuWPadBtnMaskSet(0, 0);
	WPADSetAutoSleepTime(5);
}

static void *PadMalloc(u32 size)
{
	return HuMemDirectMalloc(HEAP_HEAP2, size);
}

static u8 PadFree(void *ptr)
{
	HuMemDirectFree(ptr);
	return TRUE;
}

static void PadConnect(s32 chan, s32 result)
{
	if (result == WPAD_ERR_NONE) {
        HuAudManWPADSpeakerOn(chan);
    } else if (result == WPAD_ERR_NO_CONTROLLER) {
        HuAudManWPADSpeakerOff(chan);
    }
}

static void WPadDPDAutoSet(s16 ovl);
static void WPadParamAutoSet(s16 ovl);

void HuWPadParamSet(s16 ovl)
{
	s16 i;

    if (PadInitF) {
        KPADReset();
        for (i = 0; i < HUPAD_MAX; i++) {
            KPADSetPosParam(chanTbl[i], 0.0f, 1.0f);
            KPADSetHoriParam(chanTbl[i], 0.0f, 1.0f);
            KPADSetDistParam(chanTbl[i], 0.0f, 1.0f);
            KPADSetAccParam(chanTbl[i], 0.0f, 1.0f);
        }
        if (ovl != DLL_NONE) {
            WPadDPDAutoSet(ovl);
            WPadParamAutoSet(ovl);
        }
    }
}

void HuWPadDataRead(void)
{
	s16 i;
	for(i=0; i<HUPAD_MAX; i++) {
		HuWPadBtn[i] = _WPadBtn[i];
		HuWPadBtnDown[i] = _WPadBtnDown[i];
		HuWPadBtnRel[i] = _WPadBtnRel[i];
		HuWPadBtnRep[i] = _WPadBtnRep[i];
		HuWPadDStk[i] = _WPadDStk[i];
		HuWPadDStkDown[i] = _WPadDStkDown[i];
		HuWPadDStkRel[i] = _WPadDStkRel[i];
		HuWPadDStkRep[i] = _WPadDStkRep[i];
		_WPadErr[i] = _PadErr[i];
		HuWPadFSStkX[i] = _WPadFSStkX[i];
		HuWPadFSStkY[i] = _WPadFSStkY[i];
		HuPadStkXf[i] = _WPadStkX[i];
		HuPadStkYf[i] = _WPadStkY[i];
		_WPadBtnDown[i] = _WPadBtnRel[i] = 0;
		_WPadDStkDown[i] =_WPadDStkRel[i] = 0;
	}
}

static void WPadInit(s16 padNo, BOOL disableMotor)
{
	memset(&rumbleData[padNo], 0, sizeof(RUMBLE_DATA));
	_WPadBtn[padNo] = 0;
	_WPadBtnDown[padNo] = 0;
	_WPadBtnRel[padNo] = 0;
	_WPadBtnRep[padNo] = 0;
	_WPadRepCnt[padNo] = 20;
	_WPadBtnOld[padNo] = 0;
	_WPadDStk[padNo] = 0;
	_WPadDStkDown[padNo] = 0;
	_WPadDStkRel[padNo] = 0;
	_WPadDStkRep[padNo] = 0;
	_WPadDStkRepCnt[padNo] = 20;
	_WPadDStkRepOld[padNo] = 0;
	_WPadFSStkX[padNo] = 0;
	_WPadFSStkY[padNo] = 0;
	_WPadStkX[padNo] = 0;
	_WPadStkY[padNo] = 0;
	if(disableMotor) {
		WPADControlMotor(chanTbl[padNo], WPAD_MOTOR_STOP);
	}
}

static void PadADConv(s16 padNo, KPADStatus *status);
static void WPadBtnMaskExec(int padNo);

//TODO: This function won't pool data
static void PadReadVSync(u32 retrace_count)
{
	u16 i;
	if(InitCounter >= 0) {
		InitCounter -= HuSysVWaitGet();
		if(InitCounter < 0) {
			NeedInitF = TRUE;
		}
	} else if(PadInitF && NeedInitF != TRUE && !HuDvdErrWait) {
		if(GlobalCounterPrev == GlobalCounter) {
			RumbleCounter++;
		} else {
			RumbleCounter = 0;
			GlobalCounterPrev = GlobalCounter;
		}
		for(i=0; i<HUPAD_MAX; i++) {
			WPAD_WORK *p = &lbl_8020D0D8[i];
			KPADStatus *status = &HuWPadStatus[i][0];
			u32 type;
			u16 delta;
			_WPadValidStatusNum[i] = KPADRead(chanTbl[i], status, HUPAD_STATUS_MAX);
			_PadErr[i] = status->wpad_err;
			_PadErr[i] = WPADProbe(chanTbl[i], &type);
			if(HuHomeStartFlagGet()) {
				WPadInit(i, FALSE);
				HuHomePadRead(i);
				continue;
			} else if(_PadErr[i]) {
				WPadInit(i, TRUE);
				continue;
			}
			if (status->dev_type != WPAD_DEV_CORE && status->dev_type != WPAD_DEV_FREESTYLE
				&& status->dev_type != WPAD_DEV_CLASSIC && status->dev_type != WPAD_DEV_FUTURE) {
				WPadInit(i, TRUE);
				continue;
			}
			delta = status->hold ^ _WPadBtnOld[i];
			if(RumbleCounter == 0 || RumbleCounter > 3) {
				_WPadBtn[i] = status->hold;
			} else {
				_WPadBtn[i] |= status->hold;
			}
			_WPadBtnDown[i] |= delta & status->hold;
			_WPadBtnRel[i] |= delta & ~status->hold;
			if(status->hold && status->hold != _WPadBtnOld[i]) {
				_WPadBtnRep[i] = _WPadBtn[i];
				_WPadRepCnt[i] = 20;
			} else {
				if(_WPadRepCnt[i] < 0) {
					_WPadBtnRep[i] = _WPadBtn[i];
					_WPadRepCnt[i] = 4;
				} else if(RumbleCounter == 0) {
					_WPadBtnRep[i] = 0;
				}
				_WPadRepCnt[i]--;
			}
			_WPadBtnOld[i] = status->hold;
			if(status->dev_type == WPAD_DEV_FREESTYLE) {
				_WPadFSStkX[i] = (int)(status->ex_status.fs.stick.x*56.0f);
				_WPadFSStkY[i] = (int)(status->ex_status.fs.stick.y*56.0f);
				_WPadStkX[i] = status->ex_status.fs.stick.x;
				_WPadStkY[i] = status->ex_status.fs.stick.y;
			} else {
				_WPadFSStkX[i] = 0;
				_WPadFSStkY[i] = 0;
				_WPadStkX[i] = 0;
				_WPadStkY[i] = 0;
			}
			PadADConv(i, status);
			HuWPadRumbleExec(i);
			WPadBtnMaskExec(i);
		}
	}
	
	VCounter++;
}


static void PadADConv(s16 padNo, KPADStatus *status)
{
	u16 btn;
    u16 btnChange;
    f32 x;
    f32 y;
    f32 absX;
    f32 absY;

    btnChange = 0;
    btn = 0;
    if (status->dev_type == WPAD_DEV_FREESTYLE) {
        x = status->ex_status.fs.stick.x;
        y = status->ex_status.fs.stick.y;
    } else {
        x = 0.0f;
        y = 0.0f;
    }
    if (status->hold & WPAD_BUTTON_UP) {
        y += 1.0f;
    }
    if (status->hold & WPAD_BUTTON_DOWN) {
        y -= 1.0f;
    }
    if (status->hold & WPAD_BUTTON_LEFT) {
        x -= 1.0f;
    }
    if (status->hold & WPAD_BUTTON_RIGHT) {
        x += 1.0f;
    }
    absX = (x < 0.0f) ? -x : x;
    absY = (y < 0.0f) ? -y : y;
    if (absX > 0.4f) {
        if (x < 0.0f) {
            btn |= WPAD_BUTTON_LEFT;
        } else {
            btn |= WPAD_BUTTON_RIGHT;
        }
    }
    if (absY > 0.3f) {
        if (y < 0.0f) {
            btn |= WPAD_BUTTON_DOWN;
        } else {
            btn |= WPAD_BUTTON_UP;
        }
    }
    btnChange = btn ^ _WPadDStkRepOld[padNo];
    if (RumbleCounter == 0 || RumbleCounter > 3) {
        _WPadDStk[padNo] = btn;
    } else {
        _WPadDStk[padNo] |= btn;
    }
    _WPadDStkDown[padNo] |= btnChange & btn;
    _WPadDStkRel[padNo] |= btnChange & ~btn;
    if (btn != 0 && btn != _WPadDStkRepOld[padNo]) {
        _WPadDStkRep[padNo] = _WPadDStk[padNo];
        _WPadDStkRepCnt[padNo] = 20;
    } else {
        if (_WPadDStkRepCnt[padNo] < 0) {
            _WPadDStkRep[padNo] = _WPadDStk[padNo];
            _WPadDStkRepCnt[padNo] = 4;
        } else if (RumbleCounter == 0) {
            _WPadDStkRep[padNo] = 0;
        }
        _WPadDStkRepCnt[padNo]--;
    }
    _WPadDStkRepOld[padNo] = btn;
}

void HuWPadRumbleExec(s16 padNo)
{
	RUMBLE_DATA *rumble = &rumbleData[padNo];
	s16 time;
	if(rumble->maxTime != 0) {
		time = rumble->time%(rumble->offTime+rumble->onTime);
		if(time == 0) {
			WPADControlMotor(chanTbl[padNo], WPAD_MOTOR_RUMBLE);
		} else if(time == rumble->offTime) {
			WPADControlMotor(chanTbl[padNo], WPAD_MOTOR_STOP);
		}
		rumble->time++;
		if(rumble->time >= rumble->maxTime) {
			rumble->time = 0;
			rumble->maxTime = 0;
			WPADControlMotor(chanTbl[padNo], WPAD_MOTOR_STOP);
		}
	}
}

void HuWPadRumbleSet(s16 pad, s16 maxTime, s16 offTime, s16 onTime)
{
	RUMBLE_DATA *rumble = &rumbleData[pad];
	if(_PadErr[pad] == WPAD_ERR_NONE && rumble->maxTime <= 0) {
		rumble->time = 0;
		rumble->maxTime = maxTime;
		rumble->numRumble = 5;
		rumble->offTime = offTime;
		rumble->onTime = onTime;
	}
}

void HuWPadRumbleStop(s16 pad)
{
	RUMBLE_DATA *rumble = &rumbleData[pad];
	rumble->time = 0;
	rumble->maxTime = 0;
	WPADControlMotor(chanTbl[pad], WPAD_MOTOR_STOP);
}

static inline BOOL WPadIsInit(void)
{
	if(PadInitF == TRUE && NeedInitF == FALSE) {
		return TRUE;
	} else {
		return FALSE;
	}
}

void HuWPadRumbleAllStop(void)
{
	s16 i;
	if(WPadIsInit()) {
		for(i=0; i<HUPAD_MAX; i++) {
			HuWPadRumbleStop(i);
		}
	}
}

s8 HuWPadErrGet(s16 padNo)
{
	return _PadErr[padNo];
}

u8 HuWPadBatteryLevelGet(s16 padNo)
{
	WPADInfo info;
	if(_PadErr[padNo] == WPAD_ERR_NONE && WPADGetInfo(chanTbl[padNo], &info) == WPAD_ERR_NONE) {
		return info.battery;
	} else {
		return 0;
	}
}

BOOL HuWPadAccelGet(s16 padNo, HuVecF *acc, f32 *acc_value, f32 *acc_speed)
{
	KPADStatus *status;
	status = &HuWPadStatus[padNo][0];
	if(_PadErr[padNo] != WPAD_ERR_NONE || HuHomeStartFlagGet()) {
		return FALSE;
	}
	if(status->dev_type != WPAD_DEV_CORE && status->dev_type != WPAD_DEV_FREESTYLE
		&& status->dev_type != WPAD_DEV_CLASSIC && status->dev_type != WPAD_DEV_FUTURE) {
			return FALSE;
		}
	if(acc) {
		acc->x = status->acc.x;
		acc->y = status->acc.y;
		acc->z = status->acc.z;
	}
	if(acc_value) {
		*acc_value = status->acc_value;
	}
	if(acc_speed) {
		*acc_speed = status->acc_speed;
	}
	return TRUE;
}

BOOL HuWPadFSAccelGet(s16 padNo, HuVecF *acc, f32 *acc_value, f32 *acc_speed)
{
	KPADStatus *status;
	status = &HuWPadStatus[padNo][0];
	if(_PadErr[padNo] != WPAD_ERR_NONE || HuHomeStartFlagGet()) {
		return FALSE;
	}
	if(status->dev_type != WPAD_DEV_FREESTYLE) {
		return FALSE;
	}
	if(acc) {
		acc->x = status->ex_status.fs.acc.x;
		acc->y = status->ex_status.fs.acc.y;
		acc->z = status->ex_status.fs.acc.z;
	}
	if(acc_value) {
		*acc_value = status->ex_status.fs.acc_value;
	}
	if(acc_speed) {
		*acc_speed = status->ex_status.fs.acc_speed;
	}
	return TRUE;
}

s16 HuWPadPosGet(s16 padNo, HuVec2f *pos, HuVec2f *vec, f32 *speed)
{
	KPADStatus *status;
	status = &HuWPadStatus[padNo][0];
	if(_PadErr[padNo] != WPAD_ERR_NONE || HuHomeStartFlagGet()) {
		return FALSE;
	}
	if(status->dev_type != WPAD_DEV_CORE && status->dev_type != WPAD_DEV_FREESTYLE
		&& status->dev_type != WPAD_DEV_CLASSIC && status->dev_type != WPAD_DEV_FUTURE) {
			return FALSE;
		}
	if(!WPADIsDpdEnabled(padNo)) {
		KPADEnableDPD(padNo);
	}
	if(status->dpd_valid_fg <= 0) {
		return FALSE;
	}
	if(pos) {
		pos->x = status->pos.x;
		pos->y = status->pos.y;
	}
	if(vec) {
		vec->x = status->vec.x;
		vec->y = status->vec.y;
	}
	if(speed) {
		*speed = status->speed;
	}
	return status->dpd_valid_fg;
}

s32 HuWPadHoriGet(s16 padNo, HuVec2f *horizon, HuVec2f *hori_vec, f32 *hori_speed)
{
	KPADStatus *status;
	status = &HuWPadStatus[padNo][0];
	if(_PadErr[padNo] != WPAD_ERR_NONE || HuHomeStartFlagGet()) {
		return FALSE;
	}
	if(status->dev_type != WPAD_DEV_CORE && status->dev_type != WPAD_DEV_FREESTYLE
		&& status->dev_type != WPAD_DEV_CLASSIC && status->dev_type != WPAD_DEV_FUTURE) {
			return FALSE;
		}
	if(!WPADIsDpdEnabled(padNo)) {
		KPADEnableDPD(padNo);
	}
	if(status->dpd_valid_fg <= 0) {
		return FALSE;
	}
	if(horizon) {
		horizon->x = status->horizon.x;
		horizon->y = status->horizon.y;
	}
	if(hori_vec) {
		hori_vec->x = status->hori_vec.x;
		hori_vec->y = status->hori_vec.y;
	}
	if(hori_speed) {
		*hori_speed = status->hori_speed;
	}
	return status->dpd_valid_fg;
}

s16 HuWPadDistGet(s16 padNo, f32 *dist, f32 *dist_vec, f32 *dist_speed)
{
	KPADStatus *status;
	status = &HuWPadStatus[padNo][0];
	if(_PadErr[padNo] != WPAD_ERR_NONE || HuHomeStartFlagGet()) {
		return FALSE;
	}
	if(status->dev_type != WPAD_DEV_CORE && status->dev_type != WPAD_DEV_FREESTYLE
		&& status->dev_type != WPAD_DEV_CLASSIC && status->dev_type != WPAD_DEV_FUTURE) {
			return FALSE;
		}
	if(!WPADIsDpdEnabled(padNo)) {
		KPADEnableDPD(padNo);
	}
	if(status->dpd_valid_fg <= 0) {
		return FALSE;
	}
	if(dist) {
		*dist = status->dist;
	}
	if(dist_vec) {
		*dist_vec = status->dist_vec;
	}
	if(dist_speed) {
		*dist_speed = status->dist_speed;
	}
	return status->dpd_valid_fg;
}

void HuWPadPosParamSet(s16 padNo, f32 play_radius, f32 sensitivity)
{
	KPADSetPosParam(chanTbl[padNo], play_radius, sensitivity);
}

void HuWPadPosParamSetAll(f32 play_radius, f32 sensitivity)
{
	s16 i;
	for(i=0; i<HUPAD_MAX; i++) {
		HuWPadPosParamSet(i, play_radius, sensitivity);
	}
}

void HuWPadHoriParamSet(s16 padNo, f32 play_radius, f32 sensitivity)
{
	KPADSetHoriParam(chanTbl[padNo], play_radius, sensitivity);
}

void HuWPadHoriParamSetAll(f32 play_radius, f32 sensitivity)
{
	s16 i;
	for(i=0; i<HUPAD_MAX; i++) {
		HuWPadHoriParamSet(i, play_radius, sensitivity);
	}
}

void HuWPadDistParamSet(s16 padNo, f32 play_radius, f32 sensitivity)
{
	KPADSetDistParam(chanTbl[padNo], play_radius, sensitivity);
}

void HuWPadDistParamSetAll(f32 play_radius, f32 sensitivity)
{
	s16 i;
	for(i=0; i<HUPAD_MAX; i++) {
		HuWPadDistParamSet(i, play_radius, sensitivity);
	}
}

void HuWPadAccParamSet(s16 padNo, f32 play_radius, f32 sensitivity)
{
	KPADSetAccParam(chanTbl[padNo], play_radius, sensitivity);
}

void HuWPadAccParamSetAll(f32 play_radius, f32 sensitivity)
{
	s16 i;
	for(i=0; i<HUPAD_MAX; i++) {
		HuWPadAccParamSet(i, play_radius, sensitivity);
	}
}

void HuWPadDPDEnableSet(s16 padNo, BOOL enable)
{
	if(enable) {
		KPADEnableDPD(chanTbl[padNo]);
	} else {
		KPADDisableDPD(chanTbl[padNo]);
	}
}

s32 HuWPadVCounterGet(void)
{
	return VCounter;
}

static void WPadDPDAutoSet(s16 ovl)
{
	s16 i;
	i=0;
	while(1) {
		if(ovl != DPDOffTbl[i] && DPDOffTbl[i] != DLL_NONE) {
			i++;
		} else {
			break;
		}
	}
	
	if(ovl == DPDOffTbl[i]) {
		OSReport("# AUTO SET :: DPD OFF\n");
		for(i=0; i<HUPAD_MAX; i++) {
			HuWPadDPDEnableSet(i, FALSE);
		}
	} else {
		OSReport("# AUTO SET :: DPD ON\n");
		for(i=0; i<HUPAD_MAX; i++) {
			HuWPadDPDEnableSet(i, TRUE);
		}
	}
}

static void WPadParamAutoSet(s16 ovl)
{
	KPAD_PARAM_AUTO *pa;
	s16 i;
	i=0;
	pa = paramAutoTbl;
	while(1) {
		if(pa->ovl == ovl || pa->ovl == DLL_NONE) {
			break;
		}
		i++;
		pa++;
	}
	for(i=0; i<HUPAD_MAX; i++) {
		KPADSetPosParam(chanTbl[i], pa->posPlayRadius, pa->posSensitivity);
		KPADSetHoriParam(chanTbl[i], pa->horiPlayRadius, pa->horiSensitivity);
		KPADSetDistParam(chanTbl[i], pa->distPlayRadius, pa->distSensitivity);
		KPADSetAccParam(chanTbl[i], pa->accPlayRadius, pa->accSensitivity);
	}
	OSReport("# AUTO SET :: KPADSetPosParam (%.2f,%.2f)\n", pa->posPlayRadius, pa->posSensitivity);
    OSReport("# AUTO SET :: KPADSetHoriParam(%.2f,%.2f)\n", pa->horiPlayRadius, pa->horiSensitivity);
    OSReport("# AUTO SET :: KPADSetDistParam(%.2f,%.2f)\n", pa->distPlayRadius, pa->distSensitivity);
    OSReport("# AUTO SET :: KPADSetAccParam (%.2f,%.2f)\n", pa->accPlayRadius, pa->accSensitivity);
}

static void WPadBtnMaskExec(int padNo)
{
	if((1 << padNo) & WPadBtnPlayerMask) {
		_WPadBtn[padNo] &= ~WPadBtnMask;
		_WPadBtnDown[padNo] &= ~WPadBtnMask;
		_WPadBtnRel[padNo] &= ~WPadBtnMask;
		_WPadBtnRep[padNo] &= ~WPadBtnMask;
	}
}

void HuWPadBtnMaskSet(int playerMask, int btnMask)
{
	WPadBtnPlayerMask = playerMask;
	WPadBtnMask = btnMask;
}