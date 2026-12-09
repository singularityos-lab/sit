/* Path/Fill and Stroke
 *
 * This demo shows how to use SitPath to draw shapes that are (a bit)
 * more complex than a rounded rectangle.
 */

#include <glib/gi18n.h>
#include <sit/sit.h>

#include "paintable.h"

#define SIT_TYPE_LOGO_PAINTABLE (sit_logo_paintable_get_type ())
G_DECLARE_FINAL_TYPE (SitLogoPaintable, sit_logo_paintable, SIT, LOGO_PAINTABLE, GObject)

struct _SitLogoPaintable
{
  GObject parent_instance;

  int width;
  int height;
  SitPath *path[3];
  SitRGBA color[3];

  SitPath *stroke_path;
  SitStroke *stroke1;
  SitStroke *stroke2;
  SitRGBA stroke_color;
};

struct _SitLogoPaintableClass
{
  GObjectClass parent_class;
};

static int
sit_logo_paintable_get_intrinsic_width (SitPaintable *paintable)
{
  SitLogoPaintable *self = SIT_LOGO_PAINTABLE (paintable);

  return self->width;
}

static int
sit_logo_paintable_get_intrinsic_height (SitPaintable *paintable)
{
  SitLogoPaintable *self = SIT_LOGO_PAINTABLE (paintable);

  return self->height;
}

static void
sit_logo_paintable_snapshot (SitPaintable *paintable,
                             SitSnapshotBase  *snapshot,
                             double        width,
                             double        height)
{
  SitLogoPaintable *self = SIT_LOGO_PAINTABLE (paintable);

  for (unsigned int i = 0; i < 3; i++)
    {
      sit_snapshot_push_fill (snapshot, self->path[i], SIT_FILL_RULE_WINDING);
      sit_snapshot_append_color (snapshot,
                                 &self->color[i],
                                 &GRAPHENE_RECT_INIT (0, 0, width, height));
      sit_snapshot_pop (snapshot);
    }
  for (unsigned int i = 0; i < 3; i++)
    {
      sit_snapshot_push_stroke (snapshot, self->stroke_path, self->stroke1);
      sit_snapshot_append_color (snapshot,
                                 &self->stroke_color,
                                 &GRAPHENE_RECT_INIT (0, 0, width, height));
      sit_snapshot_pop (snapshot);
    }

  sit_snapshot_push_stroke (snapshot, self->stroke_path, self->stroke2);
  sit_snapshot_append_color (snapshot,
                             &self->stroke_color,
                             &GRAPHENE_RECT_INIT (0, 0, width, height));
  sit_snapshot_pop (snapshot);
}

static SitPaintableFlags
sit_logo_paintable_get_flags (SitPaintable *paintable)
{
  return SIT_PAINTABLE_STATIC_CONTENTS | SIT_PAINTABLE_STATIC_SIZE;
}

static void
sit_logo_paintable_paintable_init (SitPaintableInterface *iface)
{
  iface->get_intrinsic_width = sit_logo_paintable_get_intrinsic_width;
  iface->get_intrinsic_height = sit_logo_paintable_get_intrinsic_height;
  iface->snapshot = sit_logo_paintable_snapshot;
  iface->get_flags = sit_logo_paintable_get_flags;
}

/* When defining the GType, we need to implement the SitPaintable interface */
G_DEFINE_TYPE_WITH_CODE (SitLogoPaintable, sit_logo_paintable, G_TYPE_OBJECT,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_PAINTABLE,
                                                sit_logo_paintable_paintable_init))

static void
sit_logo_paintable_dispose (GObject *object)
{
  SitLogoPaintable *self = SIT_LOGO_PAINTABLE (object);

  for (unsigned int i = 0; i < 3; i++)
    sit_path_unref (self->path[i]);

  sit_path_unref (self->stroke_path);

  sit_stroke_free (self->stroke1);
  sit_stroke_free (self->stroke2);

  G_OBJECT_CLASS (sit_logo_paintable_parent_class)->dispose (object);
}

static void
sit_logo_paintable_class_init (SitLogoPaintableClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->dispose = sit_logo_paintable_dispose;
}

static void
sit_logo_paintable_init (SitLogoPaintable *self)
{
}

static SitPaintable *
sit_logo_paintable_new (void)
{
  SitLogoPaintable *self;
  graphene_rect_t bounds, bounds2;

  self = g_object_new (SIT_TYPE_LOGO_PAINTABLE, NULL);

  /* Paths and colors extracted from sit-logo.svg */
  self->path[0] = sit_path_parse ("m3.12,66.17 -2.06,-51.46 32.93,24.7 v55.58 l-30.87,-28.82 z");
  self->path[1] = sit_path_parse ("m34,95 49.4,-20.58 4.12,-51.46 -53.52,16.47 v55.58 z");
  self->path[2] = sit_path_parse ("m1.06,14.71 32.93,24.7 53.52,-16.47 -36.75,-21.88 -49.7,13.65 z");

  sit_rgba_parse (&self->color[0], "#e40000");
  sit_rgba_parse (&self->color[1], "#7fe719");
  sit_rgba_parse (&self->color[2], "#729fcf");

  self->stroke_path = sit_path_parse ("m50.6,51.3 -47.3,14 z l33,23 z v-50");
  self->stroke1 = sit_stroke_new (2.12);
  self->stroke2 = sit_stroke_new (1.25);
  sit_rgba_parse (&self->stroke_color, "#ffffff");

  sit_path_get_stroke_bounds (self->path[0], self->stroke1, &bounds);
  sit_path_get_stroke_bounds (self->path[1], self->stroke1, &bounds2);
  graphene_rect_union (&bounds, &bounds2, &bounds);
  sit_path_get_stroke_bounds (self->path[2], self->stroke1, &bounds2);
  graphene_rect_union (&bounds, &bounds2, &bounds);
  sit_path_get_stroke_bounds (self->stroke_path, self->stroke2, &bounds2);
  graphene_rect_union (&bounds, &bounds2, &bounds);

  self->width = bounds.origin.x + bounds.size.width;
  self->height = bounds.origin.y + bounds.size.height;

  return SIT_PAINTABLE (self);
}

SitWidget *
do_path_fill (SitWidget *do_widget)
{
  static SitWidget *window = NULL;

  if (!window)
    {
      SitWidget *header, *label;
      SitWidget *picture;
      SitPaintable *paintable;

      window = sit_window_new ();
      sit_window_set_resizable (SIT_WINDOW (window), FALSE);
      sit_window_set_default_size (SIT_WINDOW (window), 100, 100);
      sit_window_set_title (SIT_WINDOW (window), "Fill and Stroke");

      sit_window_set_application (SIT_WINDOW (window), SIT_APPLICATION (g_application_get_default ()));

      header = sit_header_bar_new ();
      label = sit_label_new ("Fill and Stroke");
      sit_widget_add_css_class (label, "title");
      sit_header_bar_set_title_widget (SIT_HEADER_BAR (header), label);
      sit_window_set_titlebar (SIT_WINDOW (window), header);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      paintable = sit_logo_paintable_new ();
      picture = sit_picture_new_for_paintable (paintable);
      sit_picture_set_content_fit (SIT_PICTURE (picture), SIT_CONTENT_FIT_CONTAIN);
      sit_picture_set_can_shrink (SIT_PICTURE (picture), FALSE);
      g_object_unref (paintable);

      sit_window_set_child (SIT_WINDOW (window), picture);
    }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
