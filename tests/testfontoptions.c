#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static SitWidget *antialias;
static SitWidget *subpixel;
static SitWidget *hintstyle;

static void
set_font_options (SitWidget *label)
{
  cairo_antialias_t aa;
  cairo_subpixel_order_t sp;
  cairo_hint_style_t hs;
  cairo_font_options_t *options;

  aa = sit_combo_box_get_active (SIT_COMBO_BOX (antialias));
  sp = sit_combo_box_get_active (SIT_COMBO_BOX (subpixel));
  hs = sit_combo_box_get_active (SIT_COMBO_BOX (hintstyle));

  options = cairo_font_options_create ();
  cairo_font_options_set_antialias (options, aa);
  cairo_font_options_set_subpixel_order (options, sp);
  cairo_font_options_set_hint_style (options, hs);

  sit_widget_set_font_options (label, options);
  cairo_font_options_destroy (options);

  sit_widget_queue_draw (label);
}

int
main (int argc, char *argv[])
{
  SitWidget *window, *label, *grid, *demo;

  sit_init ();

  window = sit_window_new ();
  grid = sit_grid_new ();
  sit_grid_set_row_spacing (SIT_GRID (grid), 10);
  sit_grid_set_column_spacing (SIT_GRID (grid), 10);
  sit_window_set_child (SIT_WINDOW (window), grid);
  label = sit_label_new ("Default font options");
  sit_grid_attach (SIT_GRID (grid), label, 0, 0, 2, 1);
  demo = sit_label_new ("Custom font options");
  sit_grid_attach (SIT_GRID (grid), demo, 0, 1, 2, 1);

  antialias = sit_combo_box_text_new ();
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (antialias), "Default");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (antialias), "None");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (antialias), "Gray");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (antialias), "Subpixel");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (antialias), "Fast");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (antialias), "Good");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (antialias), "Best");
  g_signal_connect_swapped (antialias, "changed", G_CALLBACK (set_font_options), demo);
  label = sit_label_new ("Antialias");
  sit_grid_attach (SIT_GRID (grid), label, 0, 2, 1, 1);
  sit_grid_attach (SIT_GRID (grid), antialias, 1, 2, 1, 1);

  subpixel = sit_combo_box_text_new ();
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (subpixel), "Default");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (subpixel), "RGB");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (subpixel), "BGR");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (subpixel), "Vertical RGB");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (subpixel), "Vertical BGR");
  g_signal_connect_swapped (subpixel, "changed", G_CALLBACK (set_font_options), demo);
  label = sit_label_new ("Subpixel");
  sit_grid_attach (SIT_GRID (grid), label, 0, 3, 1, 1);
  sit_grid_attach (SIT_GRID (grid), subpixel, 1, 3, 1, 1);

  hintstyle = sit_combo_box_text_new ();
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (hintstyle), "Default");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (hintstyle), "None");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (hintstyle), "Slight");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (hintstyle), "Medium");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (hintstyle), "Full");
  g_signal_connect_swapped (hintstyle, "changed", G_CALLBACK (set_font_options), demo);
  label = sit_label_new ("Hintstyle");
  sit_grid_attach (SIT_GRID (grid), label, 0, 4, 1, 1);
  sit_grid_attach (SIT_GRID (grid), hintstyle, 1, 4, 1, 1);

  sit_combo_box_set_active (SIT_COMBO_BOX (antialias), 0);
  sit_combo_box_set_active (SIT_COMBO_BOX (subpixel), 0);
  sit_combo_box_set_active (SIT_COMBO_BOX (hintstyle), 0);

  sit_window_present (SIT_WINDOW (window));

  while (TRUE)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
