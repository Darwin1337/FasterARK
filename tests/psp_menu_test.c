#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "psp_menu_stubs.h"

int fasterark_main(int argc, char **argv);
char *eboot_path;
unsigned char msx[] = {0};

static const int *samples;
static size_t sample_count;
static size_t next_sample;
static char selections[8];
static size_t frame_count;
static char selection;
static int text_line;
static int text_row;
static int menu_initialized;
static int graphics_initialized;
static int no_artwork;
static int progress_started;
static int install_calls;
static int exit_calls;

int sceCtrlReadBufferPositive(SceCtrlData *pad, int count)
{
    assert(count == 1);
    assert(frame_count > 0);
    assert(!graphics_initialized && !progress_started && !install_calls && !exit_calls);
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
    ++progress_started;
    return 0;
}

void kmain(void) { assert(0); }

int pspXploitInitKernelExploit(void)
{
    assert(next_sample == sample_count && progress_started == 1);
    assert(install_calls == 0);
    ++install_calls;
    return 0;
}

int pspXploitDoKernelExploit(void)
{
    assert(install_calls == 1);
    ++install_calls;
    return 0;
}

void pspXploitExecuteKernel(void (*entry)(void))
{
    assert(entry == kmain);
    assert(install_calls == 2);
    ++install_calls;
}

int sceIoOpen(const char *path, int flags, int mode)
{
    assert(graphics_initialized && next_sample == sample_count);
    return no_artwork ? -1 : 1;
}
int sceIoRead(int fd, void *buffer, SceSize size) { memset(buffer, 0, size); return size; }
int sceIoClose(int fd) { return 0; }

int ya2d_init(void)
{
    assert(frame_count > 0 && next_sample == sample_count);
    ++graphics_initialized;
    return 1;
}
void ya2d_set_vsync(int enabled) {}

struct ya2d_texture *ya2d_load_PNG_file_offset(const char *path, int location, SceOff offset)
{
    static struct ya2d_texture texture = {.height = 32};
    assert(!no_artwork);
    return &texture;
}

void ya2d_start_drawing(void) { assert(graphics_initialized); }
void ya2d_clear_screen(u32 color) {}
void ya2d_draw_texture(struct ya2d_texture *texture, int x, int y) { assert(texture); }
void ya2d_draw_rect(int x, int y, int width, int height, u32 color, int filled) {}
void *ya2d_get_drawbuffer(void) { return NULL; }
void ya2d_finish_drawing(void) {}
void ya2d_swapbuffers(void) {}

void tinyFontPrintTextScreenBuf(void *buffer, unsigned char *font,
    int x, int y, const char *text, u32 color, TinyFontState *state)
{
    assert(0);
}

void pspDebugScreenInit(void)
{
    assert(next_sample == 0 && !graphics_initialized);
    ++menu_initialized;
}

void pspDebugScreenSetXY(int x, int y)
{
    assert(x == 16 && menu_initialized == 1 && !graphics_initialized);
    text_row = y;
}

int pspDebugScreenPuts(const char *text)
{
    const int rows[] = {11, 14, 16, 19};
    assert(text_row == rows[text_line]);
    switch (text_line++) {
        case 0:
            assert(strcmp(text, "FasterARK") == 0);
            break;
        case 1:
            assert(strcmp(text, "> Install") == 0 || strcmp(text, "  Install") == 0);
            if (text[0] == '>')
                selection = 'I';
            break;
        case 2:
            assert(strcmp(text, "> Exit") == 0 || strcmp(text, "  Exit") == 0);
            if (text[0] == '>') {
                assert(!selection);
                selection = 'E';
            }
            break;
        case 3:
            assert(strcmp(text, "Up/Down: Select   X: Confirm") == 0);
            assert(selection && frame_count + 1 < sizeof(selections));
            selections[frame_count++] = selection;
            selections[frame_count] = '\0';
            selection = '\0';
            text_line = 0;
            break;
    }
    return strlen(text);
}

static void check(const int *input, size_t count, const char *expected_frames, int install)
{
    char path[] = "ms0:/PSP/GAME/FasterARK/EBOOT.PBP";
    char *argv[] = {path, NULL};
    samples = input;
    sample_count = count;
    next_sample = frame_count = 0;
    selections[0] = '\0';
    selection = '\0';
    text_line = menu_initialized = graphics_initialized = 0;
    progress_started = install_calls = exit_calls = 0;

    int status = fasterark_main(1, argv);
    assert(status == 0);
    assert(strcmp(selections, expected_frames) == 0);
    assert(progress_started == install);
    assert(install_calls == (install ? 3 : 0));
    assert(exit_calls == 1);
    assert(menu_initialized == 1 && graphics_initialized == install);
}

#define CHECK(input, frames, install) check(input, sizeof(input) / sizeof(*input), frames, install)

int main(void)
{
    const int exit_default[] = {0, 0, PSP_CTRL_CIRCLE, 0, PSP_CTRL_CROSS};
    const int install[] = {0, PSP_CTRL_UP, PSP_CTRL_UP, 0, PSP_CTRL_CROSS};
    const int return_to_exit[] = {0, PSP_CTRL_UP, 0, PSP_CTRL_DOWN, 0, PSP_CTRL_CROSS};
    const int held_at_launch[] = {PSP_CTRL_UP | PSP_CTRL_CROSS, PSP_CTRL_UP | PSP_CTRL_CROSS,
        0, PSP_CTRL_CROSS};
    const int combined_press[] = {0, PSP_CTRL_UP | PSP_CTRL_DOWN | PSP_CTRL_CROSS, 0,
        PSP_CTRL_UP | PSP_CTRL_CROSS, PSP_CTRL_CROSS, 0, PSP_CTRL_CROSS};
    const int failed_read[] = {-1, PSP_CTRL_CROSS, -1, PSP_CTRL_CROSS, 0, PSP_CTRL_CROSS};

    CHECK(exit_default, "E", 0);
    CHECK(install, "EI", 1);
    CHECK(return_to_exit, "EIE", 0);
    CHECK(held_at_launch, "E", 0);
    CHECK(combined_press, "EI", 1);
    CHECK(failed_read, "E", 0);
    no_artwork = 1;
    CHECK(install, "EI", 1);
    puts("PSP installer menu: 7 tests passed");
    return 0;
}
