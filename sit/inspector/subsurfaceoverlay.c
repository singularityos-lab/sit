
#include "config.h"
#include "subsurfaceoverlay.h"
#include "sitwidgetprivate.h"
#include "sitnative.h"
#include "gdksurfaceprivate.h"
#include "gdksubsurfaceprivate.h"
#include "gdkrgbaprivate.h"

struct _SitSubsurfaceOverlay
{
  SitInspectorOverlay parent_instance;
};

struct _SitSubsurfaceOverlayClass
{
  SitInspectorOverlayClass parent_class;
};

G_DEFINE_TYPE (SitSubsurfaceOverlay, sit_subsurface_overlay, SIT_TYPE_INSPECTOR_OVERLAY)

static void
sit_subsurface_overlay_snapshot (SitInspectorOverlay *overlay,
                                 SitSnapshot         *snapshot,
                                 GskRenderNode       *node,
                                 SitWidget           *widget)
{
  GdkSurface *surface = sit_widget_get_surface (widget);
  double native_x, native_y;

  sit_native_get_surface_transform (SIT_NATIVE (widget), &native_x, &native_y);

  sit_snapshot_save (snapshot);

  /* Subsurface positions are relative to the surface, so undo the surface
   * transform that sit_inspector_prepare_render does.
   */
  sit_snapshot_translate (snapshot, &(graphene_point_t) { - native_x, - native_y });

  for (gsize i = 0; i < gdk_surface_get_n_subsurfaces (surface); i++)
    {
      GdkSubsurface *subsurface = gdk_surface_get_subsurface (surface, i);
      graphene_rect_t rect;
      GdkRGBA color;

      if (gdk_subsurface_get_texture (subsurface) == NULL)
        continue;

      gdk_subsurface_get_texture_rect (subsurface, &rect);

      if (gdk_subsurface_is_above_parent (subsurface))
        color = GDK_RGBA ("DAA520"); /* goldenrod */
      else
        color = GDK_RGBA ("FF00FF"); /* magenta */

      /* Use 4 color nodes since a border node overlaps and prevents
       * the subsurface from being raised.
       */
      sit_snapshot_append_color (snapshot, &color, &GRAPHENE_RECT_INIT (rect.origin.x - 2, rect.origin.y - 2, 2, rect.size.height + 4));
      sit_snapshot_append_color (snapshot, &color, &GRAPHENE_RECT_INIT (rect.origin.x - 2, rect.origin.y - 2, rect.size.width + 4, 2));
      sit_snapshot_append_color (snapshot, &color, &GRAPHENE_RECT_INIT (rect.origin.x - 2, rect.origin.y + rect.size.height, rect.size.width + 4, 2));
      sit_snapshot_append_color (snapshot, &color, &GRAPHENE_RECT_INIT (rect.origin.x + rect.size.width, rect.origin.y - 2, 2, rect.size.height + 4));
    }

  sit_snapshot_restore (snapshot);
}

static void
sit_subsurface_overlay_init (SitSubsurfaceOverlay *self)
{

}

static void
sit_subsurface_overlay_class_init (SitSubsurfaceOverlayClass *klass)
{
  SitInspectorOverlayClass *overlay_class = (SitInspectorOverlayClass *)klass;

  overlay_class->snapshot = sit_subsurface_overlay_snapshot;
}

SitInspectorOverlay *
sit_subsurface_overlay_new (void)
{
  return g_object_new (SIT_TYPE_SUBSURFACE_OVERLAY, NULL);
}
