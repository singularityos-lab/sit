/* Images
 * #Keywords: GdkPaintable, SitWidgetPaintable
 *
 * SitImage and SitPicture are used to display an image; the image can be
 * in a number of formats.
 *
 * SitImage is the widget used to display icons or images that should be
 * sized and styled like an icon, while SitPicture is used for images
 * that should be displayed as-is.
 *
 * This demo code shows some of the more obscure cases, in the simple
 * case a call to sit_picture_new_for_file() or
 * sit_image_new_from_icon_name() is all you need.
 */

#include <sit/sit.h>
#include <glib/gstdio.h>
#include <stdio.h>
#include <errno.h>
#include "pixbufpaintable.h"

static SitWidget *window = NULL;

static void
toggle_sensitivity_callback (SitWidget *togglebutton,
                             gpointer   user_data)
{
  SitWidget *child;

  for (child = sit_widget_get_first_child (SIT_WIDGET (user_data));
       child != NULL;
       child = sit_widget_get_next_sibling (child))
    {
      /* don't disable our toggle */
      if (child != togglebutton)
        sit_widget_set_sensitive (child, !sit_toggle_button_get_active (SIT_TOGGLE_BUTTON (togglebutton)));
    }
}


SitWidget *
do_images (SitWidget *do_widget)
{
  SitWidget *video;
  SitWidget *frame;
  SitWidget *vbox;
  SitWidget *hbox;
  SitWidget *base_vbox;
  SitWidget *image;
  SitWidget *picture;
  SitWidget *label;
  SitWidget *button;
  GdkPaintable *paintable;
  SitWidget *state;
  GIcon *gicon;

  if (!window)
    {
      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      sit_window_set_title (SIT_WINDOW (window), "Images");
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer*)&window);

      base_vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 8);
      sit_widget_set_margin_start (base_vbox, 16);
      sit_widget_set_margin_end (base_vbox, 16);
      sit_widget_set_margin_top (base_vbox, 16);
      sit_widget_set_margin_bottom (base_vbox, 16);
      sit_window_set_child (SIT_WINDOW (window), base_vbox);

      hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 16);
      sit_box_append (SIT_BOX (base_vbox), hbox);

      vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 8);
      sit_box_append (SIT_BOX (hbox), vbox);

      label = sit_label_new ("Image from a resource");
      sit_widget_add_css_class (label, "heading");
      sit_box_append (SIT_BOX (vbox), label);

      frame = sit_frame_new (NULL);
      sit_widget_set_halign (frame, SIT_ALIGN_CENTER);
      sit_widget_set_valign (frame, SIT_ALIGN_CENTER);
      sit_box_append (SIT_BOX (vbox), frame);

      image = sit_image_new_from_resource ("/images/org.gtk.Demo4.svg");
      sit_image_set_icon_size (SIT_IMAGE (image), SIT_ICON_SIZE_LARGE);

      sit_frame_set_child (SIT_FRAME (frame), image);


      /* Animation */

      label = sit_label_new ("Animation from a resource");
      sit_widget_add_css_class (label, "heading");
      sit_box_append (SIT_BOX (vbox), label);

      frame = sit_frame_new (NULL);
      sit_widget_set_halign (frame, SIT_ALIGN_CENTER);
      sit_widget_set_valign (frame, SIT_ALIGN_CENTER);
      sit_box_append (SIT_BOX (vbox), frame);

      paintable = pixbuf_paintable_new_from_resource ("/images/floppybuddy.gif");
      picture = sit_picture_new_for_paintable (paintable);
      g_object_unref (paintable);

      sit_frame_set_child (SIT_FRAME (frame), picture);

      /* Symbolic icon */

      label = sit_label_new ("Symbolic themed icon");
      sit_widget_add_css_class (label, "heading");
      sit_box_append (SIT_BOX (vbox), label);

      frame = sit_frame_new (NULL);
      sit_widget_set_halign (frame, SIT_ALIGN_CENTER);
      sit_widget_set_valign (frame, SIT_ALIGN_CENTER);
      sit_box_append (SIT_BOX (vbox), frame);

      gicon = g_themed_icon_new_with_default_fallbacks ("battery-level-10-charging-symbolic");
      image = sit_image_new_from_gicon (gicon);
      sit_image_set_icon_size (SIT_IMAGE (image), SIT_ICON_SIZE_LARGE);
      g_object_unref (gicon);

      sit_frame_set_child (SIT_FRAME (frame), image);


      /* Stateful */

      vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 8);
      sit_box_append (SIT_BOX (hbox), vbox);

      label = sit_label_new ("Stateful icon");
      sit_widget_add_css_class (label, "heading");
      sit_box_append (SIT_BOX (vbox), label);

      frame = sit_frame_new (NULL);
      sit_widget_set_halign (frame, SIT_ALIGN_CENTER);
      sit_widget_set_valign (frame, SIT_ALIGN_CENTER);
      sit_box_append (SIT_BOX (vbox), frame);

      paintable = GDK_PAINTABLE (sit_svg_new_from_resource ("/images/stateful.gpa"));
      sit_svg_play (SIT_SVG (paintable));
      sit_svg_set_state (SIT_SVG (paintable), 0);
      image = sit_image_new_from_paintable (paintable);
      sit_image_set_pixel_size (SIT_IMAGE (image), 128);

      sit_frame_set_child (SIT_FRAME (frame), image);

      state = sit_switch_new ();
      sit_widget_set_halign (state, SIT_ALIGN_START);
      g_object_bind_property (state, "active",
                              paintable, "state",
                              G_BINDING_DEFAULT);
      sit_box_append (SIT_BOX (vbox), state);
      g_object_unref (paintable);


      /* Animations */

      label = sit_label_new ("Path animation");
      sit_widget_add_css_class (label, "heading");
      sit_box_append (SIT_BOX (vbox), label);

      frame = sit_frame_new (NULL);
      sit_widget_set_halign (frame, SIT_ALIGN_CENTER);
      sit_widget_set_valign (frame, SIT_ALIGN_CENTER);
      sit_box_append (SIT_BOX (vbox), frame);

      paintable = GDK_PAINTABLE (sit_svg_new_from_resource ("/images/animated.gpa"));
      sit_svg_play (SIT_SVG (paintable));
      sit_svg_set_state (SIT_SVG (paintable), 0);
      image = sit_image_new_from_paintable (paintable);
      sit_image_set_pixel_size (SIT_IMAGE (image), 128);

      sit_frame_set_child (SIT_FRAME (frame), image);
      g_object_unref (paintable);

      /* Video */

      vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 8);
      sit_box_append (SIT_BOX (hbox), vbox);

      label = sit_label_new ("Displaying video");
      sit_widget_add_css_class (label, "heading");
      sit_box_append (SIT_BOX (vbox), label);

      frame = sit_frame_new (NULL);
      sit_widget_set_halign (frame, SIT_ALIGN_CENTER);
      sit_widget_set_valign (frame, SIT_ALIGN_CENTER);
      sit_box_append (SIT_BOX (vbox), frame);

      video = sit_video_new_for_resource ("/images/gtk-logo.webm");
      sit_media_stream_set_loop (sit_video_get_media_stream (SIT_VIDEO (video)), TRUE);
      sit_frame_set_child (SIT_FRAME (frame), video);

      /* Widget paintables */
      vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 8);
      sit_box_append (SIT_BOX (hbox), vbox);

      label = sit_label_new ("SitWidgetPaintable");
      sit_widget_add_css_class (label, "heading");
      sit_box_append (SIT_BOX (vbox), label);

      paintable = sit_widget_paintable_new (do_widget);
      picture = sit_picture_new_for_paintable (paintable);
      sit_widget_set_size_request (picture, 100, 100);
      sit_widget_set_valign (picture, SIT_ALIGN_START);
      sit_box_append (SIT_BOX (vbox), picture);

      /* Sensitivity control */
      button = sit_toggle_button_new_with_mnemonic ("_Insensitive");
      sit_widget_set_halign (button, SIT_ALIGN_END);
      sit_widget_set_valign (button, SIT_ALIGN_END);
      sit_widget_set_vexpand (button, TRUE);
      sit_box_append (SIT_BOX (base_vbox), button);

      g_signal_connect (button, "toggled",
                        G_CALLBACK (toggle_sensitivity_callback),
                        base_vbox);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
