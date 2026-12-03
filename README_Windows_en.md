# Rogue Clone II Japanese Edition 1.3 UTF-8 port — Windows

A UTF-8 port of Jun Ohta's MS-DOS Rogue Clone II Japanese Edition 1.3
for modern terminals.

## Getting started

Intended for x64 Windows 11 or Windows 10 with Windows Terminal available.
Extract the entire ZIP to a writable folder. Windows Terminal is recommended
as the default terminal application. Use a font that supports the required
Japanese characters and emoji.

- `rogue-c2.exe` — Japanese (color and multiple scores per player)
- `rogue-c2-en.exe` — English (color and multiple scores per player)
- `rogue-c2-original.exe` — Original-style English (no color; best score per player)

Double-click `rogue-c2.exe` for normal Japanese play. No external curses
library, MSYS2 installation or compiler is needed to run the binaries.
The language is selected by the executable; it cannot be changed in-game.

To start from PowerShell in Windows Terminal, change to the extracted folder:

```powershell
.\rogue-c2.exe
```

The game screen is 80 columns by 24 rows. A standalone launch attempts to
resize the terminal. For an existing shell or when resizing is unavailable,
set the terminal to at least 80 by 24 manually. Legacy ConsoleHost and
other terminals are not guaranteed to work.

## Basic controls

h/j/k/l: left/down/up/right; y/u/b/n: diagonal movement; i: inventory;
s: search; S: save and exit; Q: quit. In the Japanese and English builds,
? opens help and o opens options. Commands are case-sensitive.
Press SPACE to acknowledge the final score screen.

## Saved games and scores

Use S and confirm the filename with Enter to save and exit.
If left unchanged, the default save filename is used.

Examples in PowerShell:

```powershell
.\rogue-c2.exe -r
.\rogue-c2.exe .\rogue-c2.save
.\rogue-c2.exe -s
.\rogue-c2.exe .\rogue-c2.esave
```

`-r` restores the default normal save (or the filename specified by the file
option). In the original-style build, use the explicit filename instead of `-r`.
In normal play, a successfully restored save file is deleted. Closing the window attempts
an emergency save at a safe command boundary, but this depends on terminal
and OS notifications. Use S for normal saving.

By default, generated files are stored in the working directory. Each
executable has its own compiled-in base name:

```text
rogue-c2.save    Normal saved game
rogue-c2.esave   Emergency saved game
rogue-c2.scores  Score records
rogue-c2.screen  Screen dump (Ctrl-D; X in the original-style build)
```

The English and original-style builds use `rogue-c2-en` and `rogue-c2-original`
respectively. Back up these files before updating. Save compatibility across
operating systems, ABIs and different build variants is not guaranteed.

## ROGUEOPTS environment variable

Example in PowerShell (current shell only):

```powershell
$env:ROGUEOPTS = 'name=Player,fruit=apple,color,passgo,nojump'
.\rogue-c2-en.exe
```

### Using ROGUEOPTS when double-clicking an executable

Register `ROGUEOPTS` as a Windows user environment variable to apply your
settings when double-clicking an executable in File Explorer, without
having to open PowerShell first.

1. Search the Start menu for "environment variables" and open
   "Edit environment variables for your account". If you open
   "Edit the system environment variables" instead, click
   "Environment Variables...".
2. Under "User variables" (the upper section), click "New...".
   If `ROGUEOPTS` already exists, select it and click "Edit..." instead.
3. Enter the variable name and value, for example:

   ```text
   Variable name:  ROGUEOPTS
   Variable value: name=Player,fruit=apple,color,passgo,nojump
   ```

   Enter the value on one line, without surrounding quotation marks
   (' or "). Change the player name, favorite fruit and options as desired.
4. Click OK to close all the settings dialogs.
5. Double-click `rogue-c2-en.exe`. If the settings are not applied, sign out
   of Windows and sign back in, then start the game again. Existing game
   and terminal processes do not pick up the changes.

The registered settings persist for future launches. To change or clear
these settings, edit or delete `ROGUEOPTS` in the same User variables dialog.
Other Rogue executables launched under the same user also inherit this
variable; use options supported by the executable you intend to run.
`Remove-Item Env:ROGUEOPTS` clears the variable only in the current PowerShell
session; it does not remove the registered user environment variable.

### Option syntax

Separate options with commas; values can be assigned with = or :.
Boolean options use forms such as `color / nocolor`.

Japanese and English build defaults:

- `askquit` — Confirm quitting (on)
- `jump` — Skip intermediate running frames (off)
- `passgo` — Follow turns in passages (on)
- `tombstone` — Display tombstone on death (on)
- `color` — Color display (on)
- `map` — Wall etc., floor, monster, item etc., player colors (cbmyg)
- `name` — Player name (login name by default)
- `fruit` — Favorite fruit (Japanese: こけもも; English: slime-mold)
- `file` — Normal save filename
- `directory` — Game directory (must already exist)

Map colors are w/r/g/y/b/m/c (white/red/green/yellow/blue/magenta/cyan).
Uppercase letters are brighter, for example `map=cbmyg` is the default map.
Example absolute save path: `file=C:/Users/Player/Rogue/rogue-c2.save`.
Relative normal save and restore paths are based on the startup directory.
The directory option changes the game working directory, including score
storage, but does not change the base for normal saved games.
The original-style build has no passgo, color, map, directory or tombstone
option; use skull instead of tombstone. Its jump option defaults to on.

## Building from source

Obtain the source distribution separately. In an MSYS2 UCRT64 shell:

```sh
pacman -S --needed make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-binutils zip
make CC=gcc PROG=rogue-c2
```

To create the Windows distribution ZIP:

```sh
make dist.win CC=gcc
```

This creates `dist/rogue-c2-windows.zip` containing the three executables,
Japanese and English Windows READMEs, `ROGUE.txt`, `LICENSE.txt` and `original-docs/`, without modifying
ordinary builds or player data. For cross-compilation from Linux, specify
an x64 MinGW-w64 compiler with `WIN_CC` or CC.
Use native Windows paths such as `C:/Users/...` for `FILEDIR`; convert MSYS2
paths using `cygpath -m`. `DESTDIR` with a drive-qualified `FILEDIR` is unsupported.
A writable NTFS location is recommended. Combined emoji, flag emoji and
grapheme-cluster display or deletion are outside the scope of this port.
The distribution README files (`.txt`) are generated automatically from
the Markdown source files (`.md`).

See `LICENSE.txt` for license and copyright notices.

`ROGUE.txt` is the Japanese gameplay guide adapted from the original ROGUE.DOC for this port.

The original distribution terms and all five original documents are included in `original-docs/`.
Jun Ohta’s original copyright terms can be read in `original-docs/utf8/README.DOC.txt`.
The original documents describe the MS-DOS edition and may differ from this port.
