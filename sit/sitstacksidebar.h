/*
 * Copyright (c) 2014 Intel Corporation
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
 * or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU Lesser General Public
 * License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program; if not, write to the Free Software Foundation,
 * Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
 *
 * Author:
 *      Ikey Doherty <michael.i.doherty@intel.com>
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitstack.h>

G_BEGIN_DECLS

#define SIT_TYPE_STACK_SIDEBAR           (sit_stack_sidebar_get_type ())
#define SIT_STACK_SIDEBAR(obj)           (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_STACK_SIDEBAR, SitStackSidebar))
#define SIT_IS_STACK_SIDEBAR(obj)        (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_STACK_SIDEBAR))

typedef struct _SitStackSidebar SitStackSidebar;

SIT_AVAILABLE_IN_ALL
GType       sit_stack_sidebar_get_type  (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
SitWidget * sit_stack_sidebar_new       (void);
SIT_AVAILABLE_IN_ALL
void        sit_stack_sidebar_set_stack (SitStackSidebar *self,
                                         SitStack        *stack);
SIT_AVAILABLE_IN_ALL
SitStack *  sit_stack_sidebar_get_stack (SitStackSidebar *self);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitStackSidebar, g_object_unref)

G_END_DECLS

