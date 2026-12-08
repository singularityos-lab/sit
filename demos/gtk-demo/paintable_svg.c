/* Paintable/SVG
 *
 * This demo shows using SitSvg to display an SVG image in
 * a SitPicture that can be scaled by resizing the window.
 */

#include <sit/sit.h>

static void
image_clicked (SitGestureClick *click,
               int n_press,
               double x,
               double y,
               SitImage *image)
{
  SitSvg *paintable = SIT_SVG (sit_image_get_paintable (image));
  guint state = sit_svg_get_state (paintable);

  if (state < 63)
    sit_svg_set_state (paintable, state + 1);
  else
    sit_svg_set_state (paintable, 0);
}

static void
open_response_cb (GObject      *source,
                  GAsyncResult *result,
                  void         *data)
{
  SitFileDialog *dialog = SIT_FILE_DIALOG (source);
  SitWidget *window = data;
  GFile *file;

  file = sit_file_dialog_open_finish (dialog, result, NULL);
  if (file)
    {
      GBytes *bytes;
      GdkPaintable *paintable;
      SitWidget *image;
      SitEventController *controller;

      bytes = g_file_load_bytes (file, NULL, NULL, NULL);
      paintable = GDK_PAINTABLE (sit_svg_new_from_bytes (bytes));
      g_bytes_unref (bytes);

      image = sit_picture_new ();
      sit_window_set_child (SIT_WINDOW (window), image);

      controller = SIT_EVENT_CONTROLLER (sit_gesture_click_new ());
      g_signal_connect (controller, "pressed",
                        G_CALLBACK (image_clicked), image);
      sit_widget_add_controller (image, controller);

      sit_picture_set_paintable (SIT_PICTURE (image), paintable);

      g_object_unref (paintable);
      g_object_unref (file);
    }
}

static void
show_file_open (SitWidget *button,
                SitWidget *window)
{
  SitFileFilter *filter;
  SitFileDialog *dialog;
  GListStore *filters;

  dialog = sit_file_dialog_new ();
  sit_file_dialog_set_title (dialog, "Open svg image");

  filter = sit_file_filter_new ();
  sit_file_filter_add_mime_type (filter, "image/svg+xml");
  sit_file_filter_add_mime_type (filter, "image/x-gtk-path-animation");
  sit_file_filter_add_pattern (filter, "*.gpa");
  filters = g_list_store_new (SIT_TYPE_FILE_FILTER);
  g_list_store_append (filters, filter);
  g_object_unref (filter);
  sit_file_dialog_set_filters (dialog, G_LIST_MODEL (filters));
  g_object_unref (filters);

  sit_file_dialog_open (dialog,
                        SIT_WINDOW (sit_widget_get_root (button)),
                        NULL,
                        open_response_cb, window);
}

static SitWidget *window;

SitWidget *
do_paintable_svg (SitWidget *do_widget)
{
  SitWidget *header;
  SitWidget *image;
  SitWidget *button;
  GdkPaintable *paintable;

  if (!window)
    {
      window = sit_window_new ();
      header = sit_header_bar_new ();
      sit_window_set_titlebar (SIT_WINDOW (window), header);
      sit_window_set_default_size (SIT_WINDOW (window), 330, 330);
      sit_window_set_title (SIT_WINDOW (window), "Paintable — SVG");
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      button = sit_button_new_with_mnemonic ("_Open");
      sit_header_bar_pack_start (SIT_HEADER_BAR (header), button);

      image = sit_picture_new ();
      sit_widget_set_size_request (image, 16, 16);

      g_signal_connect (button, "clicked", G_CALLBACK (show_file_open), window);

      sit_window_set_child (SIT_WINDOW (window), image);

      paintable = GDK_PAINTABLE (sit_svg_new_from_resource ("/paintable_svg/org.sinty.sit.NodeEditor.Devel.svg"));
      sit_picture_set_paintable (SIT_PICTURE (image), paintable);
      g_object_unref (paintable);
    }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
