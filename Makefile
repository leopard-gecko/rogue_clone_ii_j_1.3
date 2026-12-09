# Makefile for Rogue Clone II Japanese Edition 1.3 UTF-8 port
# The checked-in Makefile can be used directly.  The optional ./configure
# helper writes config.mk, which is included below when present.

-include config.mk

# PROGRAM is the canonical executable name.  PROG is a short make-time alias.
PROGRAM ?= rogue
ifneq ($(strip $(PROG)),)
ifneq ($(origin PROGRAM), command line)
PROGRAM := $(PROG)
endif
endif
FILEDIR ?=

CC ?= cc
# Do not use uname: MSYS2 is a POSIX shell, but its UCRT64 compiler
# targets native Windows. A cross compiler is detected the same way.
CC_TARGET := $(shell $(CC) -dumpmachine 2>/dev/null)
ifneq ($(findstring mingw,$(CC_TARGET)),)
EXEEXT = .exe
PROGRAM_STEM = $(patsubst %.exe,%,$(PROGRAM))
PLATFORM_DEFS = -D_WIN32_WINNT=0x0A00
PLATFORM_LDFLAGS = -municode
# Native UCRT64 and prefixed cross toolchains both provide windres.
WINDRES ?= $(if $(shell command -v $(CC_TARGET)-windres 2>/dev/null),$(CC_TARGET)-windres,windres)
RESOURCE_OBJ = rogue-c2-icon.o
else
EXEEXT =
PROGRAM_STEM = $(PROGRAM)
PLATFORM_DEFS = -D_XOPEN_SOURCE=700 -DUNIX
PLATFORM_LDFLAGS =
endif
TARGET = $(PROGRAM_STEM)$(EXEEXT)

# Default local files follow PROGRAM.  If FILEDIR is set, the defaults are
# placed under that directory unless each file is overridden explicitly.
ifneq ($(strip $(FILEDIR)),)
SAVEFILE ?= $(FILEDIR)/$(PROGRAM_STEM).save
SCOREFILE ?= $(FILEDIR)/$(PROGRAM_STEM).scores
ESAVEFILE ?= $(FILEDIR)/$(PROGRAM_STEM).esave
SCREENFILE ?= $(FILEDIR)/$(PROGRAM_STEM).screen
else
SAVEFILE ?= $(PROGRAM_STEM).save
SCOREFILE ?= $(PROGRAM_STEM).scores
ESAVEFILE ?= $(PROGRAM_STEM).esave
SCREENFILE ?= $(PROGRAM_STEM).screen
endif

CFLAGS ?= $(BASE_CFLAGS)
CPPFLAGS ?=
LDFLAGS ?=
LDLIBS ?=

# Backward-compatible uppercase aliases.
ifdef PREFIX
prefix := $(PREFIX)
endif
ifdef BINDIR
bindir := $(BINDIR)
endif

DESTDIR ?=
prefix ?= /usr/local
exec_prefix ?= $(prefix)
datarootdir ?= $(prefix)/share
datadir ?= $(datarootdir)
bindir ?= $(exec_prefix)/bin
docdir ?= $(datarootdir)/doc/$(PROGRAM)

INSTALL ?= install
MKDIR ?= mkdir -p
RM ?= rm -f
RMDIR ?= rmdir

ifneq ($(strip $(FILEDIR)),)
INSTALL_FILEDIR = $(if $(filter /%,$(FILEDIR)),$(DESTDIR)$(FILEDIR),$(FILEDIR))
endif

WARN_CFLAGS = -Wall -Wextra \
          -Wno-implicit-int -Wno-implicit-function-declaration -Wno-return-type \
          -Wno-int-conversion -Wno-incompatible-pointer-types -Wno-parentheses \
          -Wno-unused-parameter -Wno-pointer-sign -Wno-missing-parameter-type \
          -Wno-return-mismatch -Wno-builtin-declaration-mismatch -Wno-missing-field-initializers -Wno-implicit-fallthrough -Wno-sign-compare -Wno-deprecated-non-prototype -Wno-self-assign -Wno-unknown-warning-option

BASE_DEFS = $(PLATFORM_DEFS) -DCURSES
COLOR_CFLAGS ?= -DCOLOR
TOPSCO_CFLAGS ?= -DTOPSCO
LANG_CFLAGS ?= -DJAPAN
ORIGINAL_CFLAGS ?=
BASE_CFLAGS ?=
# The legacy source needs GNU89 and unsigned char on every supported platform.
# Keep variant/ABI flags even when the caller supplies CFLAGS (e.g. -O2).
override CFLAGS += -std=gnu89 -funsigned-char -fno-common $(WARN_CFLAGS)
override CPPFLAGS += $(BASE_DEFS) $(LANG_CFLAGS) $(ORIGINAL_CFLAGS) $(COLOR_CFLAGS) $(TOPSCO_CFLAGS)

# Quote both the C literal and the shell argument (paths may contain spaces).
c_string = "$(subst ",\",$(subst \,\\,$(1)))"
shell_quote = '$(subst ','"'"',$(1))'
file_define = $(call shell_quote,-D$(1)=$(call c_string,$(2)))
FILE_CPPFLAGS = $(call file_define,ROGUE_PROGRAM_NAME,$(PROGRAM_STEM)) \
                $(call file_define,ROGUE_FILE_DIR,$(FILEDIR)) \
                $(call file_define,ROGUE_SAVE_FILE,$(SAVEFILE)) \
                $(call file_define,ROGUE_SCORE_FILE,$(SCOREFILE)) \
                $(call file_define,ROGUE_ESAVE_FILE,$(ESAVEFILE)) \
                $(call file_define,ROGUE_SCREEN_FILE,$(SCREENFILE))

override CPPFLAGS += $(FILE_CPPFLAGS)

OBJS = main.o curses.o rogue_utf8.o hit.o init.o invent.o level.o machdep.o message.o \
       monster.o move.o object.o pack.o play.o random.o ring.o room.o save.o score.o \
       spechit.o throw.o trap.o use.o zap.o

ifneq ($(EXEEXT),)
DOCS = README_Windows_ja.md README_Windows_en.md LICENSE.txt ROGUE.txt
else
DOCS = README.md README_en.md LICENSE.txt ROGUE.txt
endif

# Preserve the original distribution documents and their readable UTF-8 copies.
ORIGINAL_DOC_NAMES = MANIFEST README.DOC OPTIONS.DOC ROGUE.DOC ROGUE.MAN
ORIGINAL_DOCS = original-docs/README.txt $(addprefix original-docs/,$(ORIGINAL_DOC_NAMES)) $(addprefix original-docs/utf8/,$(addsuffix .txt,$(ORIGINAL_DOC_NAMES)))

.PHONY: all clean distclean install uninstall reinstall english original FORCE

all: $(TARGET)

# Rebuild when the compiler, variant, file paths, or flags change, even
# without make clean. A stable stamp avoids recompiling unchanged builds.
BUILD_CONFIG = .build-config
$(BUILD_CONFIG): FORCE
	@printf '%s\n' $(call shell_quote,$(CC)) $(call shell_quote,$(CPPFLAGS)) $(call shell_quote,$(CFLAGS)) $(call shell_quote,$(LDFLAGS)) $(call shell_quote,$(PLATFORM_LDFLAGS)) $(call shell_quote,$(LDLIBS)) $(call shell_quote,$(WINDRES)) > "$@.tmp"
	@if cmp -s "$@.tmp" "$@"; then rm -f "$@.tmp"; else mv -f "$@.tmp" "$@"; fi

FORCE:

$(OBJS): $(BUILD_CONFIG) rogue.h rogue_utf8.h

ifneq ($(EXEEXT),)
$(RESOURCE_OBJ): rogue-c2.rc rogue-c2.ico $(BUILD_CONFIG)
	$(WINDRES) -O coff -i rogue-c2.rc -o "$@"
endif

$(TARGET): $(OBJS) $(RESOURCE_OBJ)
	$(CC) $(LDFLAGS) $(PLATFORM_LDFLAGS) -o "$@" $(OBJS) $(RESOURCE_OBJ) $(LDLIBS)

english:
	$(MAKE) clean
	$(MAKE) all LANG_CFLAGS= ORIGINAL_CFLAGS=

original:
	$(MAKE) clean
	$(MAKE) all LANG_CFLAGS= ORIGINAL_CFLAGS="-DORIGINAL" COLOR_CFLAGS= TOPSCO_CFLAGS=

install: $(TARGET)
ifneq ($(EXEEXT),)
ifneq ($(strip $(DESTDIR)),)
ifneq ($(findstring :,$(FILEDIR)),)
	@echo "DESTDIR with a drive-qualified FILEDIR is not supported; use a staging-safe path." >&2; exit 1
endif
endif
endif
	$(MKDIR) "$(DESTDIR)$(bindir)"
	$(MKDIR) "$(DESTDIR)$(docdir)"
ifneq ($(strip $(FILEDIR)),)
	$(MKDIR) "$(INSTALL_FILEDIR)"
endif
	$(INSTALL) -m 0755 "$(TARGET)" "$(DESTDIR)$(bindir)/$(TARGET)"
	@set -e; for doc in $(DOCS); do $(INSTALL) -m 0644 "$$doc" "$(DESTDIR)$(docdir)/$$doc"; done
	$(MKDIR) "$(DESTDIR)$(docdir)/original-docs/utf8"
	@set -e; for doc in $(ORIGINAL_DOCS); do $(INSTALL) -m 0644 "$$doc" "$(DESTDIR)$(docdir)/$$doc"; done

uninstall:
	-$(RM) "$(DESTDIR)$(bindir)/$(TARGET)"
	-$(foreach doc,$(DOCS),$(RM) "$(DESTDIR)$(docdir)/$(doc)";)
	-$(foreach doc,$(ORIGINAL_DOCS),$(RM) "$(DESTDIR)$(docdir)/$(doc)";)
	-$(RMDIR) "$(DESTDIR)$(docdir)/original-docs/utf8"
	-$(RMDIR) "$(DESTDIR)$(docdir)/original-docs"
	-$(RMDIR) "$(DESTDIR)$(docdir)"

reinstall: uninstall install

# Never remove player data, even when switching build variants.
clean:
	$(RM) $(OBJS) rogue-c2-icon.o $(BUILD_CONFIG) $(BUILD_CONFIG).tmp "$(PROGRAM_STEM)" "$(TARGET)" "$(PROGRAM)" "$(PROGRAM).exe" $(if $(strip $(PROG)),$(PROG) $(PROG).exe) rogue rogue.exe

distclean: clean
	$(RM) config.mk config.log

# Build a self-contained Windows distribution without touching the normal
# objects, config.mk, existing executables or player data.
WIN_CC ?= $(CC)
ZIP ?= zip
RELEASE_NUMBER ?=
# Indirection avoids marking the packaging script as a recursive recipe:
# make -n must not run a script that writes files.
DIST_MAKE = $(MAKE)
.PHONY: dist.win
dist.win:
	@sh ./dist-win.sh $(call shell_quote,$(DIST_MAKE)) $(call shell_quote,$(WIN_CC)) $(call shell_quote,$(ZIP)) $(call shell_quote,$(RELEASE_NUMBER))

# Source releases are made from the checked-out Git commit, not local build
# files. The release workflow checks that all README numbers match the tag.
.PHONY: dist.src
dist.src:
	@set -eu; number=$(call shell_quote,$(RELEASE_NUMBER)); \
	case "$$number" in [0-9][0-9][0-9]) ;; *) echo 'Set RELEASE_NUMBER to three digits (e.g. 002).' >&2; exit 1;; esac; \
	for doc in README.md README_Windows_ja.md; do \
	    git show "HEAD:$$doc" | grep -Fxq "移植版配布番号：$$number" || { echo "Committed $$doc must declare $$number." >&2; exit 1; }; \
	done; \
	for doc in README_en.md README_Windows_en.md; do \
	    git show "HEAD:$$doc" | grep -Fxq "Port release: $$number" || { echo "Committed $$doc must declare $$number." >&2; exit 1; }; \
	done; \
	name="rogue_clone_ii_j_1.3-$$number"; \
	mkdir -p dist; \
	tmp=$$(mktemp "dist/.source.XXXXXXXX"); \
	trap 'rm -f "$$tmp"' EXIT HUP INT TERM; \
	git archive --format=tar.gz --prefix="$$name/" --output="$$tmp" HEAD; \
	mv -f "$$tmp" "dist/$$name.tar.gz"; \
	printf '%s\n' "Created dist/$$name.tar.gz"
