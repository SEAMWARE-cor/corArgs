#
# FILE            makefile
#
# AUTHOR          Ken Zangelin
#
# Copyright 2026 Seamware
# SPDX-License-Identifier: Apache-2.0
#
#
# corArgs - command line options: a vector of CorArg describes each one (long
# and short name, type, default, limits, description), and corArgsParse fills
# the variables from the command line, the environment or the defaults.
#
# Every library in this stack is a SIBLING repo - `-I..` and `../<name>/lib<name>.a`
# is the layout, and it is part of the build contract rather than a convenience.
#
LIB_SO        = libcorArgs.so
LIB           = libcorArgs.a
CC            = gcc
INCLUDE       = -I..
DFLAGS        =
#
# EXTRA_CFLAGS - the hook for a caller that needs to ADD flags to this build.
# Not DFLAGS: `make DFLAGS=...` REPLACES it, and a `DFLAGS +=` here would be
# ignored along with it, so a caller adding one flag would drop every default.
#
CFLAGS        = -O2 -Wall -Wextra -Werror -fPIC -fstack-protector-strong $(DFLAGS) $(INCLUDE) -MMD -MP $(EXTRA_CFLAGS)

LIB_SOURCES   = corArgsConfig.c      \
                corArgsGlobals.c     \
                corArgsParse.c       \
                corArgsUsage.c       \
                corArgsPeek.c        \
                corArgInfoPopulate.c \
                corArgsBuiltins.c    \
                corArgsInit.c        \
                corArgsAdd.c         \
                corArgsSecret.c      \
                corArgsDuration.c    \
                CorArgsError.c       \
                corArgsStatus.c      \
                corArgsVersion.c

BUILD        ?= debug
OBJDIR        = obj/$(BUILD)
OBJECTS       = $(LIB_SOURCES:%.c=$(OBJDIR)/%.o)
DEPS          = $(OBJECTS:.o=.d) $(OBJDIR)/corArgsTest.d

#
# A bare `make` is `all` - the build and its staging to the repo root - not the first target in the file
# (envTest, below, ran alone and staged nothing: the root's libcorArgs.a stayed as it was)
#
.DEFAULT_GOAL := all

#
# corArgsTest - a smoke test of the library, built with it so it can never rot.
# It stays in obj/: it is not a tool, and nothing installs it.
#
TEST          = $(OBJDIR)/corArgsTest
TEST_LIBS     = ../corBase/libcorBase.a

#
# envTest - options set through the environment (test/envTest.c), with the prefix given with and
# without its trailing underscore; built and run
#
envTest: $(OBJDIR)/$(LIB)
	$(CC) $(CFLAGS) -o $(OBJDIR)/envTest test/envTest.c $(OBJDIR)/$(LIB) $(TEST_LIBS) -lpthread
	$(OBJDIR)/envTest ENVTEST_
	$(OBJDIR)/envTest ENVTEST

#
# parseTest - corArgsParse on a required option, -u/-U beside a bad value and the action options' (non-)
# environment variables (test/parseTest.c, run by test/parseTest.sh with each command line)
#
parseTest: $(OBJDIR)/$(LIB)
	$(CC) $(CFLAGS) -o $(OBJDIR)/parseTest test/parseTest.c $(OBJDIR)/$(LIB) $(TEST_LIBS) -lpthread
	test/parseTest.sh $(OBJDIR)/parseTest

#
# limitsTest - a string's and a float's limits, and corArgsInit's check of the table: a default outside
# a one-sided limit, a name used twice, a section heading (test/limitsTest.c, run by test/limitsTest.sh)
#
limitsTest: $(OBJDIR)/$(LIB)
	$(CC) $(CFLAGS) -o $(OBJDIR)/limitsTest test/limitsTest.c $(OBJDIR)/$(LIB) $(TEST_LIBS) -lpthread
	test/limitsTest.sh $(OBJDIR)/limitsTest

#
# durationTest - a CorArgDuration option: seconds or ISO 8601 (PT12H, P1D), its limits said as durations
# (test/durationTest.c, run by test/durationTest.sh)
#
durationTest: $(OBJDIR)/$(LIB)
	$(CC) $(CFLAGS) -o $(OBJDIR)/durationTest test/durationTest.c $(OBJDIR)/$(LIB) $(TEST_LIBS) -lpthread
	test/durationTest.sh $(OBJDIR)/durationTest

#
# envFileTest - <PREFIX><OPTION>_FILE: an option's value read from a file (test/envFileTest.c, run by
# test/envFileTest.sh)
#
envFileTest: $(OBJDIR)/$(LIB)
	$(CC) $(CFLAGS) -o $(OBJDIR)/envFileTest test/envFileTest.c $(OBJDIR)/$(LIB) $(TEST_LIBS) -lpthread
	test/envFileTest.sh $(OBJDIR)/envFileTest

#
# peekTest - corArgsPeek on a table with section headings (CORARGS_SEPARATOR, no name): passed over, not
# compared (test/peekTest.c, run by test/peekTest.sh)
#
peekTest: $(OBJDIR)/$(LIB)
	$(CC) $(CFLAGS) -o $(OBJDIR)/peekTest test/peekTest.c $(OBJDIR)/$(LIB) $(TEST_LIBS) -lpthread
	test/peekTest.sh $(OBJDIR)/peekTest

.PHONY: envTest envFileTest parseTest limitsTest durationTest peekTest

#
# The archive and the shared library are built PER FLAVOUR, in $(OBJDIR), and then STAGED to the repo
# root, where every consumer links them (../corArgs/libcorArgs.a). Unconditionally, on every build:
# built in place, a debug archive is newer than obj/release/*.o, so `make BUILD=release` after a debug
# build found nothing to do and left the other flavour's archive in place. A plain cp, not cp -p:
# the staged file gets a new mtime, so whatever links it relinks. Copied and renamed, so a process
# that has the .so mapped keeps the old file.
#
all: $(OBJDIR)/$(LIB) $(OBJDIR)/$(LIB_SO) $(TEST)
	@cp -f $(OBJDIR)/$(LIB) $(LIB).tmp && mv -f $(LIB).tmp $(LIB)
	@cp -f $(OBJDIR)/$(LIB_SO) $(LIB_SO).tmp && mv -f $(LIB_SO).tmp $(LIB_SO)

#
# The staged files by name - `make libcorArgs.a` stages the current flavour's archive.
#
$(LIB): $(OBJDIR)/$(LIB)
	@cp -f $< $@.tmp && mv -f $@.tmp $@

$(LIB_SO): $(OBJDIR)/$(LIB_SO)
	@cp -f $< $@.tmp && mv -f $@.tmp $@

#
# $(OBJDIR)/.flags - rebuild when the COMPILE LINE changes
#
# A flag change is invisible to every timestamp: the sources are older than the
# objects and make sees nothing to do, so the build silently keeps objects
# compiled with the previous flags. This records them and makes the objects
# depend on the record. The compiler is part of the line: `make pgo` passes
# CC="gcc -fprofile-use=...".
#
$(OBJDIR)/.flags: FORCE
	@mkdir -p $(OBJDIR)
	@echo '$(CC) $(CFLAGS)' | cmp -s - $@ || echo '$(CC) $(CFLAGS)' > $@

$(OBJDIR)/%.o: %.c $(OBJDIR)/.flags
	@mkdir -p $(OBJDIR)
	$(CC) $(CFLAGS) -c $< -o $@

#
# Removed first: `ar r` replaces and adds but never removes, so an object that
# is no longer built stays in the archive forever, and the next link quietly
# uses code that is not in the tree any more.
#
$(OBJDIR)/$(LIB): $(OBJECTS)
	@rm -f $@
	ar rcs $@ $(OBJECTS)

$(OBJDIR)/$(LIB_SO): $(OBJECTS)
	$(CC) -shared -o $@ $(OBJECTS)

$(TEST): $(OBJDIR)/corArgsTest.o $(OBJDIR)/$(LIB)
	$(CC) -o $@ $< $(OBJDIR)/$(LIB) $(TEST_LIBS)

#
# install - nothing to copy. Consumers compile with `-I..` and link
# `../corArgs/libcorArgs.a` straight out of the checkout, so `all` has already
# put the artefacts where every consumer looks for them.
#
install: all

di: all install

ci: clean install

clean:
	rm -rf obj $(LIB) $(LIB_SO) $(LIB).tmp $(LIB_SO).tmp *.o *.d *.gcno *.gcda

FORCE:

.PHONY: all install di ci clean FORCE

-include $(DEPS)
