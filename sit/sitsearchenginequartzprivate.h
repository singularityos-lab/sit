/*
 * Copyright (C) 2007  Kristian Rietveld  <kris@gtk.org>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include "sitsearchengineprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_SEARCH_ENGINE_QUARTZ			(_sit_search_engine_quartz_get_type ())
#define SIT_SEARCH_ENGINE_QUARTZ(obj)			(G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_SEARCH_ENGINE_QUARTZ, SitSearchEngineQuartz))
#define SIT_SEARCH_ENGINE_QUARTZ_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_SEARCH_ENGINE_QUARTZ, SitSearchEngineQuartzClass))
#define SIT_IS_SEARCH_ENGINE_QUARTZ(obj)		(G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_SEARCH_ENGINE_QUARTZ))
#define SIT_IS_SEARCH_ENGINE_QUARTZ_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_SEARCH_ENGINE_QUARTZ))
#define SIT_SEARCH_ENGINE_QUARTZ_GET_CLASS(obj)		(G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_SEARCH_ENGINE_QUARTZ, SitSearchEngineQuartzClass))

typedef struct _SitSearchEngineQuartz SitSearchEngineQuartz;
typedef struct _SitSearchEngineQuartzClass SitSearchEngineQuartzClass;
typedef struct _SitSearchEngineQuartzPrivate SitSearchEngineQuartzPrivate;

struct _SitSearchEngineQuartz
{
  SitSearchEngine parent;

  SitSearchEngineQuartzPrivate *priv;
};

struct _SitSearchEngineQuartzClass
{
  SitSearchEngineClass parent_class;
};

GType            _sit_search_engine_quartz_get_type (void);
SitSearchEngine *_sit_search_engine_quartz_new      (void);

G_END_DECLS

