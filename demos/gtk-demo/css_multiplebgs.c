/* Theming/Multiple Backgrounds
 *
 * GTK themes are written using CSS. Every widget is build of multiple items
 * that you can style very similarly to a regular website.
 */

#include <sit/sit.h>

static void
show_parsing_error (SitCssProvider *provider,
                    SitCssSection  *section,
                    const GError   *error,
                    SitTextBuffer  *buffer)
{
  const SitCssLocation *start_location, *end_location;
  SitTextIter start, end;
  const char *tag_name;

  start_location = sit_css_section_get_start_location (section);
  sit_text_buffer_get_iter_at_line_index (buffer,
                                          &start,
                                          start_location->lines,
                                          start_location->line_bytes);
  end_location = sit_css_section_get_end_location (section);
  sit_text_buffer_get_iter_at_line_index (buffer,
                                          &end,
                                          end_location->lines,
                                          end_location->line_bytes);


  if (error->domain == SIT_CSS_PARSER_WARNING)
    tag_name = "warning";
  else
    tag_name = "error";

  sit_text_buffer_apply_tag_by_name (buffer, tag_name, &start, &end);
}

static void
css_text_changed (SitTextBuffer  *buffer,
                  SitCssProvider *provider)
{
  SitTextIter start, end;
  char *text;

  sit_text_buffer_get_start_iter (buffer, &start);
  sit_text_buffer_get_end_iter (buffer, &end);
  sit_text_buffer_remove_all_tags (buffer, &start, &end);

  text = sit_text_buffer_get_text (buffer, &start, &end, FALSE);
  sit_css_provider_load_from_string (provider, text);
  g_free (text);
}

static void
clear_provider (gpointer data)
{
  SitStyleProvider *provider = data;

  sit_style_context_remove_provider_for_display (gdk_display_get_default (), provider);
}

static void
apply_css (SitWidget *widget, SitStyleProvider *provider)
{
  sit_style_context_add_provider_for_display (gdk_display_get_default (), provider, G_MAXUINT);
  g_object_set_data_full (G_OBJECT (widget), "provider", provider, clear_provider);
}

SitWidget *
do_css_multiplebgs (SitWidget *do_widget)
{
  static SitWidget *window = NULL;

  if (!window)
    {
      SitWidget *paned, *overlay, *child, *sw;
      SitStyleProvider *provider;
      SitTextBuffer *text;
      GBytes *bytes;

      window = sit_window_new ();
      sit_window_set_title (SIT_WINDOW (window), "Multiple Backgrounds");
      sit_window_set_transient_for (SIT_WINDOW (window), SIT_WINDOW (do_widget));
      sit_window_set_default_size (SIT_WINDOW (window), 400, 300);
      sit_widget_add_css_class (window, "demo");
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      overlay = sit_overlay_new ();
      sit_window_set_child (SIT_WINDOW (window), overlay);

      child = sit_drawing_area_new ();
      /* Don't set a draw_func, since we are only interested in CSS drawing,
       * which happens automatically.
       */
      sit_widget_set_name (child, "canvas");
      sit_overlay_set_child (SIT_OVERLAY (overlay), child);

      child = sit_button_new ();
      sit_overlay_add_overlay (SIT_OVERLAY (overlay), child);
      sit_widget_set_name (child, "bricks-button");
      sit_widget_set_halign (child, SIT_ALIGN_CENTER);
      sit_widget_set_valign (child, SIT_ALIGN_CENTER);
      sit_widget_set_size_request (child, 250, 84);

      paned = sit_paned_new (SIT_ORIENTATION_VERTICAL);
      sit_overlay_add_overlay (SIT_OVERLAY (overlay), paned);

      /* Need a filler so we get a handle */
      child = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_paned_set_start_child (SIT_PANED (paned), child);

      text = sit_text_buffer_new (NULL);
      sit_text_buffer_create_tag (text,
                                  "warning",
                                  "underline", PANGO_UNDERLINE_SINGLE,
                                  NULL);
      sit_text_buffer_create_tag (text,
                                  "error",
                                  "underline", PANGO_UNDERLINE_ERROR,
                                  NULL);

      provider = SIT_STYLE_PROVIDER (sit_css_provider_new ());

      sw = sit_scrolled_window_new ();
      sit_paned_set_end_child (SIT_PANED (paned), sw);
      child = sit_text_view_new_with_buffer (text);
      sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), child);
      g_signal_connect (text,
                        "changed",
                        G_CALLBACK (css_text_changed),
                        provider);

      bytes = g_resources_lookup_data ("/css_multiplebgs/css_multiplebgs.css", 0, NULL);
      sit_text_buffer_set_text (text, g_bytes_get_data (bytes, NULL), g_bytes_get_size (bytes));
      g_bytes_unref (bytes);

      g_signal_connect (provider,
                        "parsing-error",
                        G_CALLBACK (show_parsing_error),
                        sit_text_view_get_buffer (SIT_TEXT_VIEW (child)));

      apply_css (window, provider);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
