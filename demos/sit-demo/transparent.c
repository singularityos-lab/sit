/* Overlay/Transparency
 * #Keywords: SitOverlay, SitSnapshot, blur, backdrop-filter
 *
 * Blur the background behind an overlay.
 */

#include <sit/sit.h>

SitWidget *
do_transparent (SitWidget *do_widget)
{
  static SitWidget *window = NULL;
  static SitCssProvider *css_provider = NULL;

  if (!css_provider)
    {
      css_provider = sit_css_provider_new ();
      sit_css_provider_load_from_resource (css_provider, "/transparent/transparent.css");

      sit_style_context_add_provider_for_display (sit_display_get_default (),
                                                  SIT_STYLE_PROVIDER (css_provider),
                                                  SIT_STYLE_PROVIDER_PRIORITY_APPLICATION);
    }

  if (!window)
    {
      SitWidget *overlay;
      SitWidget *button;
      SitWidget *box;
      SitWidget *picture;

      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      sit_window_set_default_size (SIT_WINDOW (window), 450, 450);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      sit_window_set_title (SIT_WINDOW (window), "Transparency");

      overlay = sit_overlay_new ();
      sit_window_set_child (SIT_WINDOW (window), overlay);

      box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
      sit_widget_set_hexpand (box, TRUE);
      sit_box_set_homogeneous (SIT_BOX (box), TRUE);
      sit_widget_add_css_class (box, "floating-controls");

      sit_widget_set_halign (box, SIT_ALIGN_FILL);
      sit_widget_set_valign (box, SIT_ALIGN_END);

      sit_overlay_add_overlay (SIT_OVERLAY (overlay), box);

      button = sit_button_new_with_label ("Don't click this button!");
      sit_widget_add_css_class (button, "blur-overlay");

      sit_box_append (SIT_BOX (box), button);

      button = sit_button_new_with_label ("Maybe this one?");
      sit_widget_add_css_class (button, "blur-overlay");

      sit_box_append (SIT_BOX (box), button);

      picture = sit_picture_new_for_resource ("/transparent/portland-rose.jpg");
      sit_picture_set_content_fit (SIT_PICTURE (picture), SIT_CONTENT_FIT_COVER);
      sit_overlay_set_child (SIT_OVERLAY (overlay), picture);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
