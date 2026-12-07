#include <sit/sit.h>
#include "sit/sitatcontextprivate.h"
#include "sit/sitwidgetprivate.h"

static void
test_name_content (void)
{
  SitWidget *window, *label1, *label2, *box, *button;
  SitATContext *context;
  char *name;

  label1 = sit_label_new ("a");
  label2 = sit_label_new ("b");
  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  button = sit_button_new ();

  sit_box_append (SIT_BOX (box), label1);
  sit_box_append (SIT_BOX (box), label2);
  sit_button_set_child (SIT_BUTTON (button), box);

  window = sit_window_new ();
  sit_window_set_child (SIT_WINDOW (window), button);
  sit_window_present (SIT_WINDOW (window));

  context = sit_accessible_get_at_context (SIT_ACCESSIBLE (label1));
  name = sit_at_context_get_name (context);
  g_assert_cmpstr (name, ==, "a");
  g_free (name);
  g_object_unref (context);

  /* this is because generic doesn't allow naming */
  context = sit_accessible_get_at_context (SIT_ACCESSIBLE (box));
  name = sit_at_context_get_name (context);
  g_assert_cmpstr (name, ==, "");
  g_free (name);
  g_object_unref (context);

  context = sit_accessible_get_at_context (SIT_ACCESSIBLE (button));
  name = sit_at_context_get_name (context);
  g_assert_cmpstr (name, ==, "a b");
  g_free (name);
  g_object_unref (context);

  sit_widget_set_visible (label2, FALSE);

  context = sit_accessible_get_at_context (SIT_ACCESSIBLE (button));
  name = sit_at_context_get_name (context);
  g_assert_cmpstr (name, ==, "a");
  g_free (name);
  g_object_unref (context);

  sit_window_destroy (SIT_WINDOW (window));
}

static void
test_name_tooltip (void)
{
  SitWidget *window, *image;
  SitATContext *context;
  char *name;

  image = sit_image_new ();

  window = sit_window_new ();
  sit_window_set_child (SIT_WINDOW (window), image);
  sit_window_present (SIT_WINDOW (window));

  sit_widget_set_tooltip_text (image, "tooltip");

  context = sit_accessible_get_at_context (SIT_ACCESSIBLE (image));

  name = sit_at_context_get_name (context);
  g_assert_cmpstr (name, ==, "tooltip");
  g_free (name);

  g_object_unref (context);

  sit_window_destroy (SIT_WINDOW (window));
}

static void
test_name_menubutton (void)
{
  SitWidget *window, *widget;
  SitATContext *context;
  char *name;

  widget = sit_menu_button_new ();
  sit_menu_button_set_popover (SIT_MENU_BUTTON (widget), sit_popover_new ());

  window = sit_window_new ();
  sit_window_set_child (SIT_WINDOW (window), widget);
  sit_window_present (SIT_WINDOW (window));

  sit_widget_set_tooltip_text (widget, "tooltip");

  context = sit_accessible_get_at_context (SIT_ACCESSIBLE (widget));

  name = sit_at_context_get_name (context);
  g_assert_cmpstr (name, ==, "tooltip");
  g_free (name);

  g_object_unref (context);

  sit_window_destroy (SIT_WINDOW (window));
}

static void
test_name_label (void)
{
  SitWidget *window, *image;
  SitATContext *context;
  char *name;
  char *desc;

  image = sit_image_new ();

  window = sit_window_new ();
  sit_window_set_child (SIT_WINDOW (window), image);
  sit_window_present (SIT_WINDOW (window));

  g_object_ref_sink (image);
  sit_widget_realize_at_context (image);

  sit_widget_set_tooltip_text (image, "tooltip");

  sit_accessible_update_property (SIT_ACCESSIBLE (image),
                                  SIT_ACCESSIBLE_PROPERTY_LABEL, "label",
                                  -1);

  context = sit_accessible_get_at_context (SIT_ACCESSIBLE (image));

  name = sit_at_context_get_name (context);
  desc = sit_at_context_get_description (context);

  g_assert_cmpstr (name, ==, "label");
  g_assert_cmpstr (desc, ==, "tooltip");

  g_free (name);
  g_free (desc);

  g_object_unref (context);

  sit_window_destroy (SIT_WINDOW (window));
}

static void
test_name_prohibited (void)
{
  SitWidget *window, *widget;
  SitATContext *context;
  char *name;
  char *desc;

  widget = g_object_new (SIT_TYPE_BUTTON,
                         "accessible-role", SIT_ACCESSIBLE_ROLE_TIME,
                         "label", "too late",
                         NULL);

  window = sit_window_new ();
  sit_window_set_child (SIT_WINDOW (window), widget);
  sit_window_present (SIT_WINDOW (window));

  context = sit_accessible_get_at_context (SIT_ACCESSIBLE (widget));

  name = sit_at_context_get_name (context);
  desc = sit_at_context_get_description (context);

  g_assert_cmpstr (name, ==, "too late");
  g_assert_cmpstr (desc, ==, "");

  g_free (name);
  g_free (desc);

  g_object_unref (context);

  sit_window_destroy (SIT_WINDOW (window));
}

static void
test_name_range (void)
{
  SitWidget *window, *scale;
  SitATContext *context;
  char *name;

  scale = sit_scale_new_with_range (SIT_ORIENTATION_HORIZONTAL, 0, 100, 10);

  window = sit_window_new ();
  sit_window_set_child (SIT_WINDOW (window), scale);
  sit_window_present (SIT_WINDOW (window));

  context = sit_accessible_get_at_context (SIT_ACCESSIBLE (scale));

  g_assert_true (sit_accessible_get_accessible_role (SIT_ACCESSIBLE (scale)) == SIT_ACCESSIBLE_ROLE_SLIDER);
  g_assert_true (sit_at_context_get_accessible_role (context) == SIT_ACCESSIBLE_ROLE_SLIDER);

  sit_range_set_value (SIT_RANGE (scale), 50);

  name = sit_at_context_get_name (context);
  g_assert_cmpstr (name, ==, "");

  g_free (name);

  g_object_unref (context);

  sit_window_destroy (SIT_WINDOW (window));
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv, NULL);

  g_test_add_func ("/a11y/name/content", test_name_content);
  g_test_add_func ("/a11y/name/tooltip", test_name_tooltip);
  g_test_add_func ("/a11y/name/menubutton", test_name_menubutton);
  g_test_add_func ("/a11y/name/label", test_name_label);
  g_test_add_func ("/a11y/name/prohibited", test_name_prohibited);
  g_test_add_func ("/a11y/name/range", test_name_range);

  return g_test_run ();
}
