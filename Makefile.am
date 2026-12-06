#
# starter-addons - Makefile.am
#
# Copyright (C) 2026 Christian Brunello <brncrs@gmail.com>
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.

DIST_SUBDIRS = starter-core starter-configurable-service \
	starter-configurable-adapter doc po
SUBDIRS = po

if ENABLE_CORE
SUBDIRS += starter-core
endif

if ENABLE_STCS
SUBDIRS += starter-configurable-service
endif

if ENABLE_STCA
SUBDIRS += starter-configurable-adapter
endif

SUBDIRS += doc

EXTRA_DIST = README AUTHORS NEWS ChangeLog TODO ABOUT-NLS i18n.h \
	COPYING COPYING.LESSER \
	starter-configurable-service/plugins/README \
	starter-core/tools/README \
	starter-configurable-adapter/tools/README \
	starter-configurable-adapter/plugins/README \
	starter-addons.pc.in


pkgconfigdir = $(libdir)/pkgconfig
pkgconfig_DATA = starter-addons.pc

.PHONY: doc
doc:
	$(MAKE) $(AM_MAKEFLAGS) -C doc pdf
