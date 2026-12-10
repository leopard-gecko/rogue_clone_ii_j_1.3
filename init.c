/*
 * init.c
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

#ifdef JAPAN
char *MORE = "［続く］";
#endif
char login_name[MAX_TITLE_LENGTH];
char *nick_name = "";
static char default_nick_name[MAX_TITLE_LENGTH];
char *rest_file = 0;
boolean cant_int = 0, did_int = 0, score_only = 0, init_curses = 0;
boolean save_is_interactive = 1;
boolean show_skull = 1;
#ifndef ORIGINAL
boolean pass_go = 1, do_restore = 0;
char org_dir[ROGUE_PATH_SIZE], *game_dir = "";
#endif
#ifdef COLOR
char *color_str = "cbmyg";
boolean do_color = 1;
short c_buf[5];
short c_attr[256];
#endif
char *error_file = ROGUE_ESAVE_FILE;
#ifdef JAPAN
char *byebye_string = "それでは、またね。";
#else
char *byebye_string = "Okay, bye bye!";
#endif

extern char *fruit;
extern char *save_file;
extern short party_room, party_counter;
extern boolean jump;

init(argc, argv)
int argc;
char *argv[];
{
	char *pn;
	int seed;

#ifndef ORIGINAL
	if (!md_getcwd(org_dir, sizeof(org_dir))) {
		org_dir[0] = 0;
#ifdef JAPAN
		clean_up("作業ディレクトリを取得できません。");
#else
		clean_up("Cannot get working directory");
#endif
	}
#endif
	do_args(argc, argv);
	do_opts();

	pn = md_gln();
	if ((!pn) || (strlen(pn) >= MAX_TITLE_LENGTH)) {
#ifdef JAPAN
		clean_up("おたく、いったい誰なの？");
#else
		clean_up("Hey!  Who are you?");
#endif
	}
	(void) strcpy(login_name, pn);
	if (!nick_name[0]) {
		/* Keep the login name intact for save/score identity. Only the
		 * default display nickname is subject to the nickname limit. */
		int i = 0, width = 0, len, w;
		while (login_name[i]) {
			len = rogue_utf8_seq_len(login_name + i);
			w = rogue_utf8_char_width(login_name + i, len);
			if (width + w > PLAYER_NAME_MAX_WIDTH) break;
			width += w;
			i += len;
		}
		memcpy(default_nick_name, login_name, i);
		default_nick_name[i] = 0;
		nick_name = default_nick_name;
	}

#ifdef ORIGINAL
	if (!score_only && !rest_file) {
#ifdef JAPAN
		putstr("やあ、");
		putstr(nick_name);
		putstr("。 少しだけ待っててくれるかい ...");
#else
		putstr("Hello ");
		putstr(nick_name);
		putstr(", just a moment while I dig the dungeon...");
#endif
		fflush(stdout);
	}
#endif

#ifdef _WIN32
    md_windows_prepare_screen();
#endif
	if ((LINES < DROWS) || (COLS < DCOLS)
#ifdef _WIN32
	    || !md_screen_fits()
#endif
	   ) {
#ifdef JAPAN
		clean_up("ごめん！ 画面の大きさは最低２４×８０なんだ。");
#else
		clean_up("Must be played on 24 x 80 screen");
#endif
	}

	initscr();
	start_window();
	init_curses = 1;
	md_heed_signals();

	if (score_only) {
		put_scores((object *) 0, 0);
	}
	seed = md_gseed();
	(void) srrandom(seed);
#ifndef ORIGINAL
	if (do_restore && save_file && *save_file)
		rest_file = save_file;
#endif
	if (rest_file) {
		restore(rest_file);
		return(1);
	}
	mix_colors();
	get_wand_and_ring_materials();
	make_scroll_titles();

	level_objects.next_object = 0;
	level_monsters.next_monster = 0;
	player_init();
	party_counter = get_rand(1, PARTY_TIME);
	ring_stats(0);
	return(0);
}

player_init()
{
	object *obj;

	rogue.pack.next_object = 0;

	obj = alloc_object();
	get_food(obj, 1);
	(void) add_to_pack(obj, &rogue.pack, 1);

	obj = alloc_object();		/* initial armor */
	obj->what_is = ARMOR;
	obj->which_kind = RINGMAIL;
	obj->class = RINGMAIL+2;
	obj->is_protected = 0;
	obj->d_enchant = 1;
	(void) add_to_pack(obj, &rogue.pack, 1);
	do_wear(obj);

	obj = alloc_object();		/* initial weapons */
	obj->what_is = WEAPON;
	obj->which_kind = MACE;
	obj->damage = "2d3";
	obj->hit_enchant = obj->d_enchant = 1;
	obj->identified = 1;
	(void) add_to_pack(obj, &rogue.pack, 1);
	do_wield(obj);

	obj = alloc_object();
	obj->what_is = WEAPON;
	obj->which_kind = BOW;
	obj->damage = "1d2";
	obj->hit_enchant = 1;
	obj->d_enchant = 0;
	obj->identified = 1;
	(void) add_to_pack(obj, &rogue.pack, 1);

	obj = alloc_object();
	obj->what_is = WEAPON;
	obj->which_kind = ARROW;
	obj->quantity = get_rand(25, 35);
	obj->damage = "1d2";
	obj->hit_enchant = 0;
	obj->d_enchant = 0;
	obj->identified = 1;
	(void) add_to_pack(obj, &rogue.pack, 1);
}

clean_up(estr)
char *estr;
{
	if (save_is_interactive) {
		if (init_curses) {
			move(DROWS-1, 0);
#ifndef ORIGINAL
			clrtoeol();
#endif
			refresh();
			stop_window();
		}
		putstr("\r\n");
		putstr(estr);
		putstr("\r\n");
	}
	md_exit(0);
}

start_window()
{
	crmode();
	noecho();
	nonl();
	md_control_keyboard(0);
#ifdef _WIN32
    md_windows_enter_screen();
#endif
}

stop_window()
{
	endwin();
	md_control_keyboard(1);
}

byebye()
{
	md_ignore_signals();
	quit(1);
	md_heed_signals();
}

onintr()
{
	md_ignore_signals();
	if (cant_int) {
		did_int = 1;
	} else {
		check_message();
#ifdef JAPAN
		message("割り込みがあった。", 1);
#else
		message("Interrupt", 1);
#endif
	}
	md_heed_signals();
}


error_save()
{
	save_is_interactive = 0;
	save_into_file(error_file);
	clean_up("");
}

do_args(argc, argv)
int argc;
char *argv[];
{
	short i, j;

	for (i = 1; i < argc; i++) {
		if (argv[i][0] == '-') {
			for (j = 1; argv[i][j]; j++) {
				switch(argv[i][j]) {
				case 's':
					score_only = 1;
					break;
#ifndef ORIGINAL
				case 'r':
					do_restore = 1;
					break;
#endif
				}
			}
		} else {
			rest_file = argv[i];
		}
	}
}

opt envopt[] = {
	{ "jump",	&jump,		NULL,		0, 0 },
#ifndef ORIGINAL
	{ "passgo",	&pass_go,	NULL,		0, 0 },
	{ "tombstone",	&show_skull,	NULL,		0, 0 },
#else
	{ "skull",	&show_skull,	NULL,		0, 0 },
#endif
#ifdef COLOR
	{ "color",	&do_color,	NULL,		0, 0 },
#endif
#ifdef JAPAN
	{ "fruit",	NULL,		&fruit,		0, 0 },
#else
	{ "fruit",	NULL,		&fruit,		1, 0 },
#endif
	{ "file",	NULL,		&save_file,	0, 0 },
	{ "name",	NULL,		&nick_name,	0, 1 },
#ifndef ORIGINAL
	{ "directory",	NULL,		&game_dir,	0, 0 },
#endif
#ifdef COLOR
	{ "map",	NULL,		&color_str,	0, 0 },
#endif
	{ NULL,		NULL,		NULL,		0, 0 }
};

#ifdef JAPAN
char *optdesc[] = {
	"移動中の表示を行わない",
#ifndef ORIGINAL
	"通路の角で止まらずに進む",
	"ゲーム終了時に墓標を表示する",
#else
	"ゲーム終了時に骸骨を表示する",
#endif
#ifdef COLOR
	"キャラクターをカラーで表示する",
#endif
	"好きな果物",
	"セーブファイル名",
	"ニックネーム",
#ifndef ORIGINAL
	"ゲームディレクトリー名",
#endif
#ifdef COLOR
	"キャラクターの表示色マッピング",
#endif
	NULL
};
#else /*JAPAN*/
char *optdesc[] = {
	"Show position only at end of run",
#ifndef ORIGINAL
	"Follow turnings in passageways",
	"Print out tombstone and score when killed",
#else
	"Print out skull and score when killed",
#endif
#ifdef COLOR
	"Show characters in map with color",
#endif
	"Your favorite fruit",
	"Save filename",
	"Your nickname",
#ifndef ORIGINAL
	"Game directory name",
#endif
#ifdef COLOR
	"Color mapping for characters",
#endif
	NULL
};
#endif /*JAPAN*/


do_opts()
{
	register char *ep, *p;
	char envname[10];
	char *envbuf;
	size_t total = 1;

	strcpy(envname, "ROGUEOPT?");
	for (p = "S123456789"; *p; p++) {
		envname[8] = *p;
		if ((ep = md_getenv(envname)) != NULL) total += strlen(ep) + 1;
	}
	envbuf = malloc(total);
	if (!envbuf) { clean_up("Out of memory"); return; }
	envbuf[0] = 0;
	for (p = "S123456789"; *p; p++) {
		envname[8] = *p;
		if (ep = md_getenv(envname)) {
			strcat(envbuf, ",");
			strcat(envbuf, ep);
		}
	}
	set_opts(envbuf);
	free(envbuf);
}

set_opts(env)
char *env;
{
	short not;
#ifdef COLOR
	short i, j;
#endif
	register char *ep, *p;
	opt *op;
	char optname[20];
#ifndef ORIGINAL
    char *previous_dir = game_dir;
#endif

	if (*env != 0) {
	ep = env;
	for (;;) {
		while (*ep == ' ' || *ep == ',')
			ep++;

		if (*ep == 0)
			break;

		not = 0;
		if (!strncmp("no", ep, 2) || !strncmp("NO", ep, 2)) {
			not = 1;
			ep += 2;
		}
		p = optname;
		while (*ep && *ep != ',' && *ep != '=' && *ep != ':') {
			if (p < optname + sizeof(optname) - 1)
				*p++ = (*ep >= 'A' && *ep <= 'Z') ? *ep - 'A' + 'a' : *ep;
			ep++;
		}
		*p = 0;
		for (op = envopt; op->name; op++) {
			if (strncmp(op->name, optname, strlen(optname)))
				continue;
			if (op->bp)
				*(op->bp) = !not;
			if (op->cp && (*ep == '=' || *ep == ':'))
				env_get_value(op->cp, ep+1, op->ab, op->nc,
					option_value_capacity(op), option_value_width(op));
		}

		while (*ep && *ep != ',')
			ep++;
	}
	}


#ifdef COLOR
	for (i = 0; i < 5; i++)
		c_buf[i] = 0;
	for (i = 0; i < 256; i++)
		c_attr[i] = 0;

	if (color_str && *color_str) {
		for (i = 0; i < 5 && color_str[i]; i++) {
			j = r_index("wrgybmc?WRGYBMC", color_str[i], 0);
			if (j >= 0)
				c_buf[i] = j;
		}
		for (p = "-|#+"; *p; p++)
			c_attr[(unsigned char)*p] = c_buf[0] << 8;
		c_attr['.'] = c_buf[1] << 8;
		for (p = "ABCDEFGHIJKLMNOPQRSTUVWXYZ"; *p; p++)
			c_attr[(unsigned char)*p] = c_buf[2] << 8;
		for (p = "%!?/=)]^*:,"; *p; p++)
			c_attr[(unsigned char)*p] = c_buf[3] << 8;
		c_attr[rogue.fchar] = c_buf[4] << 8;
	}
#endif

#ifndef ORIGINAL
	if (game_dir && strcmp(game_dir, previous_dir)) {
        char target[ROGUE_PATH_SIZE], previous_cwd[ROGUE_PATH_SIZE];
        char resolved[ROGUE_PATH_SIZE], *absolute_dir = NULL;
        int ok = md_getcwd(previous_cwd, sizeof(previous_cwd)) != NULL;
        if (ok) ok = md_expand_path(*game_dir ? game_dir : org_dir,
                                   target, sizeof(target)) == 0;
        if (ok && md_chdir(target) == 0) {
            if (*game_dir) {
                if (md_getcwd(resolved, sizeof(resolved))) {
                    absolute_dir = malloc(strlen(resolved) + 1);
                    if (absolute_dir) strcpy(absolute_dir, resolved);
                }
                if (absolute_dir) game_dir = absolute_dir;
                else { md_chdir(previous_cwd); ok = 0; }
            }
        } else ok = 0;
        if (!ok) {
            game_dir = previous_dir;
#ifdef JAPAN
            if (!init_curses) clean_up("指定したゲームディレクトリに移動できません。");
#else
            if (!init_curses) clean_up("Cannot enter the specified game directory");
#endif
            sound_bell();
        }
    }
#endif

#ifdef COLOR
	if (init_curses)
		repaint_screen();
#endif
}


/* Only the two filesystem options need a larger input buffer. */
int
option_value_capacity(opt *op)
{
	return (!strcmp(op->name, "file") || !strcmp(op->name, "directory"))
		? ROGUE_PATH_SIZE : MAX_TITLE_LENGTH;
}

/* Only the nickname has the historical screen-width limit. */
int
option_value_width(opt *op)
{
	return op->cp == &nick_name ? PLAYER_NAME_MAX_WIDTH : 0;
}

env_get_value(s, e, add_blank, no_colon, capacity, max_width)
char **s, *e;
boolean add_blank, no_colon;
int capacity, max_width;
{
	int i = 0, out = 0, width = 0;
	size_t remaining = strcspn(e, ",");
	char *t;

	t = e;

	while ((*e) && (*e != ',')) {
		int clen, w;

		clen = rogue_utf8_char_len((unsigned char)*e);
		if (clen < 1) {
			clen = 1;
		}
		if ((size_t)(i + clen) > remaining || i + clen >= capacity) {
			/* Do not silently redirect a file operation to a truncated path. */
			if (capacity == ROGUE_PATH_SIZE) {
#ifdef JAPAN
				clean_up("ファイルのパスが長すぎるか、不正です。");
#else
				clean_up("File path is too long or invalid");
#endif
				return;
			}
			break;
		}
		if (max_width) {
			w = rogue_utf8_char_width(e, clen);
			if (width + w > max_width) break;
			width += w;
		}
		e += clen;
		i += clen;
	}
	if (!(*s = md_malloc(i + (add_blank ? 2 : 1)))) {
#ifdef JAPAN
		clean_up("メモリーが足りません。 ゲームを終了します。");
#else
		clean_up("Cannot alloc() memory");
#endif
	}
	while (out < i) {
		int clen;

		clen = rogue_utf8_char_len((unsigned char)t[out]);
		if (clen < 1) {
			clen = 1;
		}
		if ((clen == 1) && (t[out] == ':') && no_colon) {
			(*s)[out++] = ';';
		} else {
			memcpy((*s) + out, t + out, clen);
			out += clen;
		}
	}
	if (add_blank) {
		(*s)[out++] = ' ';
	}
	(*s)[out] = '\0';
}
