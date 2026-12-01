/*
 * curses.c - small ANSI/UTF-8 screen layer for this Rogue port.
 *
 * The original archive had a termcap-based curses emulation for old UNIX
 * and MS-DOS terminals.  For the macOS port we use ANSI escape sequences
 * and keep UTF-8 characters as display cells, so Japanese messages and
 * option input do not break the screen layout.
 */

#ifdef CURSES

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rogue.h"
#include "rogue_utf8.h"

#define CELL_BYTES 8
#define STANDOUT_ATTR 0x10000
#ifdef COLOR
#define COLOR_ATTR_MASK 0x0ff00
#endif

typedef struct cell_st {
	char s[CELL_BYTES];
	unsigned char width;
	int attr;
} CELL;

#ifdef COLOR
short terminal[DROWS][DCOLS];
#else
char terminal[DROWS][DCOLS];
#endif

static CELL buffer[DROWS][DCOLS];
static short draw_row, draw_col;
static int screen_dirty;
#ifdef _WIN32
static int screen_erase;
#endif
static int current_attr;

int LINES = DROWS, COLS = DCOLS;
WINDOW scr_buf;
WINDOW *curscr = &scr_buf;
char *CL = "\033[2J\033[H";

static void blank_cell();
static void clear_cell();
static void put_cell();
static void ansi_cursor();
static void render_screen();
static void add_utf8_seq();
#ifdef COLOR
extern boolean do_color;
static void ansi_set_attr();
static int ansi_fg_code();
static void ansi_reset_for_game();
#define ANSI_GAME_NORMAL "\033[0;37;48;5;16m"
#define ANSI_GAME_ATTR_PREFIX "\033[0;37;48;5;16"
#endif

initscr()
{
#ifdef COLOR
	ansi_reset_for_game();
#endif
	clear();
	putstr("\033[?25l");
}

endwin()
{
#ifdef _WIN32
    md_windows_leave_screen();
#else
	putstr("\033[0m");
	putstr("\033[?25h");
#endif
	putstr("\r\n");
	fflush(stdout);
	md_cbreak_no_echo_nonl(0);
}

move(row, col)
short row, col;
{
	if (row < 0) row = 0;
	if (row >= DROWS) row = DROWS - 1;
	if (col < 0) col = 0;
	if (col > DCOLS) col = DCOLS;
	curscr->_cury = row;
	curscr->_curx = col;
}

mvaddstr(row, col, str)
short row, col;
char *str;
{
	move(row, col);
	addstr(str);
}

addstr(str)
register char *str;
{
	while (str && *str) {
		addch((unsigned char)*str++);
	}
}

addch(ch)
register int ch;
{
	static char pending[CELL_BYTES];
	static int pending_len = 0;
	static int pending_need = 0;
	static int pending_attr = 0;
	unsigned char c;
	int attr;

	attr = current_attr;
#ifdef COLOR
	if (ch & COLOR_ATTR_MASK) {
		attr = (attr & ~COLOR_ATTR_MASK) | (ch & COLOR_ATTR_MASK);
	}
#endif
	c = (unsigned char)(ch & 0xff);

	if (pending_len > 0) {
		if ((c & 0xc0) != 0x80) {
            add_utf8_seq("?", 1, pending_attr);
            pending_len = pending_need = pending_attr = 0;
            addch(ch);
            return;
        }
        pending[pending_len++] = (char)c;
        if (pending_len >= pending_need) {
			pending[pending_len] = 0;
			if (rogue_utf8_valid_seq(pending, pending_len))
                add_utf8_seq(pending, pending_len, pending_attr);
            else add_utf8_seq("?", 1, pending_attr);
			pending_len = pending_need = pending_attr = 0;
		}
		return;
	}

	if (c == '\t') {
		int n = 8 - (curscr->_curx % 8);
		while (n-- > 0) addch(' ');
		return;
	}
	if (c < 0x20 || c == 0x7f) return; /* do not emit terminal controls as cells */
	if (c < 0x80) {
		char s[2];
		s[0] = (char)c;
		s[1] = 0;
		add_utf8_seq(s, 1, attr);
		return;
	}

	pending_need = rogue_utf8_char_len(c);
	if (pending_need <= 1 || pending_need >= CELL_BYTES) {
		char s[2];
		s[0] = '?';
		s[1] = 0;
		add_utf8_seq(s, 1, attr);
		pending_len = pending_need = pending_attr = 0;
		return;
	}
	pending[0] = (char)c;
	pending_len = 1;
	pending_attr = attr;
}

mvaddch(row, col, ch)
short row, col;
int ch;
{
	move(row, col);
	addch(ch);
}

mvinch(row, col)
register short row, col;
{
	move(row, col);
	if (row < 0 || row >= DROWS || col < 0 || col >= DCOLS) return ' ';
	if (buffer[row][col].width == 1 && (unsigned char)buffer[row][col].s[0] < 0x80)
		return (unsigned char)buffer[row][col].s[0];
	return ' ';
}

/* Capture the actual visible row, not msg_line (which may be longer or
 * stale), and not the ASCII-only map interface. Skip wide continuations. */
void rogue_get_message_row(char out[ROGUE_MESSAGE_ROW_BYTES])
{
    int col, n = 0, len;
    const CELL *cell;
    for (col = 0; col < DCOLS; ++col) {
        cell = &buffer[MIN_ROW-1][col];
        if (!cell->width) continue;
        len = strlen(cell->s);
        if (len < 1 || len > 4 || n + len >= ROGUE_MESSAGE_ROW_BYTES)
            break;
        memcpy(out + n, cell->s, len);
        n += len;
    }
    while (n > 0 && out[n-1] == ' ') --n;
    out[n] = 0;
}

/* Export text cells, not mvinch's ASCII-only game-map view. */
int rogue_write_screen(FILE *fp)
{
    int row, col, end;
    for (row = 0; row < DROWS; ++row) {
        end = DCOLS;
        while (end > 0 && buffer[row][end-1].width == 1 &&
               !strcmp(buffer[row][end-1].s, " ")) --end;
        for (col = 0; col < end; ++col) {
            if (buffer[row][col].width && fputs(buffer[row][col].s, fp) == EOF)
                return -1;
        }
        if (fputc('\n', fp) == EOF) return -1;
    }
    return 0;
}

clear()
{
	int r, c;
#ifdef COLOR
	ansi_reset_for_game();
#endif
	for (r = 0; r < DROWS; r++) {
		for (c = 0; c < DCOLS; c++) {
			clear_cell(r, c);
		}
	}
	move(0, 0);
	screen_dirty = 1;
#ifdef _WIN32
    /* Commit the physical clear with the next frame, not as a blank frame. */
    screen_erase = 1;
#else
	putstr(CL);
	fflush(stdout);
#endif
}

clrtoeol()
{
	int row = curscr->_cury;
	int col;
	for (col = curscr->_curx; col < DCOLS; col++) clear_cell(row, col);
	screen_dirty = 1;
}

refresh()
{
	if (screen_dirty) {
		render_screen();
		screen_dirty = 0;
	}
	ansi_cursor(curscr->_cury, curscr->_curx);
	fflush(stdout);
}

wrefresh(scr)
WINDOW *scr;
{
#ifdef _WIN32
    screen_erase = 1;
#else
	putstr(CL);
#endif
	screen_dirty = 1;
	refresh();
	scr = scr;
}

standout()
{
	current_attr |= STANDOUT_ATTR;
}

standend()
{
	current_attr = 0;
#ifdef COLOR
	ansi_reset_for_game();
#else
	putstr("\033[0m");
#endif
}

#ifdef COLOR
color(col)
short col;
{
	current_attr = (current_attr & ~COLOR_ATTR_MASK) | ((col & 0xff) << 8);
}
#endif

#ifdef JAPAN
touch(row, bcol, ecol)
register int row;
int bcol, ecol;
{
	row = row;
	bcol = bcol;
	ecol = ecol;
	screen_dirty = 1;
}
#endif

repaint_screen()
{
	screen_dirty = 1;
	refresh();
}

crmode()
{
	md_cbreak_no_echo_nonl(1);
}

noecho()
{
}

nonl()
{
}

static void
blank_cell(row, col)
int row, col;
{
	buffer[row][col].s[0] = ' ';
	buffer[row][col].s[1] = 0;
	buffer[row][col].width = 1;
	buffer[row][col].attr = 0;
	terminal[row][col] = ' ';
}

/* Clearing either half of a wide character must clear the other half.
 * Otherwise the following row repaint shifts subsequent cells left. */
static void
clear_cell(row, col)
int row, col;
{
	if (buffer[row][col].width == 0 && col > 0 &&
	    buffer[row][col-1].width == 2)
		blank_cell(row, col-1);
	if (buffer[row][col].width == 2 && col + 1 < DCOLS)
		blank_cell(row, col+1);
	blank_cell(row, col);
}

static void
add_utf8_seq(seq, len, attr)
char *seq;
int len;
int attr;
{
	int row = curscr->_cury;
	int col = curscr->_curx;
	int width, i;

	if (row < 0 || row >= DROWS || col < 0 || col >= DCOLS) return;
	if (len <= 0) return;
	if (len >= CELL_BYTES) len = CELL_BYTES - 1;

	width = rogue_utf8_char_width(seq, len);
	if (width < 1) width = 1;
	if (width > 2) width = 2;
	if (col + width > DCOLS) {
		/* Clip the rest of this string, not the final cell repeatedly. */
		curscr->_curx = DCOLS;
		return;
	}
	for (i = 0; i < width; i++) clear_cell(row, col+i);

	memset(buffer[row][col].s, 0, CELL_BYTES);
	memcpy(buffer[row][col].s, seq, len);
	buffer[row][col].s[len] = 0;
	buffer[row][col].width = (unsigned char)width;
	buffer[row][col].attr = attr;
#ifdef COLOR
	terminal[row][col] = ((width == 1 && ((unsigned char)seq[0]) < 0x80) ? ((unsigned char)seq[0]) : ' ') | (attr & COLOR_ATTR_MASK);
#else
	terminal[row][col] = (width == 1 && ((unsigned char)seq[0]) < 0x80) ? seq[0] : ' ';
#endif

	for (i = 1; i < width; i++) {
		buffer[row][col+i].s[0] = 0;
		buffer[row][col+i].width = 0;
		buffer[row][col+i].attr = attr;
#ifdef COLOR
		terminal[row][col+i] = ' ' | (attr & COLOR_ATTR_MASK);
#else
		terminal[row][col+i] = ' ';
#endif
	}
	curscr->_curx += width;
	/* DCOLS is a logical end-of-line sentinel. ansi_cursor clamps it. */
	screen_dirty = 1;
}

static void
ansi_cursor(row, col)
int row, col;
{
	char seq[32];
	if (row < 0) row = 0;
	if (row >= DROWS) row = DROWS - 1;
	if (col < 0) col = 0;
	if (col >= DCOLS) col = DCOLS - 1;
	sprintf(seq, "\033[%d;%dH", row + 1, col + 1);
	putstr(seq);
	draw_row = row;
	draw_col = col;
}

static void
put_cell(cell, attrp)
CELL *cell;
int *attrp;
{
	if (cell->width == 0) return;
	if (cell->attr != *attrp) {
#ifdef COLOR
		ansi_set_attr(cell->attr);
#else
		putstr(cell->attr ? "\033[7m" : "\033[0m");
#endif
		*attrp = cell->attr;
	}
	if (cell->s[0]) putstr(cell->s);
	else putchar(' ');
}

#ifdef COLOR
static int
ansi_fg_code(col)
int col;
{
	switch (col & 0xff) {
	case RED:      return 31;
	case GREEN:    return 32;
	case YELLOW:   return 33;
	case BLUE:     return 34;
	case MAGENTA:  return 35;
	case CYAN:     return 36;
	case RWHITE:   return 97;
	case RRED:     return 91;
	case RGREEN:   return 92;
	case RYELLOW:  return 93;
	case RBLUE:    return 94;
	case RMAGENTA: return 95;
	case RCYAN:    return 96;
	case WHITE:
	default:
		return 37;
	}
}

static void
ansi_reset_for_game()
{
	if (do_color) {
		/*
		 * Terminal.app may have a black default foreground color when the
		 * user has a light-background profile.  After forcing a black
		 * background, also force the normal foreground to white; otherwise
		 * message/status text with no Rogue color attribute becomes black on
		 * black and appears to disappear.
		 */
		putstr(ANSI_GAME_NORMAL);
	} else {
		putstr("\033[0m");
	}
}

static void
ansi_set_attr(attr)
int attr;
{
	char seq[64];
	int fg;
	int rev;

	fg = ansi_fg_code((attr & COLOR_ATTR_MASK) >> 8);
	rev = (attr & STANDOUT_ATTR) ? 1 : 0;
	if (do_color) {
		if (rev) {
			sprintf(seq, ANSI_GAME_ATTR_PREFIX ";%d;7m", fg);
		} else {
			sprintf(seq, ANSI_GAME_ATTR_PREFIX ";%dm", fg);
		}
	} else {
		if (rev) {
			strcpy(seq, "\033[0;7m");
		} else {
			strcpy(seq, "\033[0m");
		}
	}
	putstr(seq);
}
#endif

static void
render_screen()
{
	int r, c, attr = 0;
#ifdef COLOR
	/*
	 * The real terminal attributes may no longer match our in-memory
	 * attr variable.  This is especially true after changing the color
	 * option from the option screen: the terminal can still be in the
	 * forced black-background state while the next full repaint starts
	 * with attr == 0.  Reset before drawing, and reset before clearing the
	 * remainder of each line, so old black-background cells do not survive
	 * when color is turned off.
	 */
	ansi_reset_for_game();
#else
	putstr("\033[0m");
#endif
#ifdef _WIN32
	/* A full 80-cell row must not wrap/scroll an 80x24 VT viewport.
	 * This also works for the MSYS2 terminal pipe backend. */
	putstr("\033[?7l");
    if (screen_erase) {
        putstr("\033[?25l");
        putstr(CL);
        screen_erase = 0;
    }
#endif
	for (r = 0; r < DROWS; r++) {
		ansi_cursor(r, 0);
		for (c = 0; c < DCOLS; c++) {
			put_cell(&buffer[r][c], &attr);
#ifdef _WIN32
            if ((unsigned char)buffer[r][c].s[0] >= 0x80 &&
                c + buffer[r][c].width < DCOLS)
                ansi_cursor(r, c + buffer[r][c].width);
#endif
		}
#ifdef COLOR
		ansi_reset_for_game();
#else
		if (attr) putstr("\033[0m");
#endif
		attr = 0;
		/* All DCOLS cells have been painted. EL here would erase the
		 * last cell on a terminal with delayed wrap. */
	}
#ifdef _WIN32
	putstr("\033[?7h");
#endif
#ifdef COLOR
	ansi_reset_for_game();
#else
	putstr("\033[0m");
#endif
}

#endif /* CURSES */
