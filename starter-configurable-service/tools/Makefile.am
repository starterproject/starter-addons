#
# starter-addons — STCS process-transport helpers
#
# Copyright (C) 2026 Christian Brunello <brncrs@gmail.com>
#
# Installed to $(bindir) (executables / scripts).

AM_CPPFLAGS = -I$(top_builddir) -I$(top_srcdir)

bin_PROGRAMS =

if ENABLE_CURRENT_TIME
bin_PROGRAMS += current-time
current_time_SOURCES = current-time.c
current_time_CPPFLAGS = $(AM_CPPFLAGS) $(STCS_DEPS_CFLAGS)
current_time_LDADD = $(STCS_DEPS_LIBS)
endif

if ENABLE_SUN_POSITION
bin_PROGRAMS += sun-position
sun_position_SOURCES = sun-position.c
sun_position_CPPFLAGS = $(AM_CPPFLAGS) $(STCS_DEPS_CFLAGS)
sun_position_LDADD = $(STCS_DEPS_LIBS) -lm
endif
