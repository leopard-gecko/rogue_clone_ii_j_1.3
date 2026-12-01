/*
 * main.c
 *
 * This source herein may be modified and/or distributed by anybody who
 * so desires, with the following restrictions:
 *    1.)  No portion of this notice shall be removed.
 *    2.)  Credit shall not be taken for the creation of this source.
 *    3.)  This code is not to be traded, sold, or used for personal
 *         gain or profit.
 *
 */

#include "rogue.h"

extern short party_room;
#ifndef ORIGINAL
extern char *nick_name;
#endif

#ifdef _WIN32
int
rogue_main(argc, argv)
#else
int
main(argc, argv)
#endif
int argc;
char *argv[];
{
	setlocale(LC_ALL, "");
#ifndef ORIGINAL
	int first = 1;
	char buf[DESC_BUF_SIZE];
#endif

	if (init(argc, argv)) {		/* restored game */
		goto PL;
	}

	for (;;) {
		clear_level();
		make_level();
		put_objects();
		put_stairs();
		add_traps();
		put_mons();
		put_player(party_room);
		print_stats(STAT_ALL);
#ifndef ORIGINAL
		if (first) {
			snprintf(buf, sizeof(buf),
#ifdef JAPAN
				"やあ、%s。 運命の洞窟へようこそ...",
#else
				"Hello %s, welcome to the Dungeons of Doom...",
#endif
				nick_name);
			message(buf, 0);
		}
	PL:
		first = 0;
#else
	PL:
#endif
		play_level();
		free_stuff(&level_objects);
		free_stuff(&level_monsters);
	}
}
