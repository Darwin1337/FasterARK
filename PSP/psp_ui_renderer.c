#include "psp_ui.h"

typedef struct {
    uint16_t offset;
    uint8_t advance, width, height;
    int8_t x, y;
} Glyph;

typedef struct {
    const Glyph *glyph;
    const uint8_t *coverage;
} Font;

#include "psp_ui_font.inc"

static uint32_t *canvas;

void uiRect(int x, int y, int width, int height, uint32_t color)
{
    int right = x + width;
    int bottom = y + height;
    if (right > UI_WIDTH) right = UI_WIDTH;
    if (bottom > UI_HEIGHT) bottom = UI_HEIGHT;
    if (x < 0) x = 0;
    if (y < 0) y = 0;

    for (int row = y; row < bottom; ++row)
        for (int column = x; column < right; ++column)
            canvas[row * UI_STRIDE + column] = color;
}

void uiBegin(void)
{
    canvas = uiBackBuffer();
    uiRect(0, 0, UI_WIDTH, UI_HEIGHT, UI_PAPER);
}

static const Glyph *glyphFor(const Font *font, unsigned char c)
{
    return &font->glyph[(c >= 32 && c <= 126 ? c : '?') - 32];
}

int uiTextWidth(UiFont style, const char *text)
{
    int width = 0;
    for (; *text; ++text)
        width += glyphFor(&fonts[style], *text)->advance;
    return width;
}

static uint32_t blend(uint32_t background, uint32_t ink, unsigned alpha)
{
    unsigned inverse = 15 - alpha;
    unsigned red = ((background & 255) * inverse + (ink & 255) * alpha + 7) / 15;
    unsigned green = (((background >> 8) & 255) * inverse + ((ink >> 8) & 255) * alpha + 7) / 15;
    unsigned blue = (((background >> 16) & 255) * inverse + ((ink >> 16) & 255) * alpha + 7) / 15;
    return UI_RGB(red, green, blue);
}

static void drawGlyph(const Font *font, const Glyph *glyph, int x, int y, uint32_t ink)
{
    const uint8_t *coverage = font->coverage + glyph->offset;
    for (int row = 0; row < glyph->height; ++row) {
        int py = y + glyph->y + row;
        if (py < 0 || py >= UI_HEIGHT)
            continue;
        for (int column = 0; column < glyph->width; ++column) {
            int px = x + glyph->x + column;
            if (px < 0 || px >= UI_WIDTH)
                continue;
            unsigned sample = row * glyph->width + column;
            unsigned alpha = (coverage[sample / 2] >> ((sample & 1u) * 4)) & 15u;
            uint32_t *pixel = &canvas[py * UI_STRIDE + px];
            if (alpha)
                *pixel = alpha == 15 ? ink : blend(*pixel, ink, alpha);
        }
    }
}

void uiText(int x, int y, UiFont style, uint32_t ink, const char *text)
{
    const Font *font = &fonts[style];
    for (; *text && x < UI_WIDTH; ++text) {
        const Glyph *glyph = glyphFor(font, *text);
        drawGlyph(font, glyph, x, y, ink);
        x += glyph->advance;
    }
}
