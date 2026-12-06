/*
 * current-time — local wall clock as JSON for STCS process-transport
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

#include <glib.h>

static gboolean show_version = FALSE;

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

static unsigned
calculate_day_minutes (GDateTime * p)
{
  int hour;
  int minute;

  hour = g_date_time_get_hour (p);
  minute = g_date_time_get_minute (p);

  return (unsigned) (hour * 60 + minute);
}

static unsigned
calculate_day_seconds (GDateTime * p)
{
  unsigned minutes;
  int seconds;

  minutes = calculate_day_minutes (p);
  seconds = (int) g_date_time_get_seconds (p);

  return minutes * 60 + (unsigned) seconds;
}

int
main (int argc, char *argv[])
{
  g_autoptr (GDateTime) now = NULL;
  g_autoptr (GOptionContext) context = NULL;
  GError *error = NULL;
  GOptionEntry entries[] = {
    {"version", 'V', 0, G_OPTION_ARG_NONE, &show_version,
     "Print version information and exit", NULL},
    G_OPTION_ENTRY_NULL
  };

  g_set_prgname (argv[0] != NULL ? argv[0] : "current-time");

  context = g_option_context_new ("- print local time as JSON");
  g_option_context_add_main_entries (context, entries, NULL);

  if (!g_option_context_parse (context, &argc, &argv, &error))
    {
      g_printerr ("%s: %s\n", g_get_prgname (),
		  error != NULL ? error->message : "unknown error");
      g_clear_error (&error);
      return EXIT_FAILURE;
    }

  if (show_version)
    {
      print_version ();
      return EXIT_SUCCESS;
    }

  now = g_date_time_new_now_local ();

  printf ("{"
	  "\"year\": %u, "
	  "\"month\": %u, "
	  "\"day\": %u, "
	  "\"hour\": %u, "
	  "\"minute\": %u, "
	  "\"second\": %u, "
	  "\"dayMinutes\": %u, "
	  "\"daySeconds\": %u, "
	  "\"unix\": %ld, "
	  "\"UTCOffset\": %lu, "
	  "\"timezone\": \"%s\""
	  "}",
	  (unsigned) g_date_time_get_year (now),
	  (unsigned) g_date_time_get_month (now),
	  (unsigned) g_date_time_get_day_of_month (now),
	  (unsigned) g_date_time_get_hour (now),
	  (unsigned) g_date_time_get_minute (now),
	  (unsigned) g_date_time_get_seconds (now),
	  calculate_day_minutes (now),
	  calculate_day_seconds (now),
	  (long) g_date_time_to_unix (now),
	  (long) g_date_time_get_utc_offset (now),
	  g_date_time_get_timezone_abbreviation (now));

  return EXIT_SUCCESS;
}
