/* GTK - The GIMP Toolkit
 * sitlinkbutton.h - a hyperlink-enabled button
 *
 * Copyright (C) 2005 Emmanuele Bassi <ebassi@gmail.com>
 * All rights reserved.
 *
 * Based on gnome-href code by:
 * 	James Henstridge <james@daa.com.au>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitbutton.h>

G_BEGIN_DECLS

#define SIT_TYPE_LINK_BUTTON		(sit_link_button_get_type ())
#define SIT_LINK_BUTTON(obj)		(G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_LINK_BUTTON, SitLinkButton))
#define SIT_IS_LINK_BUTTON(obj)		(G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_LINK_BUTTON))

typedef struct _SitLinkButton SitLinkButton;

SIT_AVAILABLE_IN_ALL
GType                 sit_link_button_get_type          (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitWidget *           sit_link_button_new               (const char    *uri);
SIT_AVAILABLE_IN_ALL
SitWidget *           sit_link_button_new_with_label    (const char    *uri,
						         const char    *label);

SIT_AVAILABLE_IN_ALL
const char *         sit_link_button_get_uri           (SitLinkButton *link_button);
SIT_AVAILABLE_IN_ALL
void                  sit_link_button_set_uri           (SitLinkButton *link_button,
						         const char    *uri);

SIT_AVAILABLE_IN_ALL
gboolean              sit_link_button_get_visited       (SitLinkButton *link_button);
SIT_AVAILABLE_IN_ALL
void                  sit_link_button_set_visited       (SitLinkButton *link_button,
                                                         gboolean       visited);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitLinkButton, g_object_unref)

G_END_DECLS

