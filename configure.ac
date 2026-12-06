#
# starter-addons - configure.ac
#
# Copyright (C) 2026 Christian Brunello <brncrs@gmail.com>
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program.  If not, see <https://www.gnu.org/licenses/>.
# Process this file with autoconf to produce configure.

AC_INIT([starter-addons], [0.1.0], [startercontroller@gmail.com],
        [starter-addons],
        [https://starter-project.org])
AC_CONFIG_SRCDIR([starter-configurable-service/tools/sun-position.c])
AC_CONFIG_HEADERS([config.h])
AC_CONFIG_MACRO_DIRS([m4])

AM_INIT_AUTOMAKE([-Wall -Werror dist-xz])
AM_SILENT_RULES([yes])

AC_USE_SYSTEM_EXTENSIONS
AC_PROG_CC
PKG_PROG_PKG_CONFIG

AC_PATH_PROG([MAKEINFO], [makeinfo], [:])
if test "$MAKEINFO" = ":" ; then
  AC_MSG_ERROR([makeinfo not found. Please install texinfo and try again.])
fi

GETTEXT_PACKAGE=starter-addons
AC_SUBST([GETTEXT_PACKAGE])
AC_DEFINE_UNQUOTED([GETTEXT_PACKAGE], ["$GETTEXT_PACKAGE"],
  [The gettext translation domain.])
AM_GNU_GETTEXT_VERSION([0.21])
AM_GNU_GETTEXT([external])

dnl ------------------------------------------------------------------
dnl Categories (destination packages). Default: auto
dnl   auto  — enable if starter-*.pc is present, else skip with notice
dnl   yes   — require the .pc (error if missing)
dnl   no    — skip
dnl When enabled, Requires + Requires.private become *_DEPS_* for tools.
dnl ------------------------------------------------------------------

AC_ARG_ENABLE([core],
  [AS_HELP_STRING([--enable-core],
    [build add-ons for starter-core (@<:@default=auto@:>@)])],
  [], [enable_core=auto])

AC_ARG_ENABLE([configurable-service],
  [AS_HELP_STRING([--enable-configurable-service],
    [build add-ons for starter-configurable-service (@<:@default=auto@:>@)])],
  [], [enable_configurable_service=auto])

AC_ARG_ENABLE([configurable-adapter],
  [AS_HELP_STRING([--enable-configurable-adapter],
    [build add-ons for starter-configurable-adapter (@<:@default=auto@:>@)])],
  [], [enable_configurable_adapter=auto])

dnl Tools with deps beyond the destination starter package (default on).
AC_ARG_ENABLE([sun-position],
  [AS_HELP_STRING([--disable-sun-position],
    [do not build sun-position (needs libm)])],
  [], [enable_sun_position=yes])

AC_ARG_ENABLE([starter-db],
  [AS_HELP_STRING([--disable-starter-db],
    [do not build starter-db (needs flex, bison, mysqlclient via core deps)])],
  [], [enable_starter_db=yes])

enable_core_build=no
enable_stcs_build=no
enable_stca_build=no
enable_current_time_build=no
enable_sun_position_build=no
enable_starter_db_build=no

dnl ---- starter-core ----
if test "x$enable_core" != xno; then
  PKG_CHECK_MODULES([STARTER_CORE], [starter-core],
    [have_starter_core=yes], [have_starter_core=no])
  if test "x$have_starter_core" = xyes; then
    starter_core_all_req=`{
      $PKG_CONFIG --print-requires starter-core 2>/dev/null
      $PKG_CONFIG --print-requires-private starter-core 2>/dev/null
    } | tr '\n' ' ' | sed 's/  */ /g;s/^ //;s/ $//'`
    if test -n "$starter_core_all_req"; then
      PKG_CHECK_MODULES([STARTER_CORE_DEPS], [$starter_core_all_req])
    else
      STARTER_CORE_DEPS_CFLAGS=
      STARTER_CORE_DEPS_LIBS=
      AC_SUBST([STARTER_CORE_DEPS_CFLAGS])
      AC_SUBST([STARTER_CORE_DEPS_LIBS])
    fi
    enable_core_build=yes

    if test "x$enable_starter_db" != xno; then
      dnl Parser tools for starter-db (lex.l / parse.y).
      AC_PROG_YACC
      AS_CASE([$YACC],
        [yacc],
        [AC_CHECK_PROG([ST_HAVE_YACC], [yacc], [yes], [no])
         AS_IF([test "x$ST_HAVE_YACC" != "xyes"],
           [AC_MSG_ERROR([bison or yacc not found. Install bison, or use --disable-starter-db.])])])
      AC_CHECK_PROGS([BISON], [bison])
      AS_IF([test -n "$BISON"], [YACC="$BISON -y -Wno-yacc"])
      AC_PROG_LEX([noyywrap])
      AS_IF([test "x$LEX" = "x:" || test "x$LEX" = "x"],
        [AC_MSG_ERROR([flex/lex not found. Install flex, or use --disable-starter-db.])])
      enable_starter_db_build=yes
    fi
  elif test "x$enable_core" = xyes; then
    AC_MSG_ERROR([--enable-core requires pkg-config module starter-core])
  else
    AC_MSG_NOTICE([starter-core not found; skipping core add-ons])
    if test "x$enable_starter_db" = xyes; then
      AC_MSG_ERROR([--enable-starter-db requires starter-core])
    fi
  fi
fi

dnl ---- starter-configurable-service ----
if test "x$enable_configurable_service" != xno; then
  PKG_CHECK_MODULES([STCS], [starter-configurable-service],
    [have_stcs=yes], [have_stcs=no])
  if test "x$have_stcs" = xyes; then
    stcs_all_req=`{
      $PKG_CONFIG --print-requires starter-configurable-service 2>/dev/null
      $PKG_CONFIG --print-requires-private starter-configurable-service 2>/dev/null
    } | tr '\n' ' ' | sed 's/  */ /g;s/^ //;s/ $//'`
    if test -n "$stcs_all_req"; then
      PKG_CHECK_MODULES([STCS_DEPS], [$stcs_all_req])
    else
      STCS_DEPS_CFLAGS=
      STCS_DEPS_LIBS=
      AC_SUBST([STCS_DEPS_CFLAGS])
      AC_SUBST([STCS_DEPS_LIBS])
    fi
    enable_stcs_build=yes
    enable_current_time_build=yes

    if test "x$enable_sun_position" = xyes; then
      AC_CHECK_LIB([m], [sin],
        [enable_sun_position_build=yes],
        [AC_MSG_ERROR([sun-position requires libm; use --disable-sun-position to skip])])
    fi
  elif test "x$enable_configurable_service" = xyes; then
    AC_MSG_ERROR([--enable-configurable-service requires pkg-config module starter-configurable-service])
  else
    AC_MSG_NOTICE([starter-configurable-service not found; skipping STCS add-ons])
  fi
fi

dnl ---- starter-configurable-adapter ----
if test "x$enable_configurable_adapter" != xno; then
  PKG_CHECK_MODULES([STCA], [starter-configurable-adapter],
    [have_stca=yes], [have_stca=no])
  if test "x$have_stca" = xyes; then
    stca_all_req=`{
      $PKG_CONFIG --print-requires starter-configurable-adapter 2>/dev/null
      $PKG_CONFIG --print-requires-private starter-configurable-adapter 2>/dev/null
    } | tr '\n' ' ' | sed 's/  */ /g;s/^ //;s/ $//'`
    if test -n "$stca_all_req"; then
      PKG_CHECK_MODULES([STCA_DEPS], [$stca_all_req])
    else
      STCA_DEPS_CFLAGS=
      STCA_DEPS_LIBS=
      AC_SUBST([STCA_DEPS_CFLAGS])
      AC_SUBST([STCA_DEPS_LIBS])
    fi
    enable_stca_build=yes
  elif test "x$enable_configurable_adapter" = xyes; then
    AC_MSG_ERROR([--enable-configurable-adapter requires pkg-config module starter-configurable-adapter])
  else
    AC_MSG_NOTICE([starter-configurable-adapter not found; skipping STCA add-ons])
  fi
fi

AM_CONDITIONAL([ENABLE_CORE], [test "x$enable_core_build" = xyes])
AM_CONDITIONAL([ENABLE_STCS], [test "x$enable_stcs_build" = xyes])
AM_CONDITIONAL([ENABLE_STCA], [test "x$enable_stca_build" = xyes])
AM_CONDITIONAL([ENABLE_CURRENT_TIME], [test "x$enable_current_time_build" = xyes])
AM_CONDITIONAL([ENABLE_SUN_POSITION], [test "x$enable_sun_position_build" = xyes])
AM_CONDITIONAL([ENABLE_STARTER_DB], [test "x$enable_starter_db_build" = xyes])

AC_CONFIG_FILES([
  Makefile
  starter-core/Makefile
  starter-core/tools/Makefile
  starter-configurable-service/Makefile
  starter-configurable-service/tools/Makefile
  starter-configurable-adapter/Makefile
  doc/Makefile
  po/Makefile.in
  starter-addons.pc
])
AC_OUTPUT

AC_MSG_NOTICE([
starter-addons configuration summary:
  core (starter-core):                     $enable_core_build
    starter-db:                            $enable_starter_db_build
  configurable-service (STCS):             $enable_stcs_build
    current-time:                          $enable_current_time_build
    sun-position:                          $enable_sun_position_build
  configurable-adapter (STCA):             $enable_stca_build
  gettext domain:                          $GETTEXT_PACKAGE
])
