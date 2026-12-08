/* Paintable/Simple Paintable
 *
 * SitPaintable is an interface used by SIT for drawings of any sort
 * that do not require layouting or positioning.
 *
 * This demo code gives a simple example on how a paintable can
 * be created.
 *
 * Paintables can be used in many places inside SIT widgets, but the
 * most common usage is inside SitImage and that's what we're going
 * to do here.
 */

#include <sit/sit.h>

#include "paintable.h"

static SitWidget *window = NULL;

/* First, add the boilerplate for the object itself.
 * This part would normally go in the header.
 */
#define SIT_TYPE_NUCLEAR_ICON (sit_nuclear_icon_get_type ())
G_DECLARE_FINAL_TYPE (SitNuclearIcon, sit_nuclear_icon, SIT, NUCLEAR_ICON, GObject)

/* Declare the struct. */
struct _SitNuclearIcon
{
  GObject parent_instance;

  /* We store this rotation value here.
   * We are not doing with it here, but it will come in
   * very useful in the followup demos.
   */
  double rotation;
};

struct _SitNuclearIconClass
{
  GObjectClass parent_class;
};

/* This is the function that draws the actual icon.
 * We make it a custom function and define it in the paintable.h header
 * so that it can be called from all the other demos, too.
 */
void
sit_nuclear_snapshot (SitSnapshot   *snapshot,
                      const SitRGBA *foreground,
                      const SitRGBA *background,
                      double         width,
                      double         height,
                      double         rotation)
{
#define RADIUS 0.3
  SitPathBuilder *builder;
  SitPath *path;
  SitStroke *stroke;
  double size;

  sit_snapshot_append_color (snapshot,
                             background,
                             &GRAPHENE_RECT_INIT (0, 0, width, height));

  size = MIN (width, height);

  sit_snapshot_save (snapshot);

  sit_snapshot_translate (snapshot, &GRAPHENE_POINT_INIT (width / 2.0, height / 2.0));
  sit_snapshot_scale (snapshot, size, size);
  sit_snapshot_rotate (snapshot, rotation);

  builder = sit_path_builder_new ();
  sit_path_builder_add_circle (builder, graphene_point_zero (), 0.1);
  path = sit_path_builder_free_to_path (builder);
  sit_snapshot_append_fill (snapshot, path, SIT_FILL_RULE_WINDING, foreground);
  sit_path_unref (path);

  stroke = sit_stroke_new (RADIUS);
  sit_stroke_set_dash (stroke, (float[1]) { RADIUS * G_PI / 3 }, 1);
  builder = sit_path_builder_new ();
  sit_path_builder_add_circle (builder, graphene_point_zero(), RADIUS);
  path = sit_path_builder_free_to_path (builder);
  sit_snapshot_append_stroke (snapshot, path, stroke, foreground);
  sit_path_unref (path);
  sit_stroke_free (stroke);

  sit_snapshot_restore (snapshot);
}

/* Here, we implement the functionality required by the SitPaintable interface */
static void
sit_nuclear_icon_snapshot (SitPaintable *paintable,
                           SitSnapshotBase  *snapshot,
                           double        width,
                           double        height)
{
  SitNuclearIcon *nuclear = SIT_NUCLEAR_ICON (paintable);

  /* The snapshot function is the only function we need to implement.
   * It does the actual drawing of the paintable.
   */

  sit_nuclear_snapshot (snapshot,
                        &(SitRGBA) { 0, 0, 0, 1 }, /* black */
                        &(SitRGBA) { 0.9, 0.75, 0.15, 1.0 }, /* yellow */
                        width, height,
                        nuclear->rotation);
}

static SitPaintableFlags
sit_nuclear_icon_get_flags (SitPaintable *paintable)
{
  /* The flags are very useful to let SIT know that this image
   * is never going to change.
   * This allows many optimizations and should therefore always
   * be set.
   */
  return SIT_PAINTABLE_STATIC_CONTENTS | SIT_PAINTABLE_STATIC_SIZE;
}

static void
sit_nuclear_icon_paintable_init (SitPaintableInterface *iface)
{
  iface->snapshot = sit_nuclear_icon_snapshot;
  iface->get_flags = sit_nuclear_icon_get_flags;
}

/* When defining the GType, we need to implement the SitPaintable interface */
G_DEFINE_TYPE_WITH_CODE (SitNuclearIcon, sit_nuclear_icon, G_TYPE_OBJECT,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_PAINTABLE,
                                                sit_nuclear_icon_paintable_init))

/* Here's the boilerplate for the GObject declaration.
 * We don't need to do anything special here, because we keep no
 * data of our own.
 */
static void
sit_nuclear_icon_class_init (SitNuclearIconClass *klass)
{
}

static void
sit_nuclear_icon_init (SitNuclearIcon *nuclear)
{
}

/* And finally, we add a simple constructor.
 * It is declared in the header so that the other examples
 * can use it.
 */
SitPaintable *
sit_nuclear_icon_new (double rotation)
{
  SitNuclearIcon *nuclear;

  nuclear = g_object_new (SIT_TYPE_NUCLEAR_ICON, NULL);
  nuclear->rotation = rotation;

  return SIT_PAINTABLE (nuclear);
}

SitWidget *
do_paintable (SitWidget *do_widget)
{
  SitPaintable *nuclear;
  SitWidget *image;

  if (!window)
    {
      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      sit_window_set_title (SIT_WINDOW (window), "Nuclear Icon");
      sit_window_set_default_size (SIT_WINDOW (window), 300, 200);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      nuclear = sit_nuclear_icon_new (0.0);
      image = sit_image_new_from_paintable (nuclear);
      sit_image_set_pixel_size (SIT_IMAGE (image), 256);
      sit_window_set_child (SIT_WINDOW (window), image);
      g_object_unref (nuclear);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
