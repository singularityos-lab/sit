/* Overlay/Decorative Overlay
 * #Keywords: SitOverlay
 *
 * Another example of an overlay with some decorative
 * and some interactive controls.
 */

#include <sit/sit.h>

static SitTextTag *tag;

static void
margin_changed (SitAdjustment *adjustment,
                SitTextView   *text)
{
  int value;

  value = (int)sit_adjustment_get_value (adjustment);
  sit_text_view_set_left_margin (SIT_TEXT_VIEW (text), value);
  g_object_set (tag, "pixels-above-lines", value, NULL);
}

SitWidget *
do_overlay_decorative (SitWidget *do_widget)
{
  static SitWidget *window = NULL;

  if (!window)
    {
      SitWidget *overlay;
      SitWidget *sw;
      SitWidget *text;
      SitWidget *image;
      SitWidget *scale;
      SitTextBuffer *buffer;
      SitTextIter start, end;
      SitAdjustment *adjustment;

      window = sit_window_new ();
      sit_window_set_default_size (SIT_WINDOW (window), 500, 510);
      sit_window_set_title (SIT_WINDOW (window), "Decorative Overlay");

      overlay = sit_overlay_new ();
      sw = sit_scrolled_window_new ();
      sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (sw),
                                      SIT_POLICY_AUTOMATIC,
                                      SIT_POLICY_AUTOMATIC);
      text = sit_text_view_new ();
      buffer = sit_text_view_get_buffer (SIT_TEXT_VIEW (text));

      sit_text_buffer_set_text (buffer, "Dear diary...", -1);

      tag = sit_text_buffer_create_tag (buffer, "top-margin",
                                        "pixels-above-lines", 0,
                                        NULL);
      sit_text_buffer_get_start_iter (buffer, &start);
      end = start;
      sit_text_iter_forward_word_end (&end);
      sit_text_buffer_apply_tag (buffer, tag, &start, &end);

      sit_window_set_child (SIT_WINDOW (window), overlay);
      sit_overlay_set_child (SIT_OVERLAY (overlay), sw);
      sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), text);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      image = sit_picture_new_for_resource ("/overlay2/decor1.png");
      sit_overlay_add_overlay (SIT_OVERLAY (overlay), image);
      sit_widget_set_can_target (image, FALSE);
      sit_widget_set_halign (image, SIT_ALIGN_START);
      sit_widget_set_valign (image, SIT_ALIGN_START);

      image = sit_picture_new_for_resource ("/overlay2/decor2.png");
      sit_overlay_add_overlay (SIT_OVERLAY (overlay), image);
      sit_widget_set_can_target (image, FALSE);
      sit_widget_set_halign (image, SIT_ALIGN_END);
      sit_widget_set_valign (image, SIT_ALIGN_END);

      adjustment = sit_adjustment_new (0, 0, 100, 1, 1, 0);
      g_signal_connect (adjustment, "value-changed",
                        G_CALLBACK (margin_changed), text);

      scale = sit_scale_new (SIT_ORIENTATION_HORIZONTAL, adjustment);
      sit_scale_set_draw_value (SIT_SCALE (scale), FALSE);
      sit_widget_set_size_request (scale, 120, -1);
      sit_widget_set_margin_start (scale, 20);
      sit_widget_set_margin_end (scale, 20);
      sit_widget_set_margin_bottom (scale, 20);
      sit_overlay_add_overlay (SIT_OVERLAY (overlay), scale);
      sit_widget_set_halign (scale, SIT_ALIGN_START);
      sit_widget_set_valign (scale, SIT_ALIGN_END);
      sit_widget_set_tooltip_text (scale, "Margin");

      sit_adjustment_set_value (adjustment, 100);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
