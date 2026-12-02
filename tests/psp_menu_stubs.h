#ifndef PSP_MENU_STUBS_H
#define PSP_MENU_STUBS_H

#include <stdint.h>

typedef uint32_t u32;
typedef unsigned int SceSize;
typedef int SceUID;
typedef struct { u32 Buttons; } SceCtrlData;
typedef struct { unsigned int st_mode; } SceIoStat;
typedef struct { int unused; } KernelFunctions;

#define PSP_MODULE_INFO(...)
#define PSP_MAIN_THREAD_ATTR(...)
#define PSP_THREAD_ATTR_USER 1
#define PSP_THREAD_ATTR_VFPU 2
#define FIO_S_ISREG(mode) ((mode) == 0x2000)
#define PSP_CTRL_UP 0x0010
#define PSP_CTRL_DOWN 0x0040
#define PSP_CTRL_LEFT 0x0080
#define PSP_CTRL_RIGHT 0x0020
#define PSP_CTRL_LTRIGGER 0x0100
#define PSP_CTRL_RTRIGGER 0x0200
#define PSP_CTRL_CIRCLE 0x2000
#define PSP_CTRL_CROSS 0x4000
#define ARK_PATH_SIZE 108
#define FLASH1_PATH "flash1:/"
#define ARK_SETTINGS "SETTINGS.TXT"
#define ARK_SETTINGS_FLASH FLASH1_PATH ARK_SETTINGS
#define VSH_MENU "VSHMENU.PRX"
#define VSH_MENU_FLASH "flash0:/vsh/module/ark_satelite.prx"
#define USBDEV_PRX_FLASH "flash0:/kd/usbdevice.prx"
#define IDSREG_PRX_FLASH "flash0:/kd/idsregeneration.prx"


int sceIoGetstat(const char *path, SceIoStat *stat);
int sceCtrlReadBufferPositive(SceCtrlData *pad, int count);
SceUID sceKernelCreateThread(const char *name, int (*entry)(SceSize, void *),
    int priority, int stack, unsigned int attributes, void *option);
int sceKernelStartThread(SceUID thread, SceSize size, void *args);
int sceKernelWaitThreadEnd(SceUID thread, unsigned int *timeout);
int sceKernelDelayThread(unsigned int usec);
void sceKernelExitGame(void);

int pspXploitInitKernelExploit(void);
int pspXploitDoKernelExploit(void);
void pspXploitExecuteKernel(void (*entry)(void));

#endif
