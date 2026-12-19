#ifndef GAME_INIT_H
#define GAME_INIT_H

#include <revolution.h>

extern MEMHeapHandle currentHeapHandleMEM1;
extern MEMHeapHandle currentHeapHandleMEM2;
extern GXRenderModeObj *RenderMode;
extern void *DemoFrameBuffer1;
extern void *DemoFrameBuffer2;
extern void *DemoCurrentBuffer;
extern u32 minimumVcount;
extern float minimumVcountf;
extern u32 worstVcount;

void HuSysInit(GXRenderModeObj *mode);
void HuSysBeforeRender(void);
void HuSysDoneRender(s32 retrace_count);
int HuSysFirstFrameGet(void);

#endif