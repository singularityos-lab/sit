/* GTK - The GIMP Toolkit
 * Copyright © 2012 Carlos Garnacho <carlosg@gnome.org>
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

#include <sit/sitwidget.h>

G_BEGIN_DECLS

#define SIT_TYPE_TEXT_HANDLE (sit_text_handle_get_type ())
G_DECLARE_FINAL_TYPE (SitTextHandle, sit_text_handle,
		      SIT, TEXT_HANDLE, SitWidget)

typedef enum
{
  SIT_TEXT_HANDLE_ROLE_CURSOR,
  SIT_TEXT_HANDLE_ROLE_SELECTION_START,
  SIT_TEXT_HANDLE_ROLE_SELECTION_END,
} SitTextHandleRole;

SitTextHandle *    sit_text_handle_new          (SitWidget             *parent);

void               sit_text_handle_present      (SitTextHandle         *handle);

void               sit_text_handle_set_role (SitTextHandle     *handle,
					     SitTextHandleRole  role);
SitTextHandleRole  sit_text_handle_get_role (SitTextHandle     *handle);

void               sit_text_handle_set_position (SitTextHandle      *handle,
						 const SitRectangle *rect);

gboolean           sit_text_handle_get_is_dragged (SitTextHandle *handle);

G_END_DECLS

