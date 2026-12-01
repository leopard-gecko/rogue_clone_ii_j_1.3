/*
 * save.c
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

short write_failed = 0;
char *save_file = ROGUE_SAVE_FILE;

extern boolean detect_monster;
extern short cur_level, max_level;
extern char hunger_str[];
extern char login_name[];
extern short party_room;
extern short party_counter;
extern short foods;
extern boolean is_wood[];
extern short cur_room;
extern boolean being_held;
extern short bear_trap;
extern short halluc;
extern short blind;
extern short confused;
extern short levitate;
extern short haste_self;
extern boolean see_invisible;
extern boolean detect_monster;
extern boolean wizard;
extern boolean score_only;
extern short m_moves;

/* Optional UTF-8 message-row trailer. The historical native layout stays
 * byte-for-byte unchanged through saved_time, including for ASCII-only
 * messages. Old readers reject the extension rather than misread it. */
static const char message_magic[] = "RUM1";
static void write_message_row(FILE *);
static void read_message_row(FILE *, char [ROGUE_MESSAGE_ROW_BYTES]);


save_game()
{
	char fname[ROGUE_PATH_SIZE];

#ifdef JAPAN
	if (!get_input_line_size("セーブするファイル名は？", save_file, fname,
			"ゲームのセーブを中止しました。", 0, 1, sizeof(fname))) {
#else
	if (!get_input_line_size("File name?", save_file, fname,
			"Game not saved", 0, 1, sizeof(fname))) {
#endif
		return;
	}
	check_message();
	message(fname, 0);
	save_into_file(fname);
}

save_into_file(sfile)
char *sfile;
{
	FILE *fp = 0;
	int file_id;
	char name_buffer[ROGUE_PATH_SIZE];
	char temp[ROGUE_PATH_SIZE];
	struct rogue_time rt_buf;

#ifndef ORIGINAL
	if (*org_dir && md_chdir(org_dir) != 0) {
#ifdef JAPAN
        message("元の作業ディレクトリに移動できません。", 0);
#else
        message("Cannot enter the original working directory", 0);
#endif
        return;
    }
#endif
    if (md_expand_path(sfile, name_buffer, sizeof(name_buffer)) != 0) {
#ifdef JAPAN
        message("セーブファイルのパスが長すぎるか、不正です。", 0);
#else
        message("Save file path is too long or invalid", 0);
#endif
        goto err_return;
    }
    sfile = name_buffer;
    fp = md_temp_file(sfile, temp, sizeof(temp));
    if (!fp || (file_id = md_get_file_id(fp)) == -1) {
#ifdef JAPAN
        message("セーブファイルにアクセスできません。", 0);
#else
        message("Problem accessing the save file", 0);
#endif
        if (fp) { fclose(fp); md_df(temp); }
        goto err_return;
    }
	md_ignore_signals();
	write_failed = 0;
	(void) xxx(1);
	r_write(fp, (char *) &detect_monster, sizeof(detect_monster));
	r_write(fp, (char *) &cur_level, sizeof(cur_level));
	r_write(fp, (char *) &max_level, sizeof(max_level));
	write_string(hunger_str, fp);
	write_string(login_name, fp);
	r_write(fp, (char *) &party_room, sizeof(party_room));
	r_write(fp, (char *) &party_counter, sizeof(party_counter));
	write_pack(&level_monsters, fp);
	write_pack(&level_objects, fp);
	r_write(fp, (char *) &file_id, sizeof(file_id));
	rw_dungeon(fp, 1);
	r_write(fp, (char *) &foods, sizeof(foods));
	/* Keep the existing native save layout.  In particular, long and
	 * pointer sizes can differ between POSIX LP64 and Windows LLP64.
	 * Cross-ABI save interchange requires a separate format migration. */
	r_write(fp, (char *) &rogue, sizeof(fighter));
	write_pack(&rogue.pack, fp);
	rw_id(id_potions, fp, POTIONS, 1);
	rw_id(id_scrolls, fp, SCROLS, 1);
	rw_id(id_wands, fp, WANDS, 1);
	rw_id(id_rings, fp, RINGS, 1);
	r_write(fp, (char *) traps, (MAX_TRAPS * sizeof(trap)));
	r_write(fp, (char *) is_wood, (WANDS * sizeof(boolean)));
	r_write(fp, (char *) &cur_room, sizeof(cur_room));
	rw_rooms(fp, 1);
	r_write(fp, (char *) &being_held, sizeof(being_held));
	r_write(fp, (char *) &bear_trap, sizeof(bear_trap));
	r_write(fp, (char *) &halluc, sizeof(halluc));
	r_write(fp, (char *) &blind, sizeof(blind));
	r_write(fp, (char *) &confused, sizeof(confused));
	r_write(fp, (char *) &levitate, sizeof(levitate));
	r_write(fp, (char *) &haste_self, sizeof(haste_self));
	r_write(fp, (char *) &see_invisible, sizeof(see_invisible));
	r_write(fp, (char *) &detect_monster, sizeof(detect_monster));
	r_write(fp, (char *) &wizard, sizeof(wizard));
	r_write(fp, (char *) &score_only, sizeof(score_only));
	r_write(fp, (char *) &m_moves, sizeof(m_moves));
	md_gct_offset(&rt_buf, 10); /* normalize minute/day rollover */
	r_write(fp, (char *) &rt_buf, sizeof(rt_buf));
	write_message_row(fp);
	if (fclose(fp) != 0 && !write_failed) {
		write_failed = 1;
#ifdef JAPAN
		message("セーブファイルに書き込めません。", 0);
#else
		message("Cannot write save file", 0);
#endif
	}

    if (!write_failed && md_replace_file(temp, sfile) != 0) {
        write_failed = 1;
#ifdef JAPAN
        message("セーブファイルを更新できません。", 0);
#else
        message("Cannot replace save file", 0);
#endif
    }
	if (write_failed) {
		(void) md_df(temp); /* keep the previous save intact */
		md_heed_signals();
	} else {
		clean_up("");
	}

err_return:
	;
#ifndef ORIGINAL
	if (game_dir && *game_dir)
		md_chdir(game_dir);
#endif
}

restore(fname)
char *fname;
{
	FILE *fp;
	struct rogue_time saved_time, mod_time;
	char restored_row[ROGUE_MESSAGE_ROW_BYTES];
	char tbuf[MAX_TITLE_LENGTH];
	char path[ROGUE_PATH_SIZE];
	int new_file_id, saved_file_id, links;

#ifndef ORIGINAL
	if (*org_dir && md_chdir(org_dir) != 0) {
#ifdef JAPAN
        clean_up("元の作業ディレクトリに移動できません。");
#else
        clean_up("Cannot enter the original working directory");
#endif
        return;
    }
#endif

	if (md_expand_path(fname, path, sizeof(path)) != 0) {
#ifdef JAPAN
        clean_up("セーブファイルのパスが長すぎるか、不正です。");
#else
        clean_up("Save file path is too long or invalid");
#endif
        return;
    }
    fname = path;
    fp = md_fopen(fname, "rb");
    if (!fp || (new_file_id = md_get_file_id(fp)) == -1) {
        if (fp) fclose(fp);
#ifdef JAPAN
		clean_up("ファイルがオープンできませんでした。");
#else
		clean_up("Cannot open file");
#endif
		return;
	}
	links = md_link_count(fp);
	if (links != 1) {
		fclose(fp);
#ifdef JAPAN
		clean_up("ファイルはリンクされています。");
#else
		clean_up("File has link");
#endif
	}
	(void) xxx(1);
	r_read(fp, (char *) &detect_monster, sizeof(detect_monster));
	r_read(fp, (char *) &cur_level, sizeof(cur_level));
	r_read(fp, (char *) &max_level, sizeof(max_level));
	read_string(hunger_str, 8, fp);

	(void) strcpy(tbuf, login_name);
	read_string(login_name, MAX_TITLE_LENGTH, fp);
	if (strcmp(tbuf, login_name)) {
#ifdef JAPAN
		clean_up("セーブファイルの持ち主が違います。");
#else
		clean_up("You're not the original player");
#endif
	}

	r_read(fp, (char *) &party_room, sizeof(party_room));
	r_read(fp, (char *) &party_counter, sizeof(party_counter));
	read_pack(&level_monsters, fp, 0, 1);
	read_pack(&level_objects, fp, 0, 0);
	r_read(fp, (char *) &saved_file_id, sizeof(saved_file_id));
	if (new_file_id != saved_file_id) {
#ifdef JAPAN
		clean_up("これは元のセーブファイルではありません。");
#else
		clean_up("Sorry, saved game is not in the same file");
#endif
	}
	rw_dungeon(fp, 0);
	r_read(fp, (char *) &foods, sizeof(foods));
	r_read(fp, (char *) &rogue, sizeof(fighter));
	/*
	 * The fighter struct contains pointers into rogue.pack.  Pointer values
	 * saved by a previous process are invalid after restore, so clear them
	 * before read_pack() rebuilds the equipped-item pointers.
	 */
	rogue.armor = rogue.weapon = rogue.left_ring = rogue.right_ring = 0;
	rogue.pack.next_object = 0;
	read_pack(&rogue.pack, fp, 1, 0);
	rw_id(id_potions, fp, POTIONS, 0);
	rw_id(id_scrolls, fp, SCROLS, 0);
	rw_id(id_wands, fp, WANDS, 0);
	rw_id(id_rings, fp, RINGS, 0);
	r_read(fp, (char *) traps, (MAX_TRAPS * sizeof(trap)));
	r_read(fp, (char *) is_wood, (WANDS * sizeof(boolean)));
	r_read(fp, (char *) &cur_room, sizeof(cur_room));
	rw_rooms(fp, 0);
	r_read(fp, (char *) &being_held, sizeof(being_held));
	r_read(fp, (char *) &bear_trap, sizeof(bear_trap));
	r_read(fp, (char *) &halluc, sizeof(halluc));
	r_read(fp, (char *) &blind, sizeof(blind));
	r_read(fp, (char *) &confused, sizeof(confused));
	r_read(fp, (char *) &levitate, sizeof(levitate));
	r_read(fp, (char *) &haste_self, sizeof(haste_self));
	r_read(fp, (char *) &see_invisible, sizeof(see_invisible));
	r_read(fp, (char *) &detect_monster, sizeof(detect_monster));
	r_read(fp, (char *) &wizard, sizeof(wizard));
	r_read(fp, (char *) &score_only, sizeof(score_only));
	r_read(fp, (char *) &m_moves, sizeof(m_moves));
	r_read(fp, (char *) &saved_time, sizeof(saved_time));

	read_message_row(fp, restored_row);

	/* Finish reading and close before deleting; Windows can reject
	 * removal of a file while its stream is open. */
	if (ferror(fp) || md_gfmt(fp, &mod_time) != 0) {
		fclose(fp);
#ifdef JAPAN
		clean_up("セーブファイルを確認できません。");
#else
		clean_up("Cannot verify save file");
#endif
	}
	if (fclose(fp) != 0) {
#ifdef JAPAN
		clean_up("セーブファイルを閉じられません。");
#else
		clean_up("Cannot close save file");
#endif
	}
	if (has_been_touched(&saved_time, &mod_time)) {
		clear();
#ifdef JAPAN
		clean_up("ファイルが変更されています。");
#else
		clean_up("Sorry, file has been touched");
#endif
	}
	if ((!wizard) && !md_df(fname)) {
#ifdef JAPAN
		clean_up("ファイルを消すことができません。");
#else
		clean_up("Cannot delete file");
#endif
	}
	rogue_restore_message_row(restored_row);
	ring_stats(0);
	print_stats(STAT_ALL);

#ifndef ORIGINAL
	if (game_dir && *game_dir)
		md_chdir(game_dir);
#endif
}

/* Only add a trailer when the legacy ASCII screen row loses information. */
static void write_message_row(FILE *fp)
{
    char row[ROGUE_MESSAGE_ROW_BYTES];
    char size[2];
    int i, n;
    if (write_failed) return;
    rogue_get_message_row(row);
    n = strlen(row);
    for (i = 0; i < n; ++i)
        if ((unsigned char)row[i] >= 0x80) break;
    if (i == n) return;
    size[0] = (char)(n & 0xff);
    size[1] = (char)(n >> 8);
    r_write(fp, (char *)message_magic, sizeof(message_magic)-1);
    r_write(fp, size, sizeof(size));
    r_write(fp, row, n);
}

static void read_message_row(FILE *fp, char row[ROGUE_MESSAGE_ROW_BYTES])
{
    char magic[sizeof(message_magic)-1];
    unsigned char size[2];
    int n, i, len, width = 0, ch;
    /* For an old file, preserve exactly the surviving legacy screen text. */
    rogue_get_message_row(row);
    ch = fgetc(fp);
    if (ch == EOF && !ferror(fp)) return;
    if (ch == EOF) goto invalid;
    magic[0] = (char)ch;
    if (fread(magic+1, 1, sizeof(magic)-1, fp) != sizeof(magic)-1 ||
        memcmp(magic, message_magic, sizeof(magic)) ||
        fread(size, 1, sizeof(size), fp) != sizeof(size)) goto invalid;
    n = size[0] + (size[1] << 8);
    if (n <= 0 || n >= ROGUE_MESSAGE_ROW_BYTES ||
        fread(row, 1, n, fp) != (size_t)n) goto invalid;
    row[n] = 0;
    for (i = 0; i < n; i += len) {
        ch = (unsigned char)row[i];
        len = rogue_utf8_char_len(ch);
        if (ch < 0x20 || ch == 0x7f || len > n-i ||
            !rogue_utf8_valid_seq(row+i, len)) goto invalid;
        width += rogue_utf8_char_width(row+i, len);
        if (width > DCOLS) goto invalid;
    }
    if (fgetc(fp) != EOF || ferror(fp)) goto invalid;
    return;
invalid:
    fclose(fp);
    clear();
#ifdef JAPAN
    clean_up("セーブファイルの追加データが不正です。");
#else
    clean_up("Invalid extra data in save file");
#endif
}

write_pack(pack, fp)
object *pack;
FILE *fp;
{
	object t;

	while (pack = pack->next_object) {
		make_save_object(&t, pack);
		r_write(fp, (char *) &t, sizeof(object));
	}
	(void) memset(&t, 0, sizeof(object));
	r_write(fp, (char *) &t, sizeof(object));
}

make_save_object(dst, src)
object *dst, *src;
{
	*dst = *src;
	/*
	 * Save files must not contain process-local pointers.  Damage strings
	 * and list links are reconstructed after restore from stable object
	 * fields such as what_is, which_kind, and monster character.
	 */
	dst->damage = 0;
	dst->next_object = 0;
}

read_pack(pack, fp, is_rogue, is_monster)
object *pack;
FILE *fp;
boolean is_rogue, is_monster;
{
	object read_obj, *new_obj;

	for (;;) {
		r_read(fp, (char *) &read_obj, sizeof(object));
		if (read_obj.ichar == 0) {
			pack->next_object = (object *) 0;
			break;
		}
		new_obj = alloc_object();
		*new_obj = read_obj;
		new_obj->next_object = (object *) 0;
		repair_restored_object(new_obj, is_monster);
		if (is_rogue) {
			if (new_obj->in_use_flags & BEING_WORN) {
				do_wear(new_obj);
			} else if (new_obj->in_use_flags & BEING_WIELDED) {
				do_wield(new_obj);
			} else if (new_obj->in_use_flags & (ON_EITHER_HAND)) {
				do_put_on(new_obj,
					((new_obj->in_use_flags & ON_LEFT_HAND)
								? 1 : 0));
			}
		}
		pack->next_object = new_obj;
		pack = new_obj;
	}
}

repair_restored_object(obj, is_monster)
object *obj;
boolean is_monster;
{
	short mn;

	/*
	 * Old save files contain raw pointer values inside object structures.
	 * Those addresses are meaningless after a fresh process restores the game.
	 * Reattach every pointer-like field to the current process' static tables
	 * before combat, throwing, inventory, or equipped-item handling can use it.
	 */
	obj->next_object = 0;
	if (is_monster) {
		mn = obj->m_char - 'A';
		if ((mn >= 0) && (mn < MONSTERS)) {
			obj->m_damage = mon_tab[mn].m_damage;
		} else {
			obj->m_damage = "1d1";
		}
		return;
	}
	if ((obj->what_is & WEAPON) && (obj->which_kind < WEAPONS)) {
		obj->damage = weapon_damage_string(obj->which_kind);
	} else {
		obj->damage = "1d1";
	}
}

rw_dungeon(fp, rw)
FILE *fp;
boolean rw;
{
	short i, j;
	char buf[DCOLS];

	for (i = 0; i < DROWS; i++) {
		if (rw) {
			r_write(fp, (char *) dungeon[i], (DCOLS * sizeof(dungeon[0][0])));
			for (j = 0; j < DCOLS; j++) {
				buf[j] = mvinch(i, j);
			}
			r_write(fp, buf, DCOLS);
		} else {
			r_read(fp, (char *) dungeon[i], (DCOLS * sizeof(dungeon[0][0])));
			r_read(fp, buf, DCOLS);
			for (j = 0; j < DCOLS; j++) {
#ifdef COLOR
				if (i < MIN_ROW || i >= DROWS - 1)
					mvaddch(i, j, buf[j]);
				else
					mvaddch(i, j, colored(buf[j]));
#else
				mvaddch(i, j, buf[j]);
#endif
			}
		}
	}
}

rw_id(id_table, fp, n, wr)
struct id id_table[];
FILE *fp;
int n;
boolean wr;
{
	short i;

	for (i = 0; i < n; i++) {
		if (wr) {
			r_write(fp, (char *) &(id_table[i].value), sizeof(short));
			r_write(fp, (char *) &(id_table[i].id_status),
				sizeof(unsigned short));
			write_string(id_table[i].title, fp);
		} else {
			r_read(fp, (char *) &(id_table[i].value), sizeof(short));
			r_read(fp, (char *) &(id_table[i].id_status),
				sizeof(unsigned short));
			read_string(id_table[i].title, MAX_TITLE_LENGTH, fp);
		}
	}
}

write_string(s, fp)
char *s;
FILE *fp;
{
	short n;
	char tmp[MAX_TITLE_LENGTH];

	/*
	 * xxxx() encrypts in-place.  Some id_table strings are string
	 * literals (for example real potion/scroll names), so encrypting the
	 * argument itself can write into read-only memory on macOS and crash
	 * during save.  Always encrypt a writable copy instead.
	 */
	strncpy(tmp, s, sizeof(tmp) - 1);
	tmp[sizeof(tmp) - 1] = 0;
	n = strlen(tmp) + 1;
	xxxx(tmp, n);
	r_write(fp, (char *) &n, sizeof(short));
	r_write(fp, tmp, n);
}

read_string(s, maxlen, fp)
char *s;
int maxlen;
FILE *fp;
{
	short n;
	char *tmp;

	r_read(fp, (char *) &n, sizeof(short));
	if ((n <= 0) || (n > 4096)) {
#ifdef JAPAN
		clean_up("セーブファイルの文字列が壊れています。");
#else
		clean_up("Save file has a bad string");
#endif
	}
	if (!(tmp = (char *) md_malloc(n))) {
#ifdef JAPAN
		clean_up("メモリーが足りません。");
#else
		clean_up("Out of memory");
#endif
	}
	r_read(fp, tmp, n);
	xxxx(tmp, n);
    if (tmp[n-1] != 0 || memchr(tmp, 0, n-1) != NULL) {
        free(tmp);
#ifdef JAPAN
        clean_up("セーブファイルの文字列が壊れています。");
#else
        clean_up("Save file has a bad string");
#endif
        return;
    }
	rogue_utf8_safe_copy(s, maxlen, tmp);
	free(tmp);
}

rw_rooms(fp, rw)
FILE *fp;
boolean rw;
{
	short i;

	for (i = 0; i < MAXROOMS; i++) {
		rw ? r_write(fp, (char *) (rooms + i), sizeof(room)) :
			r_read(fp, (char *) (rooms + i), sizeof(room));
	}
}

r_read(fp, buf, n)
FILE *fp;
char *buf;
int n;
{
	if (fread(buf, sizeof(char), n, fp) != n) {
#ifdef JAPAN
		clean_up("ファイルが読めません。");
#else
		clean_up("Read() failed, don't know why");
#endif
	}
}

r_write(fp, buf, n)
FILE *fp;
char *buf;
int n;
{
	if (!write_failed) {
		if (fwrite(buf, sizeof(char), n, fp) != n) {
#ifdef JAPAN
			message("ファイルに書けません。", 0);
#else
			message("Write() failed, don't know why", 0);
#endif
			sound_bell();
			write_failed = 1;
		}
	}
}

#ifndef ORIGINAL
boolean
has_been_touched(saved_time, mod_time)
struct rogue_time *saved_time, *mod_time;
{
	register short *sav, *mod;
	int i;

	sav = (short *)saved_time;
	mod = (short *)mod_time;
	for (i = 0; i < 6; i++) { 
		if (*sav < *mod)
			return 1;
		else if (*sav++ > *mod++)
			return 0;
	}
	return 0;
}
#else
boolean
has_been_touched(saved_time, mod_time)
register struct rogue_time *saved_time, *mod_time;
{
	if (saved_time->year < mod_time->year) {
		return(1);
	} else if (saved_time->year > mod_time->year) {
		return(0);
	}
	if (saved_time->month < mod_time->month) {
		return(1);
	} else if (saved_time->month > mod_time->month) {
		return(0);
	}
	if (saved_time->day < mod_time->day) {
		return(1);
	} else if (saved_time->day > mod_time->day) {
		return(0);
	}
	if (saved_time->hour < mod_time->hour) {
		return(1);
	} else if (saved_time->hour > mod_time->hour) {
		return(0);
	}
	if (saved_time->minute < mod_time->minute) {
		return(1);
	} else if (saved_time->minute > mod_time->minute) {
		return(0);
	}
	if (saved_time->second < mod_time->second) {
		return(1);
	}
	return(0);
}
#endif
