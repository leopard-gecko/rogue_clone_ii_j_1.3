/*
 * message.c
 *
 * This source herein may be modified and/or distributed by anybody who
 * so desires, with the following restrictions:
 *    1.)  No portion of this notice shall be removed.
 *    2.)  Credit shall not be taken for the creation of this source.
 *    3.)  This code is not to be traded, sold, or used for personal
 *         gain or profit.
 *
 */

#include <stdio.h>
#include "rogue.h"

#define	CTRL(c)	((c) & 037)

char msg_line[(BUFSIZ > DESC_BUF_SIZE) ? BUFSIZ : DESC_BUF_SIZE] = "";
short msg_col = 0;
boolean msg_cleared = 1;
char hunger_str[8] = "";

extern boolean cant_int, did_int, interrupted, save_is_interactive;
#ifdef COLOR
extern boolean do_color;
#endif
extern short add_strength;
extern short cur_level;
int rgetchar();
static int read_key(int text_input, int force_cursor);
static int text_key(void) { return read_key(1, 0); }

message(msg, intrpt)
char *msg;
boolean intrpt;
{
	if (!save_is_interactive) {
		return;
	}
	if (intrpt) {
		interrupted = 1;
		md_slurp();
	}
	cant_int = 1;

	if (!msg_cleared) {
		int more_col = DCOLS - rogue_utf8_width(MORE);
		if (more_col > msg_col) more_col = msg_col;
		if (more_col < 0) more_col = 0;
		mvaddstr(MIN_ROW-1, more_col, MORE);
#ifdef _WIN32
        if (curscr->_curx >= DCOLS) move(MIN_ROW-1, more_col);
#endif
		refresh();
		wait_for_ack();
		check_message();
	}
	rogue_utf8_safe_copy(msg_line, sizeof(msg_line), msg);
	mvaddstr(MIN_ROW-1, 0, msg);
	addch(' ');
	refresh();
	msg_cleared = 0;
	msg_col = rogue_utf8_width(msg);

	cant_int = 0;
	if (did_int) {
		did_int = 0;
		onintr();
	}
}

/* Rebuild the visible message and its bookkeeping after save restoration.
 * No message() call: that would prompt for MORE or replace the old row. */
void rogue_restore_message_row(const char *row)
{
    move(MIN_ROW-1, 0);
    clrtoeol();
    addstr((char *)row);
    rogue_utf8_safe_copy(msg_line, sizeof(msg_line), row);
    msg_col = rogue_utf8_width(row);
    msg_cleared = !row[0];
}

remessage()
{
	char saved_msg[sizeof(msg_line)];

	if (msg_line[0]) {
		rogue_utf8_safe_copy(saved_msg, sizeof(saved_msg), msg_line);
		message(saved_msg, 0);
	}
}

check_message()
{
	if (msg_cleared) {
		return;
	}
	move(MIN_ROW-1, 0);
	clrtoeol();
	refresh();
	msg_cleared = 1;
}

get_direction()
{
	int dir;

#ifdef JAPAN
	message("方角は？", 0);
#else
	message("Direction?", 0);
#endif
	while (!is_direction(dir = rgetchar()))
		sound_bell();
	check_message();
	return dir;
}

get_input_line(prompt, insert, buf, if_cancelled, add_blank, do_echo)
char *prompt, *insert, *buf, *if_cancelled;
boolean add_blank, do_echo;
{
	return get_input_line_size(prompt, insert, buf, if_cancelled,
		add_blank, do_echo, MAX_TITLE_LENGTH);
}

int
get_input_line_size(char *prompt, char *insert, char *buf, char *if_cancelled,
	int add_blank, int do_echo, int capacity)
{
	int n;

	if ((strlen(insert) + 1) > (size_t)capacity) {
		if (if_cancelled) message(if_cancelled, 0);
		return 0;
	}
	n = do_input_line(1, 0, 0, prompt, insert,
			buf, if_cancelled, add_blank, do_echo, 0, capacity, 0);
	return ((n < 0)? 0: n);
}

input_line(row, col, insert, buf, ch)
int row, col, ch;
char *insert, *buf;
{
	return input_line_size(row, col, insert, buf, ch, MAX_TITLE_LENGTH, 0);
}

int
input_line_size(int row, int col, char *insert, char *buf, int ch, int capacity, int max_width)
{
	return do_input_line(0, row, col, "", insert, buf, "", 0, 1, ch, capacity, max_width);
}

/* Keep a complete UTF-8 suffix visible and reserve the last cell for
 * the insertion cursor. The actual input buffer is never truncated. */
static void
redraw_input(int row, int col, const char *buf)
{
    int start = strlen(buf), width = 0, prev, w;
    int room = DCOLS - 1 - col;
    if (room < 0) room = 0;
    while (start > 0) {
        prev = rogue_utf8_prev_start(buf, start);
        w = rogue_utf8_width_n(buf + prev, start - prev);
        if (width + w > room) break;
        width += w;
        start = prev;
    }
    move(row, col);
    clrtoeol();
    addstr((char *)buf + start);
    move(row, col + width);
}

do_input_line(is_msg, row,col, prompt, insert, buf, if_cancelled, add_blank, do_echo, first_ch, capacity, max_width)
boolean is_msg;
int row, col;
char *prompt, *insert, *buf, *if_cancelled;
boolean add_blank, do_echo;
int first_ch, capacity, max_width;
{
    int ch, i, n = 0, limit, slen, pending = -2;
    char seq[8];

    limit = capacity - 1 - (add_blank ? 1 : 0);
    if (limit < 0 || strlen(insert) > (size_t)limit) return -1;
    rogue_utf8_safe_copy(buf, capacity, insert);
    i = strlen(buf);
    if (is_msg) {
        message(prompt, 0);
        n = rogue_utf8_width(prompt) + 1;
    } else mvaddstr(row, col, prompt);
    if (col + n >= DCOLS) n = DCOLS - 1 - col;
    if (do_echo) redraw_input(row, col + n, buf);
    else move(row, col + n);
    refresh();

    for (;;) {
        if (pending != -2) { ch = pending; pending = -2; }
        else if (first_ch) { ch = first_ch; first_ch = 0; }
        else ch = text_key();
        if (ch == '\r' || ch == '\n' || ch == CANCEL || ch == EOF) break;
        if (ch == '\b' || ch == 0x7f) {
            if (i > 0) i = rogue_utf8_prev_start(buf, i);
            buf[i] = 0;
        } else if (ch == CTRL('U')) {
            i = 0;
            buf[0] = 0;
        } else if (ch >= ' ' && ch <= 255) {
            slen = rogue_utf8_collect(ch, text_key, seq, sizeof(seq), &pending);
            if (slen > 0 && i + slen <= limit && !(seq[0] == ' ' && i == 0) &&
                (!max_width || rogue_utf8_width_n(buf, i) +
                 rogue_utf8_char_width(seq, slen) <= max_width)) {
                memcpy(buf + i, seq, slen);
                i += slen;
                buf[i] = 0;
            }
        }
        if (do_echo) redraw_input(row, col + n, buf);
        refresh();
    }
    if (is_msg) check_message();
    while (i > 0 && buf[i-1] == ' ') i--;
    if (add_blank) buf[i++] = ' ';
    buf[i] = 0;
    if (ch == CANCEL || ch == EOF || i == 0 || (i == 1 && add_blank)) {
        if (is_msg && if_cancelled) message(if_cancelled, 0);
        return (ch == CANCEL || ch == EOF) ? -1 : 0;
    }
    return i;
}

rgetchar()
{
    return read_key(0, 0);
}

#ifdef _WIN32
int rgetchar_ack(void)
{
    return read_key(0, 1);
}
#endif

static int
read_key(int text_input, int force_cursor)
{
	int ch;
#ifdef CURSES
	int cursor_visible_here;
#endif

	for(;;) {
#ifdef CURSES
		cursor_visible_here = 1;
#ifdef COLOR
		/*
		 * Keep the real terminal cursor from sitting on (or just after) the
		 * player during normal play when color is enabled.  Input prompts and
		 * [ 続く ] / --More-- waits still show the cursor because their cursor
		 * position is on the message/options line rather than at the rogue.
		 */
		if (!force_cursor && !text_input && do_color && (curscr->_cury == rogue.row) &&
		    ((curscr->_curx == rogue.col) || (curscr->_curx == rogue.col + 1))) {
			cursor_visible_here = 0;
		}
#endif
		if (cursor_visible_here) {
			putstr("\033[?25h");
			fflush(stdout);
		}
#endif
		ch = md_read_key();
#ifdef _WIN32
		if (ch == EOF) {
			clean_up("");
			return EOF;
		}
#endif
#ifdef CURSES
		if (cursor_visible_here) {
			putstr("\033[?25l");
			fflush(stdout);
		}
#endif

		switch(ch) {
		case '\022':
			wrefresh(curscr);
			break;
#ifndef ORIGINAL
		/*
		 * can't use X for save_screen purpose
		 * because 2nd byte of kanji might be an 'X'!
		 */
		case CTRL('D'):
#else
		case 'X':
#endif
            if (text_input) return ch;
			save_screen();
			break;
		default:
			return(ch);
		}
	}
}
/*
Level: 99 Gold: 999999 Hp: 999(999) Str: 99(99) Arm: 99 Exp: 21/10000000 Hungry
階: 99 金塊: 999999 体力: 999(999) 強さ: 99(99) 守備: 99 経験: 21/10000000 空腹
0    5    1    5    2    5    3    5    4    5    5    5    6    5    7    5
*/

print_stats(stat_mask)
register stat_mask;
{
	char buf[16];
	boolean label;
	int row = DROWS - 1;

	label = (stat_mask & STAT_LABEL) ? 1 : 0;

	if (stat_mask & STAT_LEVEL) {
		if (label) {
#ifdef JAPAN
			mvaddstr(row, 0, "階: ");
#else
			mvaddstr(row, 0, "Level: ");
#endif
		}
		/* max level taken care of in make_level() */
		sprintf(buf, "%d", cur_level);
#ifdef JAPAN
		mvaddstr(row, 4, buf);
#else
		mvaddstr(row, 7, buf);
#endif
		pad(buf, 2);
	}
	if (stat_mask & STAT_GOLD) {
		if (label) {
			if (rogue.gold > MAX_GOLD) {
				rogue.gold = MAX_GOLD;
			}
#ifdef JAPAN
			mvaddstr(row, 7, "金塊: ");
#else
			mvaddstr(row, 10, "Gold: ");
#endif
		}
		sprintf(buf, "%ld", rogue.gold);
#ifdef JAPAN
		mvaddstr(row, 13, buf);
#else
		mvaddstr(row, 16, buf);
#endif
		pad(buf, 6);
	}
	if (stat_mask & STAT_HP) {
		if (label) {
#ifdef JAPAN
			mvaddstr(row, 20, "体力: ");
#else
			mvaddstr(row, 23, "Hp: ");
#endif
			if (rogue.hp_max > MAX_HP) {
				rogue.hp_current -= (rogue.hp_max - MAX_HP);
				rogue.hp_max = MAX_HP;
			}
		}
		sprintf(buf, "%d(%d)", rogue.hp_current, rogue.hp_max);
#ifdef JAPAN
		mvaddstr(row, 26, buf);
#else
		mvaddstr(row, 27, buf);
#endif
		pad(buf, 8);
	}
	if (stat_mask & STAT_STRENGTH) {
		if (label) {
#ifdef JAPAN
			mvaddstr(row, 35, "強さ: ");
#else
			mvaddstr(row, 36, "Str: ");
#endif
		}
		if (rogue.str_max > MAX_STRENGTH) {
			rogue.str_current -= (rogue.str_max - MAX_STRENGTH);
			rogue.str_max = MAX_STRENGTH;
		}
		sprintf(buf, "%d(%d)", (rogue.str_current + add_strength),
			rogue.str_max);
		mvaddstr(row, 41, buf);
		pad(buf, 6);
	}
	if (stat_mask & STAT_ARMOR) {
		if (label) {
#ifdef JAPAN
			mvaddstr(row, 48, "守備: ");
#else
			mvaddstr(row, 48, "Arm: ");
#endif
		}
		if (rogue.armor && (rogue.armor->d_enchant > MAX_ARMOR)) {
			rogue.armor->d_enchant = MAX_ARMOR;
		}
		sprintf(buf, "%d", get_armor_class(rogue.armor));
#ifdef JAPAN
		mvaddstr(row, 54, buf);
#else
		mvaddstr(row, 53, buf);
#endif
		pad(buf, 2);
	}
	if (stat_mask & STAT_EXP) {
		if (label) {
#ifdef JAPAN
			mvaddstr(row, 57, "経験: ");
#else
			mvaddstr(row, 56, "Exp: ");
#endif
		}
		/*  Max exp taken care of in add_exp() */
		sprintf(buf, "%d/%ld", rogue.exp, rogue.exp_points);
#ifdef JAPAN
		mvaddstr(row, 63, buf);
#else
		mvaddstr(row, 61, buf);
#endif
		pad(buf, 11);
	}
	if (stat_mask & STAT_HUNGER) {
#ifdef JAPAN
#ifdef CURSES
#ifdef COLOR
		extern short terminal[DROWS][DCOLS];
#else
		extern char terminal[DROWS][DCOLS];
#endif
		terminal[row][75] = ' ';	/* magic cookie */
#endif
		mvaddstr(row, 75, hunger_str);
		clrtoeol();
#else
		mvaddstr(row, 73, hunger_str);
		clrtoeol();
#endif
	}
	refresh();
}

pad(s, n)
char *s;
short n;
{
	short i;

	for (i = strlen(s); i < n; i++) {
		addch(' ');
	}
}

save_screen()
{
    FILE *fp;
    char path[ROGUE_PATH_SIZE], temp[ROGUE_PATH_SIZE];
    int ok;
    if (md_expand_path(ROGUE_SCREEN_FILE, path, sizeof(path)) != 0 ||
        !(fp = md_temp_file(path, temp, sizeof(temp)))) {
        sound_bell();
        return;
    }
    /* UTF-8 text, with LF on all platforms. No cursor movement is needed. */
    ok = rogue_write_screen(fp) == 0;
    if (fclose(fp) != 0) ok = 0;
    if (!ok || md_replace_file(temp, path) != 0) {
        md_df(temp);
        sound_bell();
    }
}

sound_bell()
{
	putchar(7);
	fflush(stdout);
}

boolean
is_digit(ch)
short ch;
{
	return(boolean)((ch >= '0') && (ch <= '9'));
}

r_index(str, ch, last)
char *str;
int ch;
boolean last;
{
	int i;

	if (last) {
		for (i = strlen(str) - 1; i >= 0; i--) {
			if (str[i] == ch) {
				return(i);
			}
		}
	} else {
		for (i = 0; str[i]; i++) {
			if (str[i] == ch) {
				return(i);
			}
		}
	}
	return(-1);
}
