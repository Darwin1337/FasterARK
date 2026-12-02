#ifndef FASTERARK_PSP_UI_H
#define FASTERARK_PSP_UI_H
#include <stdint.h>

enum { UI_WIDTH = 480, UI_HEIGHT = 272, UI_STRIDE = 512 };
#define UI_RGB(r, g, b) (0xff000000u | ((b) << 16) | ((g) << 8) | (r))
#define UI_PAPER    UI_RGB(246, 243, 234)
#define UI_WHITE    UI_RGB(255, 253, 247)
#define UI_INK      UI_RGB(38, 37, 45)
#define UI_MUTED    UI_RGB(87, 85, 91)
#define UI_RULE     UI_RGB(203, 196, 184)
#define UI_PLUM     UI_RGB(70, 50, 79)
#define UI_RUST     UI_RGB(151, 53, 38)
#define UI_TEAL     UI_RGB(28, 99, 87)
#define UI_WARM     UI_RGB(238, 228, 213)
#define UI_PALE_RED UI_RGB(248, 226, 217)

typedef enum { MENU_INSTALL, MENU_CHECK, MENU_EXIT } MenuOption;
typedef enum { FILE_PRESENT, FILE_MISSING, FILE_NOT_REGULAR, FILE_UNAVAILABLE } FileStatus;
typedef enum { UI_SMALL, UI_BODY, UI_LABEL, UI_TITLE } UiFont;
typedef enum { CHECKER_SAVEDATA, CHECKER_FLASH, CHECKER_INPUTS, CHECKER_TAB_COUNT } CheckerTab;

void uiInit(void);
uint32_t *uiBackBuffer(void);
void uiBegin(void);
void uiPresent(void);
void uiWaitFrame(void);
void uiRect(int x, int y, int width, int height, uint32_t color);
int uiTextWidth(UiFont font, const char *text);
void uiText(int x, int y, UiFont font, uint32_t color, const char *text);

void uiCheckerHeader(CheckerTab tab);
void uiCheckerStorage(int hasGoStorage, int goStorage);
void uiFooter(const char *controls, const char *action);
void uiFileResult(int x, int y, int width, const char *label, FileStatus status);
void uiDrawMenu(MenuOption selected);
void uiDrawProgress(const char *message);
#endif
