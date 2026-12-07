/*
 * Copyright (c) 2013 Red Hat, Inc.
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
 * Author: Alexander Larsson <alexl@redhat.com>
 *
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>
#include <sit/sitselectionmodel.h>

G_BEGIN_DECLS


#define SIT_TYPE_STACK (sit_stack_get_type ())
#define SIT_STACK(obj) (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_STACK, SitStack))
#define SIT_IS_STACK(obj) (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_STACK))

typedef struct _SitStack SitStack;

#define SIT_TYPE_STACK_PAGE (sit_stack_page_get_type ())
#define SIT_STACK_PAGE(obj) (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_STACK_PAGE, SitStackPage))
#define SIT_IS_STACK_PAGE(obj) (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_STACK_PAGE))

typedef struct _SitStackPage SitStackPage;

typedef enum {
  SIT_STACK_TRANSITION_TYPE_NONE,
  SIT_STACK_TRANSITION_TYPE_CROSSFADE,
  SIT_STACK_TRANSITION_TYPE_SLIDE_RIGHT,
  SIT_STACK_TRANSITION_TYPE_SLIDE_LEFT,
  SIT_STACK_TRANSITION_TYPE_SLIDE_UP,
  SIT_STACK_TRANSITION_TYPE_SLIDE_DOWN,
  SIT_STACK_TRANSITION_TYPE_SLIDE_LEFT_RIGHT,
  SIT_STACK_TRANSITION_TYPE_SLIDE_UP_DOWN,
  SIT_STACK_TRANSITION_TYPE_OVER_UP,
  SIT_STACK_TRANSITION_TYPE_OVER_DOWN,
  SIT_STACK_TRANSITION_TYPE_OVER_LEFT,
  SIT_STACK_TRANSITION_TYPE_OVER_RIGHT,
  SIT_STACK_TRANSITION_TYPE_UNDER_UP,
  SIT_STACK_TRANSITION_TYPE_UNDER_DOWN,
  SIT_STACK_TRANSITION_TYPE_UNDER_LEFT,
  SIT_STACK_TRANSITION_TYPE_UNDER_RIGHT,
  SIT_STACK_TRANSITION_TYPE_OVER_UP_DOWN,
  SIT_STACK_TRANSITION_TYPE_OVER_DOWN_UP,
  SIT_STACK_TRANSITION_TYPE_OVER_LEFT_RIGHT,
  SIT_STACK_TRANSITION_TYPE_OVER_RIGHT_LEFT,
  SIT_STACK_TRANSITION_TYPE_ROTATE_LEFT,
  SIT_STACK_TRANSITION_TYPE_ROTATE_RIGHT,
  SIT_STACK_TRANSITION_TYPE_ROTATE_LEFT_RIGHT
} SitStackTransitionType;

GDK_AVAILABLE_IN_ALL
GType                  sit_stack_page_get_type            (void) G_GNUC_CONST;
GDK_AVAILABLE_IN_ALL
SitWidget *            sit_stack_page_get_child           (SitStackPage           *self);
GDK_AVAILABLE_IN_ALL
gboolean               sit_stack_page_get_visible         (SitStackPage           *self);
GDK_AVAILABLE_IN_ALL
void                   sit_stack_page_set_visible         (SitStackPage           *self,
                                                           gboolean                visible);
GDK_AVAILABLE_IN_ALL
gboolean               sit_stack_page_get_needs_attention (SitStackPage           *self);
GDK_AVAILABLE_IN_ALL
void                   sit_stack_page_set_needs_attention (SitStackPage           *self,
                                                           gboolean                setting);
GDK_AVAILABLE_IN_ALL
gboolean               sit_stack_page_get_use_underline   (SitStackPage           *self);
GDK_AVAILABLE_IN_ALL
void                   sit_stack_page_set_use_underline   (SitStackPage           *self,
                                                           gboolean                setting);
GDK_AVAILABLE_IN_ALL
const char *           sit_stack_page_get_name            (SitStackPage           *self);
GDK_AVAILABLE_IN_ALL
void                   sit_stack_page_set_name            (SitStackPage           *self,
                                                            const char            *setting);
GDK_AVAILABLE_IN_ALL
const char *           sit_stack_page_get_title           (SitStackPage           *self);
GDK_AVAILABLE_IN_ALL
void                   sit_stack_page_set_title           (SitStackPage           *self,
                                                           const char             *setting);
GDK_AVAILABLE_IN_ALL
const char *           sit_stack_page_get_icon_name       (SitStackPage           *self);
GDK_AVAILABLE_IN_ALL
void                   sit_stack_page_set_icon_name       (SitStackPage           *self,
                                                           const char             *setting);



GDK_AVAILABLE_IN_ALL
GType                  sit_stack_get_type                (void) G_GNUC_CONST;

GDK_AVAILABLE_IN_ALL
SitWidget *            sit_stack_new                     (void);
GDK_AVAILABLE_IN_ALL
SitStackPage *         sit_stack_add_child               (SitStack               *stack,
                                                          SitWidget              *child);
GDK_AVAILABLE_IN_ALL
SitStackPage *         sit_stack_add_named               (SitStack               *stack,
                                                          SitWidget              *child,
                                                          const char             *name);
GDK_AVAILABLE_IN_ALL
SitStackPage *         sit_stack_add_titled              (SitStack               *stack,
                                                          SitWidget              *child,
                                                          const char             *name,
                                                          const char             *title);
GDK_AVAILABLE_IN_ALL
void                   sit_stack_remove                  (SitStack               *stack,
                                                          SitWidget              *child);

GDK_AVAILABLE_IN_ALL
SitStackPage *         sit_stack_get_page                (SitStack               *stack,
                                                          SitWidget              *child);
GDK_AVAILABLE_IN_ALL
SitWidget *            sit_stack_get_child_by_name       (SitStack               *stack,
                                                          const char             *name);
GDK_AVAILABLE_IN_ALL
void                   sit_stack_set_visible_child       (SitStack               *stack,
                                                          SitWidget              *child);
GDK_AVAILABLE_IN_ALL
SitWidget *            sit_stack_get_visible_child       (SitStack               *stack);
GDK_AVAILABLE_IN_ALL
void                   sit_stack_set_visible_child_name  (SitStack               *stack,
                                                          const char             *name);
GDK_AVAILABLE_IN_ALL
const char *          sit_stack_get_visible_child_name  (SitStack               *stack);
GDK_AVAILABLE_IN_ALL
void                   sit_stack_set_visible_child_full  (SitStack               *stack,
                                                          const char             *name,
                                                          SitStackTransitionType  transition);
GDK_AVAILABLE_IN_ALL
void                   sit_stack_set_hhomogeneous        (SitStack               *stack,
                                                          gboolean                hhomogeneous);
GDK_AVAILABLE_IN_ALL
gboolean               sit_stack_get_hhomogeneous        (SitStack               *stack);
GDK_AVAILABLE_IN_ALL
void                   sit_stack_set_vhomogeneous        (SitStack               *stack,
                                                          gboolean                vhomogeneous);
GDK_AVAILABLE_IN_ALL
gboolean               sit_stack_get_vhomogeneous        (SitStack               *stack);
GDK_AVAILABLE_IN_ALL
void                   sit_stack_set_transition_duration (SitStack               *stack,
                                                          guint                   duration);
GDK_AVAILABLE_IN_ALL
guint                  sit_stack_get_transition_duration (SitStack               *stack);
GDK_AVAILABLE_IN_ALL
void                   sit_stack_set_transition_type     (SitStack               *stack,
                                                          SitStackTransitionType  transition);
GDK_AVAILABLE_IN_ALL
SitStackTransitionType sit_stack_get_transition_type     (SitStack               *stack);
GDK_AVAILABLE_IN_ALL
gboolean               sit_stack_get_transition_running  (SitStack               *stack);
GDK_AVAILABLE_IN_ALL
void                   sit_stack_set_interpolate_size    (SitStack *stack,
                                                          gboolean  interpolate_size);
GDK_AVAILABLE_IN_ALL
gboolean               sit_stack_get_interpolate_size    (SitStack *stack);

GDK_AVAILABLE_IN_ALL
SitSelectionModel *    sit_stack_get_pages               (SitStack *stack);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitStack, g_object_unref)
G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitStackPage, g_object_unref)

G_END_DECLS

