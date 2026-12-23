#include "paint.h"

#include <ft2build.h>
#include FT_FREETYPE_H
const Theme themes[] = {{0xf6efde, 0x292822, 0x746a59, 0xa34429, 0xefe0c5, 0xdacbb2},
                               {0x10171b, 0xe7e3d8, 0x95a7ac, 0xf1b675, 0x213137, 0x36494e},
                               {0xe2ede4, 0x163731, 0x506d60, 0x00695b, 0xc9dfd3, 0xadcabd}};
Theme t;
Color image[360 * 360];
static FT_Library ft;
static FT_Face face;
int reading_size;
static int font_size;
static Byte widths[65536];

void reset_width_cache(void) {
    memset(widths, 0, sizeof widths);
}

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
void box(int x, int y, int w, int h, int r, Color c) {
    for (int j = 0; j < h; j++) {
        int d = j < r ? r - 1 - j : j >= h - r ? j - h + r : 0;
        int off = d ? r - (int)sqrt((double)(r * r - d * d)) : 0;
        for (int i = off; i < w - off; i++)
            pixel(x + i, y + j, c, 255);
    }
}
void stroke(int x, int y, int a, int b, int width, Color c) {
    int n = abs(a - x) + abs(b - y) + 1;
    for (int i = 0; i <= n; i++)
        box(x + (a - x) * i / n - width / 2, y + (b - y) * i / n - width / 2, width, width,
            width / 2, c);
}
/* The track follows the display edge at a 12 px inset. Cache coverage,
 * not colors, so the same narrow strips work with every theme. */
enum { ARC_RADIUS = 168, ARC_RISE = 82, ARC_TOP = 95, ARC_ROWS = 170, ARC_COLS = 8 };
static const double arc_center = 179.5;
typedef struct {
    uint16_t x;
    Byte track[ARC_COLS], thumb[ARC_COLS];
} ArcRow;
static ArcRow arc_rows[ARC_ROWS];

static Byte coverage(double distance, double half_width) {
    double a = half_width + 0.5 - distance;
    return a <= 0 ? 0 : a >= 1 ? 255 : (Byte)(a * 255 + 0.5);
}
static void prepare_arc(void) {
    double cap_x = sqrt(ARC_RADIUS * ARC_RADIUS - ARC_RISE * ARC_RISE);
    for (int i = 0; i < ARC_ROWS; i++) {
        ArcRow *row = &arc_rows[i];
        double dy = fabs(ARC_TOP + i - arc_center);
        row->x = (uint16_t)(arc_center + sqrt(ARC_RADIUS * ARC_RADIUS - dy * dy)) - 3;
        for (int j = 0; j < ARC_COLS; j++) {
            double dx = row->x + j - arc_center;
            double d = fabs(hypot(dx, dy) - ARC_RADIUS);
            row->thumb[j] = coverage(d, 2);
            if (dy * cap_x > dx * ARC_RISE)
                d = hypot(dx - cap_x, dy - ARC_RISE);
            row->track[j] = coverage(d, 1.5);
        }
    }
}
void arc_scrollbar(int count, int pos, int max_pos) {
    if (count <= SHOWN || max_pos <= 0)
        return;
    if (!arc_rows[0].x)
        prepare_arc();
    /* Map scroll distance to angle. Keep the thumb at least 19 px long
     * even in a directory of 4096 entries. */
    const double half = asin((double)ARC_RISE / ARC_RADIUS);
    double length = fmax(19.0 / ARC_RADIUS, 2 * half * SHOWN / count);
    double start = -half + (2 * half - length) * pos / max_pos;
    double end = start + length;
    double ax = ARC_RADIUS * cos(start), ay = ARC_RADIUS * sin(start);
    double bx = ARC_RADIUS * cos(end), by = ARC_RADIUS * sin(end);
    for (int i = 0; i < ARC_ROWS; i++) {
        const ArcRow *row = &arc_rows[i];
        int y = ARC_TOP + i;
        for (int j = 0; j < ARC_COLS; j++)
            pixel(row->x + j, y, t.rule, row->track[j]);

        double dy = y - arc_center;
        if (dy < ay - 2.5 || dy > by + 2.5)
            continue;
        /* Only the two moving caps need new edge samples. */
        int cap = dy < ay + 2.5 || dy > by - 2.5;
        for (int j = 0; j < ARC_COLS; j++) {
            Byte a = row->thumb[j];
            if (!a)
                continue;
            int x = row->x + j;
            if (cap) {
                double dx = x - arc_center;
                if (dy * ax < ay * dx)
                    a = coverage(hypot(dx - ax, dy - ay), 2);
                else if (dy * bx > by * dx)
                    a = coverage(hypot(dx - bx, dy - by), 2);
            }
            pixel(x, y, t.accent, a);
        }
    }
}
void arrow(int x, int y, int dir, Color color) {
    stroke(x - dir * 4, y - 7, x + dir * 3, y, 3, color);
    stroke(x + dir * 3, y, x - dir * 4, y + 7, 3, color);
}
void book_icon(int x, int y, int size, Color ink, Color paper) {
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
int font_open(const char *name) {
    if (!ft && FT_Init_FreeType(&ft))
        return 0;
    return FT_New_Face(ft, name, 0, &face) == 0;
}
void font_close(void) {
    if (face)
        FT_Done_Face(face);
    if (ft)
        FT_Done_FreeType(ft);
    ft = NULL;
    face = NULL;
}
void size_set(int px) {
    if (px != font_size) {
        FT_Set_Pixel_Sizes(face, 0, (FT_UInt)px);
        font_size = px;
    }
}
int advance(unsigned c) {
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
void span(const Byte *s, Pos p, Pos end, int x, int y, Color ink) {
    while (p < end) {
        unsigned c = utf8(s, end, &p);
        if (c > 0x10ffff)
            c = 0xfffd;
        int w = advance(c);
        glyph(x, y, c, ink);
        x += w;
    }
}
void label(const char *s, int x, int y, int px, int maxw, int center, Color ink) {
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
void middle(const char *s, int y, int px, int w, Color ink) {
    label(s, 180, y, px, w, 1, ink);
}
