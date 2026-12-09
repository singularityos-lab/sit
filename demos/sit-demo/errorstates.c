/* Error States
 *
 * SitLabel and SitEntry can indicate errors if you set the .error
 * style class on them.
 *
 * This examples shows how this can be used in a dialog for input validation.
 *
 * It also shows how pass callbacks and objects to SitBuilder with
 * SitBuilderScope and sit_builder_expose_object().
 */

#include <glib/gi18n.h>
#include <sit/sit.h>

static void
validate_more_details (SitEntry   *entry,
                       GParamSpec *pspec,
                       SitEntry   *details)
{
  if (strlen (sit_editable_get_text (SIT_EDITABLE (entry))) > 0 &&
      strlen (sit_editable_get_text (SIT_EDITABLE (details))) == 0)
    {
      sit_widget_set_tooltip_text (SIT_WIDGET (entry), "Must have details first");
      sit_widget_add_css_class (SIT_WIDGET (entry), "error");
      sit_accessible_update_state (SIT_ACCESSIBLE (entry),
                                   SIT_ACCESSIBLE_STATE_INVALID, SIT_ACCESSIBLE_INVALID_TRUE,
                                   -1);
    }
  else
    {
      sit_widget_set_tooltip_text (SIT_WIDGET (entry), "");
      sit_widget_remove_css_class (SIT_WIDGET (entry), "error");
      sit_accessible_reset_state (SIT_ACCESSIBLE (entry), SIT_ACCESSIBLE_STATE_INVALID);
    }
}

static gboolean
mode_switch_state_set (SitSwitch *sw,
                       gboolean   state,
                       SitWidget *scale)
{
  SitWidget *label;

  label = SIT_WIDGET (g_object_get_data (G_OBJECT (sw), "error_label"));

  if (!state ||
      (sit_range_get_value (SIT_RANGE (scale)) > 50))
    {
      sit_widget_set_visible (label, FALSE);
      sit_switch_set_state (sw, state);
      sit_accessible_reset_relation (SIT_ACCESSIBLE (sw), SIT_ACCESSIBLE_RELATION_ERROR_MESSAGE);
      sit_accessible_reset_state (SIT_ACCESSIBLE (sw), SIT_ACCESSIBLE_STATE_INVALID);
    }
  else
    {
      sit_widget_set_visible (label, TRUE);
      sit_accessible_update_relation (SIT_ACCESSIBLE (sw),
                                      SIT_ACCESSIBLE_RELATION_ERROR_MESSAGE, label, NULL,
                                      -1);
      sit_accessible_update_state (SIT_ACCESSIBLE (sw),
                                   SIT_ACCESSIBLE_STATE_INVALID, SIT_ACCESSIBLE_INVALID_TRUE,
                                   -1);
    }

  return TRUE;
}

static void
level_scale_value_changed (SitRange *range,
                           SitWidget *sw)
{
  SitWidget *label;

  label = SIT_WIDGET (g_object_get_data (G_OBJECT (sw), "error_label"));

  if (sit_switch_get_active (SIT_SWITCH (sw)) &&
      !sit_switch_get_state (SIT_SWITCH (sw)) &&
      (sit_range_get_value (range) > 50))
    {
      sit_widget_set_visible (label, FALSE);
      sit_switch_set_state (SIT_SWITCH (sw), TRUE);
    }
  else if (sit_switch_get_state (SIT_SWITCH (sw)) &&
          (sit_range_get_value (range) <= 50))
    {
      sit_switch_set_state (SIT_SWITCH (sw), FALSE);
    }

  sit_accessible_reset_relation (SIT_ACCESSIBLE (sw), SIT_ACCESSIBLE_RELATION_ERROR_MESSAGE);
  sit_accessible_reset_state (SIT_ACCESSIBLE (sw), SIT_ACCESSIBLE_STATE_INVALID);
}

SitWidget *
do_errorstates (SitWidget *do_widget)
{
  static SitWidget *window = NULL;

  if (!window)
    {
      SitWidget *toplevel;
      SitBuilder *builder;
      SitBuilderScope *scope;
      SitWidget *sw, *label;

      toplevel = SIT_WIDGET (sit_widget_get_root (do_widget));

      scope = sit_builder_cscope_new ();
      sit_builder_cscope_add_callback (scope, validate_more_details);
      sit_builder_cscope_add_callback (scope, mode_switch_state_set);
      sit_builder_cscope_add_callback (scope, level_scale_value_changed);
      builder = sit_builder_new ();
      sit_builder_set_scope (builder, scope);
      sit_builder_expose_object (builder, "toplevel", G_OBJECT (toplevel));
      sit_builder_add_from_resource (builder, "/errorstates/errorstates.ui", NULL);

      window = SIT_WIDGET (sit_builder_get_object (builder, "dialog"));

      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      sw = SIT_WIDGET (sit_builder_get_object (builder, "mode_switch"));
      label = SIT_WIDGET (sit_builder_get_object (builder, "error_label"));
      g_object_set_data (G_OBJECT (sw), "error_label", label);

      g_object_unref (builder);
      g_object_unref (scope);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
