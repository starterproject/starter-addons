#
# starter-addons — starter-core tools
#
# Copyright (C) 2026 Christian Brunello <brncrs@gmail.com>
#
# Installed to $(bindir).

AM_CPPFLAGS = -I$(top_builddir) -I$(top_srcdir) -I$(srcdir) -I$(builddir)
AM_YFLAGS = -d

bin_PROGRAMS =

if ENABLE_STARTER_DB
bin_PROGRAMS += starter-db

SDB_COMMON_SOURCES = \
	starter-db-session.c \
	starter-db-session.h \
	starter-db-exec.c \
	starter-db-exec.h \
	starter-db-ast.h \
	parse.y \
	lex.l

starter_db_SOURCES = starter-db.c $(SDB_COMMON_SOURCES)
starter_db_CPPFLAGS = $(AM_CPPFLAGS) $(STARTER_CORE_DEPS_CFLAGS) \
	-DLOCALEDIR=\"$(localedir)\"
starter_db_LDADD = $(STARTER_CORE_DEPS_LIBS) $(LIBINTL)
starter_db_CFLAGS = $(AM_CFLAGS)

BUILT_SOURCES = parse.h
CLEANFILES = parse.h parse.c lex.c

# Avoid host dconf/gsettings side effects during unit tests.
TESTS_ENVIRONMENT = LANG=C LC_ALL=C GSETTINGS_BACKEND=memory
TESTS = test-starter-db
check_PROGRAMS = $(TESTS)

# Compile common sources again for the test binary (no shared .a / no cycles).
test_starter_db_SOURCES = test-starter-db.c $(SDB_COMMON_SOURCES)
test_starter_db_CPPFLAGS = $(starter_db_CPPFLAGS)
test_starter_db_CFLAGS = $(AM_CFLAGS)
test_starter_db_LDADD = $(STARTER_CORE_DEPS_LIBS) $(LIBINTL)
endif

EXTRA_DIST = README test-starter-db.c
