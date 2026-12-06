/*
 * starter-db — plant database explorer (STARTER add-ons)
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

#include "i18n.h"
#include "starter-db-exec.h"
#include "starter-db-session.h"

#include <gio/gio.h>
#include <glib.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void
print_version (void)
{
  g_print ("%s (%s) %s\n", g_get_prgname (), PACKAGE_NAME, PACKAGE_VERSION);
  g_print ("Copyright (C) 2026 Christian Brunello.\n");
  g_print
    ("License GPLv3+: GNU GPL version 3 or later <https://gnu.org/licenses/gpl.html>\n"
     "This is free software: you are free to change and redistribute it.\n"
     "There is NO WARRANTY, to the extent permitted by law.\n");
}

static gboolean
run_text (SdbSession * sess, const char *text, GError ** error)
{
  gchar **parts;
  guint i;

  /* Split on ';' keeping simple statements */
  parts = g_strsplit (text, ";", -1);
  for (i = 0; parts[i] != NULL; i++)
    {
      gchar *stmt;
      SdbStmt parsed;
      gboolean cont;

      stmt = g_strstrip (parts[i]);
      if (stmt[0] == '\0')
	continue;
      {
	gchar *with_semi = g_strdup_printf ("%s;", stmt);
	if (sdb_parse_string (with_semi) != 0)
	  {
	    g_free (with_semi);
	    g_set_error (error, G_IO_ERROR, G_IO_ERROR_FAILED,
			 "%s", _("parse error"));
	    g_strfreev (parts);
	    return FALSE;
	  }
	g_free (with_semi);
      }
      parsed = sdb_parsed_stmt;
      /* steal strings from global into local copy */
      memset (&sdb_parsed_stmt, 0, sizeof (sdb_parsed_stmt));
      sdb_parsed_stmt.last_n = 100;
      cont = sdb_exec_stmt (sess, &parsed, error);
      sdb_stmt_clear (&parsed);
      if (*error != NULL)
	{
	  g_strfreev (parts);
	  return FALSE;
	}
      if (!cont)
	{
	  g_strfreev (parts);
	  return TRUE;
	}
    }
  g_strfreev (parts);
  return TRUE;
}

static int
repl (SdbSession * sess)
{
  gchar *line = NULL;
  gsize len = 0;
  GString *buf = g_string_new (NULL);

  while (TRUE)
    {
      ssize_t n;
      GError *err = NULL;

      fputs ("starter-db> ", stdout);
      fflush (stdout);
      n = getline (&line, &len, stdin);
      if (n < 0)
	break;
      g_string_append (buf, line);
      if (strchr (line, ';') == NULL)
	continue;
      if (!run_text (sess, buf->str, &err))
	{
	  if (err)
	    {
	      g_printerr ("%s: %s\n", g_get_prgname (), err->message);
	      g_clear_error (&err);
	    }
	}
      g_string_truncate (buf, 0);
    }
  free (line);
  g_string_free (buf, TRUE);
  return 0;
}

int
main (int argc, char **argv)
{
  gboolean show_version = FALSE;
  gchar *opt_host = NULL;
  gint opt_port = -1;
  gchar *opt_user = NULL;
  gchar *opt_password = NULL;
  gchar *opt_database = NULL;
  gchar *opt_format = NULL;
  gchar *opt_command = NULL;
  gchar *opt_file = NULL;
  GError *error = NULL;
  SdbSession sess;
  GOptionEntry entries[] = {
    {"host", 0, 0, G_OPTION_ARG_STRING, &opt_host,
     N_("MySQL host"), "HOST"},
    {"port", 0, 0, G_OPTION_ARG_INT, &opt_port,
     N_("MySQL port"), "PORT"},
    {"user", 0, 0, G_OPTION_ARG_STRING, &opt_user,
     N_("MySQL user"), "USER"},
    {"password", 0, 0, G_OPTION_ARG_STRING, &opt_password,
     N_("MySQL password"), "PASS"},
    {"database", 0, 0, G_OPTION_ARG_STRING, &opt_database,
     N_("MySQL database name"), "NAME"},
    {"format", 0, 0, G_OPTION_ARG_STRING, &opt_format,
     N_("Output format: table, csv, json, xml"), "FMT"},
    {"command", 'c', 0, G_OPTION_ARG_STRING, &opt_command,
     N_("Run statements and exit"), "STMT"},
    {"file", 'f', 0, G_OPTION_ARG_FILENAME, &opt_file,
     N_("Run statements from file"), "FILE"},
    {"version", 'V', 0, G_OPTION_ARG_NONE, &show_version,
     N_("Print version information and exit"), NULL},
    G_OPTION_ENTRY_NULL
  };
  GOptionContext *ctx;
  int status = 0;

  setlocale (LC_ALL, "");
  bindtextdomain (GETTEXT_PACKAGE, LOCALEDIR);
  bind_textdomain_codeset (GETTEXT_PACKAGE, "UTF-8");
  textdomain (GETTEXT_PACKAGE);

  g_set_prgname (argv[0] != NULL ? argv[0] : "starter-db");

  ctx = g_option_context_new (_("- explore STARTER plant database"));
  g_option_context_add_main_entries (ctx, entries, GETTEXT_PACKAGE);
  if (!g_option_context_parse (ctx, &argc, &argv, &error))
    {
      g_printerr ("%s: %s\n", g_get_prgname (), error->message);
      g_error_free (error);
      g_option_context_free (ctx);
      return EXIT_FAILURE;
    }
  g_option_context_free (ctx);

  if (show_version)
    {
      print_version ();
      return EXIT_SUCCESS;
    }

  sdb_session_init (&sess);
  sdb_session_seed (&sess, opt_host, opt_port, opt_user, opt_password,
		    opt_database);
  if (opt_format != NULL)
    {
      SdbFormat f;
      if (!sdb_format_parse (opt_format, &f))
	{
	  g_printerr ("%s: %s\n", g_get_prgname (), _("unknown format"));
	  status = EXIT_FAILURE;
	  goto out;
	}
      sess.format = f;
    }

  if (opt_command != NULL)
    {
      if (!run_text (&sess, opt_command, &error))
	{
	  g_printerr ("%s: %s\n", g_get_prgname (),
		      error ? error->message : _("failed"));
	  g_clear_error (&error);
	  status = EXIT_FAILURE;
	}
    }
  else if (opt_file != NULL)
    {
      gchar *contents = NULL;
      if (!g_file_get_contents (opt_file, &contents, NULL, &error))
	{
	  g_printerr ("%s: %s\n", g_get_prgname (), error->message);
	  g_clear_error (&error);
	  status = EXIT_FAILURE;
	}
      else
	{
	  if (!run_text (&sess, contents, &error))
	    {
	      g_printerr ("%s: %s\n", g_get_prgname (),
			  error ? error->message : _("failed"));
	      g_clear_error (&error);
	      status = EXIT_FAILURE;
	    }
	  g_free (contents);
	}
    }
  else if (isatty (STDIN_FILENO))
    status = repl (&sess);
  else
    {
      gchar *contents = NULL;
      gsize len = 0;
      GIOChannel *ch = g_io_channel_unix_new (STDIN_FILENO);
      if (g_io_channel_read_to_end (ch, &contents, &len, &error)
	  != G_IO_STATUS_NORMAL)
	{
	  g_printerr ("%s: %s\n", g_get_prgname (),
		      error ? error->message : _("read failed"));
	  g_clear_error (&error);
	  status = EXIT_FAILURE;
	}
      else if (!run_text (&sess, contents, &error))
	{
	  g_printerr ("%s: %s\n", g_get_prgname (),
		      error ? error->message : _("failed"));
	  g_clear_error (&error);
	  status = EXIT_FAILURE;
	}
      g_free (contents);
      g_io_channel_unref (ch);
    }

out:
  sdb_session_clear (&sess);
  g_free (opt_host);
  g_free (opt_user);
  g_free (opt_password);
  g_free (opt_database);
  g_free (opt_format);
  g_free (opt_command);
  g_free (opt_file);
  return status;
}
