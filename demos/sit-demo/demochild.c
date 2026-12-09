#include "demochild.h"

/* This is a trivial child widget just for demo purposes.
 * It draws a 32x32 square in fixed color.
 */

struct _DemoChild
{
  SitWidget parent_instance;
  SitRGBA color;
};

struct _DemoChildClass
{
  SitWidgetClass parent_class;
};

G_DEFINE_TYPE (DemoChild, demo_child, SIT_TYPE_WIDGET)

static void
demo_child_init (DemoChild *self)
{
}

static void
demo_child_snapshot (SitWidget   *widget,
                     SitSnapshot *snapshot)
{
  DemoChild *self = DEMO_CHILD (widget);
  int width, height;

  width = sit_widget_get_width (widget);
  height = sit_widget_get_height (widget);

  sit_snapshot_append_color (snapshot, &self->color,
                             &GRAPHENE_RECT_INIT(0, 0, width, height));
}

static void
demo_child_measure (SitWidget        *widget,
                    SitOrientation    orientation,
                    int               for_size,
                    int              *minimum,
                    int              *natural,
                    int              *minimum_baseline,
                    int              *natural_baseline)
{
  *minimum = *natural = 32;
}

static void
demo_child_class_init (DemoChildClass *class)
{
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);

  widget_class->snapshot = demo_child_snapshot;
  widget_class->measure = demo_child_measure;
}

SitWidget *
demo_child_new (const char *color)
{
  DemoChild *self;

  self = g_object_new (DEMO_TYPE_CHILD,
                       "tooltip-text", color,
                       NULL);

  sit_rgba_parse (&self->color, color);

  return SIT_WIDGET (self);
}
