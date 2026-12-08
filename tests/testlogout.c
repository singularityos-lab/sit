#include <sit/sit.h>

static SitWidget *win;
static SitWidget *inhibit_entry;
static SitWidget *inhibit_logout;
static SitWidget *inhibit_switch;
static SitWidget *inhibit_suspend;
static SitWidget *inhibit_idle;
static SitWidget *inhibit_label;

static void
inhibitor_toggled (SitToggleButton *button, SitApplication *app)
{
  gboolean active;
  const char *reason;
  SitApplicationInhibitFlags flags;
  SitWidget *toplevel;
  guint cookie;

  active = sit_toggle_button_get_active (button);
  reason = sit_editable_get_text (SIT_EDITABLE (inhibit_entry));

  flags = 0;
  if (sit_check_button_get_active (SIT_CHECK_BUTTON (inhibit_logout)))
    flags |= SIT_APPLICATION_INHIBIT_LOGOUT;
  if (sit_check_button_get_active (SIT_CHECK_BUTTON (inhibit_switch)))
    flags |= SIT_APPLICATION_INHIBIT_SWITCH;
  if (sit_check_button_get_active (SIT_CHECK_BUTTON (inhibit_suspend)))
    flags |= SIT_APPLICATION_INHIBIT_SUSPEND;
  if (sit_check_button_get_active (SIT_CHECK_BUTTON (inhibit_idle)))
    flags |= SIT_APPLICATION_INHIBIT_IDLE;

  toplevel = SIT_WIDGET (sit_widget_get_root (SIT_WIDGET (button)));

  if (active)
    {
      char *text;

      g_print ("Calling sit_application_inhibit: %d, '%s'\n", flags, reason);

      cookie = sit_application_inhibit (app, SIT_WINDOW (toplevel), flags, reason);
      g_object_set_data (G_OBJECT (button), "cookie", GUINT_TO_POINTER (cookie));
      if (cookie == 0)
        {
          g_signal_handlers_block_by_func (button, inhibitor_toggled, app);
          sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (button), FALSE);
          g_signal_handlers_unblock_by_func (button, inhibitor_toggled, app);
          active = FALSE;
        }
      else
        {
          text = g_strdup_printf ("%#x", cookie);
          sit_label_set_label (SIT_LABEL (inhibit_label), text);
          g_free (text);
        }
    }
  else
    {
      cookie = GPOINTER_TO_UINT (g_object_get_data (G_OBJECT (button), "cookie"));
      g_print ("Calling sit_application_uninhibit: %#x\n", cookie);
      sit_application_uninhibit (app, cookie);
      sit_label_set_label (SIT_LABEL (inhibit_label), "");
    }

  sit_widget_set_sensitive (inhibit_entry, !active);
  sit_widget_set_sensitive (inhibit_logout, !active);
  sit_widget_set_sensitive (inhibit_switch, !active);
  sit_widget_set_sensitive (inhibit_suspend, !active);
  sit_widget_set_sensitive (inhibit_idle, !active);
}

static void
activate (SitApplication *app,
          gpointer        data)
{
  SitWidget *box;
  SitWidget *separator;
  SitWidget *grid;
  SitWidget *button;
  SitWidget *label;

  win = sit_window_new ();

  box = sit_box_new (SIT_ORIENTATION_VERTICAL, 12);
  sit_widget_set_margin_start (box, 12);
  sit_widget_set_margin_end (box, 12);
  sit_widget_set_margin_top (box, 12);
  sit_widget_set_margin_bottom (box, 12);
  sit_window_set_child (SIT_WINDOW (win), box);

  grid = sit_grid_new ();
  sit_grid_set_row_spacing (SIT_GRID (grid), 6);
  sit_grid_set_column_spacing (SIT_GRID (grid), 6);

  sit_box_append (SIT_BOX (box), grid);

  label = sit_label_new ("Inhibitor");
  sit_grid_attach (SIT_GRID (grid), label, 0, 0, 1, 1);

  inhibit_label = sit_label_new ("");
  sit_grid_attach (SIT_GRID (grid), inhibit_label, 1, 0, 1, 1);

  inhibit_logout = sit_check_button_new_with_label ("Logout");
  sit_grid_attach (SIT_GRID (grid), inhibit_logout, 1, 1, 1, 1);

  inhibit_switch = sit_check_button_new_with_label ("User switching");
  sit_grid_attach (SIT_GRID (grid), inhibit_switch, 1, 2, 1, 1);

  inhibit_suspend = sit_check_button_new_with_label ("Suspend");
  sit_grid_attach (SIT_GRID (grid), inhibit_suspend, 1, 4, 1, 1);

  inhibit_idle = sit_check_button_new_with_label ("Idle");
  sit_grid_attach (SIT_GRID (grid), inhibit_idle, 1, 5, 1, 1);

  inhibit_entry = sit_entry_new ();
  sit_grid_attach (SIT_GRID (grid), inhibit_entry, 1, 6, 1, 1);

  button = sit_toggle_button_new_with_label ("Inhibit");
  g_signal_connect (button, "toggled",
                    G_CALLBACK (inhibitor_toggled), app);
  sit_grid_attach (SIT_GRID (grid), button, 2, 6, 1, 1);

  separator = sit_separator_new (SIT_ORIENTATION_HORIZONTAL);
  sit_box_append (SIT_BOX (box), separator);

  grid = sit_grid_new ();
  sit_grid_set_row_spacing (SIT_GRID (grid), 6);
  sit_grid_set_column_spacing (SIT_GRID (grid), 6);

  sit_window_present (SIT_WINDOW (win));

  sit_application_add_window (app, SIT_WINDOW (win));
}

int
main (int argc, char *argv[])
{
  SitApplication *app;

  app = sit_application_new ("org.sinty.sit.Test.session", 0);
  g_object_set (app, "register-session", TRUE, NULL);

  g_signal_connect (app, "activate",
                    G_CALLBACK (activate), NULL);

  g_application_run (G_APPLICATION (app), argc, argv);

  return 0;
}
