#include "game/fault.h"
#include <stdarg.h>
#include <stdio.h>

typedef struct Xfb_Color_s {
    u8 y;
    u8 cb;
    u8 cr;
} XFB_COLOR;

typedef struct Xfb_Geometry_s {
    void *fb[4];
    u16 width;
    u16 height;
    u16 mode;
} XFB_GEOMETRY;

static XFB_COLOR XFB_Colors[5] = {
    { 0x00, 0x80, 0x80 },
    { 0xFF, 0x80, 0x80 },
    { 0xC0, 0x80, 0x80 },
    { 0x80, 0x80, 0x80 },
    { 0x40, 0x80, 0x80 }
};

#include "Ascii8x8_1bpp.inc"

static XFB_GEOMETRY XFB_Geometry;

static s32 (*XFB_putc)(u8 c, s32 x, s32 y);

static XFB_COLOR Draw_Color;

static s32 x_start;
static s32 y_start;

static s32 XFB_putcProgressive(u8 arg0, s32 arg1, s32 arg2);
static s32 XFB_putcInterlace(u8 arg0, s32 arg1, s32 arg2);
static s32 XFB_puts(s8* arg0, s32 arg1, s32 arg2);
static s32 XFB_putcS(u8 arg0, s32 arg1, s32 arg2);
static void XFB_WriteBackCache(void);
static void XFB_CR(s32 arg0, s32* arg1, s32* arg2);

void OSPanic(const char* file, int line, const char* msg, ...) {
    static char* titleMes = "OSPanic encounterd:";
    
    va_list list;
    s32 x;
    s32 y;
    char strBuf[1024];
    s32 puts;

    x = x_start = 0x10;
    y = y_start = 0x20;
    puts = XFB_puts((s8*)titleMes, x, y);
    XFB_CR(puts + 1, &x, &y);
    sprintf(strBuf, "%s:%d", file, line);
    puts = XFB_puts((s8*)strBuf, x, y);
    XFB_CR(puts, &x, &y);
    va_start(list, msg);
    vsnprintf(strBuf, 0x400U, msg, list);
    puts = XFB_puts((s8*)strBuf, x, y);
    XFB_CR(puts, &x, &y);
    XFB_WriteBackCache();
    PPCHalt();
    va_end(list);
}

void HuFaultInitXfbDirectDraw(GXRenderModeObj *mode) {
    s32 i;
    
    for (i = 0; i < 4; i++) {
        XFB_Geometry.fb[i] = 0;
    }
    
    XFB_Geometry.width = 0;
    XFB_Geometry.height = 0;
    XFB_Geometry.mode = 0;
    
    XFB_putc = XFB_putcProgressive;
    Draw_Color = XFB_Colors[1];
    
    if (mode) {
        XFB_Geometry.width = ((u16)mode->fbWidth + 0xF) & 0xFFFFFFF0;
        XFB_Geometry.height = mode->xfbHeight;
        XFB_Geometry.mode = mode->xFBmode;
        
        if (XFB_Geometry.mode == 0) {
            XFB_putc = XFB_putcInterlace;
        } else {
            XFB_putc = XFB_putcProgressive;
        }
    }
}

void HuFaultSetXfbAddress(s16 id, void *addr) {
    if (id >= 0 && id < 4) {
        XFB_Geometry.fb[id] = addr;
    }
}

static void XFB_WriteBackCache(void) {
    s32 i;
    void *fb;
    u32 size;

    size = XFB_Geometry.width * 2 * XFB_Geometry.height;
    
    if (size != 0) {
        for (i = 0; i < 4; i += 1) {
            fb = XFB_Geometry.fb[i];
            
            if (fb) {
                DCStoreRange(fb, size);
            }
        }
    }
}

static void XFB_CR(s32 value, s32* x_ptr, s32* y_ptr) {
    s32 numLines;
    s32 y;
    s32 x;

    x = *x_ptr;
    y = *y_ptr;
    
    x = x_start;
    y += 0x12;
    
    numLines = value & 7;
    if (numLines != 0) {
        y += numLines * 0x12;
    }

    *x_ptr = x;
    *y_ptr = y;
}

static s32 XFB_puts(s8* message, s32 x, s32 y) {
    s32 i;
    s32 crNum;
    s8 c;
    
    i = 0;
    
    do {
        c = *message++;
        
        if (c == '\n') {
            XFB_CR(0, &x, &y);
            
            i += 1;
        } else {
            crNum = XFB_putcS(c, x, y);
            
            if (crNum >= 0) {
                if (crNum != 0) {
                    crNum -= 1;

                    XFB_CR(crNum, &x, &y);
                    
                    i += crNum + 1;
                }
                x += 0x10;
            } else {
                break;
            }
        }
    } while(c != 0);
    
    return i;
}

static s32 XFB_putcS(u8 c, s32 x, s32 y) {
    XFB_COLOR colorOld;
    s32 crNum;
    
    crNum = 0;
    colorOld = Draw_Color;
    
    if (x + 0x11 >= XFB_Geometry.width) {
        XFB_CR(0, &x, &y);
        crNum++;
    }
    
    Draw_Color = XFB_Colors[0];
    XFB_putc(c, x, y - 2);
    XFB_putc(c, x, y + 2);
    XFB_putc(c, x - 1, y);
    XFB_putc(c, x + 1, y);
    
    Draw_Color = colorOld;
    XFB_putc(c, x, y);
    
    return crNum;
}

static s32 XFB_putcProgressive(u8 c, s32 x, s32 y) {
    u8 *src; //sp+0x30
    s32 fbIdx; //sp+0x2C
    s32 width; //sp+0x28
    s32 i; //sp+0x24
    s32 writeMaskIdx; //sp+0x20
    s32 j; //sp+0x1C
    s32 result; //sp+0x18
    s32 xfbOfs; //sp+0x14
    s32 pitch; //sp+0x10
    u8 colorY;
    u8 colorCr;
    u8 colorCb;

    u32 writeMask;
    u32 bits;
    u8* fb;
    
    result = 0;
    
    if (c == 0) {
        return -1;
    }
    
    if ((x+16) >= XFB_Geometry.width) {
        y += 18;
        x = x_start;
        result = 1;
    }
    
    if ((y+16) >= XFB_Geometry.height) {
        return -1;
    }
    
    colorY = Draw_Color.y;
    colorCb = Draw_Color.cb;
    colorCr = Draw_Color.cr;
    
    pitch = XFB_Geometry.width * 2;
    xfbOfs = (x & 0xFFFE) * 2 + y * pitch;
    src = Ascii8x8_1bpp + (c * 8);
    
    for(i=8; i; i--, src++) {
        for(j=2; j; j--, xfbOfs += pitch) {
            for (fbIdx = 0; fbIdx < 4; fbIdx++) {
                fb = XFB_Geometry.fb[fbIdx];
                
                if (fb != 0) {
                    fb += xfbOfs;
                    
                    bits = *src;
                    writeMask = 0;
                    writeMaskIdx = 0;
                    while (writeMaskIdx < 16) {
                        if (bits & 0xF != 0) {
                            writeMask |= 3 << writeMaskIdx;
                        }
                        writeMaskIdx += 2;
                        bits >>= 1;
                    }
                    width = 8;
                    if ((s32) (x & 1) != 0) {
                        writeMask *= 2;
                        width = 10;
                    }
                    
                    while (width != 0) {
                        if (writeMask & 3) {
                            fb[1] = colorCr;
                            fb[3] = colorCb;
                            
                            if (writeMask & 1) {
                                fb[0] = colorY;
                            }
                            if (writeMask & 2) {
                                fb[2] = colorY;
                            }
                        }
                        width -= 1;
                        fb += 4;
                        writeMask = writeMask >> 2;
                    }
                }
            }
        }
    }

    return result;
}

static s32 XFB_putcInterlace(u8 c, s32 x, s32 y) {
    u8 *src; //sp+0x1C
    s32 j; //sp+0x18
    s32 i; //sp+0x14
    s32 fbIdx; //r30

    s32 xfbOfs; //sp+0x10
    s32 pitch; //sp+0xC
    u8 colorY; //sp+0xA
    u8 colorCr; //sp+0x9
    u8 colorCb; //sp+0x8

    s16 bits;
    u8* fb;
    
    if (c == 0) {
        return -1;
    }
    
    if ((x+8) >= XFB_Geometry.width || (y+8) >= XFB_Geometry.height) {
        return -1;
    }

    colorY = Draw_Color.y;
    colorCb = Draw_Color.cb;
    colorCr = Draw_Color.cr;
    
    pitch = XFB_Geometry.width * 2;
    xfbOfs = ((x & 0xFFFE) * 2) + ((y >> 1) * pitch);
    src = Ascii8x8_1bpp + c * 8;
    
    for(i=8; i; i--, y++, src++, xfbOfs += pitch) {
        for (j = 0; j < 4; j += 2) {
            fbIdx = j;
            
            if ((s32) (y & 1) != 0) {
                fbIdx++;
            }
            
            fb = XFB_Geometry.fb[fbIdx];
            
            if (fb) {
                fb = fb + xfbOfs;
                bits = *src;
                fbIdx = 4;
                
                if (x & 1) {
                    bits <<= 1;
                    fbIdx = 5;
                }

                while (fbIdx) {
                    if (bits & 3) {
                        fb[1] = colorCr;
                        fb[3] = colorCb;
                        
                        if (bits & 1) {
                            fb[0] = colorY;
                        }
                        if (bits & 2) {
                            fb[2] = colorY;
                        }
                    }
                    
                    fbIdx--;
                    fb += 4;
                    bits >>= 2;
                }
            }
        }
    }

    return 0;
}
