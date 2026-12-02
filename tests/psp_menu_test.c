#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "psp_menu_stubs.h"
#include "../PSP/psp_ui.h"

int fasterark_main(int argc, char **argv);
char *eboot_path;
extern char *curtext;
extern int working;

static const int *samples;
static size_t sample_count;
static size_t next_sample;
static char selections[16];
static size_t frame_count;
static int menu_initialized;
static int frame_open;
static int progress_started;
static int progress_frames;
static int progress_waits;
static int error_delays;
static const char *error_message;
static int thread_start_result;
static int init_result;
static int exploit_result;
static int install_calls;
static int exit_calls;
static int go_storage;
static int launch_from_go;
static int checker_page;
static int savedata_on_go;
static int savedata_path_drawn;
static char savedata_frames[16];
static size_t savedata_count;
static int checker_frames;
static int file_statuses;
static int flash1_mounted;
static int fallback_settings_present;
static int savedata_archive_present = 1;
static int working_archive_present;
static int working_archive_inaccessible;
static char fallback_status;
static const char *archive_hint;

int sceCtrlReadBufferPositive(SceCtrlData *pad, int count)
{
    assert(count == 1);
    assert(frame_count > 0);
    assert(menu_initialized == 1 && !frame_open && !progress_started && !install_calls && !exit_calls);
    assert(next_sample < sample_count);
    int buttons = samples[next_sample++];
    if (buttons < 0)
        return buttons;
    pad->Buttons = buttons;
    return 1;
}

void sceKernelExitGame(void)
{
    assert(next_sample == sample_count);
    ++exit_calls;
}

SceUID sceKernelCreateThread(const char *name, int (*entry)(SceSize, void *),
    int priority, int stack, unsigned int attributes, void *option)
{
    assert(next_sample == sample_count);
    return 1;
}

int sceKernelStartThread(SceUID thread, SceSize size, void *args)
{
    assert(next_sample == sample_count);
    assert(progress_frames == 1);
    if (thread_start_result == 0)
        ++progress_started;
    return thread_start_result;
}

int sceKernelWaitThreadEnd(SceUID thread, unsigned int *timeout)
{
    assert(thread == 1 && progress_started == 1 && !working);
    assert(progress_frames == 1 && !exit_calls);
    ++progress_waits;
    return 0;
}

int sceKernelDelayThread(unsigned int usec)
{
    assert(usec == 4 * 1000 * 1000);
    assert(progress_frames == 2 && error_message && !exit_calls);
    ++error_delays;
    return 0;
}

void kmain(void) { assert(0); }

int pspXploitInitKernelExploit(void)
{
    assert(next_sample == sample_count && progress_frames == 1);
    assert(install_calls == 0);
    ++install_calls;
    return init_result;
}

int pspXploitDoKernelExploit(void)
{
    assert(install_calls == 1);
    ++install_calls;
    return exploit_result;
}

void pspXploitExecuteKernel(void (*entry)(void))
{
    assert(entry == kmain);
    assert(install_calls == 2);
    ++install_calls;
}

int sceIoGetstat(const char *path, SceIoStat *stat)
{
    assert(menu_initialized == 1 && (frame_open || !strcmp(path, "ef0:/")));
    assert(!progress_started && !install_calls);
    if (checker_page == CHECKER_SAVEDATA + 1 && strstr(path, "/PSP/SAVEDATA/ARK_01234/")) {
        assert(strncmp(path, savedata_on_go ? "ef0:/" : "ms0:/", 5) == 0);
    }
    if ((!strcmp(path, "ef0:/") && go_storage) || (!strcmp(path, "flash1:/") && flash1_mounted)) {
        stat->st_mode = 0x1000;
        return 0;
    }
    if (!strcmp(path, "FLASH0.ARK") && working_archive_inaccessible)
        return (int)0x8001000Du; /* Access denied. */
    if (!strcmp(path, "flash0:/kd/ark_systemctrl.prx")
        || !strcmp(path, "ms0:/PSP/GAME/FasterARK/EBOOT.PBP")
        || !strcmp(path, "ms0:/PSP/LIBS/usbdevice.prx")
        || (savedata_archive_present && !strcmp(path, "ms0:/PSP/SAVEDATA/ARK_01234/FLASH0.ARK"))
        || (working_archive_present && !strcmp(path, "FLASH0.ARK"))
        || (fallback_settings_present && !strcmp(path, ARK_SETTINGS_FLASH))
        || !strcmp(path, "ms0:/PSP/SAVEDATA/ARK_01234/VSHMENU.PRX")
        || !strcmp(path, "ef0:/PSP/SAVEDATA/ARK_01234/ICON0.PNG")) {
        stat->st_mode = 0x2000;
        return 0;
    }
    if (!strcmp(path, "ms0:/PSP/GAME/FasterARK/idsregeneration.prx")) {
        stat->st_mode = 0x1000;
        return 0;
    }
    if (!strcmp(path, "flash0:/kd/ark_vshctrl.prx"))
        return (int)0x8001000Du; /* Access denied. */
    return (int)0x80010002u;
}

void uiInit(void)
{
    assert(next_sample == 0 && menu_initialized == 0);
    ++menu_initialized;
}

void uiDrawMenu(MenuOption selected)
{
    assert(menu_initialized == 1 && !frame_open && selected <= MENU_EXIT);
    assert(frame_count + 1 < sizeof(selections));
    selections[frame_count++] = "ICE"[selected];
    selections[frame_count] = '\0';
}

void uiDrawProgress(const char *text)
{
    assert(frame_count > 0 && !frame_open && next_sample == sample_count);
    if (progress_frames == 0) {
        assert(!progress_started && !install_calls);
        assert(text == curtext && strcmp(text, "Preparing ARK-5 installer...") == 0);
    } else {
        assert(progress_frames == 1 && install_calls && !working);
        assert(progress_waits == progress_started);
        error_message = text;
    }
    ++progress_frames;
}

void uiBegin(void)
{
    assert(menu_initialized == 1 && !frame_open);
    frame_open = 1;
    checker_page = 0;
    savedata_path_drawn = 0;
}

void uiCheckerHeader(CheckerTab tab)
{
    assert(frame_open && tab < CHECKER_TAB_COUNT);
    checker_page = tab + 1;
    checker_frames = checker_frames * 10 + checker_page;
}

void uiCheckerStorage(int hasGoStorage, int goStorage)
{
    assert(frame_open && checker_page == CHECKER_SAVEDATA + 1);
    assert(hasGoStorage == (go_storage || launch_from_go));
    assert(!goStorage || hasGoStorage);
    assert(savedata_count + 1 < sizeof(savedata_frames));
    savedata_on_go = goStorage;
    savedata_frames[savedata_count++] = goStorage ? 'G' : 'M';
}

void uiRect(int x, int y, int width, int height, uint32_t color) {}
void uiWaitFrame(void) { assert(0); }

void uiText(int x, int y, UiFont font, uint32_t color, const char *text)
{
    assert(checker_page > 0 && x >= 20 && x < 460);
    assert(y >= 74 && y <= 228);
    if (y == 74) {
        const char *title = checker_page == CHECKER_FLASH + 1 ? "Internal flash" : "Install inputs";
        assert(checker_page != CHECKER_SAVEDATA + 1 && strcmp(text, title) == 0);
    }
    if (checker_page == CHECKER_SAVEDATA + 1 && y == 100) {
        const char *path = savedata_on_go ? "ef0:/PSP/SAVEDATA/ARK_01234/" : "ms0:/PSP/SAVEDATA/ARK_01234/";
        assert(strcmp(text, path) == 0);
        ++savedata_path_drawn;
    }
    if (checker_page == CHECKER_INPUTS + 1 && y == 137)
        archive_hint = text;
}

void uiFileResult(int x, int y, int width, const char *label, FileStatus status)
{
    assert(checker_page > 0 && x + width <= 460 && y + 11 <= 240);
    if (!strcmp(label, "flash0:/kd/ark_systemctrl.prx") && status == FILE_PRESENT)
        file_statuses |= 1;
    if (!strcmp(label, "flash0:/kd/ark_vshctrl.prx") && status == FILE_UNAVAILABLE)
        file_statuses |= 2;
    if (!strcmp(label, "flash0:/kd/ark_inferno.prx") && status == FILE_MISSING)
        file_statuses |= 4;
    if (!strcmp(label, ARK_SETTINGS_FLASH " (fallback)")) {
        assert(checker_page == CHECKER_SAVEDATA + 1 && !savedata_on_go);
        fallback_status = "PMNU"[status];
    }
    if (!strcmp(label, "Beside FasterARK's EBOOT") && status == FILE_NOT_REGULAR)
        file_statuses |= 8;
    if (!strcmp(label, "ms0:/PSP/LIBS/ (fallback)") && status == FILE_PRESENT)
        file_statuses |= 16;
    if (checker_page == CHECKER_SAVEDATA + 1 && savedata_on_go && !strcmp(label, "ICON0.PNG") && status == FILE_PRESENT)
        file_statuses |= 32;
    if (!strcmp(label, "ms0:/PSP/SAVEDATA/ARK_01234/FLASH0.ARK") && status == FILE_PRESENT)
        file_statuses |= 64;
    if (!strcmp(label, "ms0:/PSP/SAVEDATA/ARK_01234/VSHMENU.PRX") && status == FILE_PRESENT)
        file_statuses |= 128;
}

void uiFooter(const char *controls, const char *action)
{
    assert(frame_open && !strcmp(controls, "D-pad   Change tab") && !strcmp(action, "O   Back"));
}

void uiPresent(void)
{
    assert(frame_open);
    assert(savedata_path_drawn == (checker_page == CHECKER_SAVEDATA + 1));
    frame_open = 0;
}

static void check(const int *input, size_t count, const char *expected_frames, int install,
    int expected_pages, int expected_statuses, const char *expected_sources)
{
    char path[] = "ms0:/PSP/GAME/FasterARK/EBOOT.PBP";
    char go_path[] = "ef0:/PSP/GAME/FasterARK/EBOOT.PBP";
    char *argv[] = {launch_from_go ? go_path : path, NULL};
    samples = input;
    sample_count = count;
    next_sample = frame_count = 0;
    selections[0] = '\0';
    menu_initialized = frame_open = 0;
    progress_started = progress_frames = install_calls = exit_calls = 0;
    progress_waits = error_delays = 0;
    error_message = NULL;
    checker_page = checker_frames = file_statuses = savedata_on_go = 0;
    savedata_count = 0;
    memset(savedata_frames, 0, sizeof(savedata_frames));
    fallback_status = '\0';
    archive_hint = NULL;

    int status = fasterark_main(1, argv);
    assert(status == 0);
    assert(strcmp(selections, expected_frames) == 0);
    assert(progress_started == (install && thread_start_result == 0));
    if (!install) {
        assert(install_calls == 0 && progress_frames == 0);
    } else if (init_result != 0) {
        assert(install_calls == 1 && progress_frames == 2);
        assert(!strcmp(error_message, "ERROR: could not prepare the installer"));
    } else if (exploit_result != 0) {
        assert(install_calls == 2 && progress_frames == 2);
        assert(!strcmp(error_message, "ERROR: could not start the installer"));
    } else {
        assert(install_calls == 3 && progress_frames == 1);
    }
    assert(error_delays == (error_message != NULL));
    assert(exit_calls == 1);
    assert(menu_initialized == 1 && !frame_open);
    assert(checker_frames == expected_pages && file_statuses == expected_statuses);
    assert(strcmp(savedata_frames, expected_sources) == 0);
}

#define CHECK(input, frames, install) check(input, sizeof(input) / sizeof(*input), frames, install, 0, 0, "")
#define CHECK_PAGES(input, pages, statuses, sources) \
    check(input, sizeof(input) / sizeof(*input), "ECCE", 0, pages, statuses, sources)

int main(void)
{
    const int exit_default[] = {0, 0, PSP_CTRL_CIRCLE, 0, PSP_CTRL_CROSS};
    const int install[] = {0, PSP_CTRL_UP, PSP_CTRL_UP, 0, PSP_CTRL_UP, 0, PSP_CTRL_CROSS};
    const int return_to_exit[] = {0, PSP_CTRL_LEFT, 0, PSP_CTRL_RIGHT, 0, PSP_CTRL_CROSS};
    const int held_at_launch[] = {PSP_CTRL_UP | PSP_CTRL_CROSS, PSP_CTRL_UP | PSP_CTRL_CROSS,
        0, PSP_CTRL_CROSS};
    const int combined_press[] = {0, PSP_CTRL_UP | PSP_CTRL_DOWN | PSP_CTRL_CROSS, 0,
        PSP_CTRL_UP | PSP_CTRL_CROSS, PSP_CTRL_CROSS, 0, PSP_CTRL_UP, 0, PSP_CTRL_CROSS};
    const int failed_read[] = {-1, PSP_CTRL_CROSS, -1, PSP_CTRL_CROSS, 0, PSP_CTRL_CROSS};
    const int checker[] = {0, PSP_CTRL_UP, 0, PSP_CTRL_CROSS | PSP_CTRL_CIRCLE,
        PSP_CTRL_CIRCLE, 0, PSP_CTRL_LEFT, 0, PSP_CTRL_RTRIGGER, 0, PSP_CTRL_RIGHT, PSP_CTRL_RIGHT, 0,
        PSP_CTRL_DOWN, 0, PSP_CTRL_DOWN, 0, PSP_CTRL_CIRCLE | PSP_CTRL_CROSS,
        PSP_CTRL_CROSS, 0, PSP_CTRL_DOWN, 0, PSP_CTRL_CROSS};

    const int checker_go[] = {
        0, PSP_CTRL_UP, 0, PSP_CTRL_CROSS,
        0, PSP_CTRL_RTRIGGER, PSP_CTRL_RTRIGGER, 0,
        PSP_CTRL_LTRIGGER | PSP_CTRL_RTRIGGER, PSP_CTRL_LTRIGGER, 0,
        PSP_CTRL_RIGHT, 0, PSP_CTRL_LTRIGGER, 0,
        PSP_CTRL_LEFT, 0, PSP_CTRL_LTRIGGER, 0, PSP_CTRL_RTRIGGER, 0,
        PSP_CTRL_RIGHT, 0, PSP_CTRL_RIGHT, 0,
        PSP_CTRL_CIRCLE | PSP_CTRL_CROSS, PSP_CTRL_CROSS, 0, PSP_CTRL_DOWN, 0, PSP_CTRL_CROSS,
    };
    const int checker_launched_from_go[] = {
        0, PSP_CTRL_UP, 0, PSP_CTRL_CROSS, 0, PSP_CTRL_LTRIGGER, 0, PSP_CTRL_CIRCLE,
        0, PSP_CTRL_DOWN, 0, PSP_CTRL_CROSS,
    };

    CHECK(exit_default, "E", 0);
    CHECK(install, "ECI", 1);
    CHECK(return_to_exit, "ECE", 0);
    CHECK(held_at_launch, "E", 0);
    CHECK(combined_press, "ECI", 1);
    CHECK(failed_read, "E", 0);
    CHECK_PAGES(checker, 123, 223, "M");
    assert(fallback_status == 'U');
    assert(archive_hint && !strcmp(archive_hint, "Archive found. One copy is enough."));

    go_storage = 1;
    flash1_mounted = 1;
    CHECK_PAGES(checker_go, 11211123, 255, "MGGMG");
    assert(fallback_status == 'M');
    assert(archive_hint && !strcmp(archive_hint, "Archive found. One copy is enough."));

    go_storage = 0;
    fallback_settings_present = 1;
    savedata_archive_present = 0;
    CHECK_PAGES(checker, 123, 159, "M");
    assert(fallback_status == 'P');
    assert(archive_hint && !strcmp(archive_hint, "Archive missing. Copy it to the savedata path above."));

    working_archive_inaccessible = 1;
    CHECK_PAGES(checker, 123, 159, "M");
    assert(archive_hint && !strcmp(archive_hint, "Could not check every archive location."));

    working_archive_inaccessible = 0;
    working_archive_present = 1;
    CHECK_PAGES(checker, 123, 159, "M");
    assert(archive_hint && !strcmp(archive_hint, "Archive found. One copy is enough."));
    launch_from_go = 1;
    CHECK_PAGES(checker_launched_from_go, 11, 32, "GM");

    init_result = -1;
    CHECK(install, "ECI", 1);
    init_result = 0;
    exploit_result = -1;
    CHECK(install, "ECI", 1);
    thread_start_result = -1;
    CHECK(install, "ECI", 1);

    puts("PSP installer menu, checker and progress: 15 tests passed");
    return 0;
}
