#include <sit/sit.h>

#define DEMO_TYPE_IMAGE (demo_image_get_type ())

G_DECLARE_FINAL_TYPE (DemoImage, demo_image, DEMO, IMAGE, SitWidget)

struct _DemoImage {
  SitWidget parent_instance;

  SitTexture *texture;
};

G_DEFINE_TYPE (DemoImage, demo_image, SIT_TYPE_WIDGET)

static void
demo_image_init (DemoImage *demo)
{
}

static void
demo_image_dispose (GObject *object)
{
  DemoImage *demo = DEMO_IMAGE (object);

  g_clear_object (&demo->texture);

  G_OBJECT_CLASS (demo_image_parent_class)->dispose (object);
}

static void
demo_image_measure (SitWidget      *widget,
                    SitOrientation  orientation,
                    int             for_size,
                    int            *minimum,
                    int            *natural,
                    int            *minimum_baseline,
                    int            *natural_baseline)
{
  DemoImage *demo = DEMO_IMAGE (widget);
  double scale;

  g_print ("measure\n");
  scale = sit_surface_get_scale (sit_native_get_surface (sit_widget_get_native (widget)));

  if (orientation == SIT_ORIENTATION_VERTICAL)
    {
      *minimum = *natural = (int) ceil (sit_texture_get_height (demo->texture) / scale);
      g_print ("requesting height: %d\n", *minimum);
    }
  else
    {
      *minimum = *natural = (int) ceil (sit_texture_get_width (demo->texture) / scale);
      g_print ("requesting width: %d\n", *minimum);
    }
}

static void
demo_image_snapshot (SitWidget   *widget,
                     SitSnapshot *snapshot)
{
  DemoImage *demo = DEMO_IMAGE (widget);
  SitNative *native = sit_widget_get_native (widget);
  graphene_point_t point;
  double scale;
  double ox, oy;
  double x, y, width, height;

  g_print ("snapshot\n");

  scale = sit_surface_get_scale (sit_native_get_surface (native));

  g_print ("scale %f\n", scale);

  /* width and height that give us 1-1 mapping to device pixels */
  width = sit_texture_get_width (demo->texture) / scale;
  height = sit_texture_get_height (demo->texture) / scale;

  sit_native_get_surface_transform (native, &ox, &oy);

  g_print ("surface transform %f %f\n", ox, oy);

  x = (sit_widget_get_width (widget) - width) / 2;
  y = (sit_widget_get_height (widget) - height) / 2;

  g_print ("texture origin in widget coordinates: %f %f\n", x, y);

  if (!sit_widget_compute_point (widget, SIT_WIDGET (native), &GRAPHENE_POINT_INIT (x, y), &point))
    return;

  x = point.x;
  y = point.y;

  g_print ("in window (app) coordinates: %f %f\n", x, y);

  x += ox;
  y += oy;

  g_print ("in surface (app) coordinates: %f %f\n", x, y);

  x *= scale;
  y *= scale;

  g_print ("in surface (device) coordinates: %f %f\n", x, y);

  /* Now x, y are the surface (device) coordinates of the widget's origin */

  /* Round up to the next full device pixel */

  x = ceil (x);
  y = ceil (y);

  g_print ("rounded up: %f %f\n", x, y);

  /* And back to widget coordinates */

  x /= scale;
  y /= scale;

  x -= ox;
  y -= oy;

  if (!sit_widget_compute_point (widget, SIT_WIDGET (native), &GRAPHENE_POINT_INIT (0, 0), &point))
    return;

  x -= point.x;
  y -= point.y;

  g_print ("bounds: %f %f %f %f\n", x, y, width, height);

  sit_snapshot_append_texture (snapshot, demo->texture,
                               &GRAPHENE_RECT_INIT (x, y, width, height));
}

static void
notify_scale (GObject *object,
              GParamSpec *pspec,
              SitWidget *widget)
{
  g_print ("scale change!\n");

  sit_widget_queue_resize (widget);
}

static void
demo_image_realize (SitWidget *widget)
{
  SitNative *native;
  SitSurface *surface;

  SIT_WIDGET_CLASS (demo_image_parent_class)->realize (widget);

  g_print ("realize\n");

  native = sit_widget_get_native (widget);
  surface = sit_native_get_surface (native);
  g_signal_connect (surface, "notify::scale",
                    G_CALLBACK (notify_scale), widget);
}

static void
demo_image_unrealize (SitWidget *widget)
{
  SitNative *native;
  SitSurface *surface;

  native = sit_widget_get_native (widget);
  surface = sit_native_get_surface (native);
  g_signal_handlers_disconnect_by_func (surface, notify_scale, widget);

  SIT_WIDGET_CLASS (demo_image_parent_class)->unrealize (widget);
}

static void
demo_image_class_init (DemoImageClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);

  object_class->dispose = demo_image_dispose;

  widget_class->realize = demo_image_realize;
  widget_class->unrealize = demo_image_unrealize;

  widget_class->measure = demo_image_measure;
  widget_class->snapshot = demo_image_snapshot;

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BIN_LAYOUT);
}

static SitWidget *
demo_image_new (SitTexture *texture)
{
  DemoImage *demo;

  demo = g_object_new (DEMO_TYPE_IMAGE, NULL);

  demo->texture = g_object_ref (texture);

  g_print ("texture size %dx%d\n",
           sit_texture_get_width (texture),
           sit_texture_get_height (texture));

  return SIT_WIDGET (demo);
}

static SitTexture *
make_checkerboard_texture (int width, int height)
{
  guint32 *data, *row;
  GBytes *bytes;
  SitTexture *texture;

  data = (guint32 *) g_new (guint32, width * height);

  for (int y = 0; y < height; y++)
    {
      row = data + y * width;
      for (int x = 0; x < width; x++)
        {
          if ((x + y) % 2)
            row[x] = 0xffffffff;
          else
            row[x] = 0xff000000;
        }
    }

  bytes = g_bytes_new_take (data, height * width * 4);

  texture = sit_memory_texture_new (width, height, SIT_MEMORY_DEFAULT, bytes, width * 4);

  g_bytes_unref (bytes);

  return texture;
}

static gboolean
toggle_fullscreen (SitWidget *widget,
                   GVariant  *args,
                   gpointer   data)
{
  SitWindow *window = SIT_WINDOW (widget);

  if (sit_window_is_fullscreen (window))
    sit_window_unfullscreen (window);
  else
    sit_window_fullscreen (window);

  return TRUE;
}

int
main (int argc, char *argv[])
{
  SitWidget *window;
  SitTexture *texture;
  GError *error = NULL;
  SitEventController *controller;
  SitShortcutTrigger *trigger;
  SitShortcutAction *action;
  SitShortcut *shortcut;

  sit_init ();

  if (argc > 1)
    {
      texture = sit_texture_new_from_filename (argv[1], &error);
      if (!texture)
        g_error ("%s", error->message);
    }
  else
    {
      texture = make_checkerboard_texture (100, 100);
    }

  window = sit_window_new ();

  controller = sit_shortcut_controller_new ();
  trigger = sit_keyval_trigger_new (SIT_KEY_F11, SIT_NO_MODIFIER_MASK);
  action = sit_callback_action_new (toggle_fullscreen, NULL, NULL);
  shortcut = sit_shortcut_new (trigger, action);
  sit_shortcut_controller_add_shortcut (SIT_SHORTCUT_CONTROLLER (controller), shortcut);
  sit_widget_add_controller (window, controller);

  sit_window_set_child (SIT_WINDOW (window), demo_image_new (texture));

  g_object_unref (texture);

  sit_window_present (SIT_WINDOW (window));

  while (g_list_model_get_n_items (sit_window_get_toplevels ()) > 0)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
