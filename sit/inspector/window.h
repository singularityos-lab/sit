/*
 * Copyright (c) 2008-2009  Christian Hammond
 * Copyright (c) 2008-2009  David Trowbridge
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included
 * in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */
#pragma once


#include <sit/sitwindow.h>

#include "inspectoroverlay.h"

#define SIT_TYPE_INSPECTOR_WINDOW            (sit_inspector_window_get_type())
#define SIT_INSPECTOR_WINDOW(obj)            (G_TYPE_CHECK_INSTANCE_CAST((obj), SIT_TYPE_INSPECTOR_WINDOW, SitInspectorWindow))
#define SIT_INSPECTOR_WINDOW_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST((klass), SIT_TYPE_INSPECTOR_WINDOW, SitInspectorWindowClass))
#define SIT_INSPECTOR_IS_WINDOW(obj)         (G_TYPE_CHECK_INSTANCE_TYPE((obj), SIT_TYPE_INSPECTOR_WINDOW))
#define SIT_INSPECTOR_IS_WINDOW_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE((klass), SIT_TYPE_INSPECTOR_WINDOW))
#define SIT_INSPECTOR_WINDOW_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS((obj), SIT_TYPE_INSPECTOR_WINDOW, SitInspectorWindowClass))


#define TREE_TEXT_SCALE 0.8
#define TREE_CHECKBOX_SIZE (int)(0.8 * 13)

typedef struct
{
  SitWindow parent;

  SitWidget *top_stack;
  SitWidget *object_stack;
  SitWidget *button_stack;
  SitWidget *object_tree;
  SitWidget *object_id;
  SitWidget *object_details;
  SitWidget *object_buttons;
  SitWidget *object_details_button;
  SitWidget *select_object;
  SitWidget *object_start_stack;
  SitWidget *object_center_stack;
  SitWidget *object_title;
  SitWidget *prop_list;
  SitWidget *layout_prop_list;
  SitWidget *selector;
  SitWidget *signals_list;
  SitWidget *classes_list;
  SitWidget *widget_css_node_tree;
  SitWidget *widget_recorder;
  SitWidget *object_hierarchy;
  SitWidget *size_groups;
  SitWidget *tree_data;
  SitWidget *list_data;
  SitWidget *actions;
  SitWidget *shortcuts;
  SitWidget *menu;
  SitWidget *misc_info;
  SitWidget *controllers;
  SitWidget *magnifier;
  SitWidget *a11y;
  SitWidget *sidebar_revealer;
  SitWidget *css_editor;
  SitWidget *visual;
  SitWidget *clipboard;
  SitWidget *general;
  SitWidget *logs;

  SitWidget *go_up_button;
  SitWidget *go_down_button;
  SitWidget *go_previous_button;
  SitWidget *list_position_label;
  SitWidget *go_next_button;

  GList *extra_pages;

  SitSeat *grab_seat;

  SitInspectorOverlay *flash_overlay;
  int flash_count;
  int flash_cnx;

  GArray *objects;

  GList *overlays;

  SitDisplay *inspected_display;

} SitInspectorWindow;

typedef struct
{
  SitWindowClass parent;
} SitInspectorWindowClass;


G_BEGIN_DECLS

GType      sit_inspector_window_get_type    (void);
SitWidget *sit_inspector_window_get         (SitDisplay *display);

void       sit_inspector_flash_widget       (SitInspectorWindow *iw,
                                             SitWidget          *widget);

void       sit_inspector_on_inspect         (SitWidget          *widget,
                                             SitInspectorWindow *iw);

void                    sit_inspector_window_add_overlay                        (SitInspectorWindow     *iw,
                                                                                 SitInspectorOverlay    *overlay);
void                    sit_inspector_window_remove_overlay                     (SitInspectorWindow     *iw,
                                                                                 SitInspectorOverlay    *overlay);

void                    sit_inspector_window_select_widget_under_pointer        (SitInspectorWindow     *iw);
SitDisplay *            sit_inspector_window_get_inspected_display              (SitInspectorWindow     *iw);

typedef enum
{
  CHILD_KIND_WIDGET,
  CHILD_KIND_CONTROLLER,
  CHILD_KIND_PROPERTY,
  CHILD_KIND_LISTITEM,
  CHILD_KIND_OTHER
} ChildKind;

void                    sit_inspector_window_push_object     (SitInspectorWindow *iw,
                                                              GObject            *object,
                                                              ChildKind           kind,
                                                              guint               position);
void                    sit_inspector_window_pop_object      (SitInspectorWindow *iw);
void                    sit_inspector_window_set_object      (SitInspectorWindow *iw,
                                                              GObject            *object,
                                                              ChildKind           kind,
                                                              guint               position);
void                    sit_inspector_window_replace_object  (SitInspectorWindow *iw,
                                                              GObject            *object,
                                                              ChildKind           kind,
                                                              guint               position);

gboolean                sit_inspector_is_recording           (SitWidget            *widget);
SitRenderNode *         sit_inspector_prepare_render         (SitWidget            *widget,
                                                              SitRenderer          *renderer,
                                                              SitSurface           *surface,
                                                              const cairo_region_t *region,
                                                              SitRenderNode        *root,
                                                              SitRenderNode        *widget_node);
gboolean                sit_inspector_handle_event           (SitEvent             *event);
void                    sit_inspector_trace_event            (SitEvent             *event,
                                                              SitPropagationPhase   phase,
                                                              SitWidget            *widget,
                                                              SitEventController   *controller,
                                                              SitWidget            *target,
                                                              gboolean              handled);
void                    sit_inspector_add_profile_node       (SitDisplay           *display,
                                                              SitRenderNode        *node,
                                                              SitRenderNode        *profile_node);


G_END_DECLS



// vim: set et sw=2 ts=2:
