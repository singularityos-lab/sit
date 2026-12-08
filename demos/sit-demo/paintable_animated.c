/* Paintable/Animated Paintable
 *
 * SitPaintable also allows paintables to change.
 *
 * This demo code gives an example of how this could work. It builds
 * on the previous simple example.
 *
 * Paintables can also change their size, this works similarly, but
 * we will not demonstrate this here as our icon does not have any size.
 */

#include <sit/sit.h>

#include "paintable.h"

static SitWidget *window = NULL;

/* First, add the boilerplate for the object itself.
 * This part would normally go in the header.
 */
#define SIT_TYPE_NUCLEAR_ANIMATION (sit_nuclear_animation_get_type ())
G_DECLARE_FINAL_TYPE (SitNuclearAnimation, sit_nuclear_animation, SIT, NUCLEAR_ANIMATION, GObject)

/* Do a full rotation in 5 seconds.
 * We will register the timeout for doing a single step to
 * be executed every 10ms, which means after 1000 steps
 * 10s will have elapsed.
 */
#define MAX_PROGRESS 500

/* Declare the struct. */
struct _SitNuclearAnimation
{
  GObject parent_instance;

  gboolean draw_background;

  /* This variable stores the progress of our animation.
   * We just count upwards until we hit MAX_PROGRESS and
   * then start from scratch.
   */
  int progress;

  /* This variable holds the ID of the timer that updates
   * our progress variable.
   * We need to keep track of it so that we can remove it
   * again.
   */
  guint source_id;
};

struct _SitNuclearAnimationClass
{
  GObjectClass parent_class;
};

/* Again, we implement the functionality required by the SitPaintable interface */
static void
sit_nuclear_animation_snapshot (SitPaintable *paintable,
                                SitSnapshotBase  *snapshot,
                                double        width,
                                double        height)
{
  SitNuclearAnimation *nuclear = SIT_NUCLEAR_ANIMATION (paintable);

  /* We call the function from the previous example here. */
  sit_nuclear_snapshot (snapshot,
                        &(SitRGBA) { 0, 0, 0, 1 }, /* black */
                        nuclear->draw_background
                          ? &(SitRGBA) { 0.9, 0.75, 0.15, 1.0 } /* yellow */
                          : &(SitRGBA) { 0, 0, 0, 0 }, /* transparent */
                        width, height,
                        360 * nuclear->progress / MAX_PROGRESS);
}

static SitPaintable *
sit_nuclear_animation_get_current_image (SitPaintable *paintable)
{
  SitNuclearAnimation *nuclear = SIT_NUCLEAR_ANIMATION (paintable);

  /* For non-static paintables, this function needs to be implemented.
   * It must return a static paintable with the same contents
   * as this one currently has.
   *
   * Luckily we added the rotation property to the nuclear icon
   * object previously, so we can just return an instance of that one.
   */
  return sit_nuclear_icon_new (360 * nuclear->progress / MAX_PROGRESS);
}

static SitPaintableFlags
sit_nuclear_animation_get_flags (SitPaintable *paintable)
{
  /* This time, we cannot set the static contents flag because our animation
   * changes the contents.
   * However, our size still doesn't change, so report that flag.
   */
  return SIT_PAINTABLE_STATIC_SIZE;
}

static void
sit_nuclear_animation_paintable_init (SitPaintableInterface *iface)
{
  iface->snapshot = sit_nuclear_animation_snapshot;
  iface->get_current_image = sit_nuclear_animation_get_current_image;
  iface->get_flags = sit_nuclear_animation_get_flags;
}

/* When defining the GType, we need to implement the SitPaintable interface */
G_DEFINE_TYPE_WITH_CODE (SitNuclearAnimation, sit_nuclear_animation, G_TYPE_OBJECT,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_PAINTABLE,
                                                sit_nuclear_animation_paintable_init))

/* This time, we need to implement the finalize function,
 */
static void
sit_nuclear_animation_finalize (GObject *object)
{
  SitNuclearAnimation *nuclear = SIT_NUCLEAR_ANIMATION (object);

  /* Remove the timeout we registered when constructing
   * the object. 
   */
  g_source_remove (nuclear->source_id);

  /* Don't forget to chain up to the parent class' implementation
   * of the finalize function.
   */
  G_OBJECT_CLASS (sit_nuclear_animation_parent_class)->finalize (object);
}

/* In the class declaration, we need to add our finalize function.
 */
static void
sit_nuclear_animation_class_init (SitNuclearAnimationClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  gobject_class->finalize = sit_nuclear_animation_finalize;
}

static gboolean
sit_nuclear_animation_step (gpointer data)
{
  SitNuclearAnimation *nuclear = data;

  /* Add 1 to the progress and reset it when we've reached
   * the maximum value.
   * The animation will rotate by 360 degrees at MAX_PROGRESS
   * so it will be identical to the original unrotated one.
   */
  nuclear->progress = (nuclear->progress + 1) % MAX_PROGRESS;

  /* Now we need to tell all listeners that we've changed out contents
   * so that they can redraw this paintable.
   */
  sit_paintable_invalidate_contents (SIT_PAINTABLE (nuclear));

  /* We want this timeout function to be called repeatedly,
   * so we return this value here.
   * If this was a single-shot timeout, we could also
   * return G_SOURCE_REMOVE here to get rid of it.
   */
  return G_SOURCE_CONTINUE;
}

static void
sit_nuclear_animation_init (SitNuclearAnimation *nuclear)
{
  /* Add a timer here that constantly updates our animations.
   * We want to update it often enough to guarantee a smooth animation.
   *
   * Ideally, we'd attach to the frame clock, but because we do
   * not have it available here, we just use a regular timeout
   * that hopefully triggers often enough to be smooth.
   */
  nuclear->source_id = g_timeout_add (10,
                                      sit_nuclear_animation_step,
                                      nuclear);
}

/* And finally, we add the simple constructor we declared in the header. */
SitPaintable *
sit_nuclear_animation_new (gboolean draw_background)
{
  SitNuclearAnimation *nuclear;

  nuclear = g_object_new (SIT_TYPE_NUCLEAR_ANIMATION, NULL);

  nuclear->draw_background = draw_background;

  return SIT_PAINTABLE (nuclear);
}

SitWidget *
do_paintable_animated (SitWidget *do_widget)
{
  SitPaintable *nuclear;
  SitWidget *image;

  if (!window)
    {
      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      sit_window_set_title (SIT_WINDOW (window), "Nuclear Animation");
      sit_window_set_default_size (SIT_WINDOW (window), 300, 200);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      nuclear = sit_nuclear_animation_new (TRUE);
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
