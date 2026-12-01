#ifndef PSP_MENU_STUBS_H
#define PSP_MENU_STUBS_H

#include <stdint.h>

typedef uint32_t u32;
typedef unsigned int SceSize;
typedef int SceUID;
typedef int64_t SceOff;
typedef struct { u32 Buttons; } SceCtrlData;
typedef struct { int unused; } KernelFunctions;
typedef struct TinyFontState TinyFontState;
struct ya2d_texture { int width, height, data_size; void *data; };

#define PSP_MODULE_INFO(...)
#define PSP_MAIN_THREAD_ATTR(...)
#define PSP_THREAD_ATTR_USER 1
#define PSP_THREAD_ATTR_VFPU 2
#define PSP_O_RDONLY 1
#define PSP_CTRL_UP 0x0010
#define PSP_CTRL_DOWN 0x0040
#define PSP_CTRL_CIRCLE 0x2000
#define PSP_CTRL_CROSS 0x4000
#define GU_PSM_8888 3
#define YA2D_PLACE_RAM 0

extern unsigned char msx[];

int sceIoOpen(const char *path, int flags, int mode);
int sceIoRead(int fd, void *buffer, SceSize size);
int sceIoClose(int fd);
int sceCtrlReadBufferPositive(SceCtrlData *pad, int count);
SceUID sceKernelCreateThread(const char *name, int (*entry)(SceSize, void *),
    int priority, int stack, unsigned int attributes, void *option);
int sceKernelStartThread(SceUID thread, SceSize size, void *args);
void sceKernelExitGame(void);

int pspXploitInitKernelExploit(void);
int pspXploitDoKernelExploit(void);
void pspXploitExecuteKernel(void (*entry)(void));

int ya2d_init(void);
void ya2d_set_vsync(int enabled);
struct ya2d_texture *ya2d_load_PNG_file_offset(const char *path, int location, SceOff offset);
struct ya2d_texture *ya2d_create_texture(int width, int height, int format, int place);
void ya2d_flush_texture(struct ya2d_texture *texture);
void ya2d_free_texture(struct ya2d_texture *texture);
void ya2d_start_drawing(void);
void ya2d_clear_screen(u32 color);
void ya2d_draw_texture(struct ya2d_texture *texture, int x, int y);
void ya2d_draw_rect(int x, int y, int width, int height, u32 color, int filled);
void *ya2d_get_drawbuffer(void);
void tinyFontPrintTextScreenBuf(void *buffer, unsigned char *font,
    int x, int y, const char *text, u32 color, TinyFontState *state);
void tinyFontPrintTextImage(void *image, int width, int height, unsigned char *font,
    int x, int y, const char *text, u32 color, TinyFontState *state);
void ya2d_finish_drawing(void);
void ya2d_swapbuffers(void);

#endif
