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

#ifndef STARTER_DB_SESSION_H_INCLUDED
#define STARTER_DB_SESSION_H_INCLUDED

#include <glib.h>
#include <mysql.h>

#include "starter-db-ast.h"

typedef struct
{
  gchar *host;
  gint port;
  gchar *user;
  gchar *password;
  gchar *database;
  gboolean host_set;
  gboolean port_set;
  gboolean user_set;
  gboolean password_set;
  gboolean database_set;
  SdbFormat format;
  MYSQL *mysql;
  gboolean dirty;
} SdbSession;

void sdb_session_init (SdbSession * s);
void sdb_session_clear (SdbSession * s);

/* Seed from cmdline (non-NULL / port>=0 means set). */
void sdb_session_seed (SdbSession * s,
		       const gchar * host, gint port,
		       const gchar * user, const gchar * password,
		       const gchar * database);

/* Fill unset params from GSettings org.starter.core (lazy). */
void sdb_session_apply_gsettings (SdbSession * s);

gboolean sdb_session_params_complete (const SdbSession * s, GError ** error);
gboolean sdb_session_connect (SdbSession * s, GError ** error);
void sdb_session_disconnect (SdbSession * s);

const char *sdb_format_name (SdbFormat f);
gboolean sdb_format_parse (const char *name, SdbFormat * out);

#endif /* STARTER_DB_SESSION_H_INCLUDED */
