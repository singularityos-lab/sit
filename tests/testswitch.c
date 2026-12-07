#include <stdlib.h>
#include <sit/sit.h>

static gboolean
boolean_to_text (GBinding *binding,
                 const GValue *source,
                 GValue *target,
                 gpointer dummy G_GNUC_UNUSED)
{
  if (g_value_get_boolean (source))
    g_value_set_string (target, "Enabled");
  else
    g_value_set_string (target, "Disabled");

  return TRUE;
}

static SitWidget *
make_switch (gboolean is_on,
             gboolean is_sensitive)
{
  SitWidget *hbox;
  SitWidget *sw, *label;

  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 6);

  sw = sit_switch_new ();
  sit_switch_set_active (SIT_SWITCH (sw), is_on);
  sit_box_append (SIT_BOX (hbox), sw);
  sit_widget_set_sensitive (sw, is_sensitive);

  label = sit_label_new (is_on ? "Enabled" : "Disabled");
  sit_widget_set_hexpand (label, TRUE);
  sit_box_append (SIT_BOX (hbox), label);

  g_object_bind_property_full (sw, "active",
                               label, "label",
                               G_BINDING_DEFAULT,
                               boolean_to_text,
                               NULL,
                               NULL, NULL);

  return hbox;
}

typedef struct {
  SitSwitch *sw;
  gboolean state;
} SetStateData;

static gboolean
set_state_delayed (gpointer data)
{
  SetStateData *d = data;

  sit_switch_set_state (d->sw, d->state);

  g_object_set_data (G_OBJECT (d->sw), "timeout", NULL);

  return G_SOURCE_REMOVE; 
}

static gboolean
set_state (SitSwitch *sw, gboolean state, gpointer data)
{
  SetStateData *d;
  guint id;

  id = GPOINTER_TO_UINT (g_object_get_data (G_OBJECT (sw), "timeout"));

  if (id != 0)
    g_source_remove (id);

  d = g_new (SetStateData, 1);
  d->sw = sw;
  d->state = state;

  id = g_timeout_add_full (G_PRIORITY_DEFAULT, 2000, set_state_delayed, d, g_free);
  g_object_set_data (G_OBJECT (sw), "timeout", GUINT_TO_POINTER (id));

  return TRUE;
}

static void
sw_delay_notify (GObject *obj, GParamSpec *pspec, gpointer data)
{
  SitWidget *spinner = data;
  gboolean active;
  gboolean state;

  g_object_get (obj,
                "active", &active,
                "state", &state,
                NULL);

  if (active != state)
    {
      sit_spinner_start (SIT_SPINNER (spinner));
      sit_widget_set_opacity (spinner, 1.0);
    }
  else
    {
      sit_widget_set_opacity (spinner, 0.0);
      sit_spinner_stop (SIT_SPINNER (spinner));
    }
}

static SitWidget *
make_delayed_switch (gboolean is_on,
                     gboolean is_sensitive)
{
  SitWidget *hbox;
  SitWidget *sw, *label, *spinner, *check;

  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 6);

  sw = sit_switch_new ();
  sit_switch_set_active (SIT_SWITCH (sw), is_on);
  sit_box_append (SIT_BOX (hbox), sw);
  sit_widget_set_sensitive (sw, is_sensitive);

  g_signal_connect (sw, "state-set", G_CALLBACK (set_state), NULL);

  spinner = sit_spinner_new ();
  sit_box_append (SIT_BOX (hbox), spinner);
  sit_widget_set_opacity (spinner, 0.0);

  label = sit_label_new (is_on ? "Enabled" : "Disabled");
  sit_widget_set_hexpand (label, TRUE);
  sit_box_append (SIT_BOX (hbox), label);

  g_object_bind_property_full (sw, "active",
                               label, "label",
                               G_BINDING_DEFAULT,
                               boolean_to_text,
                               NULL,
                               NULL, NULL);

  check = sit_check_button_new ();
  sit_box_append (SIT_BOX (hbox), check);
  g_object_bind_property (sw, "state",
                          check, "active",
                          G_BINDING_BIDIRECTIONAL | G_BINDING_SYNC_CREATE);

  g_signal_connect (sw, "notify", G_CALLBACK (sw_delay_notify), spinner);

  return hbox;
}

static void
quit_cb (SitWidget *widget,
         gpointer   data)
{
  gboolean *done = data;

  *done = TRUE;

  g_main_context_wakeup (NULL);
}

int main (int argc, char *argv[])
{
  SitWidget *window;
  SitWidget *vbox, *hbox;
  gboolean done = FALSE;

  sit_init ();

  window = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (window), "SitSwitch");
  sit_window_set_default_size (SIT_WINDOW (window), 400, -1);
  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done);
  sit_window_present (SIT_WINDOW (window));

  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 12);
  sit_window_set_child (SIT_WINDOW (window), vbox);

  hbox = make_switch (FALSE, TRUE);
  sit_box_append (SIT_BOX (vbox), hbox);

  hbox = make_switch (TRUE, TRUE);
  sit_box_append (SIT_BOX (vbox), hbox);

  hbox = make_switch (FALSE, FALSE);
  sit_box_append (SIT_BOX (vbox), hbox);

  hbox = make_switch (TRUE, FALSE);
  sit_box_append (SIT_BOX (vbox), hbox);

  hbox = make_delayed_switch (FALSE, TRUE);
  sit_box_append (SIT_BOX (vbox), hbox);

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return EXIT_SUCCESS;
}
