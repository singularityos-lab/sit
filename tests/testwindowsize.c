/*  gcc -g -Wall -O2 -o dialog-test dialog-test.c `pkg-config --cflags --libs gtk4` */
#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static SitWidget *window;
static SitWidget *width_chars_spin;
static SitWidget *max_width_chars_spin;
static SitWidget *default_width_spin;
static SitWidget *default_height_spin;
static SitWidget *resizable_check;

static gboolean
set_label_idle (gpointer user_data)
{
  SitLabel *label = user_data;
  SitNative *native = sit_widget_get_native (SIT_WIDGET (label));
  GdkSurface *surface = sit_native_get_surface (native);
  char *str;

  str = g_strdup_printf ("%d x %d",
                         gdk_surface_get_width (surface),
                         gdk_surface_get_height (surface));
  sit_label_set_label (label, str);
  g_free (str);

  return G_SOURCE_REMOVE;
}

static void
layout_cb (GdkSurface *surface, int width, int height, SitLabel *label)
{
  g_idle_add (set_label_idle, label);
}

static void
show_dialog (void)
{
  SitWidget *dialog;
  SitWidget *label;
  int width_chars, max_width_chars, default_width, default_height;
  gboolean resizable;

  width_chars = sit_spin_button_get_value_as_int (SIT_SPIN_BUTTON (width_chars_spin));
  max_width_chars = sit_spin_button_get_value_as_int (SIT_SPIN_BUTTON (max_width_chars_spin));
  default_width = sit_spin_button_get_value_as_int (SIT_SPIN_BUTTON (default_width_spin));
  default_height = sit_spin_button_get_value_as_int (SIT_SPIN_BUTTON (default_height_spin));
  resizable = sit_check_button_get_active (SIT_CHECK_BUTTON (resizable_check));

  dialog = sit_dialog_new_with_buttons ("Test", SIT_WINDOW (window),
                                        SIT_DIALOG_MODAL,
                                        "_Close", SIT_RESPONSE_CANCEL,
                                        NULL);

  label = sit_label_new ("Lorem ipsum dolor sit amet, consectetur adipiscing elit. "
                         "Nulla innn urna ac dui malesuada ornare. Nullam dictum "
                         "tempor mi et tincidunt. Aliquam metus nulla, auctor "
                         "vitae pulvinar nec, egestas at mi. Class aptent taciti "
                         "sociosqu ad litora torquent per conubia nostra, per "
                         "inceptos himenaeos. Aliquam sagittis, tellus congue "
                         "cursus congue, diam massa mollis enim, sit amet gravida "
                         "magna turpis egestas sapien. Aenean vel molestie nunc. "
                         "In hac habitasse platea dictumst. Suspendisse lacinia"
                         "mi eu ipsum vestibulum in venenatis enim commodo. "
                         "Vivamus non malesuada ligula.");

  sit_label_set_wrap (SIT_LABEL (label), TRUE);
  sit_label_set_width_chars (SIT_LABEL (label), width_chars);
  sit_label_set_max_width_chars (SIT_LABEL (label), max_width_chars);
  sit_window_set_default_size (SIT_WINDOW (dialog), default_width, default_height);
  sit_window_set_resizable (SIT_WINDOW (dialog), resizable);


  sit_box_append (SIT_BOX (sit_dialog_get_content_area (SIT_DIALOG (dialog))),
                      label);

  label = sit_label_new ("? x ?");

  sit_dialog_add_action_widget (SIT_DIALOG (dialog), label, SIT_RESPONSE_HELP);
  sit_widget_realize (dialog);
  g_signal_connect (sit_native_get_surface (SIT_NATIVE (dialog)), "layout",
                    G_CALLBACK (layout_cb), label);
  g_signal_connect (dialog, "response",
                    G_CALLBACK (sit_window_destroy),
                    NULL);
  sit_window_present (SIT_WINDOW (dialog));
}

static void
create_window (void)
{
  SitWidget *grid;
  SitWidget *label;
  SitWidget *button;

  window = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (window), "Window size");
  sit_window_set_resizable (SIT_WINDOW (window), FALSE);

  grid = sit_grid_new ();
  sit_grid_set_row_spacing (SIT_GRID (grid), 12);
  sit_grid_set_column_spacing (SIT_GRID (grid), 12);
  sit_window_set_child (SIT_WINDOW (window), grid);

  label = sit_label_new ("Width chars");
  sit_widget_set_halign (label, SIT_ALIGN_START);
  width_chars_spin = sit_spin_button_new_with_range (-1, 1000, 1);
  sit_widget_set_halign (width_chars_spin, SIT_ALIGN_START);

  sit_grid_attach (SIT_GRID (grid), label, 0, 0, 1, 1);
  sit_grid_attach (SIT_GRID (grid), width_chars_spin, 1, 0, 1, 1);

  label = sit_label_new ("Max width chars");
  sit_widget_set_halign (label, SIT_ALIGN_START);
  max_width_chars_spin = sit_spin_button_new_with_range (-1, 1000, 1);
  sit_widget_set_halign (width_chars_spin, SIT_ALIGN_START);

  sit_grid_attach (SIT_GRID (grid), label, 0, 1, 1, 1);
  sit_grid_attach (SIT_GRID (grid), max_width_chars_spin, 1, 1, 1, 1);

  label = sit_label_new ("Default size");
  sit_widget_set_halign (label, SIT_ALIGN_START);
  default_width_spin = sit_spin_button_new_with_range (-1, 1000, 1);
  sit_widget_set_halign (default_width_spin, SIT_ALIGN_START);
  default_height_spin = sit_spin_button_new_with_range (-1, 1000, 1);
  sit_widget_set_halign (default_height_spin, SIT_ALIGN_START);

  sit_grid_attach (SIT_GRID (grid), label, 0, 2, 1, 1);
  sit_grid_attach (SIT_GRID (grid), default_width_spin, 1, 2, 1, 1);
  sit_grid_attach (SIT_GRID (grid), default_height_spin, 2, 2, 1, 1);

  label = sit_label_new ("Resizable");
  sit_widget_set_halign (label, SIT_ALIGN_START);
  resizable_check = sit_check_button_new ();
  sit_widget_set_halign (resizable_check, SIT_ALIGN_START);

  sit_grid_attach (SIT_GRID (grid), label, 0, 3, 1, 1);
  sit_grid_attach (SIT_GRID (grid), resizable_check, 1, 3, 1, 1);

  button = sit_button_new_with_label ("Show");
  g_signal_connect (button, "clicked", G_CALLBACK (show_dialog), NULL);
  sit_grid_attach (SIT_GRID (grid), button, 2, 4, 1, 1);

  sit_window_present (SIT_WINDOW (window));

  GMainLoop *loop = g_main_loop_new (NULL, FALSE);

  g_signal_connect_swapped (window, "destroy",
                            G_CALLBACK (g_main_loop_quit),
                            loop);

  g_main_loop_run (loop);

  g_main_loop_unref (loop);
}

int
main (int argc, char *argv[])
{
  sit_init ();

  create_window ();

  return 0;
}
