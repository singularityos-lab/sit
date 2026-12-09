/* Sit+ testing utilities
 * Copyright (C) 2007 Imendio AB
 * Authors: Tim Janik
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

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>
#include <sit/sitspinbutton.h>

G_BEGIN_DECLS

/* --- Sit+ Test Utility API --- */
SIT_AVAILABLE_IN_ALL
void            sit_test_init                   (int            *argcp,
                                                 char         ***argvp,
                                                 ...);
SIT_AVAILABLE_IN_ALL
void            sit_test_register_all_types     (void);
SIT_AVAILABLE_IN_ALL
const GType*    sit_test_list_all_types         (guint          *n_types);
SIT_AVAILABLE_IN_ALL
void            sit_test_widget_wait_for_draw   (SitWidget      *widget);

G_END_DECLS

