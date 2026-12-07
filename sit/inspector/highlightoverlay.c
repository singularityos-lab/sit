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

#include "highlightoverlay.h"

#include "sitwidget.h"

struct _SitHighlightOverlay
{
  SitInspectorOverlay parent_instance;

  SitWidget *widget;
  GdkRGBA color;
};

struct _SitHighlightOverlayClass
{
  SitInspectorOverlayClass parent_class;
};

G_DEFINE_TYPE (SitHighlightOverlay, sit_highlight_overlay, SIT_TYPE_INSPECTOR_OVERLAY)

static void
sit_highlight_overlay_snapshot (SitInspectorOverlay *overlay,
                                SitSnapshot         *snapshot,
                                GskRenderNode       *node,
                                SitWidget           *widget)
{
  SitHighlightOverlay *self = SIT_HIGHLIGHT_OVERLAY (overlay);
  graphene_rect_t bounds;

  if (!sit_widget_compute_bounds (self->widget, widget, &bounds))
    return;

  sit_snapshot_append_color (snapshot,
                             &self->color,
                             &bounds);
}

static void
sit_highlight_overlay_queue_draw (SitInspectorOverlay *overlay)
{
  SitHighlightOverlay *self = SIT_HIGHLIGHT_OVERLAY (overlay);

  sit_widget_queue_draw (self->widget);
}

static void
sit_highlight_overlay_dispose (GObject *object)
{
  SitHighlightOverlay *self = SIT_HIGHLIGHT_OVERLAY (object);

  g_clear_object (&self->widget);

  G_OBJECT_CLASS (sit_highlight_overlay_parent_class)->dispose (object);
}

static void
sit_highlight_overlay_class_init (SitHighlightOverlayClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);
  SitInspectorOverlayClass *overlay_class = SIT_INSPECTOR_OVERLAY_CLASS (klass);

  overlay_class->snapshot = sit_highlight_overlay_snapshot;
  overlay_class->queue_draw = sit_highlight_overlay_queue_draw;

  gobject_class->dispose = sit_highlight_overlay_dispose;
}

static void
sit_highlight_overlay_init (SitHighlightOverlay *self)
{
  self->color = (GdkRGBA) { 0.0, 0.0, 1.0, 0.2 };
}

SitInspectorOverlay *
sit_highlight_overlay_new (SitWidget *widget)
{
  SitHighlightOverlay *self;

  self = g_object_new (SIT_TYPE_HIGHLIGHT_OVERLAY, NULL);

  self->widget = g_object_ref (widget);

  return SIT_INSPECTOR_OVERLAY (self);
}

SitWidget *
sit_highlight_overlay_get_widget (SitHighlightOverlay *self)
{
  return self->widget;
}

void
sit_highlight_overlay_set_color (SitHighlightOverlay *self,
                                 const GdkRGBA       *color)
{
  if (gdk_rgba_equal (&self->color, color))
    return;

  self->color = *color;
  sit_inspector_overlay_queue_draw (SIT_INSPECTOR_OVERLAY (self));
}
