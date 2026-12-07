/* Aspect Frame
 *
 * SitAspectFrame makes sure its child gets a specific aspect ratio.
 */

#include <sit/sit.h>

static void
setup_ui (SitWidget *window)
{
  SitWidget *box, *vbox;
  SitWidget *aspect_frame;
  SitWidget *label;
  SitWidget *scale;

  scale = sit_scale_new_with_range (SIT_ORIENTATION_HORIZONTAL, 0.2, 5.0, 0.1);
  sit_scale_set_draw_value (SIT_SCALE (scale), TRUE);
  sit_scale_set_digits (SIT_SCALE (scale), 2);
  sit_range_set_value (SIT_RANGE (scale), 1.5);

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_widget_set_vexpand (box, TRUE);

  label = sit_label_new ("This wrapping label is always given a specific aspect ratio by the aspect frame. The specific aspect ratio can be controlled by dragging the slider. The picture is always given its natural aspect ratio. Try resizing the window to see how the two aspect frames react to different available sizes, and how the box distributes space between them.");
  sit_label_set_wrap (SIT_LABEL (label), TRUE);
  sit_label_set_max_width_chars (SIT_LABEL (label), 50);
  aspect_frame = sit_aspect_frame_new (0.5, 0.5, 1.5, FALSE);
  g_object_bind_property (sit_range_get_adjustment (SIT_RANGE (scale)), "value",
                          aspect_frame, "ratio",
                          0);
  sit_aspect_frame_set_child (SIT_ASPECT_FRAME (aspect_frame), label);
  sit_widget_set_hexpand (aspect_frame, TRUE);
  sit_box_append (SIT_BOX (box), aspect_frame);

  aspect_frame = sit_aspect_frame_new (0.5, 0.5, 0, TRUE);
  sit_aspect_frame_set_child (SIT_ASPECT_FRAME (aspect_frame),
                              sit_picture_new_for_resource ("/aspect_frame/ducky.png"));
  sit_box_append (SIT_BOX (box), aspect_frame);

  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 12);
  sit_box_append (SIT_BOX (vbox), scale);
  sit_box_append (SIT_BOX (vbox), box);

  sit_window_set_child (SIT_WINDOW (window), vbox);
}

SitWidget*
do_aspect_frame (SitWidget *do_widget)
{
  static SitWidget *window = NULL;

  if (!window)
    {
      SitCssProvider *provider;

      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));

      sit_window_set_title (SIT_WINDOW (window), "Aspect Frame");
      sit_widget_add_css_class (window, "aspect-frame-demo");
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *) &window);

      provider = sit_css_provider_new ();
      sit_css_provider_load_from_resource (provider, "/aspect_frame/aspect_frame.css");
      sit_style_context_add_provider_for_display (sit_widget_get_display (do_widget),
                                                  SIT_STYLE_PROVIDER (provider),
                                                  800);
      g_object_unref (provider);

      setup_ui (window);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
