/*
 * sun-position — solar azimuth/elevation as JSON for STCS process-transport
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

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include <glib.h>

#define PI 3.14159265358979323846

#define INV_LAT 100.0
#define INV_LON 200.0

typedef struct
{
  double azimuth;		/* 0° = north, 180° = south */
  double elevation;		/* degrees above the horizon */
} SolarPosition;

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

static SolarPosition
calculate_current_solar_position (double lat, double lon)
{
  SolarPosition pos;
  g_autoptr (GDateTime) dt_local = NULL;
  g_autoptr (GDateTime) dt = NULL;
  int day_of_year;
  double hour_utc;
  double declination;
  double b;
  double eq_time;
  double solar_time_fix;
  double solar_hour;
  double hour_angle;
  double lat_rad;
  double decl_rad;
  double h_rad;
  double sin_elev;
  double cos_az;

  dt_local = g_date_time_new_now_local ();

  /* Convert to UTC to remove time zones and daylight saving. */
  dt = g_date_time_to_utc (dt_local);

  day_of_year = g_date_time_get_day_of_year (dt);

  hour_utc = g_date_time_get_hour (dt)
    + (g_date_time_get_minute (dt) / 60.0)
    + (g_date_time_get_second (dt) / 3600.0);

  declination = 23.45 * sin (2.0 * PI * (284 + day_of_year) / 365.0
			     * (PI / 180.0));

  b = 2.0 * PI * (day_of_year - 81) / 364.0;
  eq_time = 9.87 * sin (2.0 * b) - 7.53 * cos (b) - 1.5 * sin (b);

  /* Local solar time: each degree east of Greenwich adds 4 minutes. */
  solar_time_fix = eq_time + (4.0 * lon);
  solar_hour = hour_utc + (solar_time_fix / 60.0);

  hour_angle = 15.0 * (solar_hour - 12.0);

  lat_rad = lat * (PI / 180.0);
  decl_rad = declination * (PI / 180.0);
  h_rad = hour_angle * (PI / 180.0);

  sin_elev = sin (lat_rad) * sin (decl_rad)
    + cos (lat_rad) * cos (decl_rad) * cos (h_rad);
  if (sin_elev > 1.0)
    sin_elev = 1.0;
  else if (sin_elev < -1.0)
    sin_elev = -1.0;
  pos.elevation = asin (sin_elev) * (180.0 / PI);

  cos_az = (sin (decl_rad) - sin (lat_rad) * sin_elev)
    / (cos (lat_rad) * cos (asin (sin_elev)));
  if (cos_az > 1.0)
    cos_az = 1.0;
  else if (cos_az < -1.0)
    cos_az = -1.0;
  pos.azimuth = acos (cos_az) * (180.0 / PI);

  if (solar_hour > 12.0 || hour_angle > 0)
    pos.azimuth = 360.0 - pos.azimuth;

  return pos;
}

int
main (int argc, char *argv[])
{
  time_t timestamp;
  double latitude = INV_LAT;
  double longitude = INV_LON;
  SolarPosition pos;
  g_autoptr (GOptionContext) context = NULL;
  g_autoptr (GDateTime) now = NULL;
  GError *error = NULL;
  GOptionEntry entries[] = {
    {"latitude", 'a', 0, G_OPTION_ARG_DOUBLE, &latitude,
     "Reference latitude", "LAT"},
    {"longitude", 'o', 0, G_OPTION_ARG_DOUBLE, &longitude,
     "Reference longitude", "LON"},
    {"version", 'V', 0, G_OPTION_ARG_NONE, &show_version,
     "Print version information and exit", NULL},
    G_OPTION_ENTRY_NULL
  };

  g_set_prgname (argv[0] != NULL ? argv[0] : "sun-position");

  context = g_option_context_new ("- print solar position as JSON");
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

  if (latitude == INV_LAT && longitude == INV_LON)
    {
      g_printerr ("%s: latitude and longitude are mandatory\n"
		  "Try '%s --help' for more information.\n",
		  g_get_prgname (), g_get_prgname ());
      return EXIT_FAILURE;
    }

  pos = calculate_current_solar_position (latitude, longitude);

  now = g_date_time_new_now_local ();

  timestamp = g_date_time_to_unix (now);

  printf ("{\"timestamp\": %lu, \"latitude\": %lf, \"longitude\": %lf, "
	  "\"azimuth\": %lf, \"elevation\": %lf}",
	  (unsigned long) timestamp, latitude, longitude, pos.azimuth,
	  pos.elevation);

  return EXIT_SUCCESS;
}
