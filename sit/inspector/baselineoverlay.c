
#include "config.h"
#include "baselineoverlay.h"
#include "sitwidgetprivate.h"
#include "sitcssstyleprivate.h"
#include "sitcssnodeprivate.h"
#include "sitcssnumbervalueprivate.h"
#include "sitcssboxesprivate.h"

struct _SitBaselineOverlay
{
  SitInspectorOverlay parent_instance;
};

struct _SitBaselineOverlayClass
{
  SitInspectorOverlayClass parent_class;
};

G_DEFINE_TYPE (SitBaselineOverlay, sit_baseline_overlay, SIT_TYPE_INSPECTOR_OVERLAY)

static void
recurse_child_widgets (SitWidget   *widget,
                       SitSnapshot *snapshot)
{
  int baseline;
  SitWidget *child;
  SitCssBoxes boxes;

  if (!sit_widget_get_mapped (widget))
    return;

  if (sit_widget_get_overflow (widget) == SIT_OVERFLOW_HIDDEN)
    {
      sit_css_boxes_init (&boxes, widget);
      sit_snapshot_push_rounded_clip (snapshot, sit_css_boxes_get_padding_box (&boxes));
    }

  baseline = sit_widget_get_baseline (widget);

  if (baseline != -1)
    {
      GdkRGBA red = {1, 0, 0, 1};
      graphene_rect_t bounds;
      int width;

      width = sit_widget_get_width (widget);

      /* Now do all the stuff */
      sit_snapshot_push_debug (snapshot, "Widget baseline debugging");

      graphene_rect_init (&bounds,
                          0, baseline,
                          width, 1);
      sit_snapshot_append_color (snapshot, &red, &bounds);

      sit_snapshot_pop (snapshot);
    }

  /* Recurse into child widgets */
  for (child = sit_widget_get_first_child (widget);
       child != NULL;
       child = sit_widget_get_next_sibling (child))
    {
      graphene_matrix_t matrix;

      if (sit_widget_compute_transform (child, widget, &matrix))
        {
          sit_snapshot_save (snapshot);
          sit_snapshot_transform_matrix (snapshot, &matrix);
          recurse_child_widgets (child, snapshot);
          sit_snapshot_restore (snapshot);
        }
    }

  if (sit_widget_get_overflow (widget) == SIT_OVERFLOW_HIDDEN)
    sit_snapshot_pop (snapshot);
}

static void
sit_baseline_overlay_snapshot (SitInspectorOverlay *overlay,
                               SitSnapshot         *snapshot,
                               GskRenderNode       *node,
                               SitWidget           *widget)
{
  recurse_child_widgets (widget, snapshot);
}

static void
sit_baseline_overlay_init (SitBaselineOverlay *self)
{
}

static void
sit_baseline_overlay_class_init (SitBaselineOverlayClass *klass)
{
  SitInspectorOverlayClass *overlay_class = (SitInspectorOverlayClass *)klass;

  overlay_class->snapshot = sit_baseline_overlay_snapshot;
}

SitInspectorOverlay *
sit_baseline_overlay_new (void)
{
  return g_object_new (SIT_TYPE_BASELINE_OVERLAY, NULL);
}
