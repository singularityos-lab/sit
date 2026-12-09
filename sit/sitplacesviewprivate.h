/* sitplacesview.h
 *
 * Copyright (C) 2015 Georges Basile Stavracas Neto <georges.stavracas@gmail.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published
 * by the Free Software Foundation, either version 2.1 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitbox.h>
#include <sit/sitplacessidebarprivate.h>

G_BEGIN_DECLS

#define SIT_TYPE_PLACES_VIEW        (sit_places_view_get_type ())
#define SIT_PLACES_VIEW(obj)        (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_PLACES_VIEW, SitPlacesView))
#define SIT_PLACES_VIEW_CLASS(klass)(G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_PLACES_VIEW, SitPlacesViewClass))
#define SIT_IS_PLACES_VIEW(obj)     (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_PLACES_VIEW))
#define SIT_IS_PLACES_VIEW_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_PLACES_VIEW))
#define SIT_PLACES_VIEW_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_PLACES_VIEW, SitPlacesViewClass))

typedef struct _SitPlacesView SitPlacesView;
typedef struct _SitPlacesViewClass SitPlacesViewClass;

GType              sit_places_view_get_type                      (void) G_GNUC_CONST;

SitPlacesOpenFlags sit_places_view_get_open_flags                (SitPlacesView      *view);
void               sit_places_view_set_open_flags                (SitPlacesView      *view,
                                                                  SitPlacesOpenFlags  flags);

const char *       sit_places_view_get_search_query              (SitPlacesView      *view);
void               sit_places_view_set_search_query              (SitPlacesView      *view,
                                                                  const char         *query_text);

gboolean           sit_places_view_get_loading                   (SitPlacesView         *view);

SitWidget *        sit_places_view_new                           (void);

G_END_DECLS

