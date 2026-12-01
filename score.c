/*
 * score.c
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
#include <string.h>
#include <errno.h>
#include "rogue.h"

#define SCORE_MAGIC "RGS2\n"
#define SCORE_MAGIC_LEN 5

char *score_file = ROGUE_SCORE_FILE;

extern char login_name[];
extern char *m_names[];
extern short cur_level, max_level;
extern boolean score_only, show_skull, msg_cleared;

#ifdef _WIN32
static void windows_wait_for_score(void)
{
    move(DROWS - 1, 0);
    clrtoeol();
#ifdef JAPAN
    addstr("スペースキーを押すと終了します。");
#else
    addstr("Press SPACE to exit.");
#endif
    md_slurp(); /* old type-ahead should not dismiss the final score */
    refresh();
    wait_for_ack();
    md_windows_score_acknowledged();
}
#endif
extern char *byebye_string, *nick_name;
#ifdef COLOR
extern boolean do_color;
#endif

#ifndef ORIGINAL
#ifdef JAPAN
killed_by(monster, other)
object *monster;
short other;
{
	int i;
	char *p, *q;
	char buf[DESC_BUF_SIZE];
	char buf2[DESC_BUF_SIZE];
	struct rogue_time rt;
	static char xpos[] = {35,34,33,32,31,30,30,30,30,30,30,30,29,21};
	static char *str[] = {
		              "----------",
		             "/          \\",
		            "/            \\",
		           "/              \\",
		          "/                \\",
		         "/                  \\",
		         "|                  |",
		         "|                  |",
		         "|                  |",
		         "|                  |",
		         "|                  |",
		         "|                  |",
		        "*|     *  *  *      | *",
		"________)/\\\\_//(\\/(/\\)/\\//\\/|_)_______"
	};
	static char *os1[] = {
		"", "寒さにより", "飢えにより", "毒矢により", "逃亡により"
	};
	static char *os2[] = { "", "死す", "死す", "死す", "行方不明" };

	md_ignore_signals();

	if (other != QUIT) {
		rogue.gold = ((rogue.gold * 9) / 10);
	}

	if (other) {
		p = os1[other];
		q = os2[other];
	} else {
		p = m_names[monster->m_char - 'A'];
		q = "と戦いて死す";
	}
	(void) strcpy(buf, p);
	(void) strcpy(buf2, q);

	if (show_skull && other != QUIT) {
		md_gct(&rt);
		clear();
#ifdef COLOR
		color(GREEN);
#endif
		for (i = 0; i < 14; i++)
			mvaddstr(i+3, xpos[i], str[i]);
#ifdef COLOR
		color(YELLOW);
		mvaddch(15, 29, '*');
		mvaddch(15, 36, '*');
		mvaddch(15, 39, '*');
		mvaddch(15, 42, '*');
		mvaddch(15, 51, '*');
#endif
#ifdef COLOR
		color(YELLOW);
#endif
		center(6, "安らかに");
		center(7, "眠れ");
#ifdef COLOR
		standend();
#endif
		center( 9, nick_name);
		center(12, buf);
		center(13, buf2);
		strcpy(buf, "＄");
		lznum(buf+strlen(buf), rogue.gold, 0);
		center(10, buf);
		*buf = 0;
		znum(buf, rt.year + 1900, 0);
		center(14, buf);
		check_message();
		message("", 0);
	} else {
		(void) strcat(buf, buf2);
		(void) strcat(buf, "。  所持金は＄");
		lznum(buf, rogue.gold, 0);
		strcat(buf, "。");
		message(buf, 0);
	}
	message("", 0);
	put_scores(monster, other);
}
#else /*JAPAN*/
killed_by(monster, other)
object *monster;
short other;
{
	int i;
	char buf[DESC_BUF_SIZE];
	char buf2[DESC_BUF_SIZE];
	struct rogue_time rt;
	static char xpos[] = {35,34,33,32,31,30,30,30,30,30,30,29,21};
	static char *str[] = {
		              "----------",
		             "/          \\",
		            "/            \\",
		           "/              \\",
		          "/                \\",
		         "/                  \\",
		         "|                  |",
		         "|                  |",
		         "|                  |",
		         "|                  |",
		         "|                  |",
		        "*|     *  *  *      | *",
		"________)/\\\\_//(\\/(/\\)/\\//\\/|_)_______"
	};
	static char *os1[] = { "","Died of","Died of","Killed by a","Quit" };
	static char *os2[] = { "", "hypothermia", "starvation", "dart", "" };

	md_ignore_signals();

	if (other != QUIT) {
		rogue.gold = ((rogue.gold * 9) / 10);
	}

	if (other) {
		(void) strcpy(buf,  os1[other]);
		(void) strcpy(buf2, os2[other]);
	} else {
		(void) strcpy(buf, "Killed by a");
		if (is_vowel(m_names[monster->m_char - 'A'][0])) {
			(void) strcat(buf, "n");
		}
		(void) strcpy(buf2, m_names[monster->m_char - 'A']);
	}
	if (show_skull && other != QUIT) {
		md_gct(&rt);
		clear();
#ifdef COLOR
		color(GREEN);
#endif
		for (i = 0; i < 13; i++)
			mvaddstr(i+4, xpos[i], str[i]);
#ifdef COLOR
		color(YELLOW);
#endif
		center( 6, " REST ");
		center( 7, "  IN  ");
		center( 8, "PEACE ");
#ifdef COLOR
		standend();
#endif
		center(10, nick_name);
		center(12, buf);
		center(13, buf2);
		sprintf(buf, "%ld Au", rogue.gold);
		center(11, buf);
		sprintf(buf, "%d", rt.year + 1900);
		center(14, buf);
		check_message();
		message("", 0);
	} else {
		if (*buf2)
			(void) strcat(buf, " ");
		(void) strcat(buf, buf2);
		(void) strcat(buf, " with ");
		sprintf(buf+strlen(buf), "%ld gold", rogue.gold);
		message(buf, 0);
	}
	message("", 0);
	put_scores(monster, other);
}
#endif /*JAPAN*/
#else /*if ORIGINAL*/
killed_by(monster, other)
object *monster;
short other;
{
	char *p;
	char buf[DESC_BUF_SIZE];

	md_ignore_signals();

	if (other != QUIT) {
		rogue.gold = ((rogue.gold * 9) / 10);
	}

	if (other) {
		switch(other) {
		case HYPOTHERMIA:
			p = "died of hypothermia";
			break;
		case STARVATION:
			p = "died of starvation";
			break;
		case POISON_DART:
			p = "killed by a dart";
			break;
		case QUIT:
			p = "quit";
			break;
		}
		(void) strcpy(buf, p);
	} else {
		(void) strcpy(buf, "killed by ");
		if (is_vowel(m_names[monster->m_char - 'A'][0])) {
			(void) strcat(buf, "an ");
		} else {
			(void) strcat(buf, "a ");
		}
		(void) strcat(buf, m_names[monster->m_char - 'A']);
	}
	(void) strcat(buf, " with ");
	sprintf(buf+strlen(buf), "%ld gold", rogue.gold);
	if ((!other) && show_skull) {
		clear();
		mvaddstr( 4, 32,      "__---------__");
		mvaddstr( 5, 30,    "_~             ~_");
		mvaddstr( 6, 29,   "/                 \\");
		mvaddstr( 7, 28,  "~                   ~");
		mvaddstr( 8, 27, "/                     \\");
		mvaddstr( 9, 27, "|    XXXX     XXXX    |");
		mvaddstr(10, 27, "|    XXXX     XXXX    |");
		mvaddstr(11, 27, "|    XXX       XXX    |");
		mvaddstr(12, 28, "\\         @         /");
		mvaddstr(13, 29,  "--\\     @@@     /--");
		mvaddstr(14, 30,    "| |    @@@    | |");
		mvaddstr(15, 30,    "| |           | |");
		mvaddstr(16, 30,    "| vvVvvvvvvvVvv |");
		mvaddstr(17, 30,    "|  ^^^^^^^^^^^  |");
		mvaddstr(18, 31,    "\\_           _/");
		mvaddstr(19, 33,       "~---------~");
		center(21, nick_name);
		center(22, buf);
	} else {
		message(buf, 0);
	}
	message("", 0);
	put_scores(monster, other);
}
#endif /*if ORIGINAL*/

win()
{
#ifndef ORIGINAL
	register int i;
#define ________  0x00
#define _______O  0x01
#define ____O___  0x08
#define ____O_O_  0x0a
#define ____OO_O  0x0d
#define __O_____  0x20
#define __O_O___  0x28
#define __O_O__O  0x29
#define _OOO___O  0x71
#define _OOOO__O  0x79
#define _OOOO_O_  0x7a
#define O_______  0x80
#define O_____O_  0x82
#define O___O___  0x88
#define O___O__O  0x89
#define O___O_O_  0x8a
#define O___O_OO  0x8b
#define O__OOO__  0x9c
#define O__OOOO_  0x9e
#define O_O___O_  0xa2
#define OO______  0xc0
#define OO_____O  0xc1
#define OO___OO_  0xc6
#define OO__O___  0xc8
#define OOO_____  0xe0
	static char ban[7][8] = {
    {O___O___,________,____O___,O_______,____O___,_______O,OO__O___,__O_____},
    {O___O___,________,____OO_O,O_______,____O___,________,O___O___,__O_____},
    {O___O__O,OO__O___,O___O_O_,O__OOO__,_OOOO__O,OO______,O__OOO__,__O_____},
    {_OOOO_O_,__O_O___,O___O___,O_____O_,O___O_O_,__O_____,O___O___,__O_____},
    {____O_O_,__O_O___,O___O___,O__OOOO_,O___O_OO,OOO_____,O___O___,__O_____},
    {O___O_O_,__O_O__O,O___O___,O_O___O_,O___O_O_,________,O___O__O,________},
    {_OOO___O,OO___OO_,O___O___,O__OOOO_,_OOOO__O,OO_____O,OO___OO_,__O_____}
	};
#endif

	unwield(rogue.weapon);		/* disarm and relax */
	unwear(rogue.armor);
	un_put_on(rogue.left_ring);
	un_put_on(rogue.right_ring);

	clear();
#ifndef ORIGINAL
	for (i = 0; i < 7; i++)
		mvaddbanner(i+6, 10, ban[i]);
#ifdef COLOR
	color(YELLOW);
#endif
#ifdef JAPAN
center(15, "おめでとう！　君はようやく太陽の光のもとにたどりつき、");
center(16, "そして、運命の洞窟から生きて戻った勇者の一人となった。");
center(17, "君は故郷へ帰り、持ち帰った宝物を売って大金を手に入れ、");
center(18, "それからは平安に遊び暮らしたということである‥‥。　　");
#else
#define ma(y, x, s)	mvaddstr(y, x, s)
ma(15,  9, "   Congratulations,  you have made it to the light of day!");
ma(16,  9, "You have joined the elite ranks of those who have escaped the");
ma(17,  9, "Dungeons of Doom  alive.  You journey home  and sell all your");
ma(18,  9, "loot at a great profit and are admitted to the Fighters' Guild.");
#undef ma
#endif
#ifdef COLOR
	standend();
#endif
#else
	mvaddstr(10, 11, "@   @  @@@   @   @      @  @  @   @@@   @   @   @");
	mvaddstr(11, 11, " @ @  @   @  @   @      @  @  @  @   @  @@  @   @");
	mvaddstr(12, 11, "  @   @   @  @   @      @  @  @  @   @  @ @ @   @");
	mvaddstr(13, 11, "  @   @   @  @   @      @  @  @  @   @  @  @@");
	mvaddstr(14, 11, "  @    @@@    @@@        @@ @@    @@@   @   @   @");
	mvaddstr(17, 11, "Congratulations,  you have  been admitted  to  the");
	mvaddstr(18, 11, "Fighters' Guild.   You return home,  sell all your");
	mvaddstr(19, 11, "treasures at great profit and retire into comfort.");
#endif
	message("", 0);
	message("", 0);
	id_all();
	sell_pack();
	put_scores((object *) 0, WIN);
}

#ifndef ORIGINAL
mvaddbanner(row, col, ban)
short row, col;
register char *ban;
{
	register int i;
#ifdef COLOR
	/*
	 * The original non-color path draws the victory banner with '@'.
	 * A colored space is effectively invisible on the macOS black-background
	 * ANSI terminal, so use the same visible glyph and attach the green
	 * color attribute to it.
	 */
	int rev = '@' | (RGREEN << 8);
#endif

	move(row, col);
	for (i = 0; i < 59; i++) {
		if (ban[i >> 3] & (0x80 >> (i & 7)))
#ifdef COLOR
			addch(rev);
#else
			addch('@');
#endif
		else
			addch(' ');
	}
}
#endif

quit(from_intrpt)
boolean from_intrpt;
{
	char buf[128];
	short i, orow, ocol;
	boolean mc;

	md_ignore_signals();

	if (from_intrpt) {

		orow = rogue.row;
		ocol = rogue.col;
		mc = msg_cleared;

		for (i = 0; i < DCOLS; i++) {
			buf[i] = mvinch(0, i);
		}
	}
	check_message();
#ifdef JAPAN
	message("ゲームを終了してよいのですか？", 1);
#else
	message("Really quit?", 1);
#endif
	if (rgetchar() != 'y') {
		md_heed_signals();
		check_message();
		if (from_intrpt) {
			for (i = 0; i < DCOLS; i++) {
				mvaddch(0, i, buf[i]);
			}
			msg_cleared = mc;
			move(orow, ocol);
			refresh();
		}
		return;
	}
	if (from_intrpt) {
		clean_up(byebye_string);
	}
	check_message();
	killed_by((object *) 0, QUIT);
}


static void
copy_score_record(dst, src)
char *dst;
const char *src;
{
    size_t pos;
    rogue_utf8_safe_copy(dst, SCORE_RECORD_LENGTH, src);
    pos = strlen(dst);
    memset(dst + pos, ' ', SCORE_RECORD_LENGTH - 1 - pos);
    dst[SCORE_RECORD_LENGTH - 1] = 0;
    dst[SCORE_RECORD_LENGTH] = 0;
}

/* Both rule sets use the same disk format. Do not open an existing
 * score file for truncation, and do not treat access errors as absence. */
static int read_scores(const char *file, char scores[][SCORE_RECORD_LENGTH + 2],
                       char names[][SCORE_NAME_LENGTH])
{
    FILE *fp;
    char magic[SCORE_MAGIC_LEN];
    char path[ROGUE_PATH_SIZE];
    int i, len, j, digits, ok = 1;
    size_t n;
    memset(scores, 0, 10 * sizeof(*scores));
    memset(names, 0, 10 * sizeof(*names));
    if (md_expand_path(file, path, sizeof(path)) != 0) return -1;
    fp = md_fopen(path, "rb");
    if (!fp) return errno == ENOENT ? 0 : -1;
    n = fread(magic, 1, sizeof(magic), fp);
    if (ferror(fp)) ok = 0;
    len = OLD_SCORE_RECORD_LENGTH;
    if (n == sizeof(magic) && !memcmp(magic, SCORE_MAGIC, sizeof(magic)))
        len = SCORE_RECORD_LENGTH;
    else if (fseek(fp, 0, SEEK_SET) != 0) ok = 0;
    (void)xxx(1);
    for (i = 0; ok && i < 10; ++i) {
        n = fread(scores[i], 1, len, fp);
        if (!n && feof(fp) && !ferror(fp)) break;
        if (n != (size_t)len || fread(names[i], 1, SCORE_NAME_LENGTH, fp) != SCORE_NAME_LENGTH) {
            ok = 0; break;
        }
        xxxx(scores[i], len);
        xxxx(names[i], SCORE_NAME_LENGTH);
        scores[i][len] = 0;
        names[i][SCORE_NAME_LENGTH-1] = 0;
        if (!strchr(scores[i]+15, ':')) { ok = 0; break; }
        /* The gold field occupies columns 6 through 12 (space + 6 digits). */
        j = 5;
        while (j < 12 && scores[i][j] == ' ') ++j;
        digits = 0;
        while (j < 12 && scores[i][j] >= '0' && scores[i][j] <= '9') { ++j; ++digits; }
        if (!digits || digits > 6 || j != 12 || scores[i][12] != ' ') { ok = 0; break; }
    }
    if (ok && (fgetc(fp) != EOF || ferror(fp))) ok = 0;
    if (fclose(fp) != 0) ok = 0;
    return ok ? i : -1;
}

static int write_scores(const char *file, char scores[][SCORE_RECORD_LENGTH + 2],
                        char names[][SCORE_NAME_LENGTH], int count)
{
    FILE *fp;
    char path[ROGUE_PATH_SIZE], temp[ROGUE_PATH_SIZE];
    char record[SCORE_RECORD_LENGTH + 2], name[SCORE_NAME_LENGTH];
    int i, ok;
    if (md_expand_path(file, path, sizeof(path)) != 0) return -1;
    fp = md_temp_file(path, temp, sizeof(temp));
    if (!fp) return -1;
    ok = fwrite(SCORE_MAGIC, 1, SCORE_MAGIC_LEN, fp) == SCORE_MAGIC_LEN;
    (void)xxx(1);
    for (i = 0; ok && i < count; ++i) {
        copy_score_record(record, scores[i]);
        memset(name, 0, sizeof(name));
        rogue_utf8_safe_copy(name, sizeof(name), names[i]);
        xxxx(record, SCORE_RECORD_LENGTH);
        xxxx(name, SCORE_NAME_LENGTH);
        ok = fwrite(record, 1, SCORE_RECORD_LENGTH, fp) == SCORE_RECORD_LENGTH &&
             fwrite(name, 1, SCORE_NAME_LENGTH, fp) == SCORE_NAME_LENGTH;
    }
    if (fclose(fp) != 0) ok = 0;
    if (ok && md_replace_file(temp, path) == 0) return 0;
    md_df(temp);
    return -1;
}

#ifndef ORIGINAL
put_scores(monster, other)
object *monster;
short other;
{
	short i, ne, rank;
#ifndef TOPSCO
	short found_pos;
#endif
	char scores[10][SCORE_RECORD_LENGTH + 2], n_names[10][SCORE_NAME_LENGTH];
	char *p, buf[DESC_BUF_SIZE], *file = score_file;
    ne = read_scores(file, scores, n_names);
    if (ne < 0) sf_error();

#ifndef TOPSCO
    found_pos = -1;
    for (i = 0; i < ne && !score_only; i++) {
        if (name_cmp(scores[i]+15, login_name)) continue;
        if (rogue.gold <= lget_number(scores[i]+5+strspn(scores[i]+5, " "))) score_only = 1;
        else found_pos = i;
    }
    if (!score_only && found_pos != -1) {
        for (i = 0; i < ne; ) {
            if (!name_cmp(scores[i]+15, login_name)) {
                int j;
                --ne;
                for (j = i; j < ne; ++j) {
                    strcpy(scores[j], scores[j+1]);
                    strcpy(n_names[j], n_names[j+1]);
                }
            } else ++i;
        }
    }
#endif
	rank = 10;
	if (!score_only) {
		for (i = 0; i < ne; i++) {
			for (p = scores[i] + 5; *p == ' '; p++)
				/* void */;
			if (rogue.gold <= lget_number(p))
				continue;
			rank = i;
			break;
		}
		if (ne == 0)
			rank = 0;
		else if (ne < 10 && rank == 10)
			rank = ne;
		if (rank < 10) {
			insert_score(scores, n_names, nick_name,
					rank, ne, monster, other);
			if (ne < 10)
				ne++;
		}
	}

	md_ignore_signals();
	clear();
#ifdef COLOR
	color(YELLOW);
#endif
#ifdef JAPAN
#ifdef TOPSCO
	mvaddstr(3, 20, "最 高 得 点");
#else
	mvaddstr(3, 20, "最 高 得 点 者");
#endif
#else
#ifdef TOPSCO
	mvaddstr(3, 25, "Top  Ten  Scores");
#else
	mvaddstr(3, 25, "Top  Ten  Rogueists");
#endif
#endif
#ifdef COLOR
	color(GREEN);
#endif
#ifdef JAPAN
	mvaddstr(6, 0, "順位   得点    名前");
#else
	mvaddstr(6, 0, "Rank   Score   Name");
#endif
#ifdef COLOR
	standend();
#endif
	for (i = 0; i < ne; i++) {
		scores[i][1] = (i == 9)? '1': ' ';
		scores[i][2] = (i == 9)? '0': '1' + i;
		nickize(buf, scores[i], n_names[i]);
		if (i == rank) {
#ifdef COLOR
			if (do_color)
				color(RCYAN);
			else
				standout();
#else
			standout();
#endif
			mvaddstr(i+8, 0, buf);
			standend();
		} else
			mvaddstr(i+8, 0, buf);
	}
	refresh();
    if (rank < 10 && write_scores(file, scores, n_names, ne) != 0) {
#ifdef JAPAN
        message("得点ファイルを更新できません。", 0);
#else
        message("Cannot update score file", 0);
#endif
        sf_error();
    }
#ifdef _WIN32
    windows_wait_for_score();
#else
	message("", 0);
#endif
	clean_up("");
}
#else /* if ORIGINAL */
put_scores(monster, other)
object *monster;
short other;
{
	short i, rank = 10, x, ne, found_player = -1;
    char scores[10][SCORE_RECORD_LENGTH + 2];
    char n_names[10][SCORE_NAME_LENGTH];
    char buf[DESC_BUF_SIZE];
    long s;

    ne = read_scores(score_file, scores, n_names);
    if (ne < 0) sf_error();
    for (i = 0; i < ne && !score_only; ++i) {
        if (name_cmp(scores[i]+15, login_name)) continue;
        if (rogue.gold < lget_number(scores[i]+5+strspn(scores[i]+5, " "))) score_only = 1;
        else found_player = i;
    }
    if (!score_only && found_player != -1) {
        for (i = 0; i < ne; ) {
            if (!name_cmp(scores[i]+15, login_name)) {
                int j;
                --ne;
                for (j = i; j < ne; ++j) {
                    strcpy(scores[j], scores[j+1]);
                    strcpy(n_names[j], n_names[j+1]);
                }
            } else ++i;
        }
    }
	if (!score_only) {
		for (i = 0; i < ne; i++) {
			x = 5;
			while (scores[i][x] == ' ') {
				x++;
			}
			s = lget_number(scores[i] + x);

			if (rogue.gold >= s) {
				rank = i;
				break;
			}
		}
		if (ne == 0) {
			rank = 0;
		} else if ((ne < 10) && (rank == 10)) {
			rank = ne;
		}
		if (rank < 10) {
			insert_score(scores, n_names, nick_name, rank,
				ne, monster, other);
			if (ne < 10) {
				ne++;
			}
		}
	}

	clear();
	mvaddstr(3, 30, "Top  Ten  Rogueists");
	mvaddstr(8, 0, "Rank   Score   Name");

	md_ignore_signals();

	for (i = 0; i < ne; i++) {
		if (i == rank) {
			standout();
		}
		/*
		 * Score records are now built with the same " %2d ..."
		 * prefix as the non-ORIGINAL path.  Re-number columns 1
		 * and 2, not the old ORIGINAL columns 0 and 1, otherwise
		 * a newly inserted first entry is shown as rank "11".
		 */
		scores[i][1] = (i == 9) ? '1' : ' ';
		scores[i][2] = (i == 9) ? '0' : '1' + i;
		nickize(buf, scores[i], n_names[i]);
		mvaddstr(i+10, 0, buf);
		if (i == rank) {
			standend();
		}
	}
	refresh();

    if (rank < 10 && write_scores(score_file, scores, n_names, ne) != 0) {
        message("Cannot update score file", 0);
        sf_error();
    }
#ifdef _WIN32
    windows_wait_for_score();
#else
	message("", 0);
#endif
	clean_up("");
}
#endif /* if ORIGINAL */

#ifdef JAPAN
insert_score(scores, n_names, n_name, rank, n, monster, other)
char scores[][SCORE_RECORD_LENGTH + 2];
char n_names[][SCORE_NAME_LENGTH];
char *n_name;
short rank, n;
object *monster;
{
	short i;
	char *p;
	char buf[DESC_BUF_SIZE];

	if (n > 0) {
		for (i = n; i > rank; i--) {
			if ((i < 10) && (i > 0)) {
				(void) strcpy(scores[i], scores[i-1]);
				(void) strcpy(n_names[i], n_names[i-1]);
			}
		}
	}
	sprintf(buf, " %2d   %6ld   %s: ", rank+1, rogue.gold, login_name);

	if (other != WIN) {
		if (has_amulet())
			(void) strcat(buf, "魔除けを手に、");
		strcat(buf, "地下");
#ifndef ORIGINAL
		znum(buf, cur_level, 0);
#else
		znum(buf, max_level, 0);
#endif
		strcat(buf, "階にて");
	}
	if (other) {
		switch(other) {
		case HYPOTHERMIA:
			p = "寒さにより死す";
			break;
		case STARVATION:
			p = "飢えにより死す";
			break;
		case POISON_DART:
			p = "毒矢により死す";
			break;
		case QUIT:
			p = "逃亡す";
			break;
		case WIN:
			p = "運命の洞窟より生きて帰りたる勇者";
			break;
		}
		(void) strcat(buf, p);
	} else {
		(void) strcat(buf, m_names[monster->m_char - 'A']);
		(void) strcat(buf, "と戦いて死す");
	}
	strcat(buf, "。");
	copy_score_record(scores[rank], buf);
	rogue_utf8_safe_copy(n_names[rank], SCORE_NAME_LENGTH, n_name);
}

#else /*JAPAN*/

insert_score(scores, n_names, n_name, rank, n, monster, other)
char scores[][SCORE_RECORD_LENGTH + 2];
char n_names[][SCORE_NAME_LENGTH];
char *n_name;
short rank, n;
object *monster;
{
	short i;
	char *p;
	char buf[DESC_BUF_SIZE];

	if (n > 0) {
		for (i = n; i > rank; i--) {
			if ((i < 10) && (i > 0)) {
				(void) strcpy(scores[i], scores[i-1]);
				(void) strcpy(n_names[i], n_names[i-1]);
			}
		}
	}
	sprintf(buf, " %2d   %6ld   %s: ", rank+1, rogue.gold, login_name);

	if (other) {
		switch(other) {
		case HYPOTHERMIA:
			p = "died of hypothermia";
			break;
		case STARVATION:
			p = "died of starvation";
			break;
		case POISON_DART:
			p = "killed by a dart";
			break;
		case QUIT:
			p = "quit";
			break;
		case WIN:
			p = "a total winner";
			break;
		}
		(void) strcat(buf, p);
	} else {
		(void) strcat(buf, "killed by ");
		if (is_vowel(m_names[monster->m_char - 'A'][0])) {
			p = "an ";
		} else {
			p = "a ";
		}
		(void) strcat(buf, p);
		(void) strcat(buf, m_names[monster->m_char - 'A']);
	}
#ifndef ORIGINAL
	sprintf(buf+strlen(buf), " on level %d ", cur_level);
#else
	sprintf(buf+strlen(buf), " on level %d ", max_level);
#endif
	if ((other != WIN) && has_amulet()) {
		(void) strcat(buf, "with Amulet");
	}
	copy_score_record(scores[rank], buf);
	rogue_utf8_safe_copy(n_names[rank], SCORE_NAME_LENGTH, n_name);
}
#endif /*JAPAN*/

is_vowel(ch)
short ch;
{
	return( (ch == 'a') ||
		(ch == 'e') ||
		(ch == 'i') ||
		(ch == 'o') ||
		(ch == 'u') );
}

sell_pack()
{
	object *obj;
	short row = 2, val;
	char buf[DESC_BUF_SIZE];

	obj = rogue.pack.next_object;

	clear();
#ifdef JAPAN
	mvaddstr(1, 0, " 価格      持ちもの");
#else
	mvaddstr(1, 0, "Value      Item");
#endif

	while (obj) {
		if (obj->what_is != FOOD) {
			obj->identified = 1;
			val = get_value(obj);
			rogue.gold += val;

			if (row < DROWS) {
				sprintf(buf, "%5d      ", val);
				get_desc(obj, buf+11, 1);
				mvaddstr(row++, 0, buf);
			}
		}
		obj = obj->next_object;
	}
	refresh();
	if (rogue.gold > MAX_GOLD) {
		rogue.gold = MAX_GOLD;
	}
	message("", 0);
}

get_value(obj)
object *obj;
{
	short wc;
	int val;

	wc = obj->which_kind;

	switch(obj->what_is) {
	case WEAPON:
		val = id_weapons[wc].value;
		if ((wc == ARROW) || (wc == DAGGER) || (wc == SHURIKEN) ||
			(wc == DART)) {
			val *= obj->quantity;
		}
		val += (obj->d_enchant * 85) + (obj->hit_enchant * 85);
		break;
	case ARMOR:
		val = id_armors[wc].value + (obj->d_enchant * 75);
		if (obj->is_protected) {
			val += 200;
		}
		break;
	case WAND:
		val = id_wands[wc].value * (obj->class + 1);
		break;
	case SCROL:
		val = id_scrolls[wc].value * obj->quantity;
		break;
	case POTION:
		val = id_potions[wc].value * obj->quantity;
		break;
	case AMULET:
		val = 5000;
		break;
	case RING:
		val = id_rings[wc].value * (obj->class + 1);
		break;
	}
	if (val <= 0) {
		val = 10;
	}
	return(val);
}

id_all()
{
	short i;

	for (i = 0; i < SCROLS; i++) {
		id_scrolls[i].id_status = IDENTIFIED;
	}
	for (i = 0; i < WEAPONS; i++) {
		id_weapons[i].id_status = IDENTIFIED;
	}
	for (i = 0; i < ARMORS; i++) {
		id_armors[i].id_status = IDENTIFIED;
	}
	for (i = 0; i < WANDS; i++) {
		id_wands[i].id_status = IDENTIFIED;
	}
	for (i = 0; i < POTIONS; i++) {
		id_potions[i].id_status = IDENTIFIED;
	}
}

#if !defined(TOPSCO) || defined(ORIGINAL)
name_cmp(s1, s2)
char *s1, *s2;
{
    const char *end = strchr(s1, ':');
    size_t n;
    if (!end) return 1;
    n = (size_t)(end - s1);
    return n != strlen(s2) || memcmp(s1, s2, n);
}
#endif

xxxx(buf, n)
char *buf;
short n;
{
	short i;
#ifndef ORIGINAL
	char c;		/* char is already defined to be unsigned */
#else
	unsigned char c;
#endif

	for (i = 0; i < n; i++) {

		/* It does not matter if accuracy is lost during this assignment */
#ifndef ORIGINAL
		c = (char) xxx(0);
#else
		c = (unsigned char) xxx(0);
#endif

		buf[i] ^= c;
	}
}

long
xxx(st)
boolean st;
{
	static long f, s;
	long r;

	if (st) {
		f = 37;
		s = 7;
		return(0L);
	}
	r = ((f * s) + 9337) % 8887;
	f = s;
	s = r;
	return(r);
}

nickize(buf, score, n_name)
char *buf, *score, *n_name;
{
	short i = 15;
	int j;

	buf[0] = 0;
	if (!n_name[0]) {
		rogue_utf8_append(buf, DESC_BUF_SIZE, score);
		return;
	}

	for (j = 0; j < 15 && score[j]; j++) {
		buf[j] = score[j];
	}
	buf[j] = 0;

	while (score[i] && score[i] != ':' && i < SCORE_RECORD_LENGTH - 1) {
		i++;
	}

	rogue_utf8_append(buf, DESC_BUF_SIZE, n_name);
	rogue_utf8_append(buf, DESC_BUF_SIZE, score + i);
}

center(row, buf)
short row;
char *buf;
{
	short margin;

	margin = ((DCOLS - rogue_utf8_width(buf)) / 2);
	mvaddstr(row, margin, buf);
}

sf_error()
{
	message("", 1);
#ifdef JAPAN
	clean_up("得点ファイルが正しくありません。");
#else
	clean_up("Sorry, score file is out of order");
#endif
}
