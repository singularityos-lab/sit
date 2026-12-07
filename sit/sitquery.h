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
 * Based on nautilus-query.h
 */

#pragma once

#include <gio/gio.h>

G_BEGIN_DECLS

#define SIT_TYPE_QUERY          (sit_query_get_type ())
#define SIT_QUERY(obj)          (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_QUERY, SitQuery))
#define SIT_QUERY_CLASS(klass)  (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_QUERY, SitQueryClass))
#define SIT_IS_QUERY(obj)               (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_QUERY))
#define SIT_IS_QUERY_CLASS(klass)       (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_QUERY))
#define SIT_QUERY_GET_CLASS(obj)    (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_QUERY, SitQueryClass))

typedef struct _SitQuery SitQuery;
typedef struct _SitQueryClass SitQueryClass;
typedef struct _SitQueryPrivate SitQueryPrivate;

struct _SitQuery
{
  GObject parent;
};

struct _SitQueryClass
{
  GObjectClass parent_class;
};

GType        sit_query_get_type       (void);

SitQuery    *sit_query_new            (void);

const char *sit_query_get_text       (SitQuery    *query);
void         sit_query_set_text       (SitQuery    *query,
                                       const char *text);

GFile       *sit_query_get_location   (SitQuery    *query);
void         sit_query_set_location   (SitQuery    *query,
                                       GFile       *file);

gboolean     sit_query_matches_string (SitQuery    *query,
                                       const char *string);

G_END_DECLS

