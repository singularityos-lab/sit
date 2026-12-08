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

#include "fpsoverlay.h"

#include "sitwidget.h"
#include "sitwindow.h"
#include "sitnative.h"
#include "sitmain.h"

/* duration before we start fading in us */
#define GDK_FPS_OVERLAY_LINGER_DURATION (1000 * 1000)
/* duration when fade is finished in us */
#define GDK_FPS_OVERLAY_FADE_DURATION (500 * 1000)

typedef struct _SitFpsInfo SitFpsInfo;

struct _SitFpsInfo
{
  PangoFont *font;
  PangoGlyphString *glyphs;
  PangoGlyphString *digits;
  int width, height, baseline;

  gint64 last_frame;
  GskRenderNode *last_node;
};

struct _SitFpsOverlay
{
  SitInspectorOverlay parent_instance;

  GHashTable *infos; /* SitWidget => SitFpsInfo */
};

struct _SitFpsOverlayClass
{
  SitInspectorOverlayClass parent_class;
};

G_DEFINE_TYPE (SitFpsOverlay, sit_fps_overlay, SIT_TYPE_INSPECTOR_OVERLAY)

static void
sit_fps_info_free (gpointer data)
{
  SitFpsInfo *info = data;

  g_clear_pointer (&info->glyphs, pango_glyph_string_free);
  g_clear_pointer (&info->digits, pango_glyph_string_free);
  g_clear_object (&info->font);

  gsk_render_node_unref (info->last_node);

  g_free (info);
}

static SitFpsInfo *
sit_fps_info_new (SitWidget *widget)
{
  PangoLayout *layout;
  PangoLayoutIter *iter;
  PangoLayoutRun *run;
  PangoAttrList *attrs;
  SitFpsInfo *info;

  info = g_new0 (SitFpsInfo, 1);

  layout = sit_widget_create_pango_layout (widget, "000000.00 fps");
  attrs = pango_attr_list_new ();
  pango_attr_list_insert (attrs, pango_attr_font_features_new ("tnum=1"));
  pango_layout_set_attributes (layout, attrs);
  pango_attr_list_unref (attrs);
  pango_layout_get_pixel_size (layout, &info->width, &info->height);

  iter = pango_layout_get_iter (layout);
  info->baseline = pango_layout_iter_get_baseline (iter) / (double) PANGO_SCALE;
  run = pango_layout_iter_get_run_readonly (iter);

  info->glyphs = pango_glyph_string_copy (run->glyphs);
  info->font = g_object_ref (run->item->analysis.font);

  pango_layout_iter_free (iter);

  pango_layout_set_text (layout, "0123456789 ", -1);

  iter = pango_layout_get_iter (layout);
  run = pango_layout_iter_get_run_readonly (iter);

  g_assert (run->glyphs->num_glyphs == 11);

  info->digits = pango_glyph_string_copy (run->glyphs);

  pango_layout_iter_free (iter);
  g_object_unref (layout);

  return info;
}

static double
sit_fps_overlay_get_fps (SitWidget *widget)
{
  GdkFrameClock *frame_clock;

  frame_clock = sit_widget_get_frame_clock (widget);
  if (frame_clock == NULL)
    return 0.0;

  return gdk_frame_clock_get_fps (frame_clock);
}

static gboolean
sit_fps_overlay_force_redraw (SitWidget     *widget,
                              GdkFrameClock *clock,
                              gpointer       unused)
{
  gdk_surface_queue_render (sit_native_get_surface (sit_widget_get_native (widget)));

  return G_SOURCE_REMOVE;
}

static void
sit_fps_overlay_snapshot (SitInspectorOverlay *overlay,
                          SitSnapshot         *snapshot,
                          GskRenderNode       *node,
                          SitWidget           *widget)
{
  SitFpsOverlay *self = SIT_FPS_OVERLAY (overlay);
  SitFpsInfo *info;
  gint64 now;
  double fps;
  graphene_rect_t bounds;
  gboolean has_bounds;
  double overlay_opacity;

  now = gdk_frame_clock_get_frame_time (sit_widget_get_frame_clock (widget));
  info = g_hash_table_lookup (self->infos, widget);
  if (info == NULL)
    {
      info = sit_fps_info_new (widget);
      g_hash_table_insert (self->infos, widget, info);
    }
  if (info->last_node != node)
    {
      g_clear_pointer (&info->last_node, gsk_render_node_unref);
      info->last_node = gsk_render_node_ref (node);
      info->last_frame = now;
      overlay_opacity = 1.0;
    }
  else
    {
      if (now - info->last_frame > GDK_FPS_OVERLAY_LINGER_DURATION + GDK_FPS_OVERLAY_FADE_DURATION)
        {
          g_hash_table_remove (self->infos, widget);
          return;
        }
      else if (now - info->last_frame > GDK_FPS_OVERLAY_LINGER_DURATION)
        {
          overlay_opacity = 1.0 - (double) (now - info->last_frame - GDK_FPS_OVERLAY_LINGER_DURATION)
                                  / GDK_FPS_OVERLAY_FADE_DURATION;
        }
      else
        {
          overlay_opacity = 1.0;
        }
    }

  if (SIT_IS_WINDOW (widget))
    {
      SitWidget *child = sit_window_get_child (SIT_WINDOW (widget));
      if (!child ||
          !sit_widget_compute_bounds (child, widget, &bounds))
        has_bounds = sit_widget_compute_bounds (widget, widget, &bounds);
      else
        has_bounds = sit_widget_compute_bounds (child, widget, &bounds);
    }
   else
    {
      has_bounds = sit_widget_compute_bounds (widget, widget, &bounds);
    }

  sit_snapshot_save (snapshot);
  if (has_bounds)
    sit_snapshot_translate (snapshot, &GRAPHENE_POINT_INIT (bounds.origin.x + bounds.size.width - info->width, bounds.origin.y));

  if (overlay_opacity < 1.0)
    sit_snapshot_push_opacity (snapshot, overlay_opacity);

  fps = sit_fps_overlay_get_fps (widget);
  if (fps != 0.0)
    {
      GskRenderNode *fps_node;
      char fps_string[40];
      gboolean bg_drawn = FALSE;
      float bg_x = 0;

      g_snprintf (fps_string, sizeof (fps_string), "%9.2f fps", fps);
      for (int i = 0; i < 9; i++)
        {
          if (fps_string[i] == ' ')
            {
              info->glyphs->glyphs[i].glyph = info->digits->glyphs[10].glyph;
              bg_x += (float) info->glyphs->glyphs[i].geometry.width / PANGO_SCALE;
            }
          else
            {
              if (!bg_drawn)
                {
                  sit_snapshot_append_color (snapshot,
                                             &(GdkRGBA) { 0, 0, 0, 0.5 },
                                             &GRAPHENE_RECT_INIT (bg_x - 1, -1,
                                                                  info->width + 2 - bg_x, info->height + 2));
                  bg_drawn = TRUE;
                }

              if (g_ascii_isdigit (fps_string[i]))
                info->glyphs->glyphs[i].glyph = info->digits->glyphs[fps_string[i] - '0'].glyph;
            }
        }

      fps_node = gsk_text_node_new (info->font,
                                    info->glyphs,
                                    &(GdkRGBA) { 1, 1, 1, 1 },
                                    &GRAPHENE_POINT_INIT (0, info->baseline));
      sit_snapshot_append_node (snapshot, fps_node);
      gsk_render_node_unref (fps_node);
    }

  if (overlay_opacity < 1.0)
    sit_snapshot_pop (snapshot);
  sit_snapshot_restore (snapshot);

  sit_widget_add_tick_callback (widget, sit_fps_overlay_force_redraw, NULL, NULL);
}

static void
sit_fps_overlay_queue_draw (SitInspectorOverlay *overlay)
{
  SitFpsOverlay *self = SIT_FPS_OVERLAY (overlay);
  GHashTableIter iter;
  gpointer widget;

  g_hash_table_iter_init (&iter, self->infos);
  while (g_hash_table_iter_next (&iter, &widget, NULL))
    {
      GdkSurface *surface = sit_native_get_surface (sit_widget_get_native (widget));
      if (surface)
        gdk_surface_queue_render (surface);
    }
}

static void
sit_fps_overlay_dispose (GObject *object)
{
  SitFpsOverlay *self = SIT_FPS_OVERLAY (object);

  g_hash_table_unref (self->infos);

  G_OBJECT_CLASS (sit_fps_overlay_parent_class)->dispose (object);
}

static void
sit_fps_overlay_class_init (SitFpsOverlayClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);
  SitInspectorOverlayClass *overlay_class = SIT_INSPECTOR_OVERLAY_CLASS (klass);

  overlay_class->snapshot = sit_fps_overlay_snapshot;
  overlay_class->queue_draw = sit_fps_overlay_queue_draw;

  gobject_class->dispose = sit_fps_overlay_dispose;
}

static void
sit_fps_overlay_init (SitFpsOverlay *self)
{
  self->infos = g_hash_table_new_full (g_direct_hash, g_direct_equal, NULL, sit_fps_info_free);
}

SitInspectorOverlay *
sit_fps_overlay_new (void)
{
  SitFpsOverlay *self;

  self = g_object_new (SIT_TYPE_FPS_OVERLAY, NULL);

  return SIT_INSPECTOR_OVERLAY (self);
}

