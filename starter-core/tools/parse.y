%{
/*
 * starter-db — parser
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

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <glib.h>
#include "starter-db-ast.h"
#include "starter-db-session.h"
#include "i18n.h"

SdbStmt sdb_parsed_stmt;
int sdb_parse_error;

void yyerror (const char *s);
int yylex (void);
%}

%code requires {
#include "starter-db-ast.h"
}

%define api.value.type {union { int ival; char *sval; SdbFormat fmt; SdbIoKind iok; SdbDumpTarget dtarget; SdbRelateItem *ritem; }}

%token T_SET T_HOST T_PORT T_USER T_PASSWORD T_DATABASE T_FORMAT
%token T_SHOW T_CONNECTION T_CONNECT T_DISCONNECT T_PING
%token T_LIST T_SERVICES T_MATCHING T_STATISTICS T_OF
%token T_INPUTS T_OUTPUTS T_INPUT T_OUTPUT T_DESCRIBE T_READ
%token T_SINCE T_UNTIL T_LAST T_LATEST T_RELATE T_DUMP T_STATS
%token T_WITH T_LABELS T_HISTORY T_HELP
%token T_QUIT T_EXIT T_TABLE T_CSV T_JSON T_XML
%token T_SEMI T_COMMA T_ERROR
%token <ival> T_NUMBER
%token <sval> T_STRING T_REGEX T_IDENT

%type <fmt> format_name
%type <iok> io_kind
%type <dtarget> dump_target
%type <sval> match_pat help_topic
%type <ritem> relate_item

%%

input:
	  statement
	;

statement:
	  set_stmt T_SEMI
	| T_SHOW T_CONNECTION T_SEMI
	  { sdb_parsed_stmt.type = SDB_ST_SHOW_CONNECTION; }
	| T_CONNECT T_SEMI
	  { sdb_parsed_stmt.type = SDB_ST_CONNECT; }
	| T_DISCONNECT T_SEMI
	  { sdb_parsed_stmt.type = SDB_ST_DISCONNECT; }
	| T_PING T_SEMI
	  { sdb_parsed_stmt.type = SDB_ST_PING; }
	| list_stmt T_SEMI
	| stats_stmt T_SEMI
	| describe_stmt T_SEMI
	| read_stmt T_SEMI
	| latest_stmt T_SEMI
	| relate_stmt T_SEMI
	| dump_stmt T_SEMI
	| help_stmt T_SEMI
	| T_QUIT T_SEMI
	  { sdb_parsed_stmt.type = SDB_ST_QUIT; }
	| T_EXIT T_SEMI
	  { sdb_parsed_stmt.type = SDB_ST_QUIT; }
	;

set_stmt:
	  T_SET T_HOST T_STRING
	  { sdb_parsed_stmt.type = SDB_ST_SET_HOST; sdb_parsed_stmt.str1 = $3; }
	| T_SET T_PORT T_NUMBER
	  { sdb_parsed_stmt.type = SDB_ST_SET_PORT; sdb_parsed_stmt.int1 = $3; }
	| T_SET T_USER T_STRING
	  { sdb_parsed_stmt.type = SDB_ST_SET_USER; sdb_parsed_stmt.str1 = $3; }
	| T_SET T_PASSWORD T_STRING
	  { sdb_parsed_stmt.type = SDB_ST_SET_PASSWORD; sdb_parsed_stmt.str1 = $3; }
	| T_SET T_DATABASE T_STRING
	  { sdb_parsed_stmt.type = SDB_ST_SET_DATABASE; sdb_parsed_stmt.str1 = $3; }
	| T_SET T_FORMAT format_name
	  { sdb_parsed_stmt.type = SDB_ST_SET_FORMAT; sdb_parsed_stmt.format = $3; }
	;

format_name:
	  T_TABLE { $$ = SDB_FMT_TABLE; }
	| T_CSV   { $$ = SDB_FMT_CSV; }
	| T_JSON  { $$ = SDB_FMT_JSON; }
	| T_XML   { $$ = SDB_FMT_XML; }
	| T_STRING
	  {
	    SdbFormat f;
	    if (!sdb_format_parse ($1, &f))
	      { yyerror (_("unknown format")); g_free ($1); YYERROR; }
	    g_free ($1);
	    $$ = f;
	  }
	;

match_pat:
	  T_STRING { $$ = $1; sdb_parsed_stmt.matching_is_regex = FALSE; }
	| T_REGEX  { $$ = $1; sdb_parsed_stmt.matching_is_regex = TRUE; }
	;

list_stmt:
	  T_LIST T_SERVICES
	  { sdb_parsed_stmt.type = SDB_ST_LIST_SERVICES; }
	| T_LIST T_SERVICES T_MATCHING match_pat
	  {
	    sdb_parsed_stmt.type = SDB_ST_LIST_SERVICES;
	    sdb_parsed_stmt.has_matching = TRUE;
	    sdb_parsed_stmt.str1 = $4;
	  }
	| T_LIST T_INPUTS
	  { sdb_parsed_stmt.type = SDB_ST_LIST_IO; sdb_parsed_stmt.io_kind = SDB_KIND_INPUT; }
	| T_LIST T_OUTPUTS
	  { sdb_parsed_stmt.type = SDB_ST_LIST_IO; sdb_parsed_stmt.io_kind = SDB_KIND_OUTPUT; }
	| T_LIST T_INPUTS T_MATCHING match_pat
	  {
	    sdb_parsed_stmt.type = SDB_ST_LIST_IO;
	    sdb_parsed_stmt.io_kind = SDB_KIND_INPUT;
	    sdb_parsed_stmt.has_matching = TRUE;
	    sdb_parsed_stmt.str1 = $4;
	  }
	| T_LIST T_OUTPUTS T_MATCHING match_pat
	  {
	    sdb_parsed_stmt.type = SDB_ST_LIST_IO;
	    sdb_parsed_stmt.io_kind = SDB_KIND_OUTPUT;
	    sdb_parsed_stmt.has_matching = TRUE;
	    sdb_parsed_stmt.str1 = $4;
	  }
	;

stats_stmt:
	  T_STATISTICS
	  { sdb_parsed_stmt.type = SDB_ST_STATISTICS; }
	| T_STATISTICS T_OF T_STRING
	  { sdb_parsed_stmt.type = SDB_ST_STATISTICS; sdb_parsed_stmt.str1 = $3; }
	;

describe_stmt:
	  T_DESCRIBE io_kind T_STRING
	  {
	    sdb_parsed_stmt.type = SDB_ST_DESCRIBE_IO;
	    sdb_parsed_stmt.io_kind = $2;
	    sdb_parsed_stmt.str1 = $3;
	  }
	;

io_kind:
	  T_INPUT  { $$ = SDB_KIND_INPUT; }
	| T_OUTPUT { $$ = SDB_KIND_OUTPUT; }
	;

time_opts:
	  /* empty */
	| time_opts T_SINCE T_STRING
	  { g_free (sdb_parsed_stmt.since); sdb_parsed_stmt.since = $3; }
	| time_opts T_UNTIL T_STRING
	  { g_free (sdb_parsed_stmt.until); sdb_parsed_stmt.until = $3; }
	| time_opts T_LAST T_NUMBER
	  { sdb_parsed_stmt.has_last = TRUE; sdb_parsed_stmt.last_n = $3; }
	;

read_stmt:
	  T_READ io_kind T_STRING time_opts
	  {
	    sdb_parsed_stmt.type = SDB_ST_READ_IO;
	    sdb_parsed_stmt.io_kind = $2;
	    sdb_parsed_stmt.str1 = $3;
	  }
	;

latest_stmt:
	  T_LATEST T_INPUTS
	  {
	    sdb_parsed_stmt.type = SDB_ST_LATEST_IO;
	    sdb_parsed_stmt.io_kind = SDB_KIND_INPUT;
	    sdb_parsed_stmt.io_all = TRUE;
	  }
	| T_LATEST T_OUTPUTS
	  {
	    sdb_parsed_stmt.type = SDB_ST_LATEST_IO;
	    sdb_parsed_stmt.io_kind = SDB_KIND_OUTPUT;
	    sdb_parsed_stmt.io_all = TRUE;
	  }
	| T_LATEST io_kind T_STRING
	  {
	    sdb_parsed_stmt.type = SDB_ST_LATEST_IO;
	    sdb_parsed_stmt.io_kind = $2;
	    sdb_parsed_stmt.str1 = $3;
	    sdb_parsed_stmt.io_all = FALSE;
	  }
	;

relate_item:
	  io_kind T_STRING
	  {
	    SdbRelateItem *it = g_new0 (SdbRelateItem, 1);
	    it->kind = $1;
	    it->name = $2;
	    $$ = it;
	  }
	;

relate_stmt:
	  T_RELATE relate_list time_opts
	  { sdb_parsed_stmt.type = SDB_ST_RELATE; }
	;

relate_list:
	  relate_item
	  {
	    sdb_parsed_stmt.relate = g_ptr_array_new ();
	    g_ptr_array_add (sdb_parsed_stmt.relate, $1);
	  }
	| relate_list T_COMMA relate_item
	  { g_ptr_array_add (sdb_parsed_stmt.relate, $3); }
	;

dump_target:
	  T_SERVICES { $$ = SDB_DUMP_SERVICES; }
	| T_STATS    { $$ = SDB_DUMP_STATS; }
	| T_INPUTS   { $$ = SDB_DUMP_INPUTS; }
	| T_OUTPUTS  { $$ = SDB_DUMP_OUTPUTS; }
	;

dump_stmt:
	  T_DUMP dump_target dump_opts
	  {
	    sdb_parsed_stmt.type = SDB_ST_DUMP;
	    sdb_parsed_stmt.dump_target = $2;
	    if ($2 == SDB_DUMP_INPUTS || $2 == SDB_DUMP_OUTPUTS)
	      sdb_parsed_stmt.with_labels = TRUE;
	  }
	;

dump_opts:
	  /* empty */
	| dump_opts T_MATCHING match_pat
	  {
	    sdb_parsed_stmt.has_matching = TRUE;
	    g_free (sdb_parsed_stmt.str1);
	    sdb_parsed_stmt.str1 = $3;
	  }
	| dump_opts T_WITH T_STATS   { sdb_parsed_stmt.with_stats = TRUE; }
	| dump_opts T_WITH T_LABELS  { sdb_parsed_stmt.with_labels = TRUE; }
	| dump_opts T_WITH T_HISTORY { sdb_parsed_stmt.with_history = TRUE; }
	| dump_opts T_SINCE T_STRING
	  { g_free (sdb_parsed_stmt.since); sdb_parsed_stmt.since = $3; }
	| dump_opts T_UNTIL T_STRING
	  { g_free (sdb_parsed_stmt.until); sdb_parsed_stmt.until = $3; }
	| dump_opts T_LAST T_NUMBER
	  { sdb_parsed_stmt.has_last = TRUE; sdb_parsed_stmt.last_n = $3; }
	;

help_topic:
	  T_STRING { $$ = $1; }
	| T_IDENT  { $$ = $1; }
	/* Keywords that are also help topics (English). */
	| T_DUMP { $$ = g_strdup ("dump"); }
	| T_READ { $$ = g_strdup ("read"); }
	| T_SET  { $$ = g_strdup ("set"); }
	| T_LIST { $$ = g_strdup ("list"); }
	| T_RELATE { $$ = g_strdup ("relate"); }
	;

help_stmt:
	  T_HELP
	  { sdb_parsed_stmt.type = SDB_ST_HELP; }
	| T_HELP help_topic
	  { sdb_parsed_stmt.type = SDB_ST_HELP; sdb_parsed_stmt.str1 = $2; }
	;

%%

void
yyerror (const char *s)
{
  sdb_parse_error = 1;
  fprintf (stderr, "%s: %s\n", g_get_prgname (), s);
}

void
sdb_stmt_free_relate (SdbStmt *st)
{
  guint i;
  if (st->relate == NULL)
    return;
  for (i = 0; i < st->relate->len; i++)
    {
      SdbRelateItem *it = g_ptr_array_index (st->relate, i);
      g_free (it->name);
      g_free (it);
    }
  g_ptr_array_free (st->relate, TRUE);
  st->relate = NULL;
}

void
sdb_stmt_clear (SdbStmt *st)
{
  if (st == NULL)
    return;
  g_free (st->str1);
  g_free (st->since);
  g_free (st->until);
  sdb_stmt_free_relate (st);
  memset (st, 0, sizeof (*st));
  st->last_n = 100;
}
