/* Paintable/Emblems
 *
 * This demo shows how SitPaintable can be used to
 * overlay an emblem on top of an icon. The emblem
 * can either be another icon, or an arbitrary
 * paintable.
 */

#include <sit/sit.h>

#include "paintable.h"

static SitWidget *window = NULL;

#define DEMO_TYPE_ICON (demo_icon_get_type ())
G_DECLARE_FINAL_TYPE (DemoIcon, demo_icon, DEMO, ICON, GObject)

struct _DemoIcon
{
  GObject parent_instance;

  SitPaintable *icon;
  SitPaintable *emblem;
  SitPaintableFlags flags;
};

struct _DemoIconClass
{
  GObjectClass parent_class;
};

void
demo_icon_snapshot (SitPaintable *paintable,
                    SitSnapshot  *snapshot,
                    double        width,
                    double        height)
{
  DemoIcon *self = DEMO_ICON (paintable);

  sit_paintable_snapshot (self->icon, snapshot, width, height);
  sit_snapshot_save (snapshot);
  sit_snapshot_translate (snapshot, &GRAPHENE_POINT_INIT (0.5 * width, 0));
  sit_paintable_snapshot (self->emblem, snapshot, 0.5 * width, 0.5 * height);
  sit_snapshot_restore (snapshot);
}

static SitPaintableFlags
demo_icon_get_flags (SitPaintable *paintable)
{
  DemoIcon *self = DEMO_ICON (paintable);

  return self->flags;
}

static void
demo_icon_paintable_init (SitPaintableInterface *iface)
{
  iface->snapshot = demo_icon_snapshot;
  iface->get_flags = demo_icon_get_flags;
}

G_DEFINE_TYPE_WITH_CODE (DemoIcon, demo_icon, G_TYPE_OBJECT,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_PAINTABLE,
                                                demo_icon_paintable_init))

static void
demo_icon_dispose (GObject *object)
{
  DemoIcon *self = DEMO_ICON (object);

  g_signal_handlers_disconnect_by_func (self->emblem,
                                        sit_paintable_invalidate_contents,
                                        self);

  g_clear_object (&self->icon);
  g_clear_object (&self->emblem);

  G_OBJECT_CLASS (demo_icon_parent_class)->dispose (object);
}

static void
demo_icon_class_init (DemoIconClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->dispose = demo_icon_dispose;
}

static void
demo_icon_init (DemoIcon *self)
{
  self->flags = SIT_PAINTABLE_STATIC_SIZE | SIT_PAINTABLE_STATIC_CONTENTS;
}

SitPaintable *
demo_icon_new_with_paintable (const char   *icon_name,
                              SitPaintable *emblem)
{
  SitIconTheme *theme;
  SitIconPaintable *icon;
  DemoIcon *self;

  theme = sit_icon_theme_get_for_display (sit_display_get_default ());

  icon = sit_icon_theme_lookup_icon (theme,
                                     icon_name, NULL,
                                     128, 1,
                                     SIT_TEXT_DIR_LTR, 0);

  self = g_object_new (DEMO_TYPE_ICON, NULL);

  self->icon = SIT_PAINTABLE (icon);
  self->emblem = emblem;

  if ((sit_paintable_get_flags (emblem) & SIT_PAINTABLE_STATIC_CONTENTS) == 0)
    {
      self->flags &= ~SIT_PAINTABLE_STATIC_CONTENTS;

      g_signal_connect_swapped (emblem, "invalidate-contents",
                                G_CALLBACK (sit_paintable_invalidate_contents), self);
    }

  return SIT_PAINTABLE (self);
}

SitPaintable *
demo_icon_new (const char *icon_name,
               const char *emblem_name)
{
  SitIconTheme *theme;
  SitIconPaintable *emblem;

  theme = sit_icon_theme_get_for_display (sit_display_get_default ());

  emblem = sit_icon_theme_lookup_icon (theme,
                                       emblem_name, NULL,
                                       128, 1,
                                       SIT_TEXT_DIR_LTR, 0);

  return SIT_PAINTABLE (demo_icon_new_with_paintable (icon_name,
                                                      SIT_PAINTABLE (emblem)));
}

SitWidget *
do_paintable_emblem (SitWidget *do_widget)
{
  SitPaintable *icon;
  SitWidget *grid;
  SitWidget *image;

  if (!window)
    {
      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      sit_window_set_title (SIT_WINDOW (window), "Paintable — Emblems");
      sit_window_set_default_size (SIT_WINDOW (window), 300, 200);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      grid = sit_grid_new ();

      icon = demo_icon_new ("folder", "starred");
      image = sit_image_new_from_paintable (icon);
      sit_image_set_pixel_size (SIT_IMAGE (image), 256);
      sit_widget_set_hexpand (image, TRUE);
      sit_widget_set_vexpand (image, TRUE);
      sit_grid_attach (SIT_GRID (grid), image, 0, 0, 1, 1);

      icon = demo_icon_new_with_paintable ("drive-multidisk",
                                           sit_nuclear_animation_new (FALSE));
      image = sit_image_new_from_paintable (icon);
      sit_image_set_pixel_size (SIT_IMAGE (image), 256);
      sit_widget_set_hexpand (image, TRUE);
      sit_widget_set_vexpand (image, TRUE);
      sit_grid_attach (SIT_GRID (grid), image, 1, 0, 1, 1);

      sit_window_set_child (SIT_WINDOW (window), grid);
      g_object_unref (icon);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}

