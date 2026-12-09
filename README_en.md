# Rogue Clone II Japanese Edition 1.3 UTF-8 Port

Port release: 002

[日本語](README.md)

This directory contains a macOS, Linux and Windows port of the source code of the MS-DOS “Rogue Clone II Japanese Edition 1.3” created by Jun Ohta. The Japanese strings in the original source were converted to UTF-8, and the old DOS/termcap-style screen layer was replaced with a small ANSI terminal layer that understands UTF-8 display widths.

The port release number is separate from the original version number. The in-game `v` command retains the original version display.

## Requirements

This source is intended to use the standard C compiler provided by the environment on both macOS and typical Linux systems. The Makefile uses `CC ?= cc`, so `make` normally uses the system's default `cc`. You can still specify a compiler explicitly, for example with `make CC=clang` or `make CC=gcc`.

On macOS, Xcode Command Line Tools are required. If they are not installed, run the following command in Terminal:

```sh
xcode-select --install
```

On Linux, install the development packages that provide a C compiler and `make` for your distribution. For example, on Debian/Ubuntu systems:

```sh
sudo apt install build-essential
```

On Fedora-style systems, use something like:

```sh
sudo dnf install gcc make
```

For Japanese display and input, the terminal and locale must use UTF-8. Check that the output of the `locale` command contains `UTF-8` or `utf8`.

## Windows edition

See [README_Windows_en.md](README_Windows_en.md) (Japanese: [README_Windows_ja.md](README_Windows_ja.md)) for Windows usage, MSYS2 UCRT64 builds and creating the distribution ZIP. This README covers macOS and Linux.

## Build configuration with configure

The source can still be built with the Makefile alone, but for distribution builds or multiple build variants, the small hand-written `configure` script can generate `config.mk`. It does not generate Makefile or config.h.

To create the default configuration:

```sh
./configure
make clean
make
```

To set the executable name:

```sh
./configure --program=roguec2j
make clean
make
```

Examples for English and ORIGINAL builds:

```sh
./configure --default-language=en --program=roguec2e
make clean
make

./configure --original --program=roguec2-original
make clean
make
```

Main options:

```text
--prefix=DIR                   Installation prefix [/usr/local]
--exec-prefix=DIR              Executable prefix [$(prefix)]
--bindir=DIR                   Executable directory [$(exec_prefix)/bin]
--docdir=DIR                   Documentation directory [$(datarootdir)/doc/$(PROGRAM)]
--program=NAME                 Program name [rogue]
--file-dir=DIR                 Directory for local generated files
--save-file=FILE               Default save file [$(PROGRAM).save]
--score-file=FILE              Default score file [$(PROGRAM).scores]
--esave-file=FILE              Emergency save file [$(PROGRAM).esave]
--screen-file=FILE             Screen dump file [$(PROGRAM).screen]
--default-language=LANG        Build language: ja or en [ja]
--japanese                     Compatibility alias for --default-language=ja
--english                      Compatibility alias for --default-language=en
--original                     Build the original-style English version without color or TOPSCO
--enable-color                 Enable color support [default]
--disable-color                Disable color support
--enable-topsco                Keep multiple scores from the same player [default]
--disable-topsco               Keep only the best score per player
--cc=CC                        Set C compiler [cc or $CC]
```

The environment variables `CC`, `CFLAGS`, `CPPFLAGS`, `LDFLAGS`, and `LDLIBS` are honored. `DESTDIR` is honored by `make install`.

You can also use `make english` or `make original` without running `configure`.

## Build

Changing the compiler, language, build options, executable name, or generated file paths automatically rebuilds the required objects. Builds with unchanged settings remain incremental.

If you have run `./configure`, the build follows the generated `config.mk`. Otherwise, the default build is the Japanese UTF-8 build. It normally uses the environment's standard C compiler, `cc`:

```sh
make
```

To select a compiler explicitly, use for example:

```sh
make CC=clang
make CC=gcc
```

You can also select the English branch with an explicit target:

```sh
make english
```

`make english` builds the same macOS/POSIX ANSI color, TOPSCO, and UTF-8 terminal/input layer without `-DJAPAN`, so the English message branch is used.

The resulting executable is, by default:

```sh
./rogue
```

## Install

On both macOS and Linux, you can install the built executable and documentation with `make install`. To avoid naming conflicts with other versions of Rogue, for example:

```sh
./configure --program=roguec2j
make
sudo make install
```

The default installation paths are listed below for this example, which uses `--program=roguec2j`:

- Executable: `/usr/local/bin/roguec2j`
- README files, `ROGUE.txt`, `LICENSE.txt` and `original-docs/`: `/usr/local/share/doc/roguec2j/`

Without `--program`, the default executable name is `rogue`. The installation paths can be changed with options such as `--prefix`, `--bindir` and `--docdir`.

After installation, if the executable directory is included in your `PATH`, you can start the game from any directory with:

```sh
roguec2j
```

### Install without administrator privileges

To install under your home directory, for example:

```sh
./configure --prefix="$HOME/.local" --program=roguec2j
make
make install
```

If `$HOME/.local/bin` is not included in your `PATH`, add it as follows. To keep the setting for future shell sessions, add the same line to your shell's startup file (such as `~/.zshrc` for zsh).

```sh
export PATH="$HOME/.local/bin:$PATH"
```

### Staged installation for packaging

Use `DESTDIR` when building packages:

```sh
./configure --prefix=/usr --program=roguec2j
make clean
make
make DESTDIR=/tmp/pkgroot install
```

## Uninstall

From the same source directory, with the same configuration used for installation, run:

```sh
sudo make uninstall
```

If you installed without administrator privileges, omit `sudo`:

```sh
make uninstall
```

If you supplied make-time arguments such as `PROGRAM`, `PROG`, `prefix` or `DESTDIR` during installation, supply the same arguments when uninstalling.

The installed executable, README files, `ROGUE.txt`, `LICENSE.txt` and original documentation are removed. Normal save files, emergency save files, score files and screen dumps are not deleted.

## Program name and local file names

The executable name can be changed at build time with `PROGRAM` or `PROG`. `PROG` is a short alias for `PROGRAM`. The local save, score, emergency-save, and screen-dump files use the same base name.

Example:

```sh
make clean
make PROGRAM=roguec2j-ja
./roguec2j-ja
```

The short alias can be used in the same way.

```sh
make clean
make PROG=roguec2j-ja
./roguec2j-ja
```

This creates or uses local files such as:

```text
roguec2j-ja.scores
roguec2j-ja.save
roguec2j-ja.esave
roguec2j-ja.screen
```

`FILEDIR` places the default generated files under one directory. This directory is not created automatically by a normal `make` or at runtime. It is created only by `make install` when `FILEDIR` is set.

```sh
make PROGRAM=roguec2j FILEDIR="$HOME/.roguec2j"
```

The short alias can be used in the same way.

```sh
make PROG=roguec2j FILEDIR="$HOME/.roguec2j"
```

This uses the following default files:

```text
$HOME/.roguec2j/roguec2j.scores
$HOME/.roguec2j/roguec2j.save
$HOME/.roguec2j/roguec2j.esave
$HOME/.roguec2j/roguec2j.screen
```

`SAVEFILE`, `SCOREFILE`, `ESAVEFILE`, and `SCREENFILE` can override the individual file names. Individual file settings take precedence over `FILEDIR` defaults:

```sh
make PROGRAM=roguec2j FILEDIR="$HOME/.roguec2j" SCOREFILE=$HOME/.roguec2j/roguec2j.scr
```

`PROGRAM` / `PROG` can be combined with the English and original-style targets:

```sh
make english PROGRAM=roguec2-en
make original PROGRAM=roguec2-original
make english PROG=roguec2-en
make original PROG=roguec2-original
```

If both are specified, `PROGRAM` takes precedence. Use a simple shell-safe filename for `PROGRAM` / `PROG`; spaces and path separators are not intended to be used here. The runtime `file:` option can still override the normal save-file name.

## Japanese UTF-8 input

This port calls `setlocale(LC_ALL, "")`, and the bundled terminal layer treats UTF-8 as character units for display and input editing. Japanese player names, favorite fruit names, save filenames, and item call names can be typed as UTF-8 text.

Example:

```sh
ROGUEOPTS='name:ブルー・ミーニー,fruit:りんご' ./rogue
```

In text input fields:

- Backspace / Delete delete one UTF-8 character at a time.
- Ctrl-U clears the current input line.
- Long input fields show the end of the text without truncating the input.
- Emoji display widths depend on the terminal.
  Combining characters, compound emoji and flag emoji are not supported as
  single display/editing units.
- In text input and acknowledgement prompts, the cursor is shown while Rogue is waiting for keyboard input, then hidden again while the map is being redrawn.

## Quit confirmation

On macOS and Linux, quitting via Ctrl-\ (SIGQUIT) always requires confirmation. The Q command continues to require confirmation as before.

## Color support

This port enables the MS-DOS edition’s `COLOR` option on macOS/POSIX. The old attribute values are translated to ANSI color escape sequences, so it works in Terminal.app, iTerm2, and other ANSI-compatible terminals.

Color is enabled by default. While color is enabled, the port sets the game screen background to black and explicitly sets ordinary, non-map text to white. The black background is requested as ANSI 256-color color 16. This avoids black-on-black message/status text with light terminal profiles and prevents black-background cells from appearing as dark gray in some terminals.

You can disable color with:

```sh
ROGUEOPTS='nocolor' ./rogue
```

The original `map` option is also available. It controls the five color classes used by the map:

1. walls / doors / corridors: `-|#+`
2. floor: `.`
3. monsters: `A`-`Z`
4. objects / traps / stairs and similar symbols: `%!?/=)]^*:,`
5. the player character

The default is:

```sh
ROGUEOPTS='map:cbmyg' ./rogue
```

The color letters are:

- `w` white/default
- `r` red
- `g` green
- `y` yellow
- `b` blue
- `m` magenta
- `c` cyan
- uppercase letters request bright variants, for example `W`, `R`, `G`, `Y`, `B`, `M`, and `C`

The in-game option screen opened with `o` also shows the `color` and `map` options.

## Save and score files

`TOPSCO` is enabled by default in the Makefile. Scores are therefore kept as a simple top-ten list, and multiple scores by the same player name can remain as separate entries.

By default, the score file is stored in the current working directory as:

```sh
./rogue.scores
```

If you build with `PROGRAM=roguec2j-ja` or `PROG=roguec2j-ja`, the score file becomes:

```sh
./roguec2j-ja.scores
```

To place generated files under a specific directory, use `./configure --file-dir=DIR` or `make FILEDIR=DIR`. This directory is not created automatically by a normal `make` or at runtime. It is created only by `make install` when `FILEDIR` / `--file-dir` is set.

```sh
./configure --program=roguec2j --file-dir="$HOME/.roguec2j"
make clean
make
```

The runtime `directory:` option still changes to a directory during startup, but relative normal save and restore paths are based on the startup directory. `FILEDIR` / `--file-dir` is the recommended build-time setting for distribution builds. The port no longer falls back to `~/rogue.scores` when `directory:` is not specified.

Other local files such as `rogue.save`, `rogue.esave`, and `rogue.screen` are kept in the working directory by default. When `PROGRAM` / `PROG` or `FILEDIR` is changed, these names or locations change with it.

Save, score and screen dump files are written to a temporary file in the destination directory and replaced only after writing and closing succeed. Write access to the directory is required. If the top message row contains non-ASCII text, its visible UTF-8 content is appended to the existing save data. Normal saves restore the filename; emergency saves restore the last visible message. Legacy saves on the same OS/ABI remain readable, but previously lost characters cannot be recovered. Older versions cannot read saves containing the extension. ASCII-only save rows and the score format are unchanged. Screen dumps are UTF-8 text with LF line endings. Concurrent writes to a shared score file are not supported.

## Removed compatibility branches

This maintained UTF-8 port has been simplified for the current target. Old compatibility branches for MS-DOS, LSI C, Turbo C, BSD 4.2/System V terminal differences, and similar obsolete build environments have been removed.

The only historical compatibility switch intentionally kept is `ORIGINAL`, because some source sections still use it to distinguish the original rule set from the Japanese/extended behavior.

The useful gameplay and display options from the MS-DOS branch, especially `color` and `map`, remain available through the macOS/POSIX ANSI terminal layer.

## Animation and cursor behavior

This port follows the behavior used in the newer Rogue 5.4 ports: running, thrown objects, magic missiles, and dragon flame are refreshed one frame at a time with a short 30 ms delay so the movement is visible on modern fast terminals. If the `jump` option is enabled, running skips the per-step refresh and delay just as before.

When color is enabled, the real terminal cursor is not shown at the player position during normal command input. It is still shown for text input, option editing, and space-key acknowledgement prompts where the cursor is useful.

## Original-style build

To build an English version closer to the original Clone II behavior, use:

```sh
make clean
make original
```

This target enables the source-level `ORIGINAL` branch and disables color support and TOPSCO. The macOS/POSIX, UTF-8 terminal/input, and score-file fixes remain in place. The normal build remains the recommended build for regular play.

## Clean

```sh
make clean
```

This removes executables and object files. Neither `make clean` nor `make distclean` removes save, score, emergency-save, or screen dump files, including when `FILEDIR` / `--file-dir` or individual file names are specified.

To also remove `config.mk` and `config.log` created by `configure`, use:

```sh
make distclean
```

## License

For license and attribution information, see `LICENSE.txt`.

[ROGUE.txt](ROGUE.txt) is the Japanese gameplay guide adapted from the original ROGUE.DOC for this port.

The original distribution terms and all five original documents are included in `original-docs/`.
Jun Ohta’s original copyright terms can be read in `original-docs/utf8/README.DOC.txt`.
The original documents describe the MS-DOS edition and may differ from this port.
