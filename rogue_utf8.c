#ifndef _WIN32
#define _XOPEN_SOURCE 700
#endif
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <locale.h>
#include "rogue_utf8.h"

int
rogue_utf8_char_len(first_byte)
int first_byte;
{
    unsigned char c = (unsigned char) first_byte;
    if (c < 0x80) return 1;
    if (c >= 0xc2 && c <= 0xdf) return 2;
    if (c >= 0xe0 && c <= 0xef) return 3;
    if (c >= 0xf0 && c <= 0xf4) return 4;
    return 1;
}

/* Validate a complete scalar, including overlong sequences and surrogates. */
int
rogue_utf8_valid_seq(const char *s, int len)
{
    unsigned long cp;
    int i;
    unsigned char c;
    if (!s || len < 1 || len > 4) return 0;
    c = (unsigned char)s[0];
    if (len == 1) return c < 0x80;
    if (c < 0xc2 || c > 0xf4 || rogue_utf8_char_len(c) != len) return 0;
    cp = c & (0x7fU >> len);
    for (i = 1; i < len; i++) {
        c = (unsigned char)s[i];
        if ((c & 0xc0) != 0x80) return 0;
        cp = (cp << 6) | (c & 0x3f);
    }
    return cp >= (len == 2 ? 0x80UL : len == 3 ? 0x800UL : 0x10000UL)
        && cp <= 0x10ffffUL && !(cp >= 0xd800 && cp <= 0xdfff);
}

int
rogue_utf8_seq_len(const char *s)
{
    int i, len;
    if (!s || !*s) return 0;
    len = rogue_utf8_char_len((unsigned char)s[0]);
    for (i = 1; i < len; i++) if (!s[i]) return 1;
    return rogue_utf8_valid_seq(s, len) ? len : 1;
}

#ifdef _WIN32
/* Unicode 15.1 East Asian Width W/F, assigned code points. Ambiguous
 * characters use one cell. This is a scalar model, not grapheme layout. */
static const unsigned long wide_ranges[][2] = {
    {0x1100, 0x115F},
    {0x231A, 0x231B},
    {0x2329, 0x232A},
    {0x23E9, 0x23EC},
    {0x23F0, 0x23F0},
    {0x23F3, 0x23F3},
    {0x25FD, 0x25FE},
    {0x2614, 0x2615},
    {0x2648, 0x2653},
    {0x267F, 0x267F},
    {0x2693, 0x2693},
    {0x26A1, 0x26A1},
    {0x26AA, 0x26AB},
    {0x26BD, 0x26BE},
    {0x26C4, 0x26C5},
    {0x26CE, 0x26CE},
    {0x26D4, 0x26D4},
    {0x26EA, 0x26EA},
    {0x26F2, 0x26F3},
    {0x26F5, 0x26F5},
    {0x26FA, 0x26FA},
    {0x26FD, 0x26FD},
    {0x2705, 0x2705},
    {0x270A, 0x270B},
    {0x2728, 0x2728},
    {0x274C, 0x274C},
    {0x274E, 0x274E},
    {0x2753, 0x2755},
    {0x2757, 0x2757},
    {0x2795, 0x2797},
    {0x27B0, 0x27B0},
    {0x27BF, 0x27BF},
    {0x2B1B, 0x2B1C},
    {0x2B50, 0x2B50},
    {0x2B55, 0x2B55},
    {0x2E80, 0x2E99},
    {0x2E9B, 0x2EF3},
    {0x2F00, 0x2FD5},
    {0x2FF0, 0x303E},
    {0x3041, 0x3096},
    {0x3099, 0x30FF},
    {0x3105, 0x312F},
    {0x3131, 0x318E},
    {0x3190, 0x31E3},
    {0x31EF, 0x321E},
    {0x3220, 0x3247},
    {0x3250, 0x4DBF},
    {0x4E00, 0xA48C},
    {0xA490, 0xA4C6},
    {0xA960, 0xA97C},
    {0xAC00, 0xD7A3},
    {0xF900, 0xFA6D},
    {0xFA70, 0xFAD9},
    {0xFE10, 0xFE19},
    {0xFE30, 0xFE52},
    {0xFE54, 0xFE66},
    {0xFE68, 0xFE6B},
    {0xFF01, 0xFF60},
    {0xFFE0, 0xFFE6},
    {0x16FE0, 0x16FE4},
    {0x16FF0, 0x16FF1},
    {0x17000, 0x187F7},
    {0x18800, 0x18CD5},
    {0x18D00, 0x18D08},
    {0x1AFF0, 0x1AFF3},
    {0x1AFF5, 0x1AFFB},
    {0x1AFFD, 0x1AFFE},
    {0x1B000, 0x1B122},
    {0x1B132, 0x1B132},
    {0x1B150, 0x1B152},
    {0x1B155, 0x1B155},
    {0x1B164, 0x1B167},
    {0x1B170, 0x1B2FB},
    {0x1F004, 0x1F004},
    {0x1F0CF, 0x1F0CF},
    {0x1F18E, 0x1F18E},
    {0x1F191, 0x1F19A},
    {0x1F200, 0x1F202},
    {0x1F210, 0x1F23B},
    {0x1F240, 0x1F248},
    {0x1F250, 0x1F251},
    {0x1F260, 0x1F265},
    {0x1F300, 0x1F320},
    {0x1F32D, 0x1F335},
    {0x1F337, 0x1F37C},
    {0x1F37E, 0x1F393},
    {0x1F3A0, 0x1F3CA},
    {0x1F3CF, 0x1F3D3},
    {0x1F3E0, 0x1F3F0},
    {0x1F3F4, 0x1F3F4},
    {0x1F3F8, 0x1F43E},
    {0x1F440, 0x1F440},
    {0x1F442, 0x1F4FC},
    {0x1F4FF, 0x1F53D},
    {0x1F54B, 0x1F54E},
    {0x1F550, 0x1F567},
    {0x1F57A, 0x1F57A},
    {0x1F595, 0x1F596},
    {0x1F5A4, 0x1F5A4},
    {0x1F5FB, 0x1F64F},
    {0x1F680, 0x1F6C5},
    {0x1F6CC, 0x1F6CC},
    {0x1F6D0, 0x1F6D2},
    {0x1F6D5, 0x1F6D7},
    {0x1F6DC, 0x1F6DF},
    {0x1F6EB, 0x1F6EC},
    {0x1F6F4, 0x1F6FC},
    {0x1F7E0, 0x1F7EB},
    {0x1F7F0, 0x1F7F0},
    {0x1F90C, 0x1F93A},
    {0x1F93C, 0x1F945},
    {0x1F947, 0x1F9FF},
    {0x1FA70, 0x1FA7C},
    {0x1FA80, 0x1FA88},
    {0x1FA90, 0x1FABD},
    {0x1FABF, 0x1FAC5},
    {0x1FACE, 0x1FADB},
    {0x1FAE0, 0x1FAE8},
    {0x1FAF0, 0x1FAF8},
    {0x20000, 0x2A6DF},
    {0x2A700, 0x2B739},
    {0x2B740, 0x2B81D},
    {0x2B820, 0x2CEA1},
    {0x2CEB0, 0x2EBE0},
    {0x2EBF0, 0x2EE5D},
    {0x2F800, 0x2FA1D},
    {0x30000, 0x3134A},
    {0x31350, 0x323AF},
};
static int win_scalar_width(unsigned long cp)
{
    int lo = 0, hi = sizeof(wide_ranges) / sizeof(wide_ranges[0]);
    while (lo < hi) {
        int mid = lo + (hi - lo) / 2;
        if (cp < wide_ranges[mid][0]) hi = mid;
        else if (cp > wide_ranges[mid][1]) lo = mid + 1;
        else return 2;
    }
    return 1;
}
#endif

int
rogue_utf8_char_width(s, len)
const char *s;
int len;
{
#ifdef _WIN32
    unsigned long cp;
    int i;
#else
    wchar_t wc;
    mbstate_t st;
    size_t r;
    char tmp[8];
    int w;
#endif

    if (!s || len <= 0) return 0;
    if (((unsigned char)s[0]) < 0x80) {
        if (s[0] == '\t') return 8;
        if ((unsigned char)s[0] < 0x20) return 0;
        return 1;
    }
#ifdef _WIN32
    if (!rogue_utf8_valid_seq(s, len)) return 1;
    cp = (unsigned char)s[0] & (0x7fU >> len);
    for (i = 1; i < len; i++) cp = (cp << 6) | ((unsigned char)s[i] & 0x3f);
    return win_scalar_width(cp);
#else
    if (len >= (int)sizeof(tmp)) len = (int)sizeof(tmp) - 1;
    memcpy(tmp, s, len);
    tmp[len] = 0;
    memset(&st, 0, sizeof(st));
    r = mbrtowc(&wc, tmp, len, &st);
    if (r == (size_t)-1 || r == (size_t)-2 || r == 0) return 1;
    w = wcwidth(wc);
    if (w < 1) w = 1;
    if (w > 2) w = 2;
    return w;
#endif
}

int
rogue_utf8_width_n(s, nbytes)
const char *s;
int nbytes;
{
    int i = 0, w = 0, len;
    if (!s) return 0;
    while (i < nbytes && s[i]) {
        len = rogue_utf8_char_len((unsigned char)s[i]);
        if (i + len > nbytes || !rogue_utf8_valid_seq(s + i, len)) len = 1;
        w += rogue_utf8_char_width(s + i, len);
        i += len;
    }
    return w;
}

int
rogue_utf8_width(s)
const char *s;
{
    return s ? rogue_utf8_width_n(s, strlen(s)) : 0;
}

int
rogue_utf8_prev_start(s, pos)
const char *s;
int pos;
{
    int i;
    if (!s || pos <= 0) return 0;
    i = pos - 1;
    while (i > 0 && (((unsigned char)s[i] & 0xc0) == 0x80)) i--;
    return i;
}

int
rogue_utf8_collect(int first_byte, int (*reader)(void), char *out, int outsz,
                   int *pending)
{
    int need, i, c;
    if (first_byte < 0 || first_byte > 255 || outsz < 2) return 0;
    need = rogue_utf8_char_len(first_byte);
    if (need >= outsz) return 0;
    out[0] = (char)first_byte;
    for (i = 1; i < need; i++) {
        c = (*reader)();
        if (c < 0 || c > 255 || (c & 0xc0) != 0x80) {
            /* Do not eat the next ASCII key after a malformed sequence. */
            if (pending) *pending = c;
            out[0] = 0;
            return 0;
        }
        out[i] = (char)c;
    }
    out[need] = 0;
    return rogue_utf8_valid_seq(out, need) ? need : 0;
}

void
rogue_utf8_safe_copy(dst, dstsz, src)
char *dst;
int dstsz;
const char *src;
{
    int i = 0, len;
    if (dstsz <= 0) return;
    if (!src) {
        dst[0] = 0;
        return;
    }
    while (i < dstsz - 1 && src[i]) {
        len = rogue_utf8_seq_len(src + i);
        if (i + len > dstsz - 1) break;
        if (rogue_utf8_valid_seq(src + i, len)) memmove(dst + i, src + i, len);
        else dst[i] = '?';
        i += len;
    }
    dst[i] = 0;
}

void
rogue_utf8_append(dst, dstsz, src)
char *dst;
int dstsz;
const char *src;
{
    int pos, len;

    if (!dst || dstsz <= 0) return;
    if (!src) return;
    pos = strlen(dst);
    if (pos >= dstsz) {
        dst[dstsz - 1] = 0;
        return;
    }
    while (*src && pos < dstsz - 1) {
        len = rogue_utf8_seq_len(src);
        if (len < 1) len = 1;
        if (pos + len >= dstsz) break;
        if (rogue_utf8_valid_seq(src, len)) memmove(dst + pos, src, len);
        else dst[pos] = '?';
        pos += len;
        src += len;
    }
    dst[pos] = 0;
}
