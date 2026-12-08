#include <sit/sit.h>

static void
update_offset (GObject    *object,
               GParamSpec *pspec,
               SitWidget  *widget)
{
  if (sit_check_button_get_active (SIT_CHECK_BUTTON (object)))
    sit_popover_set_offset (SIT_POPOVER (widget), 12, 12);
  else
    sit_popover_set_offset (SIT_POPOVER (widget), 0, 0);
}

static void
update_shadow (GObject    *object,
               GParamSpec *pspec,
               SitWidget  *widget)
{
  const char *classes[] = {
    "no-shadow",
    "shadow1",
    "shadow2",
    "shadow3",
    "shadow4",
  };
  guint selected;

  selected = sit_drop_down_get_selected (SIT_DROP_DOWN (object));
  g_assert (selected < G_N_ELEMENTS (classes));

  for (int i = 0; i < G_N_ELEMENTS (classes); i++)
    sit_widget_remove_css_class (widget, classes[i]);

  sit_widget_add_css_class (widget, classes[selected]);
}

static const char css[] =
 "popover.no-shadow > contents { box-shadow: none; }\n"
 "popover.shadow1 > contents { box-shadow: 6px 6px rgba(128,0,255,0.5); }\n"
 "popover.shadow2 > contents { box-shadow: -6px -6px rgba(255,0,0,0.5), 6px 6px rgba(128,0,255,0.5); }\n"
 "popover.shadow3 > contents { box-shadow: -6px -6px rgba(255,0,0,0.5), 18px 18px rgba(128,0,255,0.5); }\n"
 "popover.shadow4 > contents { box-shadow: -18px -18px rgba(255,0,0,0.5), 18px 18px rgba(128,0,255,0.5); }\n";

int
main (int argc, char *argv[])
{
  SitWidget *window;
  SitWidget *box;
  SitWidget *button;
  SitWidget *popover;
  SitWidget *box2;
  SitWidget *box3;
  SitWidget *checkbox;
  SitWidget *checkbox2;
  SitWidget *dropdown;
  SitWidget *dropdown2;
  SitCssProvider *provider;

  sit_init ();

  provider = sit_css_provider_new ();
  sit_css_provider_load_from_string (provider, css);

  sit_style_context_add_provider_for_display (gdk_display_get_default (),
                                              SIT_STYLE_PROVIDER (provider),
                                              800);

  window = sit_window_new ();
  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);
  g_object_set (box,
                "margin-top", 20,
                "margin-bottom", 20,
                "margin-start", 20,
                "margin-end", 20,
                NULL);

  button = sit_menu_button_new ();

  sit_widget_set_halign (button, SIT_ALIGN_CENTER);
  sit_widget_set_valign (button, SIT_ALIGN_CENTER);

  sit_box_append (SIT_BOX (box), button);

  popover = sit_popover_new ();
  box2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);
  sit_popover_set_child (SIT_POPOVER (popover), box2);

  sit_box_append (SIT_BOX (box2), sit_label_new ("First item"));
  sit_box_append (SIT_BOX (box2), sit_label_new ("Second item"));
  sit_box_append (SIT_BOX (box2), sit_label_new ("Third item"));

  sit_menu_button_set_popover (SIT_MENU_BUTTON (button), popover);

  box3 = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);
  dropdown = sit_drop_down_new_from_strings ((const char*[]){ "Left", "Right", "Top", "Bottom", NULL });
  sit_drop_down_set_selected (SIT_DROP_DOWN (dropdown), 3);

  checkbox = sit_check_button_new_with_label ("Arrow");

  checkbox2 = sit_check_button_new_with_label ("Offset");

  dropdown2 = sit_drop_down_new_from_strings ((const char*[]){ "No Shadow", "Shadow 1", "Shadow 2", "Shadow 3", "Shadow 4", NULL });

  sit_box_append (SIT_BOX (box3), checkbox);
  sit_box_append (SIT_BOX (box3), checkbox2);
  sit_box_append (SIT_BOX (box3), dropdown);
  sit_box_append (SIT_BOX (box3), dropdown2);

  sit_box_append (SIT_BOX (box), box3);

  g_object_bind_property (checkbox, "active",
                          popover, "has-arrow",
                          G_BINDING_SYNC_CREATE);
  g_signal_connect (checkbox2, "notify::active",
                    G_CALLBACK (update_offset), popover);
  g_object_bind_property (dropdown, "selected",
                          popover, "position",
                          G_BINDING_SYNC_CREATE);
  g_signal_connect (dropdown2, "notify::selected",
                    G_CALLBACK (update_shadow), popover);
  update_shadow (G_OBJECT (dropdown2), NULL, popover);

  sit_window_set_child (SIT_WINDOW (window), box);

  sit_window_present (SIT_WINDOW (window));

  while (g_list_model_get_n_items (sit_window_get_toplevels ()) > 0)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
