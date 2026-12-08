/* Shortcuts
 * #Keywords: SitShortcutController
 *
 * SitShortcut is the abstraction used by GTK to handle shortcuts from
 * keyboard or other input devices.
 *
 * Shortcut triggers can be used to weave complex sequences of key
 * presses into sophisticated mechanisms to activate shortcuts.
 *
 * This demo code shows creative ways to do that.
 */

#include <sit/sit.h>

static SitWidget *window = NULL;

static gboolean
shortcut_activated (SitWidget *widget,
                    GVariant  *unused,
                    gpointer   row)
{
  g_print ("activated %s\n", sit_label_get_label (row));
  return TRUE;
}

static SitShortcutTrigger *
create_ctrl_g (void)
{
  return sit_keyval_trigger_new (GDK_KEY_g, GDK_CONTROL_MASK);
}

static SitShortcutTrigger *
create_x (void)
{
  return sit_keyval_trigger_new (GDK_KEY_x, 0);
}

struct {
  const char *description;
  SitShortcutTrigger * (* create_trigger_func) (void);
} shortcuts[] = {
  { "Press Ctrl-G", create_ctrl_g },
  { "Press X", create_x },
};

SitWidget *
do_shortcut_triggers (SitWidget *do_widget)
{
  guint i;

  if (!window)
    {
      SitWidget *list;
      SitEventController *controller;

      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      sit_window_set_title (SIT_WINDOW (window), "Shortcuts");
      sit_window_set_default_size (SIT_WINDOW (window), 200, -1);
      sit_window_set_resizable (SIT_WINDOW (window), FALSE);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      list = sit_list_box_new ();
      sit_widget_set_margin_top (list, 6);
      sit_widget_set_margin_bottom (list, 6);
      sit_widget_set_margin_start (list, 6);
      sit_widget_set_margin_end (list, 6);
      sit_window_set_child (SIT_WINDOW (window), list);

      for (i = 0; i < G_N_ELEMENTS (shortcuts); i++)
        {
          SitShortcut *shortcut;
          SitWidget *row;

          row = sit_label_new (shortcuts[i].description);
          sit_list_box_insert (SIT_LIST_BOX (list), row, -1);

          controller = sit_shortcut_controller_new ();
          sit_shortcut_controller_set_scope (SIT_SHORTCUT_CONTROLLER (controller), SIT_SHORTCUT_SCOPE_GLOBAL);
          sit_widget_add_controller (row, controller);

          shortcut = sit_shortcut_new (shortcuts[i].create_trigger_func(),
                                       sit_callback_action_new (shortcut_activated, row, NULL));
          sit_shortcut_controller_add_shortcut (SIT_SHORTCUT_CONTROLLER (controller), shortcut);
        }
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
