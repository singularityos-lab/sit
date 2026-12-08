/* Theming/CSS Accordion
 *
 * A simple accordion demo written using CSS transitions and multiple backgrounds
 *
 */

#include <sit/sit.h>

static void
destroy_provider (SitWidget        *window,
                  SitStyleProvider *provider)
{
  sit_style_context_remove_provider_for_display (sit_widget_get_display (window), provider);
}

SitWidget *
do_css_accordion (SitWidget *do_widget)
{
  static SitWidget *window = NULL;

  if (!window)
    {
      SitWidget *container, *styled_box, *child;
      SitCssProvider *provider;

      window = sit_window_new ();
      sit_window_set_title (SIT_WINDOW (window), "CSS Accordion");
      sit_window_set_transient_for (SIT_WINDOW (window), SIT_WINDOW (do_widget));
      sit_window_set_default_size (SIT_WINDOW (window), 600, 300);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      styled_box = sit_frame_new (NULL);
      sit_window_set_child (SIT_WINDOW (window), styled_box);
      sit_widget_add_css_class (styled_box, "accordion");
      container = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
      sit_widget_set_halign (container, SIT_ALIGN_CENTER);
      sit_widget_set_valign (container, SIT_ALIGN_CENTER);
      sit_frame_set_child (SIT_FRAME (styled_box), container);

      child = sit_button_new_with_label ("This");
      sit_box_append (SIT_BOX (container), child);

      child = sit_button_new_with_label ("Is");
      sit_box_append (SIT_BOX (container), child);

      child = sit_button_new_with_label ("A");
      sit_box_append (SIT_BOX (container), child);

      child = sit_button_new_with_label ("CSS");
      sit_box_append (SIT_BOX (container), child);

      child = sit_button_new_with_label ("Accordion");
      sit_box_append (SIT_BOX (container), child);

      child = sit_button_new_with_label (":-)");
      sit_box_append (SIT_BOX (container), child);

      provider = sit_css_provider_new ();
      sit_css_provider_load_from_resource (provider, "/css_accordion/css_accordion.css");

      sit_style_context_add_provider_for_display (sit_widget_get_display (window),
                                                  SIT_STYLE_PROVIDER (provider),
                                                  SIT_STYLE_PROVIDER_PRIORITY_APPLICATION);

      g_signal_connect (window, "destroy",
                        G_CALLBACK (destroy_provider), provider);
      g_object_unref (provider);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
