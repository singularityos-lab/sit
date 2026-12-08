/* GTK - The GIMP Toolkit
 * Copyright (C) 2000 Red Hat Software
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

#include <sit/display.h>
#include "sitimcontext.h"
#include "sitimmodule.h"

G_BEGIN_DECLS

void          sit_im_modules_init (void);

void           sit_im_module_ensure_extension_point  (void);
SitIMContext * _sit_im_module_create                 (const char *context_id);
const char   * _sit_im_module_get_default_context_id (SitDisplay *display);

G_END_DECLS

