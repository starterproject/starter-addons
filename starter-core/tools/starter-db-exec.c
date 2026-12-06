/*
 * starter-db — execute statements + result formatting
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

#include "starter-db-exec.h"

#include "i18n.h"
#include "parse.h"

#include <ctype.h>
#include <gio/gio.h>
#include <regex.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct yy_buffer_state *YY_BUFFER_STATE;
YY_BUFFER_STATE yy_scan_string (const char *str);
void yy_delete_buffer (YY_BUFFER_STATE b);
int yyparse (void);

int
sdb_parse_string (const char *text)
{
  YY_BUFFER_STATE buf;
  int rc;

  sdb_stmt_clear (&sdb_parsed_stmt);
  sdb_parsed_stmt.last_n = 100;
  sdb_parse_error = 0;
  buf = yy_scan_string (text);
  rc = yyparse ();
  yy_delete_buffer (buf);
  if (rc != 0 || sdb_parse_error)
    return -1;
  return 0;
}

static const char *
label_type (SdbIoKind k)
{
  return k == SDB_KIND_INPUT ? "STInput" : "STOutput";
}

static gboolean
name_matches (const char *name, const SdbStmt * st)
{
  regex_t re;
  int r;

  if (!st->has_matching || st->str1 == NULL)
    return TRUE;
  if (!st->matching_is_regex)
    return strstr (name, st->str1) != NULL;
  if (regcomp (&re, st->str1, REG_EXTENDED | REG_NOSUB) != 0)
    return FALSE;
  r = regexec (&re, name, 0, NULL, 0);
  regfree (&re);
  return r == 0;
}

static gchar *
sql_escape (MYSQL * m, const char *s)
{
  gsize n;
  gchar *out;

  if (s == NULL)
    return g_strdup ("");
  n = strlen (s);
  out = g_malloc (n * 2 + 1);
  mysql_real_escape_string (m, out, s, (unsigned long) n);
  return out;
}

static void
print_table (MYSQL_RES * res)
{
  MYSQL_FIELD *fields;
  MYSQL_ROW row;
  unsigned n;
  unsigned i;
  GArray *widths;
  GPtrArray *rows;
  guint r;

  fields = mysql_fetch_fields (res);
  n = mysql_num_fields (res);
  widths = g_array_sized_new (FALSE, TRUE, sizeof (guint), n);
  for (i = 0; i < n; i++)
    {
      guint w = (guint) strlen (fields[i].name);
      g_array_append_val (widths, w);
    }
  rows = g_ptr_array_new_with_free_func ((GDestroyNotify) g_strfreev);
  while ((row = mysql_fetch_row (res)) != NULL)
    {
      gchar **cells = g_new0 (gchar *, n + 1);
      for (i = 0; i < n; i++)
	{
	  cells[i] = g_strdup (row[i] != NULL ? row[i] : "NULL");
	  if (strlen (cells[i]) > g_array_index (widths, guint, i))
	    g_array_index (widths, guint, i) = (guint) strlen (cells[i]);
	}
      g_ptr_array_add (rows, cells);
    }
  for (i = 0; i < n; i++)
    printf ("%s%-*s", i ? "  " : "", (int) g_array_index (widths, guint, i),
	    fields[i].name);
  printf ("\n");
  for (i = 0; i < n; i++)
    {
      guint w = g_array_index (widths, guint, i);
      if (i)
	fputs ("  ", stdout);
      while (w--)
	putchar ('-');
    }
  printf ("\n");
  for (r = 0; r < rows->len; r++)
    {
      gchar **cells = g_ptr_array_index (rows, r);
      for (i = 0; i < n; i++)
	printf ("%s%-*s", i ? "  " : "",
		(int) g_array_index (widths, guint, i), cells[i]);
      printf ("\n");
    }
  g_ptr_array_free (rows, TRUE);
  g_array_free (widths, TRUE);
}

static void
print_csv (MYSQL_RES * res)
{
  MYSQL_FIELD *fields;
  MYSQL_ROW row;
  unsigned n, i;

  fields = mysql_fetch_fields (res);
  n = mysql_num_fields (res);
  for (i = 0; i < n; i++)
    printf ("%s%s", i ? "," : "", fields[i].name);
  printf ("\n");
  while ((row = mysql_fetch_row (res)) != NULL)
    {
      for (i = 0; i < n; i++)
	{
	  const char *v = row[i] != NULL ? row[i] : "";
	  gboolean q = strchr (v, ',') || strchr (v, '"') || strchr (v, '\n');
	  if (i)
	    putchar (',');
	  if (q)
	    {
	      putchar ('"');
	      for (; *v; v++)
		{
		  if (*v == '"')
		    putchar ('"');
		  putchar (*v);
		}
	      putchar ('"');
	    }
	  else
	    fputs (v, stdout);
	}
      printf ("\n");
    }
}

static void
json_escape (const char *s)
{
  putchar ('"');
  for (; s && *s; s++)
    {
      if (*s == '"' || *s == '\\')
	{
	  putchar ('\\');
	  putchar (*s);
	}
      else if ((unsigned char) *s < 0x20)
	printf ("\\u%04x", (unsigned char) *s);
      else
	putchar (*s);
    }
  putchar ('"');
}

static void
print_json (MYSQL_RES * res)
{
  MYSQL_FIELD *fields;
  MYSQL_ROW row;
  unsigned n, i;
  gboolean first = TRUE;

  fields = mysql_fetch_fields (res);
  n = mysql_num_fields (res);
  printf ("[\n");
  while ((row = mysql_fetch_row (res)) != NULL)
    {
      if (!first)
	printf (",\n");
      first = FALSE;
      printf ("  {");
      for (i = 0; i < n; i++)
	{
	  if (i)
	    printf (", ");
	  json_escape (fields[i].name);
	  printf (": ");
	  if (row[i] == NULL)
	    printf ("null");
	  else
	    json_escape (row[i]);
	}
      printf ("}");
    }
  printf ("\n]\n");
}

static void
xml_escape (const char *s)
{
  for (; s && *s; s++)
    {
      switch (*s)
	{
	case '&':
	  fputs ("&amp;", stdout);
	  break;
	case '<':
	  fputs ("&lt;", stdout);
	  break;
	case '>':
	  fputs ("&gt;", stdout);
	  break;
	case '"':
	  fputs ("&quot;", stdout);
	  break;
	default:
	  putchar (*s);
	}
    }
}

static void
print_xml (MYSQL_RES * res)
{
  MYSQL_FIELD *fields;
  MYSQL_ROW row;
  unsigned n, i;

  fields = mysql_fetch_fields (res);
  n = mysql_num_fields (res);
  printf ("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<rows>\n");
  while ((row = mysql_fetch_row (res)) != NULL)
    {
      printf ("  <row");
      for (i = 0; i < n; i++)
	{
	  printf (" %s=\"", fields[i].name);
	  xml_escape (row[i] != NULL ? row[i] : "");
	  printf ("\"");
	}
      printf ("/>\n");
    }
  printf ("</rows>\n");
}

static gboolean
run_query (SdbSession * sess, const char *sql, GError ** error)
{
  MYSQL_RES *res;

  if (mysql_query (sess->mysql, sql) != 0)
    {
      g_set_error (error, G_IO_ERROR, G_IO_ERROR_FAILED,
		   "%s", mysql_error (sess->mysql));
      return FALSE;
    }
  res = mysql_store_result (sess->mysql);
  if (res == NULL)
    {
      if (mysql_field_count (sess->mysql) == 0)
	return TRUE;
      g_set_error (error, G_IO_ERROR, G_IO_ERROR_FAILED,
		   "%s", mysql_error (sess->mysql));
      return FALSE;
    }
  switch (sess->format)
    {
    case SDB_FMT_CSV:
      print_csv (res);
      break;
    case SDB_FMT_JSON:
      print_json (res);
      break;
    case SDB_FMT_XML:
      print_xml (res);
      break;
    case SDB_FMT_TABLE:
    default:
      print_table (res);
      break;
    }
  mysql_free_result (res);
  return TRUE;
}

static gboolean
ensure_db (SdbSession * sess, GError ** error)
{
  return sdb_session_connect (sess, error);
}

static void
print_help (const char *topic)
{
  if (topic == NULL || topic[0] == '\0')
    {
      puts (_("Commands:"));
      puts ("  SET HOST|PORT|USER|PASSWORD|DATABASE|FORMAT ...;");
      puts ("  SHOW CONNECTION;  CONNECT;  DISCONNECT;  PING;");
      puts ("  LIST SERVICES [MATCHING pat];");
      puts ("  LIST INPUTS|OUTPUTS [MATCHING pat];");
      puts ("  STATISTICS [OF \"service\"];");
      puts ("  DESCRIBE INPUT|OUTPUT \"name\";");
      puts ("  READ INPUT|OUTPUT \"name\" [SINCE t] [UNTIL t] [LAST n];");
      puts ("  LATEST INPUTS|OUTPUTS;  LATEST INPUT|OUTPUT \"name\";");
      puts ("  RELATE INPUT|OUTPUT \"a\", ... [SINCE t] [UNTIL t] [LAST n];");
      puts
	("  DUMP SERVICES|STATS|INPUTS|OUTPUTS [MATCHING /re/] [WITH ...];");
      puts ("  HELP [topic];  QUIT;");
      puts (_("Keywords are English; messages follow the locale (gettext)."));
      return;
    }
  if (g_ascii_strcasecmp (topic, "dump") == 0)
    puts (_("DUMP SERVICES|STATS|INPUTS|OUTPUTS [MATCHING /regex/|\"sub\"]\n"
	    "  [WITH STATS] [WITH LABELS] [WITH HISTORY] [SINCE t] [UNTIL t] [LAST n];"));
  else if (g_ascii_strcasecmp (topic, "read") == 0)
    puts (_("READ INPUT|OUTPUT \"name\" [SINCE t] [UNTIL t] [LAST n];"));
  else if (g_ascii_strcasecmp (topic, "set") == 0)
    puts (_
	  ("SET HOST|USER|PASSWORD|DATABASE \"...\"; SET PORT n; SET FORMAT table|csv|json|xml;"));
  else
    printf (_("No help for '%s'. Try HELP;\n"), topic);
}

gboolean
sdb_exec_stmt (SdbSession * sess, SdbStmt * st, GError ** error)
{
  gchar *sql = NULL;
  gboolean ok = TRUE;

  switch (st->type)
    {
    case SDB_ST_SET_HOST:
      g_free (sess->host);
      sess->host = g_strdup (st->str1);
      sess->host_set = TRUE;
      sess->dirty = TRUE;
      break;
    case SDB_ST_SET_PORT:
      sess->port = st->int1;
      sess->port_set = TRUE;
      sess->dirty = TRUE;
      break;
    case SDB_ST_SET_USER:
      g_free (sess->user);
      sess->user = g_strdup (st->str1);
      sess->user_set = TRUE;
      sess->dirty = TRUE;
      break;
    case SDB_ST_SET_PASSWORD:
      g_free (sess->password);
      sess->password = g_strdup (st->str1);
      sess->password_set = TRUE;
      sess->dirty = TRUE;
      break;
    case SDB_ST_SET_DATABASE:
      g_free (sess->database);
      sess->database = g_strdup (st->str1);
      sess->database_set = TRUE;
      sess->dirty = TRUE;
      break;
    case SDB_ST_SET_FORMAT:
      sess->format = st->format;
      break;
    case SDB_ST_SHOW_CONNECTION:
      sdb_session_apply_gsettings (sess);
      printf
	("host=%s\nport=%d\nuser=%s\ndatabase=%s\npassword=%s\nformat=%s\n",
	 sess->host_set ? sess->host : "", sess->port_set ? sess->port : -1,
	 sess->user_set ? sess->user : "",
	 sess->database_set ? sess->database : "",
	 sess->password_set ? "set" : "unset",
	 sdb_format_name (sess->format));
      break;
    case SDB_ST_CONNECT:
      ok = sdb_session_connect (sess, error);
      if (ok)
	puts (_("connected"));
      break;
    case SDB_ST_DISCONNECT:
      sdb_session_disconnect (sess);
      puts (_("disconnected"));
      break;
    case SDB_ST_PING:
      if (!ensure_db (sess, error))
	return TRUE;
      if (mysql_query (sess->mysql, "SELECT 1") != 0)
	{
	  g_set_error (error, G_IO_ERROR, G_IO_ERROR_FAILED,
		       "%s", mysql_error (sess->mysql));
	  break;
	}
      mysql_free_result (mysql_store_result (sess->mysql));
      printf (_("ok (server %s)\n"), mysql_get_server_info (sess->mysql));
      break;
    case SDB_ST_HELP:
      print_help (st->str1);
      break;
    case SDB_ST_QUIT:
      return FALSE;

    case SDB_ST_LIST_SERVICES:
      if (!ensure_db (sess, error))
	break;
      sql =
	g_strdup
	("SELECT service_name, updated_at FROM stats ORDER BY service_name");
      if (st->has_matching)
	{
	  /* filter client-side after fetch for regex; substring via LIKE */
	  if (!st->matching_is_regex)
	    {
	      gchar *esc = sql_escape (sess->mysql, st->str1);
	      g_free (sql);
	      sql = g_strdup_printf
		("SELECT service_name, updated_at FROM stats "
		 "WHERE service_name LIKE '%%%s%%' ORDER BY service_name",
		 esc);
	      g_free (esc);
	    }
	}
      if (st->has_matching && st->matching_is_regex)
	{
	  MYSQL_RES *res;
	  MYSQL_ROW row;
	  if (mysql_query (sess->mysql, sql) != 0)
	    {
	      g_set_error (error, G_IO_ERROR, G_IO_ERROR_FAILED, "%s",
			   mysql_error (sess->mysql));
	      break;
	    }
	  res = mysql_store_result (sess->mysql);
	  printf ("service_name\tupdated_at\n");
	  while ((row = mysql_fetch_row (res)) != NULL)
	    {
	      if (name_matches (row[0], st))
		printf ("%s\t%s\n", row[0], row[1] ? row[1] : "");
	    }
	  mysql_free_result (res);
	}
      else
	ok = run_query (sess, sql, error);
      break;

    case SDB_ST_STATISTICS:
      if (!ensure_db (sess, error))
	break;
      if (st->str1 != NULL)
	{
	  gchar *esc = sql_escape (sess->mysql, st->str1);
	  sql = g_strdup_printf
	    ("SELECT service_name, updated_at, "
	     "TIMESTAMPDIFF(SECOND, updated_at, UTC_TIMESTAMP()) AS age_s, "
	     "cpu_last, vmrss_last, threads_last "
	     "FROM stats WHERE service_name='%s'", esc);
	  g_free (esc);
	}
      else
	sql = g_strdup
	  ("SELECT service_name, updated_at, "
	   "TIMESTAMPDIFF(SECOND, updated_at, UTC_TIMESTAMP()) AS age_s, "
	   "cpu_last, vmrss_last, threads_last "
	   "FROM stats ORDER BY service_name");
      ok = run_query (sess, sql, error);
      break;

    case SDB_ST_LIST_IO:
    case SDB_ST_DESCRIBE_IO:
      if (!ensure_db (sess, error))
	break;
      {
	const char *ty = label_type (st->io_kind);
	if (st->type == SDB_ST_DESCRIBE_IO)
	  {
	    gchar *esc = sql_escape (sess->mysql, st->str1);
	    sql = g_strdup_printf
	      ("SELECT id, name, description, type, unit, min, max, step "
	       "FROM labels WHERE name='%s' AND type='%s'", esc, ty);
	    g_free (esc);
	  }
	else if (st->has_matching && !st->matching_is_regex)
	  {
	    gchar *esc = sql_escape (sess->mysql, st->str1);
	    sql = g_strdup_printf
	      ("SELECT id, name, type, unit, min, max, step FROM labels "
	       "WHERE type='%s' AND name LIKE '%%%s%%' ORDER BY name", ty,
	       esc);
	    g_free (esc);
	  }
	else
	  {
	    sql = g_strdup_printf
	      ("SELECT id, name, type, unit, min, max, step FROM labels "
	       "WHERE type='%s' ORDER BY name", ty);
	  }
	if (st->has_matching && st->matching_is_regex
	    && st->type == SDB_ST_LIST_IO)
	  {
	    MYSQL_RES *res;
	    MYSQL_ROW row;
	    if (mysql_query (sess->mysql, sql) != 0)
	      {
		g_set_error (error, G_IO_ERROR, G_IO_ERROR_FAILED, "%s",
			     mysql_error (sess->mysql));
		break;
	      }
	    res = mysql_store_result (sess->mysql);
	    printf ("id\tname\ttype\tunit\tmin\tmax\tstep\n");
	    while ((row = mysql_fetch_row (res)) != NULL)
	      {
		if (name_matches (row[1], st))
		  printf ("%s\t%s\t%s\t%s\t%s\t%s\t%s\n",
			  row[0], row[1], row[2], row[3], row[4], row[5],
			  row[6]);
	      }
	    mysql_free_result (res);
	  }
	else
	  ok = run_query (sess, sql, error);
      }
      break;

    case SDB_ST_READ_IO:
      if (!ensure_db (sess, error))
	break;
      {
	gchar *esc = sql_escape (sess->mysql, st->str1);
	GString *q = g_string_new (NULL);
	gint lim = st->has_last ? st->last_n : 100;
	g_string_printf (q,
			 "SELECT h.timestamp, l.name, h.value, h.flags, h.source "
			 "FROM history h JOIN labels l ON l.id=h.label_id "
			 "WHERE l.name='%s' AND l.type='%s'",
			 esc, label_type (st->io_kind));
	if (st->since)
	  {
	    gchar *e = sql_escape (sess->mysql, st->since);
	    g_string_append_printf (q, " AND h.timestamp >= '%s'", e);
	    g_free (e);
	  }
	if (st->until)
	  {
	    gchar *e = sql_escape (sess->mysql, st->until);
	    g_string_append_printf (q, " AND h.timestamp <= '%s'", e);
	    g_free (e);
	  }
	g_string_append_printf (q, " ORDER BY h.timestamp DESC LIMIT %d",
				lim);
	g_free (esc);
	ok = run_query (sess, q->str, error);
	g_string_free (q, TRUE);
      }
      break;

    case SDB_ST_LATEST_IO:
      if (!ensure_db (sess, error))
	break;
      if (!st->io_all && st->str1 != NULL)
	{
	  gchar *esc = sql_escape (sess->mysql, st->str1);
	  sql = g_strdup_printf
	    ("SELECT h.timestamp, l.name, h.value, h.flags, h.source "
	     "FROM history h JOIN labels l ON l.id=h.label_id "
	     "WHERE l.name='%s' AND l.type='%s' "
	     "ORDER BY h.timestamp DESC LIMIT 1",
	     esc, label_type (st->io_kind));
	  g_free (esc);
	}
      else
	{
	  sql = g_strdup_printf
	    ("SELECT h.timestamp, l.name, h.value, h.flags, h.source "
	     "FROM history h "
	     "INNER JOIN ("
	     "  SELECT label_id, MAX(timestamp) AS ts FROM history GROUP BY label_id"
	     ") last ON last.label_id=h.label_id AND last.ts=h.timestamp "
	     "JOIN labels l ON l.id=h.label_id "
	     "WHERE l.type='%s' ORDER BY l.name", label_type (st->io_kind));
	}
      ok = run_query (sess, sql, error);
      break;

    case SDB_ST_RELATE:
      if (!ensure_db (sess, error) || st->relate == NULL)
	break;
      {
	GString *names = g_string_new ("");
	guint i;
	gint lim = st->has_last ? st->last_n : 100;
	for (i = 0; i < st->relate->len; i++)
	  {
	    SdbRelateItem *it = g_ptr_array_index (st->relate, i);
	    gchar *esc = sql_escape (sess->mysql, it->name);
	    if (i)
	      g_string_append (names, ",");
	    g_string_append_printf (names, "'%s'", esc);
	    g_free (esc);
	  }
	{
	  GString *q = g_string_new (NULL);
	  g_string_printf (q,
			   "SELECT h.timestamp AS time, l.type AS kind, l.name, h.value "
			   "FROM history h JOIN labels l ON l.id=h.label_id "
			   "WHERE l.name IN (%s)", names->str);
	  if (st->since)
	    {
	      gchar *e = sql_escape (sess->mysql, st->since);
	      g_string_append_printf (q, " AND h.timestamp >= '%s'", e);
	      g_free (e);
	    }
	  if (st->until)
	    {
	      gchar *e = sql_escape (sess->mysql, st->until);
	      g_string_append_printf (q, " AND h.timestamp <= '%s'", e);
	      g_free (e);
	    }
	  g_string_append_printf (q, " ORDER BY h.timestamp DESC LIMIT %d",
				  lim * (int) st->relate->len);
	  ok = run_query (sess, q->str, error);
	  g_string_free (q, TRUE);
	}
	g_string_free (names, TRUE);
      }
      break;

    case SDB_ST_DUMP:
      if (!ensure_db (sess, error))
	break;
      if (st->with_history && !st->has_last)
	st->last_n = 1000;
      if (st->dump_target == SDB_DUMP_SERVICES
	  || st->dump_target == SDB_DUMP_STATS)
	{
	  const char *base =
	    st->with_stats || st->dump_target == SDB_DUMP_STATS
	    ? "SELECT service_name, updated_at, cpu_last, vmrss_last, "
	    "threads_last, vmsize_last FROM stats"
	    : "SELECT service_name, updated_at FROM stats";
	  sql = g_strdup_printf ("%s ORDER BY service_name", base);
	  if (st->has_matching && st->matching_is_regex)
	    {
	      MYSQL_RES *res;
	      MYSQL_ROW row;
	      unsigned n, i;
	      MYSQL_FIELD *fields;
	      if (mysql_query (sess->mysql, sql) != 0)
		{
		  g_set_error (error, G_IO_ERROR, G_IO_ERROR_FAILED, "%s",
			       mysql_error (sess->mysql));
		  break;
		}
	      res = mysql_store_result (sess->mysql);
	      fields = mysql_fetch_fields (res);
	      n = mysql_num_fields (res);
	      for (i = 0; i < n; i++)
		printf ("%s%s", i ? "\t" : "", fields[i].name);
	      printf ("\n");
	      while ((row = mysql_fetch_row (res)) != NULL)
		{
		  if (!name_matches (row[0], st))
		    continue;
		  for (i = 0; i < n; i++)
		    printf ("%s%s", i ? "\t" : "", row[i] ? row[i] : "");
		  printf ("\n");
		}
	      mysql_free_result (res);
	    }
	  else if (st->has_matching && !st->matching_is_regex)
	    {
	      gchar *esc = sql_escape (sess->mysql, st->str1);
	      g_free (sql);
	      sql = g_strdup_printf
		("%s WHERE service_name LIKE '%%%s%%' ORDER BY service_name",
		 base, esc);
	      g_free (esc);
	      ok = run_query (sess, sql, error);
	    }
	  else
	    ok = run_query (sess, sql, error);
	}
      else
	{
	  /* INPUTS / OUTPUTS dump */
	  SdbIoKind kind =
	    st->dump_target ==
	    SDB_DUMP_INPUTS ? SDB_KIND_INPUT : SDB_KIND_OUTPUT;
	  const char *ty = label_type (kind);
	  GString *q = g_string_new (NULL);
	  g_string_printf (q,
			   "SELECT id, name, description, type, unit, min, max, step "
			   "FROM labels WHERE type='%s' ORDER BY name", ty);
	  if (mysql_query (sess->mysql, q->str) != 0)
	    {
	      g_set_error (error, G_IO_ERROR, G_IO_ERROR_FAILED, "%s",
			   mysql_error (sess->mysql));
	      g_string_free (q, TRUE);
	      break;
	    }
	  {
	    MYSQL_RES *res = mysql_store_result (sess->mysql);
	    MYSQL_ROW row;
	    GPtrArray *names = g_ptr_array_new_with_free_func (g_free);
	    if (st->with_labels || !st->with_history)
	      {
		/* print labels using current format via temp — simple TSV header */
		printf ("# labels\n");
		printf
		  ("id\tname\tdescription\ttype\tunit\tmin\tmax\tstep\n");
	      }
	    while ((row = mysql_fetch_row (res)) != NULL)
	      {
		if (!name_matches (row[1], st))
		  continue;
		g_ptr_array_add (names, g_strdup (row[1]));
		if (st->with_labels || !st->with_history)
		  printf ("%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n",
			  row[0], row[1], row[2] ? row[2] : "", row[3],
			  row[4], row[5], row[6], row[7]);
	      }
	    mysql_free_result (res);
	    if (st->with_history)
	      {
		guint i;
		gint lim = st->has_last ? st->last_n : 1000;
		printf ("# history\n");
		for (i = 0; i < names->len; i++)
		  {
		    const char *nm = g_ptr_array_index (names, i);
		    gchar *esc = sql_escape (sess->mysql, nm);
		    GString *hq = g_string_new (NULL);
		    g_string_printf (hq,
				     "SELECT h.timestamp, l.name, h.value, h.flags, h.source "
				     "FROM history h JOIN labels l ON l.id=h.label_id "
				     "WHERE l.name='%s'", esc);
		    if (st->since)
		      {
			gchar *e = sql_escape (sess->mysql, st->since);
			g_string_append_printf (hq,
						" AND h.timestamp >= '%s'",
						e);
			g_free (e);
		      }
		    if (st->until)
		      {
			gchar *e = sql_escape (sess->mysql, st->until);
			g_string_append_printf (hq,
						" AND h.timestamp <= '%s'",
						e);
			g_free (e);
		      }
		    g_string_append_printf (hq,
					    " ORDER BY h.timestamp DESC LIMIT %d",
					    lim);
		    g_free (esc);
		    ok = run_query (sess, hq->str, error);
		    g_string_free (hq, TRUE);
		    if (!ok)
		      break;
		  }
	      }
	    g_ptr_array_free (names, TRUE);
	  }
	  g_string_free (q, TRUE);
	}
      break;

    default:
      g_set_error (error, G_IO_ERROR, G_IO_ERROR_FAILED,
		   "%s", _("internal: unknown statement"));
      ok = FALSE;
      break;
    }

  g_free (sql);
  return TRUE;
}
