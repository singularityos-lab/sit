/* Paintable/Symbolic Paintable
 *
 * SitPaintables can be made to follow the theme's colors. SIT calls
 * icons that do this symbolic icons, paintables that want to have
 * the same effect can implement the SitSymbolicPaintable interface.
 *
 * We will adapt the original paintable example by adding the ability
 * to recolor the paintable based on the symbolic colors.
 */

#include <sit/sit.h>

#include "paintable.h"

static SitWidget *window = NULL;

/* First, add the boilerplate for the object itself.
 * This part would normally go in the header.
 */
#define SIT_TYPE_NUCLEAR_SYMBOLIC (sit_nuclear_symbolic_get_type ())
G_DECLARE_FINAL_TYPE (SitNuclearSymbolic, sit_nuclear_symbolic, SIT, NUCLEAR_SYMBOLIC, GObject)

/* Declare a few warning levels, so we can pick colors based on them */
typedef enum
{
  WARNING_NONE,
  WARNING_ALERT,
  WARNING_EMERGENCY
} WarningLevel;

/* Declare the struct. */
struct _SitNuclearSymbolic
{
  GObject parent_instance;

  WarningLevel warning_level;
};

struct _SitNuclearSymbolicClass
{
  GObjectClass parent_class;
};

/* Add a function to draw the nuclear icon in the given colors */
static void
sit_nuclear_symbolic_snapshot_symbolic (SitSymbolicPaintable *paintable,
                                        SitSnapshotBase          *snapshot,
                                        double                width,
                                        double                height,
                                        const SitRGBA        *colors,
                                        gsize                 n_colors)
{
  SitNuclearSymbolic *self = SIT_NUCLEAR_SYMBOLIC (paintable);
  static const SitRGBA transparent = { 0, };
  const SitRGBA *bg_color;

  /* select the right background color from the warning level */
  switch (self->warning_level)
  {
    case WARNING_NONE:
      bg_color = &transparent;
      break;
    case WARNING_ALERT:
      bg_color = &colors[SIT_SYMBOLIC_COLOR_WARNING];
      break;
    case WARNING_EMERGENCY:
      bg_color = &colors[SIT_SYMBOLIC_COLOR_ERROR];
      break;
    default:
      /* This should never happen, but we better do defensive coding
       * with this critical icon */
      g_assert_not_reached ();
      bg_color = &transparent;
      break;
  }

  /* Draw the icon with the selected warning color */
  sit_nuclear_snapshot (snapshot,
                        &colors[SIT_SYMBOLIC_COLOR_FOREGROUND],
                        bg_color,
                        width, height,
                        0);
}

static void
sit_nuclear_symbolic_symbolic_paintable_init (SitSymbolicPaintableInterface *iface)
{
  iface->snapshot_symbolic = sit_nuclear_symbolic_snapshot_symbolic;
}

/* We need to implement the functionality required by the SitPaintable interface */
static void
sit_nuclear_symbolic_snapshot (SitPaintable *paintable,
                                SitSnapshotBase  *snapshot,
                                double        width,
                                double        height)
{
  /* Calling this function without passing a color is a neat trick
   * to make SIT use default colors and otherwise forward the call
   * to the snapshotting function above.
   */
  sit_symbolic_paintable_snapshot_symbolic (SIT_SYMBOLIC_PAINTABLE (paintable),
                                            snapshot,
                                            width, height,
                                            NULL, 0);
}

static SitPaintableFlags
sit_nuclear_symbolic_get_flags (SitPaintable *paintable)
{
  /* This image has a static size, but the contents may change:
   * We draw different things when the warning level changes.
   */
  return SIT_PAINTABLE_STATIC_SIZE;
}

static void
sit_nuclear_symbolic_paintable_init (SitPaintableInterface *iface)
{
  iface->snapshot = sit_nuclear_symbolic_snapshot;
  iface->get_flags = sit_nuclear_symbolic_get_flags;
}

/* When defining the GType, we need to implement bot the SitPaintable
 * and the SitSymbolicPaintable interface */
G_DEFINE_TYPE_WITH_CODE (SitNuclearSymbolic, sit_nuclear_symbolic, G_TYPE_OBJECT,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_PAINTABLE,
                                                sit_nuclear_symbolic_paintable_init)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_SYMBOLIC_PAINTABLE,
                                                sit_nuclear_symbolic_symbolic_paintable_init))

static void
sit_nuclear_symbolic_class_init (SitNuclearSymbolicClass *klass)
{
}

static void
sit_nuclear_symbolic_init (SitNuclearSymbolic *nuclear)
{
}

/* And finally, we add the simple constructor we declared in the header. */
SitPaintable *
sit_nuclear_symbolic_new (void)
{
  return g_object_new (SIT_TYPE_NUCLEAR_SYMBOLIC, NULL);
}

/* Add some fun feature to the button */
static void
nuclear_button_clicked (SitButton          *button,
                        SitNuclearSymbolic *nuclear)
{
  if (nuclear->warning_level >= WARNING_EMERGENCY)
    {
      /* On maximum warning level, reset the warning */
      nuclear->warning_level = WARNING_NONE;
      /* And sometimes (but not always to confuse people)
       * close the window.
       */
      if (g_random_boolean ())
        sit_window_close (SIT_WINDOW (window));
    }
  else
    {
      /* Otherwise just increase the warning level */
      nuclear->warning_level++;
    }

  /* Don't forget to emit the signal causing the paintable to redraw.
   * Changing the warning level changes the background color after all.
   */
  sit_paintable_invalidate_contents (SIT_PAINTABLE (nuclear));
}

SitWidget *
do_paintable_symbolic (SitWidget *do_widget)
{
  SitPaintable *nuclear;
  SitWidget *image, *button;

  if (!window)
    {
      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      sit_window_set_title (SIT_WINDOW (window), "Don't click!");
      sit_window_set_default_size (SIT_WINDOW (window), 200, 200);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      button = sit_button_new ();
      sit_window_set_child (SIT_WINDOW (window), button);

      nuclear = sit_nuclear_symbolic_new ();
      image = sit_image_new_from_paintable (nuclear);
      sit_image_set_pixel_size (SIT_IMAGE (image), 256);

      sit_button_set_child (SIT_BUTTON (button), image);
      g_signal_connect (button, "clicked", G_CALLBACK (nuclear_button_clicked), nuclear);
      g_object_unref (nuclear);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
