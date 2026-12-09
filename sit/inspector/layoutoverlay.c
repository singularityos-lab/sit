
#include "config.h"
#include "layoutoverlay.h"
#include "sitwidgetprivate.h"
#include "sitcssstyleprivate.h"
#include "sitcssnodeprivate.h"
#include "sitcssnumbervalueprivate.h"
#include "sitnative.h"

struct _SitLayoutOverlay
{
  SitInspectorOverlay parent_instance;
};

struct _SitLayoutOverlayClass
{
  SitInspectorOverlayClass parent_class;
};

G_DEFINE_TYPE (SitLayoutOverlay, sit_layout_overlay, SIT_TYPE_INSPECTOR_OVERLAY)


static int
get_number (SitCssValue *value)
{
  double d = sit_css_number_value_get (value, 100);

  if (d < 1)
    return ceil (d);
  else
    return floor (d);
}

static void
get_box_margin (SitCssStyle *style,
                SitBorder   *margin)
{
  margin->top = get_number (style->size->margin_top);
  margin->left = get_number (style->size->margin_left);
  margin->bottom = get_number (style->size->margin_bottom);
  margin->right = get_number (style->size->margin_right);
}

static void
get_box_border (SitCssStyle *style,
                SitBorder   *border)
{
  border->top = get_number (style->border->border_top_width);
  border->left = get_number (style->border->border_left_width);
  border->bottom = get_number (style->border->border_bottom_width);
  border->right = get_number (style->border->border_right_width);
}

static void
get_box_padding (SitCssStyle *style,
                 SitBorder   *border)
{
  border->top = get_number (style->size->padding_top);
  border->left = get_number (style->size->padding_left);
  border->bottom = get_number (style->size->padding_bottom);
  border->right = get_number (style->size->padding_right);
}

static void
recurse_child_widgets (SitWidget   *widget,
                       SitSnapshot *snapshot)
{
  int width = sit_widget_get_width (widget);
  int height = sit_widget_get_height (widget);
  gboolean needs_clip;
  SitCssStyle *style;
  SitWidget *child;
  SitBorder boxes[4];
  const SitRGBA colors[4] = {
    {0.7, 0.0, 0.7, 0.6}, /* Padding */
    {0.0, 0.0, 0.0, 0.0}, /* Border */
    {0.7, 0.7, 0.0, 0.6}, /* CSS Margin */
    {0.7, 0.0, 0.0, 0.6}, /* Widget Margin */
  };
  int i;

  if (!sit_widget_get_mapped (widget))
    return;

  G_STATIC_ASSERT (G_N_ELEMENTS (boxes) == G_N_ELEMENTS (colors));

  style = sit_css_node_get_style (sit_widget_get_css_node (widget));
  get_box_padding (style, &boxes[0]);
  get_box_border (style, &boxes[1]);
  get_box_margin (style, &boxes[2]);

  /* TODO: Eh, left = start? RTL? */
  boxes[3].left = sit_widget_get_margin_start (widget);
  boxes[3].top = sit_widget_get_margin_top (widget);
  boxes[3].right = sit_widget_get_margin_end (widget);
  boxes[3].bottom = sit_widget_get_margin_bottom (widget);

  /* width/height are the content size and we're going to grow that
   * as we're drawing the boxes, as well as offset the origin.
   * Right now we're at the widget's own origin.
   */
  sit_snapshot_save (snapshot);
  sit_snapshot_push_debug (snapshot, "Widget layout debugging");

  for (i = 0; i < G_N_ELEMENTS (boxes); i ++)
    {
      const SitRGBA *color = &colors[i];
      const SitBorder *box = &boxes[i];

      if (sit_rgba_is_clear (color))
        goto next;

      if (box->top > 0)
        sit_snapshot_append_color (snapshot, color,
                                   &GRAPHENE_RECT_INIT ( 0, - box->top, width, box->top));
      if (box->right > 0)
        sit_snapshot_append_color (snapshot, color,
                                   &GRAPHENE_RECT_INIT (width, 0, box->right, height));
      if (box->bottom > 0)
        sit_snapshot_append_color (snapshot, color,
                                   &GRAPHENE_RECT_INIT (0, height, width, box->bottom));
      if (box->left > 0)
        sit_snapshot_append_color (snapshot, color,
                                   &GRAPHENE_RECT_INIT (- box->left, 0, box->left, height));

next:
      /* Grow box + offset */
      width += box->left + box->right;
      height += box->top + box->bottom;
      sit_snapshot_translate (snapshot, &GRAPHENE_POINT_INIT (- box->left, - box->top));
    }

  sit_snapshot_pop (snapshot);


  needs_clip = sit_widget_get_overflow (widget) == SIT_OVERFLOW_HIDDEN &&
               sit_widget_get_first_child (widget) != NULL;

  if (needs_clip)
    sit_snapshot_push_clip (snapshot,
                            &GRAPHENE_RECT_INIT (0, 0, sit_widget_get_width (widget), sit_widget_get_height (widget)));

  /* Recurse into child widgets */
  for (child = sit_widget_get_first_child (widget);
       child != NULL;
       child = sit_widget_get_next_sibling (child))
    {
      sit_snapshot_save (snapshot);
      sit_snapshot_transform (snapshot, child->priv->transform);

      recurse_child_widgets (child, snapshot);

      sit_snapshot_restore (snapshot);
    }

  if (needs_clip)
    sit_snapshot_pop (snapshot);

  sit_snapshot_restore (snapshot);
}

static void
sit_layout_overlay_snapshot (SitInspectorOverlay *overlay,
                             SitSnapshot         *snapshot,
                             SitRenderNode       *node,
                             SitWidget           *widget)
{
  recurse_child_widgets (widget, snapshot);
}

static void
sit_layout_overlay_init (SitLayoutOverlay *self)
{

}

static void
sit_layout_overlay_class_init (SitLayoutOverlayClass *klass)
{
  SitInspectorOverlayClass *overlay_class = (SitInspectorOverlayClass *)klass;

  overlay_class->snapshot = sit_layout_overlay_snapshot;
}

SitInspectorOverlay *
sit_layout_overlay_new (void)
{
  return g_object_new (SIT_TYPE_LAYOUT_OVERLAY, NULL);
}
