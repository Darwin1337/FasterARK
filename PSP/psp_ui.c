#include <string.h>
#include "psp_ui.h"

enum { LEFT = 20, RIGHT = 460, TILE_WIDTH = 140, TILE_GAP = 10 };

typedef struct {
    const char *title;
    const char *detail;
    const char *command;
} MenuTile;

static const MenuTile tiles[] = {
    [MENU_INSTALL] = {"Install", "Writes ARK-5 to internal flash. Keep the PSP powered on.", "X   Start install"},
    [MENU_CHECK] = {"Check files", "Read-only. Inspect internal flash, savedata and install inputs.", "X   Open checker"},
    [MENU_EXIT] = {"Exit", "Return to the PSP home screen.", "X   Exit"},
};

static void textRight(int x, int y, UiFont font, uint32_t color, const char *text)
{
    uiText(x - uiTextWidth(font, text), y, font, color, text);
}

static void outline(int x, int y, int w, int h, uint32_t color)
{
    uiRect(x, y, w, 1, color);
    uiRect(x, y + h - 1, w, 1, color);
    uiRect(x, y + 1, 1, h - 2, color);
    uiRect(x + w - 1, y + 1, 1, h - 2, color);
}

static void topRule(void)
{
    uiRect(0, 0, UI_WIDTH, 4, UI_PLUM);
}

void uiFooter(const char *controls, const char *action)
{
    uiRect(0, 240, UI_WIDTH, 32, UI_WARM);
    uiRect(LEFT, 240, RIGHT - LEFT, 1, UI_RULE);
    uiText(LEFT, 247, UI_BODY, UI_MUTED, controls);
    if (action)
        textRight(RIGHT, 247, UI_BODY, UI_PLUM, action);
}

/* Draw the three action symbols using the same two-pixel stroke. */
static void icon(MenuOption option, int x, int y, uint32_t color)
{
    if (option == MENU_INSTALL) {
        uiRect(x + 2, y + 15, 20, 2, color);
        uiRect(x + 2, y + 11, 2, 4, color);
        uiRect(x + 20, y + 11, 2, 4, color);
        uiRect(x + 11, y, 2, 11, color);
        for (int step = 0; step < 5; ++step) {
            uiRect(x + 6 + step, y + 6 + step, 2, 2, color);
            uiRect(x + 16 - step, y + 6 + step, 2, 2, color);
        }
    } else if (option == MENU_CHECK) {
        outline(x + 3, y, 13, 13, color);
        outline(x + 4, y + 1, 11, 11, color);
        for (int step = 0; step < 6; ++step)
            uiRect(x + 14 + step, y + 11 + step, 2, 2, color);
    } else {
        outline(x + 3, y, 11, 18, color);
        outline(x + 4, y + 1, 9, 16, color);
        uiRect(x + 10, y + 7, 11, 3, color);
        for (int step = 0; step < 5; ++step) {
            uiRect(x + 16 + step, y + 3 + step, 2, 2, color);
            uiRect(x + 16 + step, y + 13 - step, 2, 2, color);
        }
    }
}

void uiDrawMenu(MenuOption selected)
{
    uiBegin();
    topRule();
    uiText(LEFT, 17, UI_TITLE, UI_INK, "FasterARK");
    uiText(LEFT, 57, UI_BODY, UI_MUTED, "ARK-5 firmware installer");
    textRight(RIGHT, 27, UI_SMALL, UI_PLUM, "PLAYSTATION PORTABLE");
    uiRect(LEFT, 82, RIGHT - LEFT, 1, UI_RULE);

    for (MenuOption option = MENU_INSTALL; option <= MENU_EXIT; ++option) {
        int x = LEFT + (TILE_WIDTH + TILE_GAP) * option;
        const int focused = option == selected;
        const uint32_t accent = option == MENU_INSTALL ? UI_RUST : UI_PLUM;
        const uint32_t face = focused ? accent : UI_WHITE;
        const uint32_t ink = focused ? UI_WHITE : UI_INK;
        uiRect(x, 101, TILE_WIDTH, 76, face);
        outline(x, 101, TILE_WIDTH, 76, focused ? accent : UI_RULE);
        icon(option, x + 12, 113, focused ? ink : accent);
        uiText(x + 12, 140, UI_LABEL, ink, tiles[option].title);
        if (focused)
            uiRect(x + 12, 165, 21, 2, UI_WHITE);
    }

    const uint32_t detail = selected == MENU_INSTALL ? UI_RUST : UI_MUTED;
    if (selected == MENU_INSTALL)
        uiRect(LEFT, 193, RIGHT - LEFT, 29, UI_PALE_RED);
    uiText(LEFT + (selected == MENU_INSTALL ? 9 : 0), 199, UI_BODY, detail, tiles[selected].detail);
    uiFooter("D-pad   Select", tiles[selected].command);
    uiPresent();
}

void uiCheckerHeader(CheckerTab tab)
{
    static const char *const names[CHECKER_TAB_COUNT] = {"Savedata", "System flash", "Install inputs"};
    char indicator[] = "READ-ONLY   0 / 3";
    indicator[12] = '1' + tab;

    topRule();
    uiText(LEFT, 12, UI_LABEL, UI_INK, "Installation checker");
    textRight(RIGHT, 18, UI_SMALL, UI_PLUM, indicator);
    uiRect(LEFT, 40, RIGHT - LEFT, 30, UI_WARM);
    for (int i = 0; i < CHECKER_TAB_COUNT; ++i) {
        int x = LEFT + i * (RIGHT - LEFT) / CHECKER_TAB_COUNT;
        int next = LEFT + (i + 1) * (RIGHT - LEFT) / CHECKER_TAB_COUNT;
        int width = next - x;
        uiText(x + (width - uiTextWidth(UI_BODY, names[i])) / 2, 47, UI_BODY,
               i == tab ? UI_PLUM : UI_MUTED, names[i]);
        if (i == tab)
            uiRect(x, 68, width, 2, UI_PLUM);
    }
}

void uiCheckerStorage(int hasGoStorage, int goStorage)
{
    if (!hasGoStorage) {
        uiText(LEFT, 76, UI_LABEL, UI_INK, "Memory Stick");
        return;
    }

    static const char *const labels[] = {"L   Memory Stick", "R   PSP Go internal storage"};
    const int width = (RIGHT - LEFT) / 2;
    for (int source = 0; source < 2; ++source) {
        int x = LEFT + source * width;
        int selected = source == goStorage;
        uiRect(x, 76, width, 22, selected ? UI_PLUM : UI_WHITE);
        outline(x, 76, width, 22, selected ? UI_PLUM : UI_RULE);
        uiText(x + 11, 77, UI_BODY, selected ? UI_WHITE : UI_PLUM, labels[source]);
        if (selected)
            uiRect(x + 11, 94, 14, 2, UI_WHITE);
    }
}

void uiFileResult(int x, int y, int width, const char *label, FileStatus status)
{
    static const char *const labels[] = {"Present", "Missing", "Not a file", "Unavailable"};
    static const uint32_t colors[] = {UI_TEAL, UI_RUST, UI_RUST, UI_MUTED};
    uiText(x, y, UI_SMALL, UI_INK, label);
    textRight(x + width, y, UI_SMALL, colors[status], labels[status]);
}

static void drawMessage(const char *message)
{
    /* A progress message can contain one full archive member path. */
    char line[112];
    for (int row = 0; row < 2 && *message; ++row) {
        size_t used = 0;
        int remaining = RIGHT - LEFT - 42;
        if (row == 1)
            remaining -= uiTextWidth(UI_BODY, "...");
        while (*message && used < sizeof(line) - 4) {
            char letter[] = {*message, '\0'};
            remaining -= uiTextWidth(UI_BODY, letter);
            if (remaining < 0)
                break;
            line[used++] = *message++;
        }
        if (row == 1 && *message) {
            memcpy(line + used, "...", 3);
            used += 3;
        }
        line[used] = '\0';
        uiText(LEFT + 17, 148 + row * 20, UI_BODY, UI_INK, line);
    }
}

void uiDrawProgress(const char *message)
{
    const int error = strncmp(message, "ERROR", 5) == 0;
    const uint32_t accent = error ? UI_RUST : UI_PLUM;

    uiBegin();
    topRule();
    uiText(LEFT, 17, UI_TITLE, UI_INK, "FasterARK");
    uiText(LEFT, 57, UI_BODY, UI_MUTED, "Firmware installation");
    uiRect(LEFT, 94, RIGHT - LEFT, 122, error ? UI_PALE_RED : UI_WHITE);
    outline(LEFT, 94, RIGHT - LEFT, 122, error ? UI_RUST : UI_RULE);
    uiRect(LEFT, 94, RIGHT - LEFT, 4, accent);
    uiText(LEFT + 17, 113, UI_LABEL, accent, error ? "Install error" : "Installing ARK-5");
    drawMessage(message);
    uiFooter("Keep the PSP powered on", 0);
    uiPresent();
}
