/*
 * Copyright (C) 2005 Novell, Inc.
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
 *
 * Author: Anders Carlsson <andersca@imendio.com> 
 *
 * Based on nautilus-search-engine.h
 */

#pragma once

#include "sitquery.h"
#include "sitfilesystemmodelprivate.h"
#include <gio/gio.h>

G_BEGIN_DECLS

#define SIT_TYPE_SEARCH_ENGINE		(_sit_search_engine_get_type ())
#define SIT_SEARCH_ENGINE(obj)		(G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_SEARCH_ENGINE, SitSearchEngine))
#define SIT_SEARCH_ENGINE_CLASS(klass)	(G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_SEARCH_ENGINE, SitSearchEngineClass))
#define SIT_IS_SEARCH_ENGINE(obj)		(G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_SEARCH_ENGINE))
#define SIT_IS_SEARCH_ENGINE_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_SEARCH_ENGINE))
#define SIT_SEARCH_ENGINE_GET_CLASS(obj)    (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_SEARCH_ENGINE, SitSearchEngineClass))

typedef struct _SitSearchEngine SitSearchEngine;
typedef struct _SitSearchEngineClass SitSearchEngineClass;
typedef struct _SitSearchEnginePrivate SitSearchEnginePrivate;
typedef struct _SitSearchHit SitSearchHit;

G_DEFINE_AUTOPTR_CLEANUP_FUNC (SitSearchEngine, g_object_unref)

struct _SitSearchHit
{
  GFile *file;
  GFileInfo *info; /* may be NULL */
};

struct _SitSearchEngine
{
  GObject parent;

  SitSearchEnginePrivate *priv;
};

struct _SitSearchEngineClass 
{
  GObjectClass parent_class;
  
  /* VTable */
  void     (*set_query)       (SitSearchEngine *engine, 
			       SitQuery        *query);
  void     (*start)           (SitSearchEngine *engine);
  void     (*stop)            (SitSearchEngine *engine);
  
  /* Signals */
  void     (*hits_added)      (SitSearchEngine *engine, 
			       GList           *hits);
  void     (*finished)        (SitSearchEngine *engine);
  void     (*error)           (SitSearchEngine *engine, 
			       const char      *error_message);
};

GType            _sit_search_engine_get_type        (void);

SitSearchEngine* _sit_search_engine_new             (void);

void             _sit_search_engine_set_query       (SitSearchEngine *engine, 
                                                     SitQuery        *query);
void	         _sit_search_engine_start           (SitSearchEngine *engine);
void	         _sit_search_engine_stop            (SitSearchEngine *engine);

void	         _sit_search_engine_hits_added      (SitSearchEngine *engine, 
						     GList           *hits);
void             _sit_search_engine_finished        (SitSearchEngine *engine,
                                                     gboolean         got_results);
void	         _sit_search_engine_error           (SitSearchEngine *engine, 
						     const char      *error_message);

void             _sit_search_hit_free (SitSearchHit *hit);
SitSearchHit    *_sit_search_hit_dup (SitSearchHit *hit);

void             _sit_search_engine_set_model       (SitSearchEngine    *engine,
                                                     SitFileSystemModel *model);

G_END_DECLS

