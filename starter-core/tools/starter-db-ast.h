/*
 * starter-db — statement AST
 *
 * Copyright (C) 2026 Christian Brunello <brncrs@gmail.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
*/

#ifndef STARTER_DB_AST_H_INCLUDED
#define STARTER_DB_AST_H_INCLUDED

#include <glib.h>

typedef enum
{
  SDB_KIND_INPUT = 1,
  SDB_KIND_OUTPUT
} SdbIoKind;

typedef enum
{
  SDB_FMT_TABLE = 0,
  SDB_FMT_CSV,
  SDB_FMT_JSON,
  SDB_FMT_XML
} SdbFormat;

typedef enum
{
  SDB_ST_NONE = 0,
  SDB_ST_SET_HOST,
  SDB_ST_SET_PORT,
  SDB_ST_SET_USER,
  SDB_ST_SET_PASSWORD,
  SDB_ST_SET_DATABASE,
  SDB_ST_SET_FORMAT,
  SDB_ST_SHOW_CONNECTION,
  SDB_ST_CONNECT,
  SDB_ST_DISCONNECT,
  SDB_ST_PING,
  SDB_ST_LIST_SERVICES,
  SDB_ST_STATISTICS,
  SDB_ST_LIST_IO,
  SDB_ST_DESCRIBE_IO,
  SDB_ST_READ_IO,
  SDB_ST_LATEST_IO,
  SDB_ST_RELATE,
  SDB_ST_DUMP,
  SDB_ST_HELP,
  SDB_ST_QUIT
} SdbStmtType;

typedef enum
{
  SDB_DUMP_SERVICES = 1,
  SDB_DUMP_STATS,
  SDB_DUMP_INPUTS,
  SDB_DUMP_OUTPUTS
} SdbDumpTarget;

typedef struct
{
  SdbIoKind kind;
  gchar *name;
} SdbRelateItem;

typedef struct
{
  SdbStmtType type;

  /* SET / filters / names */
  gchar *str1;			/* name, match, help topic, SET value */
  gint int1;			/* port */
  gchar *since;
  gchar *until;
  SdbFormat format;
  SdbIoKind io_kind;
  gboolean io_all;		/* LATEST INPUTS / OUTPUTS */
  gboolean has_matching;
  gboolean matching_is_regex;
  gboolean with_stats;
  gboolean with_labels;
  gboolean with_history;
  gboolean has_last;
  gint last_n;
  SdbDumpTarget dump_target;
  GPtrArray *relate;		/* SdbRelateItem* */
} SdbStmt;

void sdb_stmt_clear (SdbStmt * st);
void sdb_stmt_free_relate (SdbStmt * st);

/* Filled by the parser; owned by caller after yyparse. */
extern SdbStmt sdb_parsed_stmt;
extern int sdb_parse_error;

#endif /* STARTER_DB_AST_H_INCLUDED */
