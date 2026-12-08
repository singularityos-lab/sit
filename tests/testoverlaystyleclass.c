#include <sit/sit.h>

static gboolean
overlay_get_child_position (SitOverlay *overlay,
                            SitWidget *child,
                            GdkRectangle *allocation,
                            gpointer user_data)
{
  SitWidget *custom_child = user_data;
  SitRequisition req;

  if (child != custom_child)
    return FALSE;

  sit_widget_get_preferred_size (child, NULL, &req);

  allocation->x = 120;
  allocation->y = 0;
  allocation->width = req.width;
  allocation->height = req.height;

  return TRUE;
}

int
main (int argc, char *argv[])
{
  SitWidget *win, *overlay, *grid, *main_child, *child, *label, *sw;
  SitCssProvider *provider;
  char *str;

  sit_init ();

  provider = sit_css_provider_new ();
  sit_css_provider_load_from_string (provider,
    "label { border: 3px solid black; border-radius: 5px; padding: 2px; }"
    ".top { border-top-style: none; border-top-right-radius: 0px; border-top-left-radius: 0px; }"
    ".bottom { border-bottom-style: none; border-bottom-right-radius: 0px; border-bottom-left-radius: 0px; }"
    ".left { border-left-style: none; border-top-left-radius: 0px; border-bottom-left-radius: 0px; }"
    ".right { border-right-style: none; border-top-right-radius: 0px; border-bottom-right-radius: 0px; }");
  sit_style_context_add_provider_for_display (gdk_display_get_default (),
                                              SIT_STYLE_PROVIDER (provider),
                                              SIT_STYLE_PROVIDER_PRIORITY_APPLICATION);

  win = sit_window_new ();
  sit_window_set_default_size (SIT_WINDOW (win), 600, 600);

  grid = sit_grid_new ();
  label = sit_label_new ("Out of overlay");
  sit_widget_set_hexpand (label, TRUE);
  sit_widget_set_vexpand (label, TRUE);
  sit_grid_attach (SIT_GRID (grid), label, 0, 0, 1, 1);

  overlay = sit_overlay_new ();
  sw = sit_scrolled_window_new ();
  sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (sw),
                                  SIT_POLICY_ALWAYS,
                                  SIT_POLICY_ALWAYS);
  sit_overlay_set_child (SIT_OVERLAY (overlay), sw);

  main_child = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), main_child);
  sit_widget_set_hexpand (main_child, TRUE);
  sit_widget_set_vexpand (main_child, TRUE);
  label = sit_label_new ("Main child");
  sit_widget_set_halign (label, SIT_ALIGN_CENTER);
  sit_widget_set_valign (label, SIT_ALIGN_CENTER);
  sit_box_append (SIT_BOX (main_child), label);

  child = sit_label_new (NULL);
  str = g_strdup_printf ("%p", child);
  sit_label_set_text (SIT_LABEL (child), str);
  g_free (str);
  g_print ("Bottom/Right child: %p\n", child);
  sit_widget_set_halign (child, SIT_ALIGN_END);
  sit_widget_set_valign (child, SIT_ALIGN_END);
  sit_overlay_add_overlay (SIT_OVERLAY (overlay), child);

  child = sit_label_new (NULL);
  str = g_strdup_printf ("%p", child);
  sit_label_set_text (SIT_LABEL (child), str);
  g_free (str);
  g_print ("Left/Top child: %p\n", child);
  sit_widget_set_halign (child, SIT_ALIGN_START);
  sit_widget_set_valign (child, SIT_ALIGN_START);
  sit_overlay_add_overlay (SIT_OVERLAY (overlay), child);

  child = sit_label_new (NULL);
  str = g_strdup_printf ("%p", child);
  sit_label_set_text (SIT_LABEL (child), str);
  g_free (str);
  g_print ("Right/Center child: %p\n", child);
  sit_widget_set_halign (child, SIT_ALIGN_END);
  sit_widget_set_valign (child, SIT_ALIGN_CENTER);
  sit_overlay_add_overlay (SIT_OVERLAY (overlay), child);

  child = sit_label_new (NULL);
  str = g_strdup_printf ("%p", child);
  sit_label_set_text (SIT_LABEL (child), str);
  g_free (str);
  sit_widget_set_margin_start (child, 55);
  sit_widget_set_margin_top (child, 4);
  g_print ("Left/Top margined child: %p\n", child);
  sit_widget_set_halign (child, SIT_ALIGN_START);
  sit_widget_set_valign (child, SIT_ALIGN_START);
  sit_overlay_add_overlay (SIT_OVERLAY (overlay), child);

  child = sit_label_new (NULL);
  str = g_strdup_printf ("%p", child);
  sit_label_set_text (SIT_LABEL (child), str);
  g_free (str);
  g_print ("Custom get-child-position child: %p\n", child);
  sit_widget_set_halign (child, SIT_ALIGN_START);
  sit_widget_set_valign (child, SIT_ALIGN_START);
  sit_overlay_add_overlay (SIT_OVERLAY (overlay), child);

  g_signal_connect (overlay, "get-child-position",
                    G_CALLBACK (overlay_get_child_position), child);

  sit_grid_attach (SIT_GRID (grid), overlay, 1, 0, 1, 3);
  sit_window_set_child (SIT_WINDOW (win), grid);

  g_print ("\n");

  sit_window_present (SIT_WINDOW (win));

  while (TRUE)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
