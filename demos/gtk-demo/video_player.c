/* Video Player
 * #Keywords: SitVideo, SitMediaStream, SitMediaFile, GdkPaintable
 * #Keywords: SitMediaControls
 *
 * This is a simple video player using just GTK widgets.
 */

#include <sit/sit.h>

static SitWidget *window = NULL;

static void
open_dialog_response_cb (GObject *source,
                         GAsyncResult *result,
                         void *user_data)
{
  SitFileDialog *dialog = SIT_FILE_DIALOG (source);
  SitWidget *video = user_data;
  GFile *file;

  file = sit_file_dialog_open_finish (dialog, result, NULL);
  if (file)
    {
      sit_video_set_file (SIT_VIDEO (video), file);
      g_object_unref (file);
    }
}

static void
open_clicked_cb (SitWidget *button,
                 SitWidget *video)
{
  SitFileDialog *dialog;
  SitFileFilter *filter;
  GListStore *filters;

  dialog = sit_file_dialog_new ();
  sit_file_dialog_set_title (dialog, "Select a video");

  filters = g_list_store_new (SIT_TYPE_FILE_FILTER);

  filter = sit_file_filter_new ();
  sit_file_filter_add_pattern (filter, "*");
  sit_file_filter_set_name (filter, "All Files");
  g_list_store_append (filters, filter);
  g_object_unref (filter);

  filter = sit_file_filter_new ();
  sit_file_filter_add_mime_type (filter, "image/*");
  sit_file_filter_set_name (filter, "Images");
  g_list_store_append (filters, filter);
  g_object_unref (filter);

  filter = sit_file_filter_new ();
  sit_file_filter_add_mime_type (filter, "video/*");
  sit_file_filter_set_name (filter, "Video");
  g_list_store_append (filters, filter);

  sit_file_dialog_set_default_filter (dialog, filter);
  g_object_unref (filter);

  sit_file_dialog_set_filters (dialog, G_LIST_MODEL (filters));
  g_object_unref (filters);

  sit_file_dialog_open (dialog,
                        SIT_WINDOW (sit_widget_get_root (button)),
                        NULL,
                        open_dialog_response_cb, video);
}

static void
logo_clicked_cb (SitWidget *button,
                 gpointer   video)
{
  GFile *file;

  file = g_file_new_for_uri ("resource:///images/gtk-logo.webm");
  sit_video_set_file (SIT_VIDEO (video), file);
  g_object_unref (file);
}

static void
bbb_clicked_cb (SitWidget *button,
                gpointer   video)
{
  GFile *file;

  file = g_file_new_for_uri ("https://download.blender.org/peach/trailer/trailer_400p.ogg");
  sit_video_set_file (SIT_VIDEO (video), file);
  g_object_unref (file);
}

static void
fullscreen_clicked_cb (SitWidget *button,
                       gpointer   unused)
{
  SitWidget *widget_window = SIT_WIDGET (sit_widget_get_root (button));

  sit_window_fullscreen (SIT_WINDOW (widget_window));
}

static gboolean
toggle_fullscreen (SitWidget *widget,
                   GVariant  *args,
                   gpointer   data)
{
  GdkSurface *surface;
  GdkToplevelState state;

  surface = sit_native_get_surface (SIT_NATIVE (widget));
  state = gdk_toplevel_get_state (GDK_TOPLEVEL (surface));

  if (state & GDK_TOPLEVEL_STATE_FULLSCREEN)
    sit_window_unfullscreen (SIT_WINDOW (widget));
  else
    sit_window_fullscreen (SIT_WINDOW (widget));

  return TRUE;
}

SitWidget *
do_video_player (SitWidget *do_widget)
{
  SitWidget *title;
  SitWidget *video;
  SitWidget *button;
  SitWidget *image;
  SitWidget *fullscreen_button;
  SitEventController *controller;

  if (!window)
    {
      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      sit_window_set_title (SIT_WINDOW (window), "Video Player");
      sit_window_set_default_size (SIT_WINDOW (window), 600, 400);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      video = sit_video_new ();
      sit_video_set_autoplay (SIT_VIDEO (video), TRUE);
      sit_video_set_graphics_offload (SIT_VIDEO (video), SIT_GRAPHICS_OFFLOAD_ENABLED);
      sit_window_set_child (SIT_WINDOW (window), video);

      title = sit_header_bar_new ();
      sit_window_set_titlebar (SIT_WINDOW (window), title);

      button = sit_button_new_with_mnemonic ("_Open");
      g_signal_connect (button, "clicked", G_CALLBACK (open_clicked_cb), video);
      sit_header_bar_pack_start (SIT_HEADER_BAR (title), button);

      button = sit_button_new ();
      image = sit_image_new_from_resource ("/cursors/images/sit_logo_cursor.png");
      sit_accessible_update_relation (SIT_ACCESSIBLE (image),
                                      SIT_ACCESSIBLE_RELATION_LABELLED_BY, button, NULL,
                                      -1);
      sit_image_set_pixel_size (SIT_IMAGE (image), 24);
      sit_button_set_child (SIT_BUTTON (button), image);
      g_signal_connect (button, "clicked", G_CALLBACK (logo_clicked_cb), video);
      sit_accessible_update_property (SIT_ACCESSIBLE (button),
                                      SIT_ACCESSIBLE_PROPERTY_LABEL, "GTK Logo",
                                      -1);
      sit_header_bar_pack_start (SIT_HEADER_BAR (title), button);

      button = sit_button_new ();
      image = sit_image_new_from_resource ("/video-player/bbb.png");
      sit_accessible_update_relation (SIT_ACCESSIBLE (image),
                                      SIT_ACCESSIBLE_RELATION_LABELLED_BY, button, NULL,
                                      -1);
      sit_image_set_pixel_size (SIT_IMAGE (image), 24);
      sit_button_set_child (SIT_BUTTON (button), image);
      g_signal_connect (button, "clicked", G_CALLBACK (bbb_clicked_cb), video);
      sit_accessible_update_property (SIT_ACCESSIBLE (button),
                                      SIT_ACCESSIBLE_PROPERTY_LABEL, "Big Buck Bunny",
                                      -1);
      sit_header_bar_pack_start (SIT_HEADER_BAR (title), button);

      fullscreen_button = sit_button_new_from_icon_name ("view-fullscreen-symbolic");
      g_signal_connect (fullscreen_button, "clicked", G_CALLBACK (fullscreen_clicked_cb), NULL);
      sit_accessible_update_property (SIT_ACCESSIBLE (fullscreen_button),
                                      SIT_ACCESSIBLE_PROPERTY_LABEL, "Fullscreen",
                                      -1);

      sit_header_bar_pack_end (SIT_HEADER_BAR (title), fullscreen_button);

      controller = sit_shortcut_controller_new ();
      sit_shortcut_controller_set_scope (SIT_SHORTCUT_CONTROLLER (controller),
                                         SIT_SHORTCUT_SCOPE_GLOBAL);
      sit_widget_add_controller (window, controller);
      sit_shortcut_controller_add_shortcut (SIT_SHORTCUT_CONTROLLER (controller),
           sit_shortcut_new (sit_keyval_trigger_new (GDK_KEY_F11, 0),
                             sit_callback_action_new (toggle_fullscreen, NULL, NULL)));
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
