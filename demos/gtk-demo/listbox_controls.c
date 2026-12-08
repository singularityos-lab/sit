/* List Box/Controls
 *
 * SitListBox is well-suited for creating “button strips” — lists of
 * controls for use in preference dialogs or settings panels. To create
 * this style of list, use the .rich-list style class.
 */

#include <sit/sit.h>

static SitWidget *window;
static SitWidget *switch_widget;
static SitWidget *check;
static SitWidget *image;

static void
row_activated (SitListBox    *list,
               SitListBoxRow *row)
{
  if (sit_widget_is_ancestor (switch_widget, SIT_WIDGET (row)))
    {
      sit_switch_set_active (SIT_SWITCH (switch_widget),
                             !sit_switch_get_active (SIT_SWITCH (switch_widget)));
    }
  else if (sit_widget_is_ancestor (check, SIT_WIDGET (row)))
    {
      sit_check_button_set_active (SIT_CHECK_BUTTON (check),
                                   !sit_check_button_get_active (SIT_CHECK_BUTTON (check)));
    }
  else if (sit_widget_is_ancestor (image, SIT_WIDGET (row)))
    {
      sit_widget_set_opacity (image,
                              1.0 - sit_widget_get_opacity (image));
    }
}

SitWidget *
do_listbox_controls (SitWidget *do_widget)
{
  if (!window)
    {
      SitBuilderScope *scope;
      SitBuilder *builder;

      scope = sit_builder_cscope_new ();
      sit_builder_cscope_add_callback (scope, row_activated);
      builder = sit_builder_new ();
      sit_builder_set_scope (builder, scope);

      sit_builder_add_from_resource (builder, "/listbox_controls/listbox_controls.ui", NULL);

      window = SIT_WIDGET (sit_builder_get_object (builder, "window"));
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      switch_widget = SIT_WIDGET (sit_builder_get_object (builder, "switch"));
      check = SIT_WIDGET (sit_builder_get_object (builder, "check"));
      image = SIT_WIDGET (sit_builder_get_object (builder, "image"));

      g_object_unref (builder);
      g_object_unref (scope);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
