#include <string.h>
#include <pspsdk.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <pspgu.h>

#include <systemctrl_ark.h>
#include <rebootexconfig.h>
#include <libpspexploit.h>
#include <ya2d.h>
#include <tinyfont.h>

PSP_MODULE_INFO("FasterARK PSP", PSP_MODULE_USER, 1, 0);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER | PSP_THREAD_ATTR_VFPU);


KernelFunctions k_tbl;

#define CLEAR_COLOR 0x00000000
#define WHITE_COLOR 0xFFFFFFFF
#define MENU_PANEL_COLOR 0xFF202020

typedef enum {
    MENU_INSTALL,
    MENU_EXIT
} MenuOption;

typedef struct
{
    u32 magic;
    u32 version;
    u32 param_offset;
    u32 icon0_offset;
    u32 icon1_offset;
    u32 pic0_offset;
    u32 pic1_offset;
    u32 snd0_offset;
    u32 elf_offset;
    u32 psar_offset;
} PBPHeader;

int working = 1;
char* curtext = NULL;


struct ya2d_texture* background;
struct ya2d_texture* icon;

extern void kmain();
extern char* eboot_path;

static void startFrame(void){
    ya2d_start_drawing();
    ya2d_clear_screen(CLEAR_COLOR);
    if (background)
        ya2d_draw_texture(background, 0, 0);
    if (icon)
        ya2d_draw_texture(icon, 0, 272-icon->height);
}

static void drawInstallMenu(struct ya2d_texture *panel, MenuOption selected){
    /* Draw the panel and its labels together through the GPU. */
    u32 *pixels = panel->data;
    for (size_t i = 0; i < panel->data_size / sizeof(*pixels); ++i)
        pixels[i] = MENU_PANEL_COLOR;

    tinyFontPrintTextImage(pixels, panel->width, panel->height, msx,
        16, 12, "FasterARK", WHITE_COLOR, NULL);
    tinyFontPrintTextImage(pixels, panel->width, panel->height, msx, 16, 34,
        selected == MENU_INSTALL ? "> Install" : "  Install", WHITE_COLOR, NULL);
    tinyFontPrintTextImage(pixels, panel->width, panel->height, msx, 16, 48,
        selected == MENU_EXIT ? "> Exit" : "  Exit", WHITE_COLOR, NULL);
    tinyFontPrintTextImage(pixels, panel->width, panel->height, msx,
        16, 72, "Up/Down: Select   X: Confirm", WHITE_COLOR, NULL);
    ya2d_flush_texture(panel);

    startFrame();
    ya2d_draw_texture(panel, 112, 80);
    ya2d_finish_drawing();
    ya2d_swapbuffers();
}

static MenuOption chooseInstallAction(void){
    const u32 directions = PSP_CTRL_UP | PSP_CTRL_DOWN;
    /* A button already held when FasterARK opens must be released first. */
    u32 previous = directions | PSP_CTRL_CROSS;
    MenuOption selected = MENU_EXIT;
    struct ya2d_texture *panel = ya2d_create_texture(256, 96, GU_PSM_8888, YA2D_PLACE_RAM);
    if (!panel)
        return MENU_EXIT;
    drawInstallMenu(panel, selected);

    for (;;){
        SceCtrlData pad;
        if (sceCtrlReadBufferPositive(&pad, 1) != 1)
            continue;

        u32 pressed = pad.Buttons & ~previous;
        previous = pad.Buttons;
        u32 navigation = pressed & directions;

        /* A direction and Cross in the same sample only moves the cursor. */
        if (navigation == PSP_CTRL_UP && selected != MENU_INSTALL){
            selected = MENU_INSTALL;
            drawInstallMenu(panel, selected);
        }
        else if (navigation == PSP_CTRL_DOWN && selected != MENU_EXIT){
            selected = MENU_EXIT;
            drawInstallMenu(panel, selected);
        }
        else if (!navigation && (pressed & PSP_CTRL_CROSS)){
            break;
        }
    }

    ya2d_free_texture(panel);
    return selected;
}

int drawthread(SceSize args, void *argp){
    
    while (working){
        startFrame();

        if (curtext){
            ya2d_draw_rect(100, 100, 8*strlen(curtext), 8, 0x8000ff00, 1);
            tinyFontPrintTextScreenBuf(ya2d_get_drawbuffer(), msx, 100, 100, curtext, WHITE_COLOR, NULL);
        }

        ya2d_finish_drawing();
        ya2d_swapbuffers();
    }

    return 0;
}

static void loadGraphics(const char *path){
    ya2d_init();
    ya2d_set_vsync(1);

    PBPHeader header;
    int fd = sceIoOpen(path, PSP_O_RDONLY, 0777);
    if (fd >= 0){
        int size = sceIoRead(fd, &header, sizeof(header));
        sceIoClose(fd);
        if (size == sizeof(header)){
            background = ya2d_load_PNG_file_offset(path, YA2D_PLACE_RAM, header.pic1_offset);
            icon = ya2d_load_PNG_file_offset(path, YA2D_PLACE_RAM, header.icon0_offset);
        }
    }
}

static void startProgressDrawing(void){
    SceUID thid = sceKernelCreateThread("draw_thread", &drawthread, 0x10, 0x20000, PSP_THREAD_ATTR_USER|PSP_THREAD_ATTR_VFPU, NULL);
    if (thid >= 0){
        sceKernelStartThread(thid, 0, NULL);
    }
}

int main(int argc, char** argv){

    int res = 0;
    eboot_path = argv[0];

    loadGraphics(eboot_path);

    if (chooseInstallAction() == MENU_EXIT){
        sceKernelExitGame();
        return 0;
    }

    startProgressDrawing();
    curtext = "ARK-5 Loader Started.";
    
    curtext = "Initializing kernel exploit...";
    res = pspXploitInitKernelExploit();

    if (res == 0){

        curtext = "Corrupting kernel...";
        res = pspXploitDoKernelExploit();
        
        if (res == 0){
            pspXploitExecuteKernel(kmain);
        }
        else {
            curtext = "ERROR executing kernel exploit";
        }
    
    }
    else{
        curtext = "ERROR initializing libpspexploit";
    }

    sceKernelExitGame();
    return 0;
}
