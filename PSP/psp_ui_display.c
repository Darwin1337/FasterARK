#include <pspdisplay.h>
#include <pspge.h>
#include "psp_ui.h"

static uint32_t *videoMemory;
static unsigned backIndex;

void uiInit(void)
{
    videoMemory = sceGeEdramGetAddr();
    backIndex = 0;
    sceDisplaySetMode(PSP_DISPLAY_MODE_LCD, UI_WIDTH, UI_HEIGHT);
}

uint32_t *uiBackBuffer(void)
{
    /* The CPU writes the back buffer through the uncached VRAM alias. */
    return (uint32_t *)((uintptr_t)(videoMemory + backIndex * UI_STRIDE * UI_HEIGHT) | 0x40000000u);
}

void uiWaitFrame(void)
{
    sceDisplayWaitVblankStart();
}

void uiPresent(void)
{
    sceDisplaySetFrameBuf(videoMemory + backIndex * UI_STRIDE * UI_HEIGHT,
                          UI_STRIDE, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
    uiWaitFrame();
    backIndex ^= 1u;
}
