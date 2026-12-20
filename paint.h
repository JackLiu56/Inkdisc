#ifndef INK_PAINT_H
#define INK_PAINT_H
#include <ft2build.h>
#include FT_FREETYPE_H
typedef uint32_t Color;
typedef struct {
    Color bg, fg, muted, accent, tile, rule;
} Theme;
static const Theme themes[] = {{0xf6efde, 0x292822, 0x746a59, 0xa34429, 0xefe0c5, 0xdacbb2},
                               {0x10171b, 0xe7e3d8, 0x95a7ac, 0xf1b675, 0x213137, 0x36494e},
                               {0xe2ede4, 0x163731, 0x506d60, 0x00695b, 0xc9dfd3, 0xadcabd}};
static Theme t;
static Color image[360 * 360];
static FT_Library ft;
static FT_Face face;
static int font_size, reading_size;
static Byte widths[65536];
static void pixel(int x, int y, Color c, unsigned a) {
    if ((unsigned)x >= 360 || (unsigned)y >= 360 || !a)
        return;
    Color *d = &image[y * 360 + x];
    if (a == 255) {
        *d = 0xff000000u | c;
        return;
    }
    Color dst = *d, r = 0xff000000u;
    for (int shift = 0; shift <= 16; shift += 8)
        r |= ((((c >> shift) & 255) * a + ((dst >> shift) & 255) * (255 - a) + 127) / 255) << shift;
    *d = r;
}
static void box(int x, int y, int w, int h, int r, Color c) {
    for (int j = 0; j < h; j++) {
        int d = j < r ? r - 1 - j : j >= h - r ? j - h + r : 0;
        int off = d ? r - (int)sqrt((double)(r * r - d * d)) : 0;
        for (int i = off; i < w - off; i++)
            pixel(x + i, y + j, c, 255);
    }
}
static void stroke(int x, int y, int a, int b, int width, Color c) {
    int n = abs(a - x) + abs(b - y) + 1;
    for (int i = 0; i <= n; i++)
        box(x + (a - x) * i / n - width / 2, y + (b - y) * i / n - width / 2, width, width,
            width / 2, c);
}
static void arrow(int x, int y, int dir, Color color) {
    stroke(x - dir * 4, y - 7, x + dir * 3, y, 3, color);
    stroke(x + dir * 3, y, x - dir * 4, y + 7, 3, color);
}
static void book_icon(int x, int y, int size, Color ink, Color paper) {
    int k = size / 2;
    for (int sign = -1; sign <= 1; sign += 2) {
        for (int i = 1; i <= k; i++) {
            int dy = (k - i) * (k - i) / (k * 4);
            box(x + sign * i, y - k / 2 + dy, 1, k, 0, ink);
            if (i > k / 10 && i < k - k / 10)
                box(x + sign * i, y - k / 2 + dy + k / 10, 1, k - k / 4, 0, paper);
        }
    }
    box(x + k / 2, y - k / 2, k / 5, k / 2, 0, ink);
}
static int font_open(const char *name) {
    if (!ft && FT_Init_FreeType(&ft))
        return 0;
    return FT_New_Face(ft, name, 0, &face) == 0;
}
static void font_close(void) {
    if (face)
        FT_Done_Face(face);
    if (ft)
        FT_Done_FreeType(ft);
    ft = NULL;
    face = NULL;
}
static void size_set(int px) {
    if (px != font_size) {
        FT_Set_Pixel_Sizes(face, 0, (FT_UInt)px);
        font_size = px;
    }
}
static int advance(unsigned c) {
    int cache = font_size == reading_size && c < 65536;
    if (cache && widths[c])
        return widths[c];
    int a = font_size;
    if (!FT_Load_Char(face, c, FT_LOAD_DEFAULT))
        a = (int)((face->glyph->advance.x + 32) >> 6);
    if (a < 1)
        a = 1;
    if (cache && a < 256)
        widths[c] = (Byte)a;
    return a;
}
static void glyph(int x, int cy, unsigned c, Color ink) {
    if (FT_Load_Char(face, c, FT_LOAD_RENDER | FT_LOAD_NO_BITMAP))
        return;
    FT_GlyphSlot g = face->glyph;
    FT_Bitmap *bm = &g->bitmap;
    int y = cy + (font_size * 37) / 100 - g->bitmap_top;
    if (bm->pixel_mode != FT_PIXEL_MODE_GRAY)
        return;
    for (unsigned j = 0; j < bm->rows; j++)
        for (unsigned i = 0; i < bm->width; i++)
            pixel(x + g->bitmap_left + (int)i, y + (int)j, ink, bm->buffer[j * bm->pitch + i]);
}
static void span(const Byte *s, Pos p, Pos end, int x, int y, Color ink) {
    while (p < end) {
        unsigned c = utf8(s, end, &p);
        if (c > 0x10ffff)
            c = 0xfffd;
        int w = advance(c);
        glyph(x, y, c, ink);
        x += w;
    }
}
static void label(const char *s, int x, int y, int px, int maxw, int center, Color ink) {
    size_set(px);
    Pos n = (Pos)strlen(s), p = 0, cut = 0;
    int w = 0, cutw = 0, dots = advance(0x2026);
    while (p < n) {
        Pos q = p;
        unsigned c = utf8((const Byte *)s, n, &q);
        if (c > 0x10ffff)
            c = 0xfffd;
        int a = advance(c);
        if (w + a > maxw)
            break;
        w += a;
        p = q;
        if (w + dots <= maxw) {
            cut = p;
            cutw = w;
        }
    }
    if (p < n) {
        w = cutw + dots;
        p = cut;
    }
    if (center)
        x -= w / 2;
    span((const Byte *)s, 0, p, x, y, ink);
    if (p < n)
        glyph(x + cutw, y, 0x2026, ink);
}
static void middle(const char *s, int y, int px, int w, Color ink) {
    label(s, 180, y, px, w, 1, ink);
}
#endif
