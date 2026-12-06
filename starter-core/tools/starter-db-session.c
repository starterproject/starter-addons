/*
 * starter-db — connection session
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

#include "starter-db-session.h"

#include "i18n.h"

#include <gio/gio.h>
#include <string.h>

void
sdb_session_init (SdbSession * s)
{
  memset (s, 0, sizeof (*s));
  s->port = -1;
  s->format = SDB_FMT_TABLE;
}

void
sdb_session_clear (SdbSession * s)
{
  sdb_session_disconnect (s);
  g_free (s->host);
  g_free (s->user);
  g_free (s->password);
  g_free (s->database);
  memset (s, 0, sizeof (*s));
  s->port = -1;
}

void
sdb_session_apply_gsettings (SdbSession * s)
{
  GSettingsSchemaSource *src;
  GSettingsSchema *schema;
  GSettings *gs;
  gchar *v;

  src = g_settings_schema_source_get_default ();
  if (src == NULL)
    return;
  schema = g_settings_schema_source_lookup (src, "org.starter.core", TRUE);
  if (schema == NULL)
    return;
  g_settings_schema_unref (schema);

  gs = g_settings_new ("org.starter.core");
  if (gs == NULL)
    return;

  if (!s->host_set)
    {
      v = g_settings_get_string (gs, "db-host");
      if (v != NULL && v[0] != '\0')
	{
	  g_free (s->host);
	  s->host = v;
	  s->host_set = TRUE;
	}
      else
	g_free (v);
    }
  if (!s->port_set)
    {
      s->port = g_settings_get_int (gs, "db-port");
      s->port_set = TRUE;
    }
  if (!s->user_set)
    {
      v = g_settings_get_string (gs, "db-user");
      if (v != NULL && v[0] != '\0')
	{
	  g_free (s->user);
	  s->user = v;
	  s->user_set = TRUE;
	}
      else
	g_free (v);
    }
  if (!s->password_set)
    {
      v = g_settings_get_string (gs, "db-pass");
      if (v != NULL)
	{
	  g_free (s->password);
	  s->password = v;
	  s->password_set = TRUE;
	}
    }
  if (!s->database_set)
    {
      v = g_settings_get_string (gs, "db-name");
      if (v != NULL && v[0] != '\0')
	{
	  g_free (s->database);
	  s->database = v;
	  s->database_set = TRUE;
	}
      else
	g_free (v);
    }
  g_object_unref (gs);
}

void
sdb_session_seed (SdbSession * s,
		  const gchar * host, gint port,
		  const gchar * user, const gchar * password,
		  const gchar * database)
{
  if (host != NULL)
    {
      g_free (s->host);
      s->host = g_strdup (host);
      s->host_set = TRUE;
    }
  if (port >= 0)
    {
      s->port = port;
      s->port_set = TRUE;
    }
  if (user != NULL)
    {
      g_free (s->user);
      s->user = g_strdup (user);
      s->user_set = TRUE;
    }
  if (password != NULL)
    {
      g_free (s->password);
      s->password = g_strdup (password);
      s->password_set = TRUE;
    }
  if (database != NULL)
    {
      g_free (s->database);
      s->database = g_strdup (database);
      s->database_set = TRUE;
    }
  /* GSettings filled lazily on connect so HELP/--version stay quiet. */
}

gboolean
sdb_session_params_complete (const SdbSession * s, GError ** error)
{
  /* Mutable cast: fill gaps from gsettings before validating. */
  sdb_session_apply_gsettings ((SdbSession *) s);

  if (!s->host_set || s->host == NULL || s->host[0] == '\0')
    {
      g_set_error (error, G_IO_ERROR, G_IO_ERROR_FAILED,
		   "%s",
		   _
		   ("missing database host (SET HOST or --host / gsettings)"));
      return FALSE;
    }
  if (!s->port_set || s->port <= 0)
    {
      g_set_error (error, G_IO_ERROR, G_IO_ERROR_FAILED,
		   "%s",
		   _
		   ("missing database port (SET PORT or --port / gsettings)"));
      return FALSE;
    }
  if (!s->user_set || s->user == NULL || s->user[0] == '\0')
    {
      g_set_error (error, G_IO_ERROR, G_IO_ERROR_FAILED,
		   "%s",
		   _
		   ("missing database user (SET USER or --user / gsettings)"));
      return FALSE;
    }
  if (!s->password_set)
    {
      g_set_error (error, G_IO_ERROR, G_IO_ERROR_FAILED,
		   "%s",
		   _
		   ("missing database password (SET PASSWORD or --password / gsettings)"));
      return FALSE;
    }
  if (!s->database_set || s->database == NULL || s->database[0] == '\0')
    {
      g_set_error (error, G_IO_ERROR, G_IO_ERROR_FAILED,
		   "%s",
		   _
		   ("missing database name (SET DATABASE or --database / gsettings)"));
      return FALSE;
    }
  return TRUE;
}

gboolean
sdb_session_connect (SdbSession * s, GError ** error)
{
  if (!sdb_session_params_complete (s, error))
    return FALSE;

  if (s->mysql != NULL && !s->dirty)
    return TRUE;

  sdb_session_disconnect (s);

  s->mysql = mysql_init (NULL);
  if (s->mysql == NULL)
    {
      g_set_error (error, G_IO_ERROR, G_IO_ERROR_FAILED,
		   "%s", _("mysql_init failed"));
      return FALSE;
    }

  if (mysql_real_connect (s->mysql, s->host, s->user, s->password,
			  s->database, (unsigned) s->port, NULL, 0) == NULL)
    {
      g_set_error (error, G_IO_ERROR, G_IO_ERROR_FAILED,
		   _("connect failed: %s"), mysql_error (s->mysql));
      mysql_close (s->mysql);
      s->mysql = NULL;
      return FALSE;
    }

  mysql_query (s->mysql, "SET SESSION TRANSACTION READ ONLY");
  s->dirty = FALSE;
  return TRUE;
}

void
sdb_session_disconnect (SdbSession * s)
{
  if (s->mysql != NULL)
    {
      mysql_close (s->mysql);
      s->mysql = NULL;
    }
}

const char *
sdb_format_name (SdbFormat f)
{
  switch (f)
    {
    case SDB_FMT_CSV:
      return "csv";
    case SDB_FMT_JSON:
      return "json";
    case SDB_FMT_XML:
      return "xml";
    case SDB_FMT_TABLE:
    default:
      return "table";
    }
}

gboolean
sdb_format_parse (const char *name, SdbFormat * out)
{
  if (g_ascii_strcasecmp (name, "table") == 0)
    *out = SDB_FMT_TABLE;
  else if (g_ascii_strcasecmp (name, "csv") == 0)
    *out = SDB_FMT_CSV;
  else if (g_ascii_strcasecmp (name, "json") == 0)
    *out = SDB_FMT_JSON;
  else if (g_ascii_strcasecmp (name, "xml") == 0)
    *out = SDB_FMT_XML;
  else
    return FALSE;
  return TRUE;
}
