/*
 * starter-db — unit tests (parser, session, offline exec)
 *
 * Copyright (C) 2026 Christian Brunello <brncrs@gmail.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "starter-db-ast.h"
#include "starter-db-exec.h"
#include "starter-db-session.h"

#include <glib.h>
#include <string.h>

static void
test_format_parse (void)
{
  SdbFormat f;

  g_assert_true (sdb_format_parse ("table", &f));
  g_assert_cmpint (f, ==, SDB_FMT_TABLE);
  g_assert_true (sdb_format_parse ("CSV", &f));
  g_assert_cmpint (f, ==, SDB_FMT_CSV);
  g_assert_true (sdb_format_parse ("json", &f));
  g_assert_cmpint (f, ==, SDB_FMT_JSON);
  g_assert_true (sdb_format_parse ("xml", &f));
  g_assert_cmpint (f, ==, SDB_FMT_XML);
  g_assert_false (sdb_format_parse ("yaml", &f));
  g_assert_cmpstr (sdb_format_name (SDB_FMT_XML), ==, "xml");
}

static void
assert_parse_ok (const char *text, SdbStmtType want)
{
  g_assert_cmpint (sdb_parse_string (text), ==, 0);
  g_assert_cmpint (sdb_parsed_stmt.type, ==, want);
}

static void
test_parse_session (void)
{
  assert_parse_ok ("SET HOST \"h\";", SDB_ST_SET_HOST);
  g_assert_cmpstr (sdb_parsed_stmt.str1, ==, "h");
  sdb_stmt_clear (&sdb_parsed_stmt);

  assert_parse_ok ("SET PORT 3307;", SDB_ST_SET_PORT);
  g_assert_cmpint (sdb_parsed_stmt.int1, ==, 3307);
  sdb_stmt_clear (&sdb_parsed_stmt);

  assert_parse_ok ("SET FORMAT json;", SDB_ST_SET_FORMAT);
  g_assert_cmpint (sdb_parsed_stmt.format, ==, SDB_FMT_JSON);
  sdb_stmt_clear (&sdb_parsed_stmt);

  assert_parse_ok ("SHOW CONNECTION;", SDB_ST_SHOW_CONNECTION);
  sdb_stmt_clear (&sdb_parsed_stmt);
  assert_parse_ok ("CONNECT;", SDB_ST_CONNECT);
  sdb_stmt_clear (&sdb_parsed_stmt);
  assert_parse_ok ("DISCONNECT;", SDB_ST_DISCONNECT);
  sdb_stmt_clear (&sdb_parsed_stmt);
  assert_parse_ok ("PING;", SDB_ST_PING);
  sdb_stmt_clear (&sdb_parsed_stmt);
  assert_parse_ok ("QUIT;", SDB_ST_QUIT);
  sdb_stmt_clear (&sdb_parsed_stmt);
  assert_parse_ok ("EXIT;", SDB_ST_QUIT);
  sdb_stmt_clear (&sdb_parsed_stmt);
}

static void
test_parse_explore (void)
{
  assert_parse_ok ("LIST SERVICES;", SDB_ST_LIST_SERVICES);
  sdb_stmt_clear (&sdb_parsed_stmt);

  assert_parse_ok ("LIST SERVICES MATCHING \"Core\";", SDB_ST_LIST_SERVICES);
  g_assert_true (sdb_parsed_stmt.has_matching);
  g_assert_false (sdb_parsed_stmt.matching_is_regex);
  g_assert_cmpstr (sdb_parsed_stmt.str1, ==, "Core");
  sdb_stmt_clear (&sdb_parsed_stmt);

  assert_parse_ok ("LIST INPUTS MATCHING /T01/;", SDB_ST_LIST_IO);
  g_assert_cmpint (sdb_parsed_stmt.io_kind, ==, SDB_KIND_INPUT);
  g_assert_true (sdb_parsed_stmt.matching_is_regex);
  g_assert_cmpstr (sdb_parsed_stmt.str1, ==, "T01");
  sdb_stmt_clear (&sdb_parsed_stmt);

  assert_parse_ok ("STATISTICS OF \"ST:Core\";", SDB_ST_STATISTICS);
  g_assert_cmpstr (sdb_parsed_stmt.str1, ==, "ST:Core");
  sdb_stmt_clear (&sdb_parsed_stmt);

  assert_parse_ok ("DESCRIBE OUTPUT \"Lamp\";", SDB_ST_DESCRIBE_IO);
  g_assert_cmpint (sdb_parsed_stmt.io_kind, ==, SDB_KIND_OUTPUT);
  sdb_stmt_clear (&sdb_parsed_stmt);

  assert_parse_ok
    ("READ INPUT \"a\" SINCE \"2026-11-01\" UNTIL \"2026-11-15\" LAST 20;",
     SDB_ST_READ_IO);
  g_assert_cmpstr (sdb_parsed_stmt.str1, ==, "a");
  g_assert_cmpstr (sdb_parsed_stmt.since, ==, "2026-11-01");
  g_assert_cmpstr (sdb_parsed_stmt.until, ==, "2026-11-15");
  g_assert_true (sdb_parsed_stmt.has_last);
  g_assert_cmpint (sdb_parsed_stmt.last_n, ==, 20);
  sdb_stmt_clear (&sdb_parsed_stmt);

  assert_parse_ok ("LATEST INPUTS;", SDB_ST_LATEST_IO);
  g_assert_true (sdb_parsed_stmt.io_all);
  sdb_stmt_clear (&sdb_parsed_stmt);

  assert_parse_ok ("LATEST OUTPUT \"x\";", SDB_ST_LATEST_IO);
  g_assert_false (sdb_parsed_stmt.io_all);
  g_assert_cmpstr (sdb_parsed_stmt.str1, ==, "x");
  sdb_stmt_clear (&sdb_parsed_stmt);

  assert_parse_ok ("RELATE INPUT \"a\", OUTPUT \"b\" LAST 5;", SDB_ST_RELATE);
  g_assert_nonnull (sdb_parsed_stmt.relate);
  g_assert_cmpuint (sdb_parsed_stmt.relate->len, ==, 2);
  g_assert_cmpint (sdb_parsed_stmt.last_n, ==, 5);
  sdb_stmt_clear (&sdb_parsed_stmt);

  assert_parse_ok
    ("DUMP INPUTS MATCHING /x/ WITH LABELS WITH HISTORY LAST 50;",
     SDB_ST_DUMP);
  g_assert_cmpint (sdb_parsed_stmt.dump_target, ==, SDB_DUMP_INPUTS);
  g_assert_true (sdb_parsed_stmt.with_labels);
  g_assert_true (sdb_parsed_stmt.with_history);
  g_assert_cmpint (sdb_parsed_stmt.last_n, ==, 50);
  sdb_stmt_clear (&sdb_parsed_stmt);

  assert_parse_ok ("DUMP SERVICES WITH STATS;", SDB_ST_DUMP);
  g_assert_true (sdb_parsed_stmt.with_stats);
  sdb_stmt_clear (&sdb_parsed_stmt);

  assert_parse_ok ("HELP dump;", SDB_ST_HELP);
  g_assert_cmpstr (sdb_parsed_stmt.str1, ==, "dump");
  sdb_stmt_clear (&sdb_parsed_stmt);
}

static void
test_parse_error (void)
{
  g_assert_cmpint (sdb_parse_string ("SELECT * FROM labels;"), !=, 0);
  sdb_stmt_clear (&sdb_parsed_stmt);
  g_assert_cmpint (sdb_parse_string ("LIST;"), !=, 0);
  sdb_stmt_clear (&sdb_parsed_stmt);
}

static void
test_session_params (void)
{
  SdbSession s;
  GError *err = NULL;

  sdb_session_init (&s);
  /* host_set with empty string: gsettings must not overwrite (*_set). */
  s.host_set = TRUE;
  s.host = g_strdup ("");
  s.port_set = TRUE;
  s.port = 3306;
  s.user_set = TRUE;
  s.user = g_strdup ("u");
  s.password_set = TRUE;
  s.password = g_strdup ("p");
  s.database_set = TRUE;
  s.database = g_strdup ("STARTER");
  g_assert_false (sdb_session_params_complete (&s, &err));
  g_assert_nonnull (err);
  g_clear_error (&err);

  sdb_session_clear (&s);
  sdb_session_init (&s);
  sdb_session_seed (&s, "127.0.0.1", 3306, "u", "p", "STARTER");
  g_assert_true (sdb_session_params_complete (&s, &err));
  g_assert_no_error (err);

  sdb_session_clear (&s);
}

static void
test_exec_offline (void)
{
  SdbSession s;
  GError *err = NULL;
  SdbStmt st;

  sdb_session_init (&s);
  memset (&st, 0, sizeof (st));
  st.last_n = 100;

  g_assert_cmpint (sdb_parse_string ("SET FORMAT csv;"), ==, 0);
  st = sdb_parsed_stmt;
  memset (&sdb_parsed_stmt, 0, sizeof (sdb_parsed_stmt));
  sdb_parsed_stmt.last_n = 100;
  g_assert_true (sdb_exec_stmt (&s, &st, &err));
  g_assert_no_error (err);
  g_assert_cmpint (s.format, ==, SDB_FMT_CSV);
  sdb_stmt_clear (&st);

  g_assert_cmpint (sdb_parse_string ("SET HOST \"db.example\";"), ==, 0);
  st = sdb_parsed_stmt;
  memset (&sdb_parsed_stmt, 0, sizeof (sdb_parsed_stmt));
  g_assert_true (sdb_exec_stmt (&s, &st, &err));
  g_assert_cmpstr (s.host, ==, "db.example");
  sdb_stmt_clear (&st);

  g_assert_cmpint (sdb_parse_string ("HELP;"), ==, 0);
  st = sdb_parsed_stmt;
  memset (&sdb_parsed_stmt, 0, sizeof (sdb_parsed_stmt));
  g_assert_true (sdb_exec_stmt (&s, &st, &err));
  g_assert_no_error (err);
  sdb_stmt_clear (&st);

  g_assert_cmpint (sdb_parse_string ("QUIT;"), ==, 0);
  st = sdb_parsed_stmt;
  memset (&sdb_parsed_stmt, 0, sizeof (sdb_parsed_stmt));
  g_assert_false (sdb_exec_stmt (&s, &st, &err));
  g_assert_no_error (err);
  sdb_stmt_clear (&st);

  sdb_session_clear (&s);
}

int
main (int argc, char **argv)
{
  g_set_prgname ("test-starter-db");
  g_test_init (&argc, &argv, NULL);

  g_test_add_func ("/starter-db/format-parse", test_format_parse);
  g_test_add_func ("/starter-db/parse-session", test_parse_session);
  g_test_add_func ("/starter-db/parse-explore", test_parse_explore);
  g_test_add_func ("/starter-db/parse-error", test_parse_error);
  g_test_add_func ("/starter-db/session-params", test_session_params);
  g_test_add_func ("/starter-db/exec-offline", test_exec_offline);

  return g_test_run ();
}
