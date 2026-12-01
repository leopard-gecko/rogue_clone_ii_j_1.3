#ifndef ROGUE_UTF8_H
#define ROGUE_UTF8_H

int rogue_utf8_char_len(int first_byte);
int rogue_utf8_valid_seq(const char *s, int len);
int rogue_utf8_seq_len(const char *s);
int rogue_utf8_char_width(const char *s, int len);
int rogue_utf8_width_n(const char *s, int nbytes);
int rogue_utf8_width(const char *s);
int rogue_utf8_prev_start(const char *s, int pos);
int rogue_utf8_collect(int first_byte, int (*reader)(void), char *out, int outsz, int *pending);
void rogue_utf8_safe_copy(char *dst, int dstsz, const char *src);
void rogue_utf8_append(char *dst, int dstsz, const char *src);

#endif
