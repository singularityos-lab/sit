/*
 * Copyright © 2018 Benjamin Otte
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Benjamin Otte <otte@gnome.org>
 */

#include "config.h"

#include "focusoverlay.h"

#include "sitwidget.h"
#include "sitroot.h"
#include "sitnative.h"

struct _SitFocusOverlay
{
  SitInspectorOverlay parent_instance;

  GdkRGBA color;
};

struct _SitFocusOverlayClass
{
  SitInspectorOverlayClass parent_class;
};

G_DEFINE_TYPE (SitFocusOverlay, sit_focus_overlay, SIT_TYPE_INSPECTOR_OVERLAY)

static void
sit_focus_overlay_snapshot (SitInspectorOverlay *overlay,
                            SitSnapshot         *snapshot,
                            GskRenderNode       *node,
                            SitWidget           *widget)
{
  SitFocusOverlay *self = SIT_FOCUS_OVERLAY (overlay);
  SitWidget *focus;
  graphene_rect_t bounds;

  if (!SIT_IS_NATIVE (widget))
    return;

  focus = sit_root_get_focus (SIT_ROOT (sit_widget_get_root (widget)));
  if (!focus)
    return;

  if (!sit_widget_is_ancestor (focus, widget))
    return;

  if (SIT_WIDGET (sit_widget_get_native (focus)) != widget)
    return;

  if (!sit_widget_compute_bounds (focus, widget, &bounds))
    return;

  sit_snapshot_append_color (snapshot, &self->color, &bounds);
}

static void
sit_focus_overlay_queue_draw (SitInspectorOverlay *overlay)
{
}

static void
sit_focus_overlay_class_init (SitFocusOverlayClass *klass)
{
  SitInspectorOverlayClass *overlay_class = SIT_INSPECTOR_OVERLAY_CLASS (klass);

  overlay_class->snapshot = sit_focus_overlay_snapshot;
  overlay_class->queue_draw = sit_focus_overlay_queue_draw;
}

static void
sit_focus_overlay_init (SitFocusOverlay *self)
{
  self->color = (GdkRGBA) { 0.5, 0.0, 1.0, 0.2 };
}

SitInspectorOverlay *
sit_focus_overlay_new (void)
{
  SitFocusOverlay *self;

  self = g_object_new (SIT_TYPE_FOCUS_OVERLAY, NULL);

  return SIT_INSPECTOR_OVERLAY (self);
}

void
sit_focus_overlay_set_color (SitFocusOverlay *self,
                             const GdkRGBA   *color)
{
  if (gdk_rgba_equal (&self->color, color))
    return;

  self->color = *color;
  sit_inspector_overlay_queue_draw (SIT_INSPECTOR_OVERLAY (self));
}
