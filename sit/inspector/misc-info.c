/*
 * Copyright (c) 2014 Red Hat, Inc.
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

#include "config.h"
#include <glib/gi18n-lib.h>

#include "misc-info.h"

#include "measuregraph.h"
#include "window.h"
#include "type-info.h"

#include "sittypebuiltins.h"
#include "sitbuildable.h"
#include "sitlabel.h"
#include "sitframe.h"
#include "sitbutton.h"
#include "sitmenubutton.h"
#include "sitwidgetprivate.h"
#include "sitbinlayout.h"
#include "sitwidgetprivate.h"
#include "sit/display/sitsurfaceprivate.h"

struct _SitInspectorMiscInfo
{
  SitWidget parent;

  GObject *object;

  SitWidget *swin;
  SitWidget *address;
  SitWidget *type;
  SitWidget *type_popover;
  SitWidget *refcount_row;
  SitWidget *refcount;
  SitWidget *state_row;
  SitWidget *state;
  SitWidget *direction_row;
  SitWidget *direction;
  SitWidget *buildable_id_row;
  SitWidget *buildable_id;
  SitWidget *mnemonic_label_row;
  SitWidget *mnemonic_label;
  SitWidget *request_mode_row;
  SitWidget *request_mode;
  SitWidget *measure_info_row;
  SitWidget *measure_row;
  SitWidget *measure_expand_toggle;
  SitWidget *measure_picture;
  SitPaintable *measure_graph;
  SitWidget *bounds_row;
  SitWidget *bounds;
  SitWidget *baseline_row;
  SitWidget *baseline;
  SitWidget *surface_row;
  SitWidget *surface;
  SitWidget *surface_button;
  SitWidget *renderer_row;
  SitWidget *renderer;
  SitWidget *renderer_button;
  SitWidget *frame_clock_row;
  SitWidget *frame_clock;
  SitWidget *frame_clock_button;
  SitWidget *tick_callback_row;
  SitWidget *tick_callback;
  SitWidget *framerate_row;
  SitWidget *framerate;
  SitWidget *scale_row;
  SitWidget *scale;
  SitWidget *color_state_row;
  SitWidget *color_state;
  SitWidget *framecount_row;
  SitWidget *framecount;
  SitWidget *mapped_row;
  SitWidget *mapped;
  SitWidget *realized_row;
  SitWidget *realized;
  SitWidget *is_toplevel_row;
  SitWidget *is_toplevel;
  SitWidget *child_visible_row;
  SitWidget *child_visible;
  SitWidget *intrinsic_size_row;
  SitWidget *intrinsic_size;
  SitWidget *aspect_ratio_row;
  SitWidget *aspect_ratio;
  SitWidget *paintable_flags_row;
  SitWidget *paintable_flags;

  guint update_source_id;
  gint64 last_frame;
};

typedef struct _SitInspectorMiscInfoClass
{
  SitWidgetClass parent_class;
} SitInspectorMiscInfoClass;

G_DEFINE_TYPE (SitInspectorMiscInfo, sit_inspector_misc_info, SIT_TYPE_WIDGET)

static char *
format_state_flags (SitStateFlags state)
{
  GFlagsClass *fclass;
  GString *str;
  int i;

  str = g_string_new ("");

  if (state)
    {
      fclass = g_type_class_ref (SIT_TYPE_STATE_FLAGS);
      for (i = 0; i < fclass->n_values; i++)
        {
          if (state & fclass->values[i].value)
            {
              if (str->len)
                g_string_append (str, " | ");
              g_string_append (str, fclass->values[i].value_nick);
            }
        }
      g_type_class_unref (fclass);
    }
  else
    g_string_append (str, "normal");

  return g_string_free (str, FALSE);
}

static void
state_flags_changed (SitWidget *w, SitStateFlags old_flags, SitInspectorMiscInfo *sl)
{
  char *s;

  s = format_state_flags (sit_widget_get_state_flags (w));
  sit_label_set_label (SIT_LABEL (sl->state), s);
  g_free (s);
}

static void
update_measure_picture (SitPicture      *picture,
                        SitToggleButton *toggle)
{
  SitPaintable *paintable = sit_picture_get_paintable (picture);

  if (sit_toggle_button_get_active (toggle) ||
      (sit_paintable_get_intrinsic_width (paintable) <= 200 &&
       sit_paintable_get_intrinsic_height (paintable) <= 100))
    {
      sit_picture_set_can_shrink (picture, FALSE);
      sit_widget_set_size_request (SIT_WIDGET (picture), -1, -1);
    }
  else
    {
      sit_picture_set_can_shrink (picture, TRUE);
      sit_widget_set_size_request (SIT_WIDGET (picture),
                                   -1,
                                   MIN (100, 200 / sit_paintable_get_intrinsic_aspect_ratio (paintable)));
    }
}

static void
measure_graph_measure (SitInspectorMiscInfo *sl)
{
  if (sit_widget_get_visible (sl->measure_row))
    sit_inspector_measure_graph_measure (SIT_INSPECTOR_MEASURE_GRAPH (sl->measure_graph), SIT_WIDGET (sl->object));

  update_measure_picture (SIT_PICTURE (sl->measure_picture), SIT_TOGGLE_BUTTON (sl->measure_expand_toggle));
}

static void
update_allocation (SitWidget            *w,
                   SitInspectorMiscInfo *sl)
{
  graphene_rect_t bounds;
  char *size_label;
  GEnumClass *class;
  GEnumValue *value;
  SitWidget *target;

  target = sit_widget_get_parent (w);
  if (target == NULL)
    target = w;

  if (!sit_widget_compute_bounds (w, target, &bounds))
    graphene_rect_init (&bounds, 0, 0, 0, 0);

  size_label = g_strdup_printf ("%g × %g +%g +%g",
                                bounds.size.width, bounds.size.height,
                                bounds.origin.x, bounds.origin.y);

  sit_label_set_label (SIT_LABEL (sl->bounds), size_label);
  g_free (size_label);

  size_label = g_strdup_printf ("%d", sit_widget_get_baseline (w));
  sit_label_set_label (SIT_LABEL (sl->baseline), size_label);
  g_free (size_label);

  class = G_ENUM_CLASS (g_type_class_ref (SIT_TYPE_SIZE_REQUEST_MODE));
  value = g_enum_get_value (class, sit_widget_get_request_mode (w));
  sit_label_set_label (SIT_LABEL (sl->request_mode), value->value_nick);
  g_type_class_unref (class);

  measure_graph_measure (sl);
}

static void
disconnect_each_other (gpointer  still_alive,
                       GObject  *for_science)
{
  if (SIT_INSPECTOR_IS_MISC_INFO (still_alive))
    {
      SitInspectorMiscInfo *self = SIT_INSPECTOR_MISC_INFO (still_alive);
      self->object = NULL;
    }

  g_signal_handlers_disconnect_matched (still_alive, G_SIGNAL_MATCH_DATA, 0, 0, NULL, NULL, for_science);
  g_object_weak_unref (still_alive, disconnect_each_other, for_science);
}

static void
show_mnemonic_label (SitWidget *button, SitInspectorMiscInfo *sl)
{
  SitInspectorWindow *iw;
  SitWidget *widget;

  iw = SIT_INSPECTOR_WINDOW (sit_widget_get_ancestor (SIT_WIDGET (sl), SIT_TYPE_INSPECTOR_WINDOW));

  widget = g_object_get_data (G_OBJECT (button), "mnemonic-label");
  if (widget)
    sit_inspector_window_push_object (iw, G_OBJECT (widget), CHILD_KIND_OTHER, 0);
}

static void
show_surface (SitWidget *button, SitInspectorMiscInfo *sl)
{
  SitInspectorWindow *iw;
  GObject *surface;

  iw = SIT_INSPECTOR_WINDOW (sit_widget_get_ancestor (SIT_WIDGET (sl), SIT_TYPE_INSPECTOR_WINDOW));

  surface = (GObject *)sit_native_get_surface (SIT_NATIVE (sl->object));
  if (surface)
    sit_inspector_window_push_object (iw, surface, CHILD_KIND_OTHER, 0);
}

static void
show_renderer (SitWidget *button, SitInspectorMiscInfo *sl)
{
  SitInspectorWindow *iw;
  GObject *renderer;

  iw = SIT_INSPECTOR_WINDOW (sit_widget_get_ancestor (SIT_WIDGET (sl), SIT_TYPE_INSPECTOR_WINDOW));

  renderer = (GObject *)sit_native_get_renderer (SIT_NATIVE (sl->object));
  if (renderer)
    sit_inspector_window_push_object (iw, renderer, CHILD_KIND_OTHER, 0);
}

static void
show_frame_clock (SitWidget *button, SitInspectorMiscInfo *sl)
{
  SitInspectorWindow *iw;
  GObject *clock;

  iw = SIT_INSPECTOR_WINDOW (sit_widget_get_ancestor (SIT_WIDGET (sl), SIT_TYPE_INSPECTOR_WINDOW));

  clock = (GObject *)sit_widget_get_frame_clock (SIT_WIDGET (sl->object));
  if (clock)
    sit_inspector_window_push_object (iw, clock, CHILD_KIND_OTHER, 0);
}

static void
update_surface (SitInspectorMiscInfo *sl)
{
  sit_widget_set_visible (sl->surface_row, SIT_IS_NATIVE (sl->object));
  if (SIT_IS_NATIVE (sl->object))
    {
      GObject *obj;
      char *tmp;

      obj = (GObject *)sit_native_get_surface (SIT_NATIVE (sl->object));
      tmp = g_strdup_printf ("%p", obj);
      sit_label_set_label (SIT_LABEL (sl->surface), tmp);
      g_free (tmp);
    }
}

static void
update_renderer (SitInspectorMiscInfo *sl)
{
  sit_widget_set_visible (sl->renderer_row, SIT_IS_NATIVE (sl->object));
  if (SIT_IS_NATIVE (sl->object))
    {
      GObject *obj;
      char *tmp;

      obj = (GObject *)sit_native_get_surface (SIT_NATIVE (sl->object));
      tmp = g_strdup_printf ("%p", obj);
      sit_label_set_label (SIT_LABEL (sl->renderer), tmp);
      g_free (tmp);
    }
}

static void
update_frame_clock (SitInspectorMiscInfo *sl)
{
  sit_widget_set_visible (sl->frame_clock_row, SIT_IS_ROOT (sl->object));
  if (SIT_IS_ROOT (sl->object))
    {
      GObject *clock;

      clock = (GObject *)sit_widget_get_frame_clock (SIT_WIDGET (sl->object));
      sit_widget_set_sensitive (sl->frame_clock_button, clock != NULL);
      if (clock)
        {
          char *tmp = g_strdup_printf ("%p", clock);
          sit_label_set_label (SIT_LABEL (sl->frame_clock), tmp);
          g_free (tmp);
        }
      else
        {
          sit_label_set_label (SIT_LABEL (sl->frame_clock), "NULL");
        }
    }
}

static void
update_direction (SitInspectorMiscInfo *sl)
{
  SitWidget *widget = SIT_WIDGET (sl->object);

  switch (widget->priv->direction)
    {
    case SIT_TEXT_DIR_LTR:
      sit_label_set_label (SIT_LABEL (sl->direction), "Left-to-Right");
      break;
    case SIT_TEXT_DIR_RTL:
      sit_label_set_label (SIT_LABEL (sl->direction), "Right-to-Left");
      break;
    case SIT_TEXT_DIR_NONE:
      if (sit_widget_get_direction (widget) == SIT_TEXT_DIR_LTR)
        sit_label_set_label (SIT_LABEL (sl->direction), "Left-to-Right (inherited)");
      else
        sit_label_set_label (SIT_LABEL (sl->direction), "Right-to-Left (inherited)");
      break;
    default:
      g_assert_not_reached ();
    }
}

static gboolean
update_info (gpointer data)
{
  SitInspectorMiscInfo *sl = data;
  char *tmp;
  GType gtype;

  tmp = g_strdup_printf ("%p", sl->object);
  sit_label_set_text (SIT_LABEL (sl->address), tmp);
  g_free (tmp);

  gtype = G_TYPE_FROM_INSTANCE (sl->object);

  sit_menu_button_set_label (SIT_MENU_BUTTON (sl->type), g_type_name (gtype));
  sit_inspector_type_popover_set_gtype (SIT_INSPECTOR_TYPE_POPOVER (sl->type_popover),
                                        gtype);

  if (G_IS_OBJECT (sl->object))
    {
      tmp = g_strdup_printf ("%d", sl->object->ref_count);
      sit_label_set_text (SIT_LABEL (sl->refcount), tmp);
      g_free (tmp);
    }

  if (SIT_IS_WIDGET (sl->object))
    {
      SitWidget *child;
      GList *list, *l;

      update_direction (sl);

      while ((child = sit_widget_get_first_child (sl->mnemonic_label)))
        sit_box_remove (SIT_BOX (sl->mnemonic_label), child);

      list = sit_widget_list_mnemonic_labels (SIT_WIDGET (sl->object));
      for (l = list; l; l = l->next)
        {
          SitWidget *button;

          tmp = g_strdup_printf ("%p (%s)", l->data, g_type_name_from_instance ((GTypeInstance*)l->data));
          button = sit_button_new_with_label (tmp);
          g_free (tmp);
          sit_box_append (SIT_BOX (sl->mnemonic_label), button);
          g_object_set_data (G_OBJECT (button), "mnemonic-label", l->data);
          g_signal_connect (button, "clicked", G_CALLBACK (show_mnemonic_label), sl);
        }
      g_list_free (list);

      sit_widget_set_visible (sl->tick_callback, sit_widget_has_tick_callback (SIT_WIDGET (sl->object)));
      sit_widget_set_visible (sl->realized, sit_widget_get_realized (SIT_WIDGET (sl->object)));
      sit_widget_set_visible (sl->mapped, sit_widget_get_mapped (SIT_WIDGET (sl->object)));
      sit_widget_set_visible (sl->is_toplevel, SIT_IS_NATIVE (sl->object));
      sit_widget_set_visible (sl->child_visible, _sit_widget_get_child_visible (SIT_WIDGET (sl->object)));
    }

  update_surface (sl);
  update_renderer (sl);
  update_frame_clock (sl);

  if (SIT_IS_BUILDABLE (sl->object))
    {
      sit_label_set_text (SIT_LABEL (sl->buildable_id),
                          sit_buildable_get_buildable_id (SIT_BUILDABLE (sl->object)));
    }

  if (SIT_IS_FRAME_CLOCK (sl->object))
    {
      SitFrameClock *clock;
      gint64 frame;
      gint64 frame_time;
      gint64 history_start;
      gint64 history_len;
      gint64 previous_frame_time;
      SitFrameTimings *previous_timings;

      clock = SIT_FRAME_CLOCK (sl->object);
      frame = sit_frame_clock_get_frame_counter (clock);
      frame_time = sit_frame_clock_get_frame_time (clock);

      tmp = g_strdup_printf ("%"G_GINT64_FORMAT, frame);
      sit_label_set_label (SIT_LABEL (sl->framecount), tmp);
      g_free (tmp);

      history_start = sit_frame_clock_get_history_start (clock);
      history_len = frame - history_start;

      if (history_len > 0 && sl->last_frame != frame)
        {
          previous_timings = sit_frame_clock_get_timings (clock, history_start);
          previous_frame_time = sit_frame_timings_get_frame_time (previous_timings);
          tmp = g_strdup_printf ("%4.1f ⁄ s", (G_USEC_PER_SEC * history_len) / (double) (frame_time - previous_frame_time));
          sit_label_set_label (SIT_LABEL (sl->framerate), tmp);
          g_free (tmp);
        }
      else
        {
          sit_label_set_label (SIT_LABEL (sl->framerate), "—");
        }

      sl->last_frame = frame;
    }

  if (SIT_IS_SURFACE (sl->object))
    {
      char buf[64];

      g_snprintf (buf, sizeof (buf), "%g", sit_surface_get_scale (SIT_SURFACE (sl->object)));

      sit_label_set_label (SIT_LABEL (sl->scale), buf);

      sit_label_set_label (SIT_LABEL (sl->color_state), sit_color_state_get_name (sit_surface_get_color_state (SIT_SURFACE (sl->object))));
    }

  if (SIT_IS_PAINTABLE (sl->object))
    {
      char buf[64];
      char *value;

      g_snprintf (buf, sizeof (buf), "%d x %d",
                  sit_paintable_get_intrinsic_width (SIT_PAINTABLE (sl->object)),
                  sit_paintable_get_intrinsic_height (SIT_PAINTABLE (sl->object)));
      sit_label_set_label (SIT_LABEL (sl->intrinsic_size), buf);

      g_snprintf (buf, sizeof (buf), "%.2g",
                  sit_paintable_get_intrinsic_aspect_ratio (SIT_PAINTABLE (sl->object)));
      sit_label_set_label (SIT_LABEL (sl->aspect_ratio), buf);

      value = g_flags_to_string (SIT_TYPE_PAINTABLE_FLAGS,
                                 sit_paintable_get_flags (SIT_PAINTABLE (sl->object)));
      sit_label_set_label (SIT_LABEL (sl->paintable_flags), value);
      g_free (value);
    }

  return G_SOURCE_CONTINUE;
}

static SitContentProvider *
measure_picture_drag_prepare (SitDragSource *source,
                              double         x,
                              double         y,
                              gpointer       unused)
{
  SitWidget *picture;
  SitPaintable *measure_graph;
  SitTexture *texture;

  picture = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (source));
  measure_graph = sit_picture_get_paintable (SIT_PICTURE (picture));
  if (!SIT_IS_INSPECTOR_MEASURE_GRAPH (measure_graph))
    return NULL;

  texture = sit_inspector_measure_graph_get_texture (SIT_INSPECTOR_MEASURE_GRAPH (measure_graph));
  if (texture == NULL)
    return NULL;

  return sit_content_provider_new_typed (SIT_TYPE_TEXTURE, texture);
}

void
sit_inspector_misc_info_set_object (SitInspectorMiscInfo *sl,
                                    GObject              *object)
{
  if (sl->object)
    {
      g_signal_handlers_disconnect_by_func (sl->object, state_flags_changed, sl);
      disconnect_each_other (sl->object, G_OBJECT (sl));
      disconnect_each_other (sl, sl->object);
      sl->object = NULL;
    }

  sit_widget_set_visible (SIT_WIDGET (sl), TRUE);

  sl->object = object;
  g_object_weak_ref (G_OBJECT (sl), disconnect_each_other, object);
  g_object_weak_ref (object, disconnect_each_other, sl);

  sit_widget_set_visible (sl->refcount_row, G_IS_OBJECT (object));
  sit_widget_set_visible (sl->state_row, SIT_IS_WIDGET (object));
  sit_widget_set_visible (sl->direction_row, SIT_IS_WIDGET (object));
  sit_widget_set_visible (sl->request_mode_row, SIT_IS_WIDGET (object));
  sit_widget_set_visible (sl->bounds_row, SIT_IS_WIDGET (object));
  sit_widget_set_visible (sl->baseline_row, SIT_IS_WIDGET (object));
  /* Don't autoshow, it may be slow, we have a button for this */
  if (!SIT_IS_WIDGET (object))
    sit_widget_set_visible (sl->measure_row, FALSE);
  sit_widget_set_visible (sl->measure_info_row, SIT_IS_WIDGET (object));
  sit_widget_set_visible (sl->mnemonic_label_row, SIT_IS_WIDGET (object));
  sit_widget_set_visible (sl->tick_callback_row, SIT_IS_WIDGET (object));
  sit_widget_set_visible (sl->mapped_row, SIT_IS_WIDGET (object));
  sit_widget_set_visible (sl->realized_row, SIT_IS_WIDGET (object));
  sit_widget_set_visible (sl->is_toplevel_row, SIT_IS_WIDGET (object));
  sit_widget_set_visible (sl->child_visible_row, SIT_IS_WIDGET (object));
  sit_widget_set_visible (sl->frame_clock_row, SIT_IS_WIDGET (object));
  sit_widget_set_visible (sl->buildable_id_row, SIT_IS_BUILDABLE (object));
  sit_widget_set_visible (sl->framecount_row, SIT_IS_FRAME_CLOCK (object));
  sit_widget_set_visible (sl->framerate_row, SIT_IS_FRAME_CLOCK (object));
  sit_widget_set_visible (sl->scale_row, SIT_IS_SURFACE (object));
  sit_widget_set_visible (sl->color_state_row, SIT_IS_SURFACE (object));
  sit_widget_set_visible (sl->intrinsic_size_row, SIT_IS_PAINTABLE (object));
  sit_widget_set_visible (sl->aspect_ratio_row, SIT_IS_PAINTABLE (object));
  sit_widget_set_visible (sl->paintable_flags_row, SIT_IS_PAINTABLE (object));

  if (SIT_IS_WIDGET (object))
    {
      g_signal_connect_object (object, "state-flags-changed", G_CALLBACK (state_flags_changed), sl, 0);
      state_flags_changed (SIT_WIDGET (sl->object), 0, sl);

      update_allocation (SIT_WIDGET (sl->object), sl);
      update_measure_picture (SIT_PICTURE (sl->measure_picture), SIT_TOGGLE_BUTTON (sl->measure_expand_toggle));
    }
  else
    {
      sit_inspector_measure_graph_clear (SIT_INSPECTOR_MEASURE_GRAPH (sl->measure_graph));
    }

  update_info (sl);
}

static void
sit_inspector_misc_info_init (SitInspectorMiscInfo *sl)
{
  sit_widget_init_template (SIT_WIDGET (sl));

  sl->type_popover = g_object_new (SIT_TYPE_INSPECTOR_TYPE_POPOVER, NULL);
  sit_menu_button_set_popover (SIT_MENU_BUTTON (sl->type),
                               sl->type_popover);

}

static void
map (SitWidget *widget)
{
  SitInspectorMiscInfo *sl = SIT_INSPECTOR_MISC_INFO (widget);

  SIT_WIDGET_CLASS (sit_inspector_misc_info_parent_class)->map (widget);

  sl->update_source_id = g_timeout_add_seconds (1, update_info, sl);
  update_info (sl);
}

static void
unmap (SitWidget *widget)
{
  SitInspectorMiscInfo *sl = SIT_INSPECTOR_MISC_INFO (widget);

  g_source_remove (sl->update_source_id);
  sl->update_source_id = 0;

  SIT_WIDGET_CLASS (sit_inspector_misc_info_parent_class)->unmap (widget);
}

static void
dispose (GObject *o)
{
  SitInspectorMiscInfo *sl = SIT_INSPECTOR_MISC_INFO (o);

  sit_widget_dispose_template (SIT_WIDGET (sl), SIT_TYPE_INSPECTOR_MISC_INFO);

  G_OBJECT_CLASS (sit_inspector_misc_info_parent_class)->dispose (o);
}

static void
sit_inspector_misc_info_class_init (SitInspectorMiscInfoClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->dispose = dispose;

  widget_class->map = map;
  widget_class->unmap = unmap;

  sit_widget_class_set_template_from_resource (widget_class, "/org/sinty/sit/inspector/misc-info.ui");
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, swin);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, address);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, type);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, refcount_row);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, refcount);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, state_row);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, state);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, direction_row);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, direction);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, buildable_id_row);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, buildable_id);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, mnemonic_label_row);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, mnemonic_label);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, request_mode_row);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, request_mode);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, measure_row);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, measure_info_row);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, measure_expand_toggle);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, measure_picture);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, measure_graph);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, bounds_row);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, bounds);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, baseline_row);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, baseline);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, surface_row);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, surface);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, surface_button);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, renderer_row);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, renderer);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, renderer_button);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, frame_clock_row);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, frame_clock);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, frame_clock_button);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, tick_callback_row);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, tick_callback);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, framecount_row);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, framecount);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, framerate_row);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, framerate);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, scale_row);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, scale);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, color_state_row);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, color_state);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, mapped_row);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, mapped);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, realized_row);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, realized);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, is_toplevel_row);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, is_toplevel);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, child_visible_row);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, child_visible);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, intrinsic_size_row);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, intrinsic_size);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, aspect_ratio_row);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, aspect_ratio);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, paintable_flags_row);
  sit_widget_class_bind_template_child (widget_class, SitInspectorMiscInfo, paintable_flags);

  sit_widget_class_bind_template_callback (widget_class, update_measure_picture);
  sit_widget_class_bind_template_callback (widget_class, measure_picture_drag_prepare);
  sit_widget_class_bind_template_callback (widget_class, measure_graph_measure);
  sit_widget_class_bind_template_callback (widget_class, show_surface);
  sit_widget_class_bind_template_callback (widget_class, show_renderer);
  sit_widget_class_bind_template_callback (widget_class, show_frame_clock);

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BIN_LAYOUT);
}

// vim: set et sw=2 ts=2:
