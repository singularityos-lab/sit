#include <sit/sit.h>

static void
set_insensitive (SitButton *b, SitWidget *w)
{
  sit_widget_set_sensitive (w, FALSE);
}

static void
state_flags_changed (SitWidget *widget)
{
  SitStateFlags flags;
  const char *sep;

  g_print ("state changed: \n");

  flags = sit_widget_get_state_flags (widget);
  sep = "";
  if (flags & SIT_STATE_FLAG_ACTIVE)
    {
      g_print ("%sactive", sep);
      sep = "|";
    }
  if (flags & SIT_STATE_FLAG_PRELIGHT)
    {
      g_print ("%sprelight", sep);
      sep = "|";
    }
  if (flags & SIT_STATE_FLAG_SELECTED)
    {
      g_print ("%sselected", sep);
      sep = "|";
    }
  if (flags & SIT_STATE_FLAG_INSENSITIVE)
    {
      g_print ("%sinsensitive", sep);
      sep = "|";
    }
  if (flags & SIT_STATE_FLAG_INCONSISTENT)
    {
      g_print ("%sinconsistent", sep);
      sep = "|";
    }
  if (flags & SIT_STATE_FLAG_FOCUSED)
    {
      g_print ("%sfocused", sep);
      sep = "|";
    }
  if (sep[0] == 0)
    g_print ("normal");
  g_print ("\n");
}

int main (int argc, char *argv[])
{
  SitWidget *window;
  SitWidget *box;
  SitWidget *bu;
  SitWidget *w, *c;

  sit_init ();

  window = sit_window_new ();
  box = sit_box_new (SIT_ORIENTATION_VERTICAL, 5);
  sit_window_set_child (SIT_WINDOW (window), box);

  w = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 15);
  sit_box_append (SIT_BOX (box), w);
  sit_box_append (SIT_BOX (w), sit_entry_new ());
  bu = sit_button_new_with_label ("Bu");
  sit_box_append (SIT_BOX (w), bu);
  c = sit_switch_new ();
  sit_switch_set_active (SIT_SWITCH (c), TRUE);
  sit_widget_set_halign (c, SIT_ALIGN_CENTER);
  sit_widget_set_valign (c, SIT_ALIGN_CENTER);
  sit_box_append (SIT_BOX (box), c);
  g_signal_connect (bu, "clicked", G_CALLBACK (set_insensitive), w);
  g_signal_connect (bu, "state-flags-changed", G_CALLBACK (state_flags_changed), NULL);

  g_object_bind_property (c, "active", w, "sensitive", G_BINDING_BIDIRECTIONAL);

  sit_window_present (SIT_WINDOW (window));

  while (TRUE)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
