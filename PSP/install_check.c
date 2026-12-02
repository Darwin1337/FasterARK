#include <string.h>

#include <pspctrl.h>
#include <pspiofilemgr.h>
#include <pspmacros.h>
#include <systemctrl.h>
#include <systemctrl_ark.h>

#include "install_check.h"
#include "psp_ui.h"
#include "psp_menu_input.h"

#define ARRAY_COUNT(items) ((int)(sizeof(items) / sizeof((items)[0])))
/* The PSP I/O API returns negative SCE errno codes. */
#define PSP_IO_ENOENT  0x80010002u
#define PSP_IO_ENOTDIR 0x80010014u

#define MEMORY_STICK_SAVEDATA "ms0:/PSP/SAVEDATA/ARK_01234/"
#define PSP_GO_SAVEDATA "ef0:/PSP/SAVEDATA/ARK_01234/"
#define FIRMWARE_ARCHIVE "FLASH0.ARK"

/* PSP entries in ARK-5/flash0.txt, followed by FasterARK's library copies. */
static const char *const flashFiles[] = {
    "flash0:/kd/ark_systemctrl.prx",
    "flash0:/kd/ark_vshctrl.prx",
    "flash0:/kd/ark_xmbctrl.prx",
    "flash0:/kd/ark_inferno.prx",
    "flash0:/kd/ark_stargate.prx",
    "flash0:/kd/ark_popcorn.prx",
    "flash0:/kd/ark_pspcompat.prx",
    USBDEV_PRX_FLASH,
    IDSREG_PRX_FLASH,
};

/* The PSP packaging target stages these alongside the firmware archive. */
static const char *const savedataAssets[] = {
    "PARAM.SFO", "SAVEDATA.BIN", "ICON0.PNG", "ICON1.PMF", "PIC1.PNG", "SND0.AT3",
};

static const char *const fullFiles[] = {
    VSH_MENU, "VBOOT.PBP", "THEME.ARK", "LANG.ARK", "LEDA.PRX", "PLUGINS.TXT",
};

static FileStatus checkFile(const char *path)
{
    if (!path)
        return FILE_UNAVAILABLE;

    SceIoStat stat;
    int result = sceIoGetstat(path, &stat);
    if (result >= 0)
        return FIO_S_ISREG(stat.st_mode) ? FILE_PRESENT : FILE_NOT_REGULAR;
    if ((u32)result == PSP_IO_ENOENT || (u32)result == PSP_IO_ENOTDIR)
        return FILE_MISSING;
    return FILE_UNAVAILABLE;
}

enum { CHECK_LEFT = 20, CHECK_RIGHT = 250, CHECK_COL = 210, CHECK_WIDE = 440, CHECK_ROW = 11 };

static void drawFileInDirectory(int x, int y, int width, const char *label,
                                const char *directory, const char *name)
{
    char path[ARK_PATH_SIZE];
    size_t dirLength = directory ? strlen(directory) : sizeof(path);
    size_t nameLength = strlen(name) + 1;
    if (dirLength + nameLength > sizeof(path)) {
        uiFileResult(x, y, width, label, FILE_UNAVAILABLE);
        return;
    }
    memcpy(path, directory, dirLength);
    memcpy(path + dirLength, name, nameLength);
    uiFileResult(x, y, width, label, checkFile(path));
}

static void drawFiles(int x, int y, int width, const char *directory, const char *const *files, int count)
{
    for (int i = 0; i < count; ++i)
        drawFileInDirectory(x, y + i * CHECK_ROW, width, files[i], directory, files[i]);
}

static void heading(int x, int y, const char *text)
{
    uiText(x, y, UI_SMALL, UI_PLUM, text);
}

static void note(int y, const char *text)
{
    uiText(CHECK_LEFT, y, UI_SMALL, UI_MUTED, text);
}

static void drawFlashPage(void)
{
    heading(CHECK_LEFT, 98, "FILES WRITTEN DURING INSTALL");
    uiText(429, 98, UI_SMALL, UI_PLUM, "STATUS");
    for (int i = 0; i < ARRAY_COUNT(flashFiles); i += 2)
        uiRect(CHECK_LEFT, 112 + i * CHECK_ROW, CHECK_WIDE, CHECK_ROW, UI_WHITE);
    drawFiles(CHECK_LEFT, 112, CHECK_WIDE, "", flashFiles, ARRAY_COUNT(flashFiles));
    heading(CHECK_LEFT, 214, "VSH MENU COPY IF PROVIDED");
    uiFileResult(CHECK_LEFT, 226, CHECK_WIDE, VSH_MENU_FLASH, checkFile(VSH_MENU_FLASH));
}

static void drawFallbackSettings(int y)
{
    FileStatus settings = checkFile(ARK_SETTINGS_FLASH);
    SceIoStat flash1;
    if (settings == FILE_MISSING && sceIoGetstat(FLASH1_PATH, &flash1) < 0)
        settings = FILE_UNAVAILABLE;
    uiFileResult(CHECK_RIGHT, y, CHECK_COL, ARK_SETTINGS_FLASH " (fallback)", settings);
}

static void drawSavedataPage(int goStorage)
{
    const char *directory = goStorage ? PSP_GO_SAVEDATA : MEMORY_STICK_SAVEDATA;
    note(100, directory);
    uiRect(240, 113, 1, 125, UI_RULE);
    heading(CHECK_LEFT, 113, "FIRMWARE ARCHIVE");
    heading(CHECK_RIGHT, 113, "SETTINGS AND UPDATES");
    drawFileInDirectory(CHECK_LEFT, 124, CHECK_COL, FIRMWARE_ARCHIVE, directory, FIRMWARE_ARCHIVE);
    note(136, goStorage ? "See Install inputs for archive lookup paths." : "FasterARK reads this archive during installation.");
    drawFileInDirectory(CHECK_RIGHT, 124, CHECK_COL, ARK_SETTINGS, directory, ARK_SETTINGS);
    if (!goStorage)
        drawFallbackSettings(135);
    drawFileInDirectory(CHECK_RIGHT, goStorage ? 135 : 146, CHECK_COL, "UPDATER.TXT", directory, "UPDATER.TXT");

    uiRect(CHECK_LEFT, 158, CHECK_WIDE, 1, UI_RULE);
    heading(CHECK_LEFT, 160, "METADATA AND ARTWORK");
    heading(CHECK_RIGHT, 160, "OPTIONAL FEATURES / FULL PACKAGE");
    drawFiles(CHECK_LEFT, 173, CHECK_COL, directory, savedataAssets, ARRAY_COUNT(savedataAssets));
    drawFiles(CHECK_RIGHT, 173, CHECK_COL, directory, fullFiles, ARRAY_COUNT(fullFiles));
}

static void drawArchiveInputs(void)
{
    const char *savedataArchive = MEMORY_STICK_SAVEDATA FIRMWARE_ARCHIVE;
    FileStatus savedata = checkFile(savedataArchive);
    FileStatus workingFolder = checkFile(FIRMWARE_ARCHIVE);

    heading(CHECK_LEFT, 101, "FIRMWARE ARCHIVE / FLASH0.ARK");
    uiFileResult(CHECK_LEFT, 114, CHECK_WIDE, savedataArchive, savedata);
    uiFileResult(CHECK_LEFT, 125, CHECK_WIDE, "Extra lookup (FasterARK's working folder)", workingFolder);
    if (savedata == FILE_PRESENT || workingFolder == FILE_PRESENT)
        note(137, "Archive found. One copy is enough.");
    else if (savedata == FILE_UNAVAILABLE || workingFolder == FILE_UNAVAILABLE)
        note(137, "Could not check every archive location.");
    else
        note(137, "Archive missing. Copy it to the savedata path above.");
}

static void drawSourcesPage(const char *ebootPath)
{
    char directory[ARK_PATH_SIZE];
    const char *slash = ebootPath ? strrchr(ebootPath, '/') : NULL;
    size_t dirLength = slash ? (size_t)(slash - ebootPath) + 1 : sizeof(directory);
    if (dirLength < sizeof(directory)) {
        memcpy(directory, ebootPath, dirLength);
        directory[dirLength] = '\0';
    }

    const char *appDir = dirLength < sizeof(directory) ? directory : NULL;
    drawArchiveInputs();
    uiRect(CHECK_LEFT, 152, CHECK_WIDE, 1, UI_RULE);
    heading(CHECK_LEFT, 158, "USB HELPER / usbdevice.prx");
    heading(CHECK_RIGHT, 158, "IDSTORAGE HELPER / idsregeneration.prx");
    drawFileInDirectory(CHECK_LEFT, 171, CHECK_COL, "Beside FasterARK's EBOOT", appDir, "usbdevice.prx");
    uiFileResult(CHECK_LEFT, 182, CHECK_COL, "ms0:/PSP/LIBS/ (fallback)", checkFile("ms0:/PSP/LIBS/usbdevice.prx"));
    drawFileInDirectory(CHECK_RIGHT, 171, CHECK_COL, "Beside FasterARK's EBOOT", appDir, "idsregeneration.prx");
    uiFileResult(CHECK_RIGHT, 182, CHECK_COL, "ms0:/PSP/LIBS/ (fallback)", checkFile("ms0:/PSP/LIBS/idsregeneration.prx"));

    uiRect(CHECK_LEFT, 198, CHECK_WIDE, 1, UI_RULE);
    heading(CHECK_LEFT, 204, "OPTIONAL VSH MENU AND INSTALLER APP");
    uiFileResult(CHECK_LEFT, 217, CHECK_WIDE, MEMORY_STICK_SAVEDATA VSH_MENU, checkFile(MEMORY_STICK_SAVEDATA VSH_MENU));
    uiFileResult(CHECK_LEFT, 228, CHECK_WIDE, "Running FasterARK EBOOT", checkFile(ebootPath));
}

static void drawPage(CheckerTab tab, int hasGoStorage, int goStorage, const char *ebootPath)
{
    uiBegin();
    uiCheckerHeader(tab);

    if (tab == CHECKER_SAVEDATA) {
        uiCheckerStorage(hasGoStorage, goStorage);
        drawSavedataPage(goStorage);
    } else if (tab == CHECKER_FLASH) {
        uiText(CHECK_LEFT, 74, UI_LABEL, UI_INK, "Internal flash");
        drawFlashPage();
    } else {
        uiText(CHECK_LEFT, 74, UI_LABEL, UI_INK, "Install inputs");
        drawSourcesPage(ebootPath);
    }

    uiFooter("D-pad   Change tab", "O   Back");
    uiPresent();
}

void showInstallationCheck(const char *ebootPath, u32 *previous)
{
    SceIoStat stat;
    const int launchedFromGo = ebootPath && strncmp(ebootPath, "ef0:/", 5) == 0;
    const int hasGoStorage = launchedFromGo || sceIoGetstat("ef0:/", &stat) >= 0;
    int goStorage = launchedFromGo;
    CheckerTab tab = CHECKER_SAVEDATA;
    drawPage(tab, hasGoStorage, goStorage, ebootPath);

    for (;;) {
        SceCtrlData pad;
        if (sceCtrlReadBufferPositive(&pad, 1) != 1)
            continue;

        u32 pressed = pad.Buttons & ~*previous;
        *previous = pad.Buttons;
        if (pressed & PSP_CTRL_CIRCLE)
            return;

        if (pressed & PSP_MENU_DIRECTIONS) {
            int nextTab = (int)tab + menuMovement(pressed);
            if (nextTab < 0 || nextTab >= CHECKER_TAB_COUNT || nextTab == (int)tab)
                continue;
            tab = nextTab;
        } else if (tab == CHECKER_SAVEDATA && hasGoStorage) {
            const u32 shoulderKeys = PSP_CTRL_LTRIGGER | PSP_CTRL_RTRIGGER;
            u32 source = pad.Buttons & shoulderKeys;
            if (!(pressed & shoulderKeys) || source == shoulderKeys)
                continue;
            int nextSource = source == PSP_CTRL_RTRIGGER;
            if (nextSource == goStorage)
                continue;
            goStorage = nextSource;
        } else {
            continue;
        }
        drawPage(tab, hasGoStorage, goStorage, ebootPath);
    }
}
