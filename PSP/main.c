#include <stddef.h>
#include <string.h>

#include <pspsdk.h>
#include <pspctrl.h>

#include <systemctrl_ark.h>
#include <rebootexconfig.h>
#include <libpspexploit.h>

#include "install_check.h"
#include "psp_ui.h"
#include "psp_menu_input.h"

PSP_MODULE_INFO("FasterARK PSP", PSP_MODULE_USER, 1, 0);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER | PSP_THREAD_ATTR_VFPU);


KernelFunctions k_tbl;

int working = 1;
char* curtext = NULL;

extern void kmain();
extern char* eboot_path;

static MenuOption chooseInstallAction(void){
    const u32 directions = PSP_MENU_DIRECTIONS;
    /* A button already held when FasterARK opens must be released first. */
    u32 previous = directions | PSP_CTRL_CROSS | PSP_CTRL_CIRCLE;
    MenuOption selected = MENU_EXIT;
    uiDrawMenu(selected);

    for (;;){
        SceCtrlData pad;
        if (sceCtrlReadBufferPositive(&pad, 1) != 1)
            continue;

        u32 pressed = pad.Buttons & ~previous;
        previous = pad.Buttons;
        u32 navigation = pressed & directions;
        int movement = menuMovement(navigation);

        /* A direction and Cross in the same sample only moves the cursor. */
        if (movement < 0 && selected != MENU_INSTALL){
            --selected;
            uiDrawMenu(selected);
        }
        else if (movement > 0 && selected != MENU_EXIT){
            ++selected;
            uiDrawMenu(selected);
        }
        else if (!navigation && (pressed & PSP_CTRL_CROSS)){
            if (selected == MENU_CHECK){
                showInstallationCheck(eboot_path, &previous);
                uiDrawMenu(selected);
                continue;
            }
            return selected;
        }
    }
}

static int drawthread(SceSize args, void *argp)
{
    char previous[224] = "";
    while (working) {
        char message[sizeof(previous)];
        strncpy(message, curtext, sizeof(message) - 1);
        message[sizeof(message) - 1] = '\0';
        if (strcmp(message, previous) != 0) {
            strcpy(previous, message);
            uiDrawProgress(message);
        } else {
            uiWaitFrame();
        }
    }

    return 0;
}

static SceUID startProgressDrawing(void){
    SceUID thid = sceKernelCreateThread("draw_thread", &drawthread, 0x10, 0x20000, PSP_THREAD_ATTR_USER|PSP_THREAD_ATTR_VFPU, NULL);
    if (thid < 0)
        return thid;

    int result = sceKernelStartThread(thid, 0, NULL);
    return result < 0 ? result : thid;
}

static void showStartupError(SceUID progressThread, const char *message){
    /* Finish the current frame before handing the display back to main. */
    working = 0;
    if (progressThread >= 0)
        sceKernelWaitThreadEnd(progressThread, NULL);

    uiDrawProgress(message);
    sceKernelDelayThread(4 * 1000 * 1000);
}

int main(int argc, char** argv){

    int res = 0;
    eboot_path = argv[0];

    uiInit();
    if (chooseInstallAction() == MENU_EXIT){
        sceKernelExitGame();
        return 0;
    }

    curtext = "Preparing ARK-5 installer...";
    uiDrawProgress(curtext);
    working = 1;
    SceUID progressThread = startProgressDrawing();
    res = pspXploitInitKernelExploit();

    if (res == 0){

        curtext = "Preparing system access...";
        res = pspXploitDoKernelExploit();
        
        if (res == 0){
            pspXploitExecuteKernel(kmain);
        }
        else {
            showStartupError(progressThread, "ERROR: could not start the installer");
        }
    
    }
    else{
        showStartupError(progressThread, "ERROR: could not prepare the installer");
    }

    sceKernelExitGame();
    return 0;
}
