/* OpenGL/Shadertoy
 * #Keywords: SitGLArea
 *
 * Generate pixels using a custom fragment shader.
 *
 * The names of the uniforms are compatible with the shaders on shadertoy.com, so
 * many of the shaders there work here too.
 */
#include <math.h>
#include <sit/sit.h>
#include <epoxy/gl.h>
#include "gtkshadertoy.h"

static SitWidget *demo_window = NULL;
static SitWidget *shadertoy = NULL;
static SitTextBuffer *textbuffer = NULL;

static void
run (void)
{
  SitTextIter start, end;
  char *text;

  sit_text_buffer_get_bounds (textbuffer, &start, &end);
  text = sit_text_buffer_get_text (textbuffer, &start, &end, FALSE);

  sit_shadertoy_set_image_shader (SIT_SHADERTOY (shadertoy), text);
  g_free (text);
}

static void
run_clicked_cb (SitWidget *button,
                gpointer   user_data)
{
  run ();
}

static void
load_clicked_cb (SitWidget *button,
                 gpointer   user_data)
{
  const char *path = user_data;
  GBytes *initial_shader;

  initial_shader = g_resources_lookup_data (path, 0, NULL);
  sit_text_buffer_set_text (textbuffer, g_bytes_get_data (initial_shader, NULL), -1);
  g_bytes_unref (initial_shader);

  run ();
}

static void
clear_clicked_cb (SitWidget *button,
                  gpointer   user_data)
{
  sit_text_buffer_set_text (textbuffer, "", 0);
}

static void
close_window (SitWidget *widget)
{
  /* Reset the state */
  demo_window = NULL;
  shadertoy = NULL;
  textbuffer = NULL;
}

static SitWidget *
new_shadertoy (const char *path)
{
  GBytes *shader;
  SitWidget *toy;

  toy = sit_shadertoy_new ();
  shader = g_resources_lookup_data (path, 0, NULL);
  sit_shadertoy_set_image_shader (SIT_SHADERTOY (toy),
                                  g_bytes_get_data (shader, NULL));
  g_bytes_unref (shader);

  return toy;
}

static SitWidget *
new_button (const char *path)
{
  SitWidget *button, *toy;

  button = sit_button_new ();
  g_signal_connect (button, "clicked", G_CALLBACK (load_clicked_cb), (char *)path);

  toy = new_shadertoy (path);
  sit_widget_set_size_request (toy, 64, 36);
  sit_button_set_child (SIT_BUTTON (button),  toy);

  return button;
}

static SitWidget *
create_shadertoy_window (SitWidget *do_widget)
{
  SitWidget *window, *box, *hbox, *button, *textview, *sw, *aspect, *centerbox;

  window = sit_window_new ();
  sit_window_set_display (SIT_WINDOW (window),  sit_widget_get_display (do_widget));
  sit_window_set_title (SIT_WINDOW (window), "Shadertoy");
  sit_window_set_default_size (SIT_WINDOW (window), 690, 740);
  g_signal_connect (window, "destroy", G_CALLBACK (close_window), NULL);

  box = sit_box_new (SIT_ORIENTATION_VERTICAL, FALSE);
  sit_widget_set_margin_start (box, 12);
  sit_widget_set_margin_end (box, 12);
  sit_widget_set_margin_top (box, 12);
  sit_widget_set_margin_bottom (box, 12);
  sit_box_set_spacing (SIT_BOX (box), 6);
  sit_window_set_child (SIT_WINDOW (window), box);

  aspect = sit_aspect_frame_new (0.5, 0.5, 1.77777, FALSE);
  sit_widget_set_hexpand (aspect, TRUE);
  sit_widget_set_vexpand (aspect, TRUE);
  sit_box_append (SIT_BOX (box), aspect);

  shadertoy = new_shadertoy ("/shadertoy/alienplanet.glsl");
  sit_aspect_frame_set_child (SIT_ASPECT_FRAME (aspect), sit_graphics_offload_new (shadertoy));

  sw = sit_scrolled_window_new ();
  sit_scrolled_window_set_min_content_height (SIT_SCROLLED_WINDOW (sw), 250);
  sit_scrolled_window_set_has_frame (SIT_SCROLLED_WINDOW (sw), TRUE);
  sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (sw),
                                  SIT_POLICY_AUTOMATIC,
                                  SIT_POLICY_AUTOMATIC);
  sit_widget_set_hexpand (sw, TRUE);
  sit_box_append (SIT_BOX (box), sw);

  textview = sit_text_view_new ();
  sit_text_view_set_monospace (SIT_TEXT_VIEW (textview), TRUE);
  g_object_set (textview,
                "left-margin", 20,
                "right-margin", 20,
                "top-margin", 20,
                "bottom-margin", 20,
                NULL);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), textview);

  textbuffer = sit_text_view_get_buffer (SIT_TEXT_VIEW (textview));
  sit_text_buffer_set_text (textbuffer,
                            sit_shadertoy_get_image_shader (SIT_SHADERTOY (shadertoy)),
                            -1);

  centerbox = sit_center_box_new ();
  sit_box_append (SIT_BOX (box), centerbox);

  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, FALSE);
  sit_box_set_spacing (SIT_BOX (hbox), 6);
  sit_center_box_set_start_widget (SIT_CENTER_BOX (centerbox), hbox);

  button = sit_button_new_from_icon_name ("view-refresh-symbolic");
  sit_widget_set_tooltip_text (button, "Restart the demo");
  sit_widget_set_valign (button, SIT_ALIGN_CENTER);
  g_signal_connect (button, "clicked", G_CALLBACK (run_clicked_cb), NULL);
  sit_box_append (SIT_BOX (hbox), button);

  button = sit_button_new_from_icon_name ("edit-clear-all-symbolic");
  sit_widget_set_tooltip_text (button, "Clear the text view");
  sit_widget_set_valign (button, SIT_ALIGN_CENTER);
  g_signal_connect (button, "clicked", G_CALLBACK (clear_clicked_cb), NULL);
  sit_box_append (SIT_BOX (hbox), button);

  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, FALSE);
  sit_box_set_spacing (SIT_BOX (hbox), 6);
  sit_center_box_set_end_widget (SIT_CENTER_BOX (centerbox), hbox);

  button = new_button ("/shadertoy/alienplanet.glsl");
  sit_box_append (SIT_BOX (hbox), button);

  button = new_button ("/shadertoy/mandelbrot.glsl");
  sit_box_append (SIT_BOX (hbox), button);

  button = new_button ("/shadertoy/neon.glsl");
  sit_box_append (SIT_BOX (hbox), button);

  button = new_button ("/shadertoy/cogs.glsl");
  sit_box_append (SIT_BOX (hbox), button);

  button = new_button ("/shadertoy/glowingstars.glsl");
  sit_box_append (SIT_BOX (hbox), button);

  return window;
}

SitWidget *
do_shadertoy (SitWidget *do_widget)
{
  if (!demo_window)
    demo_window = create_shadertoy_window (do_widget);

  if (!sit_widget_get_visible (demo_window))
    sit_widget_set_visible (demo_window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (demo_window));

  return demo_window;
}
