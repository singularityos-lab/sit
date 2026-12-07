#include <sit/sit.h>

#define DEMO_TYPE_WIDGET (demo_widget_get_type ())

G_DECLARE_FINAL_TYPE (DemoWidget, demo_widget, DEMO, WIDGET, SitWidget)

struct _DemoWidget
{
  SitWidget parent_instance;
};

struct _DemoWidgetClass
{
  SitWidgetClass parent_class;
};

G_DEFINE_TYPE (DemoWidget, demo_widget, SIT_TYPE_WIDGET)

static void
demo_widget_init (DemoWidget *self)
{
}

static void
demo_widget_class_init (DemoWidgetClass *class)
{
}

static void
test_custom_widget_role (void)
{
  SitWidget *widget;

  widget = g_object_new (DEMO_TYPE_WIDGET, NULL);
  g_object_ref_sink (widget);

  g_assert_true (sit_accessible_get_accessible_role (SIT_ACCESSIBLE (widget)) == SIT_ACCESSIBLE_ROLE_GENERIC);

  g_object_unref (widget);
}

static void
test_custom_widget_role_explicit (void)
{
  SitWidget *widget;

  widget = g_object_new (DEMO_TYPE_WIDGET,
                         "accessible-role", SIT_ACCESSIBLE_ROLE_LABEL,
                         NULL);
  g_object_ref_sink (widget);

  g_assert_true (sit_accessible_get_accessible_role (SIT_ACCESSIBLE (widget)) == SIT_ACCESSIBLE_ROLE_LABEL);

  g_object_unref (widget);
}

static void
test_custom_widget_ui (void)
{
  SitBuilder *builder;
  SitWidget *widget;

  g_type_ensure (DEMO_TYPE_WIDGET);

  builder = sit_builder_new ();
  sit_builder_add_from_string (builder,
    "<interface>"
    "  <object class='DemoWidget' id='test'>"
    "  </object>"
    "</interface>", -1, NULL);

  widget = SIT_WIDGET (sit_builder_get_object (builder, "test"));

  g_assert_true (sit_accessible_get_accessible_role (SIT_ACCESSIBLE (widget)) == SIT_ACCESSIBLE_ROLE_GENERIC);

  g_object_unref (builder);
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv, NULL);

  g_test_add_func ("/a11y/custom-widget/role", test_custom_widget_role);
  g_test_add_func ("/a11y/custom-widget/explicit-role", test_custom_widget_role_explicit);
  g_test_add_func ("/a11y/custom-widget/ui", test_custom_widget_ui);

  return g_test_run ();
}
