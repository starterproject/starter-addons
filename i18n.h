/*
 * starter-addons - i18n.h
 *
 * Copyright (C) 2026 Christian Brunello <brncrs@gmail.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */

#ifndef STARTER_ADDONS_I18N_H_INCLUDED
#define STARTER_ADDONS_I18N_H_INCLUDED

#include "config.h"

#include <libintl.h>

/* UI messages and help descriptions only.  Language keywords stay English. */
#define _(String) gettext (String)
#define N_(String) (String)

#endif /* STARTER_ADDONS_I18N_H_INCLUDED */
