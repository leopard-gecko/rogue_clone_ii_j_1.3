/*
 * machdep.c
 *
 * This source herein may be modified and/or distributed by anybody who
 * so desires, with the following restrictions:
 *    1.)  No portion of this notice shall be removed.
 *    2.)  Credit shall not be taken for the creation of this source.
 *    3.)  This code is not to be traded, sold, or used for personal
 *         gain or profit.
 *
 */

/* Included in this file are the system dependent routines used by the
 * macOS/POSIX and native Windows port. Old MS-DOS, LSI C, BSD 4.2, and System V compatibility
 * branches have been removed from this maintained UTF-8 version.
 */

#include <stdio.h>
#ifdef _WIN32
#  define WIN32_LEAN_AND_MEAN
#  include <windows.h>
#  include <io.h>
#  include <direct.h>
#  include <stdint.h>
#  include <fcntl.h>
#  include <process.h>
#  include <wchar.h>
#  include <errno.h>
#elif defined(UNIX)
#  include <sys/types.h>
#  include <sys/stat.h>
#  include <sys/time.h>
#  include <sys/ioctl.h>
#  include <termios.h>
#  include <unistd.h>
#  include <fcntl.h>
#  include <time.h>
#  include <stdlib.h>
#  include <string.h>
#endif /* UNIX */
#include <signal.h>
#include <errno.h>
#include <sys/stat.h>
#include "rogue.h"

#ifdef _WIN32
/* All game strings and paths are UTF-8; use the wide Windows APIs at the
 * operating system boundary. These helpers do not depend on the ANSI ACP. */
static wchar_t *win_wide(const char *s)
{
    int n;
    wchar_t *w;
    if (!s) return NULL;
    n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s, -1, NULL, 0);
    if (!n) { errno = EINVAL; return NULL; }
    w = malloc((size_t)n * sizeof(*w));
    if (!w) return NULL;
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s, -1, w, n)) {
        free(w); errno = EINVAL; return NULL;
    }
    return w;
}

static char *win_utf8(const wchar_t *w)
{
    int n;
    char *s;
    if (!w) return NULL;
    n = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, w, -1, NULL, 0, NULL, NULL);
    if (!n) { errno = EINVAL; return NULL; }
    s = malloc((size_t)n);
    if (!s) return NULL;
    if (!WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, w, -1, s, n, NULL, NULL)) {
        free(s); errno = EINVAL; return NULL;
    }
    return s;
}

/* Extended-length paths are needed for native Windows file APIs, even
 * when the game UTF-8 buffer itself is large enough. */
static wchar_t *win_path(const char *name)
{
    wchar_t *w = win_wide(name), *full, *out;
    DWORD n, got;
    size_t len, prefix;
    if (!w || !*w || !wcsncmp(w, L"\\\\?\\", 4) || !wcsncmp(w, L"\\\\.\\", 4)) return w;
    n = GetFullPathNameW(w, 0, NULL, NULL);
    if (!n) { free(w); errno = EINVAL; return NULL; }
    full = malloc((size_t)n * sizeof(*full));
    if (!full) { free(w); return NULL; }
    got = GetFullPathNameW(w, n, full, NULL);
    if (!got || got >= n) { free(w); free(full); errno = EINVAL; return NULL; }
    if (got < MAX_PATH - 12) { free(full); return w; }
    free(w);
    for (got = 0; full[got]; ++got) if (full[got] == L'/') full[got] = L'\\';
    len = wcslen(full);
    prefix = (full[0] == L'\\' && full[1] == L'\\') ? 8 : 4;
    out = malloc((len + prefix + 1) * sizeof(*out));
    if (out) {
        if (prefix == 8) { wcscpy(out, L"\\\\?\\UNC\\"); wcscat(out, full + 2); }
        else { wcscpy(out, L"\\\\?\\"); wcscat(out, full); }
    }
    free(full);
    return out;
}

FILE *md_fopen(const char *name, const char *mode)
{
    wchar_t *wname = win_path(name), *wmode = win_wide(mode);
    FILE *fp = NULL;
    if (wname && wmode) fp = _wfopen(wname, wmode);
    free(wname);
    free(wmode);
    return fp;
}

static int win_file_info(FILE *fp, BY_HANDLE_FILE_INFORMATION *info)
{
    intptr_t h = _get_osfhandle(_fileno(fp));
    if (h == -1) return -1;
    return GetFileInformationByHandle((HANDLE)h, info) ? 0 : -1;
}

static HANDLE win_in, win_out;
static DWORD win_in_mode, win_out_mode;
static UINT win_out_cp;
static int win_has_in, win_has_out, win_active, win_stdout_mode = -1;
static int win_stdin_mode = -1;
static volatile LONG win_interrupt_enabled, win_interrupt_pending;
static unsigned char win_key_bytes[4];
static int win_key_pos, win_key_len;
static wchar_t win_repeat_unit, win_held_unit;
static unsigned int win_repeat_count;
static int win_held_valid;
static int win_standalone, win_screen_started, win_score_ack;
static int win_command_wait;
static volatile LONG win_close_pending;
static HANDLE win_close_done;

/* A single attached process is the conservative direct-launch heuristic.
 * Existing shells usually remain attached; mintty uses pipes instead. */
static int win_is_standalone(void)
{
    DWORD processes[2];
    return win_has_in && win_has_out &&
           GetConsoleProcessList(processes, 2) == 1 &&
           processes[0] == GetCurrentProcessId();
}

void md_windows_enter_screen(void)
{
    win_screen_started = 1;
    putstr("\033[?25l\033[3 q"); /* blinking underline while reading */
    fflush(stdout);
}

void md_windows_leave_screen(void)
{
    if (!win_screen_started) return;
    /* SGR reset returns to terminal defaults: never change OSC 10/11. */
    putstr("\033[0m\033[?7h\033[0 q\033[?25h");
    fflush(stdout);
    win_screen_started = 0;
}

void md_windows_score_acknowledged(void)
{
    win_score_ack = 1;
}

/* Only the main game thread may serialize state. In particular, never
 * save from the handler, during a level transition, or in a nested prompt. */
static void win_check_close(void)
{
    if (!InterlockedCompareExchange(&win_close_pending, 0, 0)) return;
    if (win_command_wait && win_active) {
        win_command_wait = 0;
        error_save();
    }
    exit(0);
}

void md_windows_command_wait(int on)
{
    win_command_wait = on;
    if (on) win_check_close();
}

/* Delay the wrap after the last column until the next printable character.
 * The renderer also disables autowrap while painting a complete frame. */
static BOOL win_enable_output(void)
{
    DWORD mode = win_out_mode | ENABLE_PROCESSED_OUTPUT |
                 ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    if (!SetConsoleMode(win_out, mode | DISABLE_NEWLINE_AUTO_RETURN) &&
        !SetConsoleMode(win_out, mode)) return FALSE;
    return SetConsoleOutputCP(CP_UTF8);
}

int md_screen_fits(void)
{
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (!win_has_out || !GetConsoleScreenBufferInfo(win_out, &info))
        return 1; /* e.g. mintty pipe: viewport size not available */
    return info.srWindow.Right - info.srWindow.Left + 1 >= DCOLS &&
           info.srWindow.Bottom - info.srWindow.Top + 1 >= DROWS;
}

void md_windows_prepare_screen(void)
{
    CONSOLE_SCREEN_BUFFER_INFO info;
    int i;
    if (!win_standalone || !GetConsoleScreenBufferInfo(win_out, &info)) return;
    if (info.srWindow.Right - info.srWindow.Left + 1 == DCOLS &&
        info.srWindow.Bottom - info.srWindow.Top + 1 == DROWS) return;
    /* Windows Terminal/ConPTY handles this VT window operation, if enabled.
     * Do not change the geometry of an existing shell or a pipe backend. */
    putstr("\033[8;24;80t");
    fflush(stdout);
    for (i = 0; i < 20; ++i) {
        Sleep(25);
        if (GetConsoleScreenBufferInfo(win_out, &info) &&
            info.srWindow.Right - info.srWindow.Left + 1 == DCOLS &&
            info.srWindow.Bottom - info.srWindow.Top + 1 == DROWS) break;
        if (InterlockedCompareExchange(&win_close_pending, 0, 0)) break;
    }
}

static BOOL WINAPI win_control_event(DWORD event)
{
    /* Never run game code from the Windows console handler thread. */
    if (event == CTRL_C_EVENT || event == CTRL_BREAK_EVENT) {
        if (InterlockedCompareExchange(&win_interrupt_enabled, 0, 0))
            InterlockedExchange(&win_interrupt_pending, 1);
        return TRUE;
    }
    if (event == CTRL_CLOSE_EVENT || event == CTRL_LOGOFF_EVENT ||
        event == CTRL_SHUTDOWN_EVENT) {
        InterlockedExchange(&win_close_pending, 1);
        /* Windows may terminate the process when its own timeout expires.
         * Give the main thread a bounded chance to reach a safe save point. */
        if (win_close_done) WaitForSingleObject(win_close_done, 3500);
        return TRUE;
    }
    return FALSE;
}

static void win_restore_console(void)
{
    md_windows_leave_screen();
    fflush(stdout);
    if (win_has_in) SetConsoleMode(win_in, win_in_mode);
    if (win_has_out) {
        SetConsoleMode(win_out, win_out_mode);
        SetConsoleOutputCP(win_out_cp);
    }
    if (win_stdout_mode != -1) _setmode(_fileno(stdout), win_stdout_mode);
    if (win_stdin_mode != -1) _setmode(_fileno(stdin), win_stdin_mode);
    win_active = 0;
    if (win_close_done) SetEvent(win_close_done);
    /* A pending handler can still be waiting on this event. Let Windows
     * release the handle at process exit rather than closing it underneath it. */
}

static int win_setup_console(void)
{
    win_in = GetStdHandle(STD_INPUT_HANDLE);
    win_out = GetStdHandle(STD_OUTPUT_HANDLE);
    win_has_in = GetConsoleMode(win_in, &win_in_mode) != 0;
    win_has_out = GetConsoleMode(win_out, &win_out_mode) != 0;
    win_out_cp = GetConsoleOutputCP();
    if (atexit(win_restore_console) != 0) return -1;
    if (win_has_out && !win_enable_output()) return -1;
    /* The renderer supplies its own CR/LF and writes UTF-8 bytes. */
    /* Keep complete UTF-8 frames in the CRT buffer; refresh flushes them.
     * This avoids the small default buffer splitting a multibyte cell. */
    (void)setvbuf(stdout, NULL, _IOFBF, 128 * 1024);
    win_stdout_mode = _setmode(_fileno(stdout), _O_BINARY);
    if (win_stdout_mode == -1) return -1;
    if (!win_has_in) {
        win_stdin_mode = _setmode(_fileno(stdin), _O_BINARY);
        if (win_stdin_mode == -1) return -1;
    }
    win_standalone = win_is_standalone();
    if (GetConsoleCP() != 0) {
        win_close_done = CreateEventW(NULL, TRUE, FALSE, NULL);
        if (!win_close_done) return -1;
        if (!SetConsoleCtrlHandler(win_control_event, TRUE)) return -1;
    }
    return 0;
}

/* During automatic movement/rest, look only at the head of the queue.
 * Never consume ordinary type-ahead. Key-up and non-key records are not
 * game commands. Ctrl-C cancels running even with jump enabled. */
void md_poll_interrupt(void)
{
    extern boolean interrupted;
    INPUT_RECORD rec;
    DWORD got;
    if (InterlockedCompareExchange(&win_close_pending, 0, 0)) interrupted = 1;
    if (InterlockedExchange(&win_interrupt_pending, 0)) interrupted = 1;
    if (!win_active || !win_has_in || win_key_pos < win_key_len ||
        win_repeat_count || win_held_valid ||
        !InterlockedCompareExchange(&win_interrupt_enabled, 0, 0)) return;
    while (PeekConsoleInputW(win_in, &rec, 1, &got) && got) {
        if (rec.EventType == KEY_EVENT && rec.Event.KeyEvent.bKeyDown) {
            if (rec.Event.KeyEvent.uChar.UnicodeChar != 3) break;
            if (ReadConsoleInputW(win_in, &rec, 1, &got) && got)
                interrupted = 1;
            break;
        }
        if (!ReadConsoleInputW(win_in, &rec, 1, &got) || !got) break;
    }
}

/* Native console input records expose control characters and repeat counts
 * without line editing, and let us ignore focus/resize/mouse events. */
static int win_next_unit(void)
{
    INPUT_RECORD rec;
    KEY_EVENT_RECORD *key;
    DWORD got, wait;
    extern boolean wizard;
    win_check_close();
    if (win_held_valid) {
        win_held_valid = 0;
        return win_held_unit;
    }
    if (win_repeat_count) {
        --win_repeat_count;
        return win_repeat_unit;
    }
    for (;;) {
        win_check_close();
        if (InterlockedExchange(&win_interrupt_pending, 0) &&
            InterlockedCompareExchange(&win_interrupt_enabled, 0, 0)) {
            onintr();
        }
        wait = WaitForSingleObject(win_in, 50);
        if (wait == WAIT_TIMEOUT) continue;
        if (wait != WAIT_OBJECT_0 ||
            !ReadConsoleInputW(win_in, &rec, 1, &got)) return EOF;
        if (!got || rec.EventType != KEY_EVENT) continue;
        key = &rec.Event.KeyEvent;
        if (!key->bKeyDown) continue;
        if (key->uChar.UnicodeChar == 3 && !wizard) {
            if (InterlockedCompareExchange(&win_interrupt_enabled, 0, 0)) onintr();
            continue;
        }
        if (!key->uChar.UnicodeChar) {
            if (key->wVirtualKeyCode != VK_DELETE) continue;
            win_repeat_unit = 0x7f;
        } else win_repeat_unit = key->uChar.UnicodeChar;
        /* UTF-16 surrogate pairs are assembled by md_read_key. */
        win_repeat_count = (win_repeat_unit >= 0xd800 && win_repeat_unit <= 0xdfff)
            ? 0 : (key->wRepeatCount > 0 ? key->wRepeatCount - 1 : 0);
        return win_repeat_unit;
    }
}

int md_read_key(void)
{
    wchar_t w[2];
    int n, unit, next;
    win_check_close();
    if (!win_has_in) return getchar();
    if (win_key_pos < win_key_len) return win_key_bytes[win_key_pos++];
    for (;;) {
        unit = win_next_unit();
        if (unit == EOF) return EOF;
        w[0] = (wchar_t)unit;
        n = 1;
        if (w[0] >= 0xd800 && w[0] <= 0xdbff) {
            next = win_next_unit();
            if (next == EOF) return EOF;
            if (next < 0xdc00 || next > 0xdfff) {
                win_held_unit = (wchar_t)next;
                win_held_valid = 1;
                continue;
            }
            w[1] = (wchar_t)next;
            n = 2;
        } else if (w[0] >= 0xdc00 && w[0] <= 0xdfff) continue;
        win_key_len = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, w, n,
                         (char *)win_key_bytes, sizeof(win_key_bytes), NULL, NULL);
        if (win_key_len > 0) {
            win_key_pos = 1;
            return win_key_bytes[0];
        }
    }
}

int md_run_shell(void)
{
    const wchar_t *cmd = _wgetenv(L"COMSPEC");
    intptr_t result;
    if (win_has_out) SetConsoleOutputCP(win_out_cp);
    if (cmd && *cmd) result = _wspawnl(_P_WAIT, cmd, cmd, (wchar_t *)NULL);
    else result = _wspawnlp(_P_WAIT, L"cmd.exe", L"cmd.exe", (wchar_t *)NULL);
    return (int)result;
}

/* MinGW-w64's Unicode entry point avoids loss of non-ASCII command-line
 * filenames before the game's UTF-8 argument parser sees them. */
extern int rogue_main(int, char **);
int wmain(int argc, wchar_t **wargv)
{
    char **argv = calloc((size_t)argc + 1, sizeof(*argv));
    int i, rc;
    if (!argv) return 1;
    for (i = 0; i < argc; i++) {
        argv[i] = win_utf8(wargv[i]);
        if (!argv[i]) {
            while (i > 0) free(argv[--i]);
            free(argv);
            fputs("Cannot convert command line to UTF-8.\n", stderr);
            return 1;
        }
    }
    if (win_setup_console() != 0) {
        fputs("Cannot initialize Windows VT console.\n", stderr);
        rc = 1;
    } else rc = rogue_main(argc, argv);
    for (i = 0; i < argc; i++) free(argv[i]);
    free(argv);
    return rc;
}
#endif /* _WIN32 */

putstr(s)
	register char *s;
{
	fputs(s, stdout);
}

#ifndef ORIGINAL
/*
 * md_getcwd:
 *
 * get full pathname of current directory and place it into dir.
 * maximum length of pathname is given as len.
 * return dir on success, or NULL on failure.
 */

char *
md_getcwd(dir, len)
char *dir;
size_t len;
{
#ifdef _WIN32
    wchar_t *w = _wgetcwd(NULL, 0);
    char *utf8 = win_utf8(w);
    free(w);
    if (!utf8) return NULL;
    if (strlen(utf8) >= len) { free(utf8); errno = ERANGE; return NULL; }
    strcpy(dir, utf8);
    free(utf8);
    return dir;
#else
	return (getcwd(dir, len));
#endif
}
#endif

#ifndef ORIGINAL
/*
 * md_chdir:
 *
 * change directory to dir. * return 0 on success, or -1 on failure.
 */

md_chdir(dir)
char *dir;
{
#ifdef _WIN32
    wchar_t *w = win_path(dir);
    int rc;
    if (!w) return -1;
    rc = _wchdir(w);
    free(w);
    return rc;
#elif defined(UNIX)
	return (chdir(dir));
#endif /* UNIX */

}
#endif /* ORIGINAL */


/* md_slurp:
 *
 * This routine throws away all keyboard input that has not
 * yet been read.  It is used to get rid of input that the user may have
 * typed-ahead.
 *
 * This function is not necessary, so it may be stubbed.  The might cause
 * message-line output to flash by because the game has continued to read
 * input without waiting for the user to read the message.  Not such a
 * big deal.
 */

md_slurp()
{
#ifdef _WIN32
    win_key_pos = win_key_len = 0;
    win_repeat_count = 0;
    win_held_valid = 0;
    if (win_has_in) FlushConsoleInputBuffer(win_in);
#elif defined(UNIX)
	tcflush(0, TCIFLUSH);
#endif /* UNIX */

}

/* md_control_keyboard(): modern POSIX terminals are handled by
 * md_cbreak_no_echo_nonl(), so this compatibility hook is a no-op.
 */

md_control_keyboard(mode)
boolean mode;
{
	mode = mode;
}

/* md_heed_signals():
 *
 * This routine tells the program to call particular routines when
 * certain interrupts/events occur:
 *
 *      SIGINT: call onintr() to interrupt fight with monster or long rest.
 *      SIGQUIT: call byebye() to check for game termination.
 *      SIGHUP: call error_save() to save game when terminal hangs up.
 *
 *		On VMS, SIGINT and SIGQUIT correspond to ^C and ^Y.
 *
 * This routine is not strictly necessary and can be stubbed.  This will
 * mean that the game cannot be interrupted properly with keyboard
 * input, this is not usually critical.
 */

md_heed_signals()
{
#ifdef _WIN32
    InterlockedExchange(&win_interrupt_enabled, 1);
#elif defined(UNIX)
	signal(SIGINT, onintr);
	signal(SIGQUIT, byebye);
	signal(SIGHUP, error_save);
#endif /* UNIX */

}

/* md_ignore_signals():
 *
 * This routine tells the program to completely ignore the events mentioned
 * in md_heed_signals() above.  The event handlers will later be turned on
 * by a future call to md_heed_signals(), so md_heed_signals() and
 * md_ignore_signals() need to work together.
 *
 * This function should be implemented or the user risks interrupting
 * critical sections of code, which could cause score file, or saved-game
 * file, corruption.
 */

md_ignore_signals()
{
#ifdef _WIN32
    InterlockedExchange(&win_interrupt_enabled, 0);
    InterlockedExchange(&win_interrupt_pending, 0);
#elif defined(UNIX)
	signal(SIGQUIT, SIG_IGN);
	signal(SIGINT, SIG_IGN);
	signal(SIGHUP, SIG_IGN);
#endif /* UNIX */

}

/* md_get_file_id():
 *
 * This function returns an integer that uniquely identifies the specified
 * file.  It need not check for the file's existence.  In UNIX, the inode
 * number is used.
 *
 * This function need not be implemented.  To stub the routine, just make
 * it return 0.  This will make the game less able to prevent users from
 * modifying saved-game files.  This is probably no big deal.
 */

int
md_get_file_id(fp)
FILE *fp;
{
#ifdef _WIN32
    BY_HANDLE_FILE_INFORMATION info;
    DWORD id;
    if (win_file_info(fp, &info) != 0) return -1;
    /* Existing save record is an int. Fold the volume and 64-bit file index
     * into that field, reserving -1 as the failure value. */
    id = info.nFileIndexLow ^ info.nFileIndexHigh ^ info.dwVolumeSerialNumber;
    return (int)(id & 0x7fffffffUL);
#elif defined(UNIX)
	struct stat sbuf;

	if (fstat(fileno(fp), &sbuf)) {
		return(-1);
	}
	return((int) sbuf.st_ino);
#endif /* UNIX */

}

/* md_link_count():
 *
 * This routine returns the number of hard links to the specified file.
 *
 * This function is not strictly necessary.  On systems without hard links
 * this routine can be stubbed by just returning 1.
 */

int
md_link_count(fp)
FILE *fp;
{
#ifdef _WIN32
    BY_HANDLE_FILE_INFORMATION info;
    if (win_file_info(fp, &info) != 0) return -1;
    return (int)info.nNumberOfLinks;
#elif defined(UNIX)
	struct stat sbuf;

	if (fstat(fileno(fp), &sbuf)) return -1;
	return((int) sbuf.st_nlink);
#endif /* UNIX */
}

/* md_gct(): (Get Current Time)
 *
 * This function returns the current year, month(1-12), day(1-31), hour(0-23),
 * minute(0-59), and second(0-59).  This is used for identifying the time
 * at which a game is saved.
 *
 * This function is not strictly necessary.  It can be stubbed by returing
 * zeros instead of the correct year, month, etc.  If your operating
 * system doesn't provide all of the time units requested here, then you
 * can provide only those that it does, and return zeros for the others.
 * If you cannot provide good time values, then users may be able to copy
 * saved-game files and play them.  
 */

void md_gct_offset(struct rogue_time *rt_buf, int offset)
{
    time_t seconds = time(NULL) + offset;
    struct tm *t = localtime(&seconds);
    memset(rt_buf, 0, sizeof(*rt_buf));
    if (!t) return;
    rt_buf->year = t->tm_year;
    rt_buf->month = t->tm_mon + 1;
    rt_buf->day = t->tm_mday;
    rt_buf->hour = t->tm_hour;
    rt_buf->minute = t->tm_min;
    rt_buf->second = t->tm_sec;
}

md_gct(rt_buf)
struct rogue_time *rt_buf;
{
    md_gct_offset(rt_buf, 0);
}

/* md_gfmt: (Get File Modification Time)
 *
 * This routine returns a file's date of last modification in the same format
 * as md_gct() above.
 *
 * This function is not strictly necessary.  It is used to see if saved-game
 * files have been modified since they were saved.  If you have stubbed the
 * routine md_gct() above by returning constant values, then you may do
 * exactly the same here.
 * Or if md_gct() is implemented correctly, but your system does not provide
 * file modification dates, you may return some date far in the past so
 * that the program will never know that a saved-game file being modified.  
 * You may also do this if you wish to be able to restore games from
 * saved-games that have been modified.
 */

int
md_gfmt(fp, rt_buf)
FILE *fp;
struct rogue_time *rt_buf;
{
#ifdef _WIN32
    BY_HANDLE_FILE_INFORMATION info;
    SYSTEMTIME utc, st;
    if (win_file_info(fp, &info) != 0 ||
        !FileTimeToSystemTime(&info.ftLastWriteTime, &utc) ||
        !SystemTimeToTzSpecificLocalTime(NULL, &utc, &st)) return -1;
    rt_buf->year = st.wYear - 1900;
    rt_buf->month = st.wMonth;
    rt_buf->day = st.wDay;
    rt_buf->hour = st.wHour;
    rt_buf->minute = st.wMinute;
    rt_buf->second = st.wSecond;
    return 0;
#else
	struct stat sbuf;
	time_t seconds;
	struct tm *t;

	if (fstat(fileno(fp), &sbuf)) return -1;
	seconds = sbuf.st_mtime;
	t = localtime(&seconds);
	if (!t) return -1;


	rt_buf->year = t->tm_year;
	rt_buf->month = t->tm_mon + 1;
	rt_buf->day = t->tm_mday;
	rt_buf->hour = t->tm_hour;
	rt_buf->minute = t->tm_min;
	rt_buf->second = t->tm_sec;
	return 0;
#endif
}

/* md_df: (Delete File)
 *
 * This function deletes the specified file, and returns true (1) if the
 * operation was successful.  This is used to delete saved-game files
 * after restoring games from them.
 *
 * Again, this function is not strictly necessary, and can be stubbed
 * by simply returning 1.  In this case, saved-game files will not be
 * deleted and can be replayed.
 */

boolean
md_df(fname)
char *fname;
{
#ifdef _WIN32
    wchar_t *w = win_path(fname);
    int rc;
    if (!w) return 0;
    rc = _wunlink(w);
    free(w);
    return rc == 0;
#else
	if (unlink(fname)) {
		return(0);
	}
	return(1);
#endif
}

/* Use a new file in the destination directory. Exclusive creation prevents
 * accidentally truncating an existing file (including another game's temp).
 * No directory is created here. The caller owns the stream and temp path. */
FILE *md_temp_file(const char *dest, char *temp, size_t capacity)
{
    const char *slash = strrchr(dest, '/');
    size_t prefix;
    unsigned int attempt;
    static unsigned int sequence;
#ifdef _WIN32
    const char *backslash = strrchr(dest, '\\');
    unsigned long pid = GetCurrentProcessId();
    if (backslash && (!slash || backslash > slash)) slash = backslash;
#else
    unsigned long pid = (unsigned long)getpid();
#endif
    prefix = slash ? (size_t)(slash - dest + 1) : 0;
#ifdef _WIN32
    if (!prefix && dest[0] && dest[1] == ':') prefix = 2;
#endif
    if (!*dest || (slash && !slash[1]) || prefix >= capacity) { errno = EINVAL; return NULL; }
    memcpy(temp, dest, prefix);
    for (attempt = 0; attempt < 128; ++attempt) {
        int fd, n;
        FILE *fp;
        n = snprintf(temp + prefix, capacity - prefix, ".rogue-tmp-%lu-%u", pid, ++sequence);
        if (n < 0 || (size_t)n >= capacity - prefix) { errno = ENAMETOOLONG; return NULL; }
#ifdef _WIN32
        {
            wchar_t *w = win_path(temp);
            if (!w) return NULL;
            fd = _wopen(w, _O_RDWR | _O_CREAT | _O_EXCL | _O_BINARY, _S_IREAD | _S_IWRITE);
            free(w);
        }
#else
        fd = open(temp, O_RDWR | O_CREAT | O_EXCL, 0600);
#endif
        if (fd < 0) { if (errno == EEXIST) continue; return NULL; }
#ifdef _WIN32
        fp = _fdopen(fd, "w+b");
        if (!fp) _close(fd);
#else
        fp = fdopen(fd, "w+b");
        if (!fp) close(fd);
#endif
        if (!fp) md_df(temp);
        return fp;
    }
    errno = EEXIST;
    return NULL;
}

int md_replace_file(const char *temp, const char *dest)
{
#ifdef _WIN32
    wchar_t *a = win_path(temp), *b = win_path(dest);
    BOOL ok = a && b && MoveFileExW(a, b, MOVEFILE_REPLACE_EXISTING);
    free(a);
    free(b);
    return ok ? 0 : -1;
#else
    return rename(temp, dest);
#endif
}

/* Expand only a home-relative path, consistently for save and restore. */
int md_expand_path(const char *path, char *out, size_t capacity)
{
    const char *home = NULL;
    if (path[0] == '~' && (path[1] == '/' || path[1] == 0
#ifdef _WIN32
        || path[1] == '\\'
#endif
        )) {
        home = md_getenv("HOME");
        if (!home || !*home) return -1;
        ++path;
    }
    if ((home ? strlen(home) : 0) + strlen(path) >= capacity) return -1;
    if (home) { strcpy(out, home); strcat(out, path); }
    else strcpy(out, path);
    return 0;
}

/* md_gln: (Get login name)
 *
 * This routine returns the login name of the user.  This string is
 * used mainly for identifying users in score files.
 *
 * A dummy string may be returned if you are unable to implement this
 * function, but then the score file would only have one name in it.
 */

char *
md_gln()
{
#ifdef _WIN32
    char *t = md_getenv("USERNAME");
    if (!t || !*t) t = md_getenv("USER");
    if (!t || !*t)
#ifdef JAPAN
        t = "戦士";
#else
        t = "Fighter";
#endif
    return t;
#elif defined(UNIX)
	char *getlogin();
	char *t;

	t = getlogin();
	if (!t || !*t)
		t = md_getenv("USER");
	if (!t || !*t)
#ifdef JAPAN
		t = "戦士";
#else
		t = "Fighter";
#endif
	return(t);
#endif /* UNIX */

}

/* md_sleep:
 *
 * This routine causes the game to pause for the specified number of
 * seconds.
 *
 * This routine is not necessary at all, and can be stubbed with no ill
 * effects.
 */

md_sleep(nsecs)
int nsecs;
{
#ifdef _WIN32
    if (nsecs > 0) Sleep((DWORD)nsecs * 1000U);
    md_poll_interrupt();
#else
	(void) sleep(nsecs);
#endif
}

/* md_delay_msecs:
 *
 * Short animation delay used by the macOS/UTF-8 port.  The old game
 * often refreshed intermediate frames for running, thrown objects,
 * magic missiles, and dragon flame; modern terminals are fast enough
 * that those frames are otherwise almost invisible.
 */

md_delay_msecs(msecs)
int msecs;
{
#ifdef _WIN32
    if (msecs > 0) Sleep((DWORD)msecs);
    md_poll_interrupt();
#elif defined(UNIX)
	struct timeval tv;

	if (msecs <= 0) {
		return;
	}
	tv.tv_sec = msecs / 1000;
	tv.tv_usec = (msecs % 1000) * 1000;
	(void) select(0, (fd_set *)0, (fd_set *)0, (fd_set *)0, &tv);
#else
	msecs = msecs;
#endif
}


/* md_getenv()
 *
 * This routine gets certain values from the user's environment.  These
 * values are strings, and each string is identified by a name.  The names
 * of the values needed, and their use, is as follows:
 *
 *   TERMCAP
 *     The name of the users's termcap file, NOT the termcap entries
 *     themselves.  This is used ONLY if the program is compiled with
 *     CURSES defined (-DCURSES).  Even in this case, the program need
 *     not find a string for TERMCAP.  If it does not, it will use the
 *     default termcap file as returned by md_gdtcf();
 *   TERM
 *     The name of the users's terminal.  This is used ONLY if the program
 *     is compiled with CURSES defined (-DCURSES).  In this case, the string
 *     value for TERM must be found, or the routines in curses.c cannot
 *     function, and the program will quit.
 *   ROGUEOPTS
 *     A string containing the various game options.  This need not be
 *     defined.
 *   HOME
 *     The user's home directory.  This is only used when the user specifies
 *     '~' as the first character of a saved-game file.  This string need
 *     not be defined.
 *
 * If your system does not provide a means of searching for these values,
 * you will have to do it yourself.  None of the values above really need
 * to be defined except TERM when the program is compiled with CURSES
 * defined.  In this case, as a bare minimum, you can check the 'name'
 * parameter, and if it is "TERM" find the terminal name and return that,
 * else return zero.  If the program is not compiled with CURSES, you can
 * get by with simply always returning zero.  Returning zero indicates
 * that their is no defined value for the given string.
 */

char *
md_getenv(name)
char *name;
{
#ifdef _WIN32
    /* The callers consume the returned string before the next md_getenv. */
    static char *value;
    wchar_t *wname = win_wide(name);
    const wchar_t *wvalue;
    free(value);
    value = NULL;
    if (!wname) return NULL;
    wvalue = _wgetenv(wname);
    if ((!wvalue || !*wvalue) && !strcmp(name, "HOME"))
        wvalue = _wgetenv(L"USERPROFILE");
    value = win_utf8(wvalue);
    free(wname);
    return value;
#else
	char *getenv();

	return getenv(name);
#endif
}

/* md_malloc()
 *
 * This routine allocates, and returns a pointer to, the specified number
 * of bytes.  This routines absolutely MUST be implemented for your
 * particular system or the program will not run at all.  Return zero
 * when no more memory can be allocated.
 */

char *
md_malloc(n)
int n;
{
	return (char *) malloc(n);
}

/* md_gseed() (Get Seed)
 *
 * This function returns a seed for the random number generator (RNG).  This
 * seed causes the RNG to begin generating numbers at some point in it's
 * sequence.  Without a random seed, the RNG will generate the same set
 * of numbers, and every game will start out exactly the same way.  A good
 * number to use is the process id, given by getpid() on most UNIX systems.
 *
 * You need to find some single random integer, such as:
 *   process id.
 *   current time (minutes + seconds) returned from md_gct(), if implemented.
 *   
 * It will not help to return "get_rand()" or "rand()" or the return value of
 * any pseudo-RNG.  If you don't have a random number, you can just return 1,
 * but this means your games will ALWAYS start the same way, and will play
 * exactly the same way given the same input.
 */

md_gseed()
{
#ifdef _WIN32
    return (int)GetCurrentProcessId();
#elif defined(UNIX)
	return(getpid());
#endif /* UNIX */

}

/* md_exit():
 *
 * This function causes the program to discontinue execution and exit.
 * This function must be implemented or the program will continue to
 * hang when it should quit.
 */

md_exit(status)
int status;
{
#ifdef _WIN32
    extern boolean save_is_interactive;
    INPUT_RECORD rec;
    DWORD got;
    if (win_standalone && !win_score_ack && save_is_interactive &&
        !InterlockedCompareExchange(&win_close_pending, 0, 0)) {
#ifdef JAPAN
        putstr("スペースキーを押すと終了します。\r\n");
#else
        putstr("Press SPACE to exit.\r\n");
#endif
        fflush(stdout);
        md_slurp();
        while (!InterlockedCompareExchange(&win_close_pending, 0, 0)) {
            DWORD wait = WaitForSingleObject(win_in, 50);
            if (wait == WAIT_TIMEOUT) continue;
            if (wait != WAIT_OBJECT_0 || !ReadConsoleInputW(win_in, &rec, 1, &got)) break;
            if (got && rec.EventType == KEY_EVENT && rec.Event.KeyEvent.bKeyDown &&
                rec.Event.KeyEvent.uChar.UnicodeChar == L' ') break;
        }
    }
#endif
#ifndef ORIGINAL
	if (*org_dir)
		md_chdir(org_dir);
#endif
	exit(status);
}

/* If you have a viable curses/termlib library, then use it and don't bother
 * implementing the routines below.  And don't compile with -DCURSES.
 */

#ifdef CURSES


md_reset_signals()
{
#ifdef _WIN32
    InterlockedExchange(&win_interrupt_enabled, 0);
    InterlockedExchange(&win_interrupt_pending, 0);
#elif defined(UNIX)
	signal(SIGINT, SIG_DFL);
	signal(SIGQUIT, SIG_DFL);
	signal(SIGHUP, SIG_DFL);
	signal(SIGTERM, SIG_DFL);
#endif /* UNIX */
}

/* md_cbreak_no_echo_nonl:
 *
 * This routine sets up some terminal characteristics.  The tty-driver
 * must be told to:
 *   1.)  Not echo input.
 *   2.)  Transmit input characters immediately upon typing. (cbreak mode)
 *   3.)  Move the cursor down one line, without changing column, and
 *        without generating a carriage-return, when it
 *        sees a line-feed.  This is only necessary if line-feed is ever
 *        used in the termcap 'do' (cursor down) entry, in which case,
 *        your system should must have a way of accomplishing this.
 *
 * When the parameter 'on' is true, the terminal is set up as specified
 * above.  When this parameter is false, the terminal is restored to the
 * original state.
 *
 * Raw mode should not to be used.  Keyboard signals/events/interrupts should
 * be sent, although they are not strictly necessary.  See notes in
 * md_heed_signals().
 *
 * This function must be implemented for rogue to run properly if the
 * program is compiled with CURSES defined to use the enclosed curses
 * emulation package.  If you are not using this, then this routine is
 * totally unnecessary.
 * 
 * Notice that information is saved between calls.  This is used to
 * restore the terminal to an initial saved state.
 *
 */

md_cbreak_no_echo_nonl(on)
boolean on;
{
#ifdef _WIN32
    DWORD mode;
    if (on) {
        if (win_has_out && !win_enable_output()) {
            fputs("Cannot enable Windows VT output.\n", stderr);
            exit(1);
        }
        if (win_has_in) {
            mode = win_in_mode & ~(ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT |
                    ENABLE_PROCESSED_INPUT | ENABLE_QUICK_EDIT_MODE | ENABLE_VIRTUAL_TERMINAL_INPUT |
                    ENABLE_MOUSE_INPUT | ENABLE_WINDOW_INPUT);
            mode |= ENABLE_EXTENDED_FLAGS;
            if (!SetConsoleMode(win_in, mode)) {
                fputs("Cannot enable Windows console input.\n", stderr);
                exit(1);
            }
        }
        win_active = 1;
    } else if (win_active) {
        if (win_has_in) SetConsoleMode(win_in, win_in_mode);
        /* Keep UTF-8 output active for cleanup text and the exit prompt.
         * The original code page is restored on process exit. */
        if (win_has_out) SetConsoleMode(win_out, win_out_mode);
        win_active = 0;
    }
#elif defined(UNIX)
	static struct termios tty_save;
	static int saved = 0;
	struct termios tty;

	if (on) {
		if (!saved) {
			tcgetattr(0, &tty_save);
			saved = 1;
		}
		tty = tty_save;
		tty.c_lflag &= ~(ICANON | ECHO);
		tty.c_iflag &= ~(ICRNL | IXON);
		tty.c_oflag &= ~(OPOST);
		tty.c_cc[VMIN] = 1;
		tty.c_cc[VTIME] = 0;
		tcsetattr(0, TCSAFLUSH, &tty);
	} else if (saved) {
		tcsetattr(0, TCSAFLUSH, &tty_save);
	}
#endif /* UNIX */

}

/* md_gdtcf(): (Get Default Termcap File)
 *
 * This function is called ONLY when the program is compiled with CURSES
 * defined.  If you use your system's curses/termlib library, this function
 * won't be called.  On most UNIX systems, "/etc/termcap" suffices.
 *
 * If their is no such termcap file, then return 0, but in that case, you
 * must have a TERMCAP file returned from md_getenv("TERMCAP").  The latter
 * will override the value returned from md_gdtcf().  If the program is
 * compiled with CURSES defined, and md_gdtcf() returns 0, and
 * md_getenv("TERMCAP") returns 0, the program will have no terminal
 * capability information and will quit.
 */

char *
md_gdtcf()
{
#ifdef _WIN32
    return NULL;
#elif defined(UNIX)
	return("/etc/termcap");
#endif /* UNIX */
}

/* md_tstp():
 *
 * This function puts the game to sleep and returns to the shell.  This
 * only applies to UNIX 4.2 and 4.3.  For other systems, the routine should
 * be provided as a do-nothing routine.  md_tstp() will only be referenced
 * in the code when compiled with CURSES defined.
 *
 */

md_tstp()
{
#ifdef UNIX
#endif /* UNIX */
}

#endif /* CURSES */
