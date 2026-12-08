/* Constraints/Builder
 *
 * SitConstraintLayouts can be created in .ui files, and constraints can
 * be set up at that time as well, as this example demonstrates. It shows
 * various ways to do spacing and sizing with constraints.
 *
 * Make the window wider to see the rows react differently
 */

#include <glib/gi18n.h>
#include <sit/sit.h>

G_DECLARE_FINAL_TYPE (ConstraintsGrid, constraints_grid, CONSTRAINTS, GRID, SitWidget)

struct _ConstraintsGrid
{
  SitWidget parent_instance;
};

G_DEFINE_TYPE (ConstraintsGrid, constraints_grid, SIT_TYPE_WIDGET)

static void
constraints_grid_init (ConstraintsGrid *grid)
{
}

static void
constraints_grid_dispose (GObject *object)
{
  SitWidget *widget = SIT_WIDGET (object);
  SitWidget *child;

  while ((child = sit_widget_get_first_child (widget)))
    sit_widget_unparent (child);

  G_OBJECT_CLASS (constraints_grid_parent_class)->dispose (object);
}

static void
constraints_grid_class_init (ConstraintsGridClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->dispose = constraints_grid_dispose;
}

SitWidget *
do_constraints_builder (SitWidget *do_widget)
{
 static SitWidget *window;

 if (!window)
   {
     SitBuilder *builder;

     g_type_ensure (constraints_grid_get_type ());

     builder = sit_builder_new_from_resource ("/constraints_builder/constraints_builder.ui");

     window = SIT_WIDGET (sit_builder_get_object (builder, "window1"));
     sit_window_set_display (SIT_WINDOW (window),
                             sit_widget_get_display (do_widget));
     g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

     g_object_unref (builder);
   }

 if (!sit_widget_get_visible (window))
   sit_widget_set_visible (window, TRUE);
 else
   sit_window_destroy (SIT_WINDOW (window));

 return window;
}
