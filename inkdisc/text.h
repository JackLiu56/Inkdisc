/* Inkdisc - text decoding and page layout. Offsets are into normalized UTF-8. */
#ifndef INK_TEXT_H
#define INK_TEXT_H
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define MAX_BYTES (12u * 1024u * 1024u)
typedef unsigned char Byte;
typedef uint32_t Pos;
typedef struct {
    Pos start, end;
    int x, y;
} Line;
typedef struct {
    Line lines[16];
    int count;
    Pos next;
} Page;

static unsigned utf8(const Byte *s, Pos end, Pos *p) {
    if (*p >= end)
        return 0;
    unsigned c = s[(*p)++];
    if (c < 128)
        return c;
    if (c < 194 || c > 244)
        return 0xffffffffu;
    unsigned n = c < 224 ? 1 : c < 240 ? 2 : 3;
    unsigned u = c & (127u >> (n + 1));
    if (end - *p < n)
        return 0xffffffffu;
    for (unsigned i = 0; i < n; i++) {
        unsigned b = s[*p];
        if ((b & 192) != 128)
            return 0xffffffffu;
        (*p)++;
        u = u * 64 + (b & 63);
    }
    if ((n == 2 && u < 2048) || (n == 3 && u < 65536) || u > 0x10ffff ||
        (u >= 0xd800 && u <= 0xdfff))
        return 0xffffffffu;
    return u;
}
static Pos encode(Byte *out, unsigned u) {
    if (u < 128) {
        out[0] = (Byte)u;
        return 1;
    }
    unsigned n = u < 2048 ? 2 : u < 65536 ? 3 : 4;
    for (unsigned j = n - 1; j > 0; j--) {
        out[j] = (Byte)(128 + (u & 63));
        u >>= 6;
    }
    out[0] = (Byte)((n == 2 ? 192 : n == 3 ? 224 : 240) + u);
    return n;
}
static unsigned word16(const Byte *p, int be) { return p[be] + 256u * p[!be]; }
static int valid_utf8(const Byte *s, Pos n) {
    Pos p = 0;
    while (p < n)
        if (utf8(s, n, &p) == 0xffffffffu)
            return 0;
    return 1;
}
/* The 126 x 190 GBK table is bundled, so no firmware iconv modules are needed. */
static Byte gbtable[126 * 190 * 2];
static int have_gbk;
static int read_gbk(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f)
        return 0;
    have_gbk = fread(gbtable, 1, sizeof gbtable, f) == sizeof gbtable;
    fclose(f);
    return have_gbk;
}
static Byte *decode(const Byte *raw, Pos n, Pos *length) {
    *length = 0;
    if (!n || n > MAX_BYTES)
        return NULL;
    int wide = n >= 2 && (word16(raw, 0) == 0xfeff || word16(raw, 0) == 0xfffe);
    int be = wide && raw[0] == 0xfe;
    int bom = n >= 3 && !memcmp(raw, "\xef\xbb\xbf", 3);
    int gb = !wide && !bom && !valid_utf8(raw, n);
    if (gb && !have_gbk)
        return NULL;
    Pos p = wide ? 2 : bom ? 3 : 0, j = 0;
    Byte *out = (Byte *)malloc((wide || gb || bom ? 3u : 1u) * n + 4);
    if (!out)
        return NULL;
    int cr = 0;
    while (p < n) {
        unsigned u;
        if (wide) {
            if (n - p < 2)
                break;
            u = word16(raw + p, be);
            p += 2;
            if (u >= 0xd800 && u <= 0xdbff && n - p >= 2) {
                unsigned v = word16(raw + p, be);
                if (v >= 0xdc00 && v <= 0xdfff) {
                    p += 2;
                    u = 65536 + 1024 * (u - 0xd800) + v - 0xdc00;
                }
            }
            if (u >= 0xd800 && u <= 0xdfff)
                u = 0xfffd;
        } else if (gb) {
            u = raw[p++];
            if (u == 128)
                u = 0x20ac;
            else if (u > 128) {
                unsigned v = p < n ? raw[p] : 0;
                if (u <= 254 && v >= 64 && v <= 254 && v != 127) {
                    p++;
                    u = word16(gbtable + 2 * ((u - 129) * 190 + v - 64 - (v > 127)), 0);
                    if (!u)
                        u = 0xfffd;
                } else
                    u = 0xfffd;
            }
        } else
            u = utf8(raw, n, &p);
        if (u > 0x10ffff)
            u = 0xfffd;
        if (cr && u == '\n') {
            cr = 0;
            continue;
        }
        cr = u == '\r';
        if (cr || u == 0x2028 || u == 0x2029)
            u = '\n';
        if (u == '\t')
            u = ' ';
        if (u < 32 && u != '\n')
            continue;
        j += encode(out + j, u);
    }
    while (j && (out[j - 1] == ' ' || out[j - 1] == '\n'))
        j--;
    out[j] = 0;
    *length = j;
    if (!j) {
        free(out);
        return NULL;
    }
    Byte *small = (Byte *)realloc(out, j + 1);
    return small ? small : out;
}
static int advance(unsigned c);
static int wordchar(unsigned c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '\'';
}
static int closing(unsigned c) {
    return c == 0x3002 || c == 0x3001 || c == 0xff0c || c == 0xff01 || c == 0xff1f || c == 0x201d ||
           c == 0x2019 || c == 0xff09 || c == 0x300b || c == 0xff1a || c == 0xff1b || c == ',' ||
           c == '.' || c == '!' || c == '?';
}
/* The farthest corner of each row stays inside a 169px radius. */
static Page layout(const Byte *s, Pos n, Pos p, int px) {
    Page pg = {0};
    int step = px + 7, rows = 270 / step, top = 180 - (rows * step) / 2;
    for (int i = 0; i < rows && p < n; i++) {
        int y = top + i * step + step / 2;
        int dy = abs(y - 180) + (step + 1) / 2;
        int half = (int)sqrt(169.0 * 169 - dy * dy) - 2;
        Line *line = &pg.lines[pg.count++];
        line->x = 180 - half;
        line->y = y;
        line->start = line->end = p;
        int used = 0;
        Pos last = p, word = p;
        unsigned prev = 0;
        while (p < n) {
            Pos q = p;
            unsigned u = utf8(s, n, &q);
            if (u == '\n') {
                p = q;
                break;
            }
            int w = advance(u);
            if (used + w > half * 2 && p > line->start) {
                if (wordchar(u) && wordchar(prev) && word > line->start)
                    p = word;
                else if ((closing(u) || prev == 0x201c || prev == 0x300a || prev == 0xff08) &&
                         last > line->start)
                    p = last;
                line->end = p;
                while (p < n && s[p] == ' ')
                    p++;
                if (p < n && s[p] == '\n')
                    p++;
                break;
            }
            if (!wordchar(prev))
                word = p;
            used += w;
            last = p;
            prev = u;
            p = q;
            line->end = p;
        }
    }
    pg.next = p;
    return pg;
}
#endif
