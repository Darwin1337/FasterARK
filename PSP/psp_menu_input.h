#ifndef FASTERARK_PSP_MENU_INPUT_H
#define FASTERARK_PSP_MENU_INPUT_H

#include <pspctrl.h>

#define PSP_MENU_PREVIOUS (PSP_CTRL_UP | PSP_CTRL_LEFT)
#define PSP_MENU_NEXT (PSP_CTRL_DOWN | PSP_CTRL_RIGHT)
#define PSP_MENU_DIRECTIONS (PSP_MENU_PREVIOUS | PSP_MENU_NEXT)

static inline int menuMovement(unsigned int buttons)
{
    return !!(buttons & PSP_MENU_NEXT) - !!(buttons & PSP_MENU_PREVIOUS);
}
#endif
