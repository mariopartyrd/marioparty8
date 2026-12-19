#include "game/init.h"
#include "game/fault.h"
#include <revolution/os.h>
#include <revolution/gx.h>
#include <revolution/dvd.h>
#include <revolution/vi.h>
#include <revolution/pad.h>

#define FIFO_SIZE 0x60000

struct memory_info {
    void *start;
    void *end;
};

extern void HuAudInit(const char *brsarPath);
extern void HuPadInit(void (*onInit)(void));

extern void GWPlayerPadInit(void);

extern void HuCardInit(void);
extern void HuHomeInit(void);
extern void HuNandInit(void);

extern u32 frand(void);

static MEMAllocator expHeapAlloc;
static GXRenderModeObj rmodeobj;

static BOOL FirstFrame = TRUE;
GXRenderModeObj *RenderMode;
static void *DefaultFifo;
static GXFifoObj *DefaultFifoObj;
void *DemoFrameBuffer1;
void *DemoFrameBuffer2;
void *DemoCurrentBuffer;
u32 minimumVcount;
float minimumVcountf;
u32 worstVcount;
static int initVcount;
MEMHeapHandle currentHeapHandleMEM2;
MEMHeapHandle currentHeapHandleMEM1;


static void InitRenderMode(GXRenderModeObj *mode);
static void InitMem();
static void InitGX();
static void InitVI();
static void SwapBuffers();
static void LoadMemInfo();

void HuSysInit(GXRenderModeObj *mode)
{
    OSInit();
    DVDInit();
    VIInit();
    PADInit();
	initVcount = 1;
    if(VIGetTvFormat() != VI_MPAL &&
		SCGetProgressiveMode() == SC_PROGRESSIVE_MODE_ON &&
		VIGetDTVStatus() == 1) {
			initVcount = 2;
			if(VIGetScanMode() != 2) {
				initVcount = 100;
			}
			mode = &GXNtsc480Prog;
    }
    InitRenderMode(mode);
    InitMem();
    VIConfigure(RenderMode);
    VIConfigurePan(0, 0, 640, 480);
    DefaultFifo = MEMAllocFromExpHeap(currentHeapHandleMEM1, FIFO_SIZE);
    DefaultFifoObj = GXInit(DefaultFifo, FIFO_SIZE);
    InitGX();
    InitVI();
    HuFaultInitXfbDirectDraw(RenderMode);
    HuFaultSetXfbAddress(0, DemoFrameBuffer1);
    HuFaultSetXfbAddress(1, DemoFrameBuffer2);
    HuDvdErrDispInit(RenderMode, DemoFrameBuffer1, DemoFrameBuffer2);
    frand();
    HuMemInitAll();
	HuPadInit(GWPlayerPadInit);
    HuAudInit("/sound/MP8SND.brsar");
    minimumVcount = minimumVcountf = 1.0f;
    worstVcount = 0;
    OSInitFastCast();
    HuCardInit();
	HuHomeInit();
	HuNandInit();
}

static void InitRenderMode(GXRenderModeObj *mode)
{
    if(mode != NULL) {
        RenderMode = mode;
		RenderMode->viWidth = 660;
		RenderMode->viXOrigin = 30;
        return;
    }
    switch(VIGetTvFormat()) {
        case 0:
            RenderMode = &GXNtsc480IntDf;
            break;
            
        case 1:
            RenderMode = &GXPal528IntDf;
            break;
            
        case 2:
            RenderMode = &GXMpal480IntDf;
            break;
            
        default:
            OSPanic("init.c", 203, "DEMOInit: invalid TV format\n");
            break;
    }
    GXAdjustForOverscan(RenderMode, &rmodeobj, 0, 16);
    RenderMode = &rmodeobj;
}

static void InitGX()
{
    GXSetViewport(0, 0, RenderMode->fbWidth, RenderMode->xfbHeight, 0, 1);
    GXSetScissor(0, 0, RenderMode->fbWidth, RenderMode->efbHeight);
    GXSetDispCopySrc(0, 0, RenderMode->fbWidth, RenderMode->efbHeight);
    GXSetDispCopyDst(RenderMode->fbWidth, RenderMode->xfbHeight);
    GXSetDispCopyYScale(GXGetYScaleFactor(RenderMode->efbHeight, RenderMode->xfbHeight));
    GXSetCopyFilter(RenderMode->aa, RenderMode->sample_pattern, GX_TRUE, RenderMode->vfilter);
    if(RenderMode->aa) {
        GXSetPixelFmt(GX_PF_RGB565_Z16, GX_ZC_LINEAR);
    } else {
        GXSetPixelFmt(GX_PF_RGB8_Z24, GX_ZC_LINEAR);
    }
    GXCopyDisp(DemoCurrentBuffer, GX_TRUE);
    GXSetDispCopyGamma(GX_GM_1_0);
}

static void InitMem()
{
    void *spC = NULL;
    void *sp8 = NULL;
    u32 fbSize = (u16)(((u16)RenderMode->fbWidth+15) & ~15)*RenderMode->xfbHeight*2;
	void *arenaLo;
	void *arenaHi;
    u32 *fb1;
    u32 *fb2;
    u32 i;
	arenaLo = (void *)OSRoundUp32B(OSGetMEM2ArenaLo());
    DemoFrameBuffer1 = (void *)OSRoundUp32B((u32)arenaLo);
    DemoFrameBuffer2 = (void *)OSRoundUp32B((u32)DemoFrameBuffer1+fbSize);
	arenaLo = (void *)OSRoundUp32B((u32)DemoFrameBuffer2+fbSize);
	OSSetMEM2ArenaLo(arenaLo);
    DemoCurrentBuffer = DemoFrameBuffer2;
    fb1 = DemoFrameBuffer1;
    fb2 = DemoFrameBuffer2;
    for(i=0; i<fbSize/4; i++, fb1++, fb2++) {
        *fb1 = *fb2 = 0x800080;
    }
    DCStoreRangeNoSync(DemoFrameBuffer1, fbSize);
    DCStoreRangeNoSync(DemoFrameBuffer2, fbSize);
    arenaLo = (void *)OSRoundUp32B(OSGetArenaLo());
	arenaHi = (void *)OSRoundDown32B(OSGetArenaHi());
	currentHeapHandleMEM1 = MEMCreateExpHeapEx(arenaLo, (u32)arenaHi-(u32)arenaLo, 4);
	arenaLo = (void *)OSRoundUp32B(OSGetMEM2ArenaLo());
	arenaHi = (void *)OSRoundDown32B(OSGetMEM2ArenaHi());
	currentHeapHandleMEM2 = MEMCreateExpHeapEx(arenaLo, (u32)arenaHi-(u32)arenaLo, 4);
	MEMInitAllocatorForExpHeap(&expHeapAlloc, currentHeapHandleMEM2, 32);
}

static void InitVI()
{
    int i;
    VISetNextFrameBuffer(DemoFrameBuffer1);
    DemoCurrentBuffer = DemoFrameBuffer2;
    VIFlush();
    for(i=0; i<initVcount; i++) {
		VIWaitForRetrace();
	}
}

void HuSysBeforeRender(void)
{
    if(RenderMode->field_rendering) {
        GXSetViewportJitter(0, 0, RenderMode->fbWidth, RenderMode->xfbHeight, 0, 1, VIGetNextField());
    } else {
        GXSetViewport(0, 0, RenderMode->fbWidth, RenderMode->xfbHeight, 0, 1);
    }
    GXInvalidateVtxCache();
    GXInvalidateTexAll();
}

void HuSysDoneRender(s32 retrace_count)
{
    s32 retrace_dist;
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetColorUpdate(GX_TRUE);
    GXDrawDone();
    GXCopyDisp(DemoCurrentBuffer, GX_TRUE);
    if(minimumVcount != 0) {
        retrace_dist = VIGetRetraceCount()-retrace_count;
        if(worstVcount < retrace_dist) {
            worstVcount = retrace_dist;
        }
        while(VIGetRetraceCount()-retrace_count < minimumVcount-1) {
            VIWaitForRetrace();
        }
    }
    SwapBuffers();
}

static void SwapBuffers()
{
    VISetNextFrameBuffer(DemoCurrentBuffer);
    if(FirstFrame) {
        VISetBlack(GX_FALSE);
        FirstFrame = FALSE;
    }
    VIFlush();
    VIWaitForRetrace();
    if(DemoCurrentBuffer == DemoFrameBuffer1) {
        DemoCurrentBuffer = DemoFrameBuffer2;
    } else {
        DemoCurrentBuffer = DemoFrameBuffer1;
    }
}

int HuSysFirstFrameGet(void)
{
	return FirstFrame;
}