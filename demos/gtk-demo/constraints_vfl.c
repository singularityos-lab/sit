/* Constraints/VFL
 *
 * SitConstraintLayout allows defining constraints using a
 * compact syntax called Visual Format Language, or VFL.
 *
 * A typical example of a VFL specification looks like this:
 *
 * H:|-[button1(==button2)]-12-[button2]-|
 */

#include <glib/gi18n.h>
#include <sit/sit.h>

G_DECLARE_FINAL_TYPE (VflGrid, vfl_grid, VFL, GRID, SitWidget)

struct _VflGrid
{
  SitWidget parent_instance;

  SitWidget *button1, *button2;
  SitWidget *button3;
};

G_DEFINE_TYPE (VflGrid, vfl_grid, SIT_TYPE_WIDGET)

static void
vfl_grid_dispose (GObject *object)
{
  VflGrid *self = VFL_GRID (object);

  g_clear_pointer (&self->button1, sit_widget_unparent);
  g_clear_pointer (&self->button2, sit_widget_unparent);
  g_clear_pointer (&self->button3, sit_widget_unparent);

  G_OBJECT_CLASS (vfl_grid_parent_class)->dispose (object);
}

static void
vfl_grid_class_init (VflGridClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->dispose = vfl_grid_dispose;

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_CONSTRAINT_LAYOUT);
}

/* Layout:
 *
 *   +-----------------------------+
 *   | +-----------+ +-----------+ |
 *   | |  Child 1  | |  Child 2  | |
 *   | +-----------+ +-----------+ |
 *   | +-------------------------+ |
 *   | |         Child 3         | |
 *   | +-------------------------+ |
 *   +-----------------------------+
 *
 * Constraints:
 *
 *   super.start = child1.start - 8
 *   child1.width = child2.width
 *   child1.end = child2.start - 12
 *   child2.end = super.end - 8
 *   super.start = child3.start - 8
 *   child3.end = super.end - 8
 *   super.top = child1.top - 8
 *   super.top = child2.top - 8
 *   child1.bottom = child3.top - 12
 *   child2.bottom = child3.top - 12
 *   child3.height = child1.height
 *   child3.height = child2.height
 *   child3.bottom = super.bottom - 8
 *
 * Visual format:
 *
 *   H:|-8-[view1(==view2)-12-[view2]-8-|
 *   H:|-8-[view3]-8-|
 *   V:|-8-[view1]-12-[view3(==view1)]-8-|
 *   V:|-8-[view2]-12-[view3(==view2)]-8-|
 */
static void
build_constraints (VflGrid          *self,
                   SitConstraintLayout *manager)
{
  const char * const vfl[] = {
    "H:|-[button1(==button2)]-12-[button2]-|",
    "H:|-[button3]-|",
    "V:|-[button1]-12-[button3(==button1)]-|",
    "V:|-[button2]-12-[button3(==button2)]-|",
  };
  GError *error = NULL;

  sit_constraint_layout_add_constraints_from_description (manager, vfl, G_N_ELEMENTS (vfl),
                                                          8, 8,
                                                          &error,
                                                          "button1", self->button1,
                                                          "button2", self->button2,
                                                          "button3", self->button3,
                                                          NULL);
  if (error != NULL)
    {
      g_printerr ("VFL parsing error:\n%s", error->message);
      g_error_free (error);
    }
}

static void
vfl_grid_init (VflGrid *self)
{
  SitWidget *widget = SIT_WIDGET (self);

  self->button1 = sit_button_new_with_label ("Child 1");
  sit_widget_set_parent (self->button1, widget);
  sit_widget_set_name (self->button1, "button1");

  self->button2 = sit_button_new_with_label ("Child 2");
  sit_widget_set_parent (self->button2, widget);
  sit_widget_set_name (self->button2, "button2");

  self->button3 = sit_button_new_with_label ("Child 3");
  sit_widget_set_parent (self->button3, widget);
  sit_widget_set_name (self->button3, "button3");

  SitLayoutManager *manager = sit_widget_get_layout_manager (SIT_WIDGET (self));
  build_constraints (self, SIT_CONSTRAINT_LAYOUT (manager));
}

SitWidget *
do_constraints_vfl (SitWidget *do_widget)
{
 static SitWidget *window;

 if (!window)
   {
     SitWidget *box, *grid;

     window = sit_window_new ();
     sit_window_set_display (SIT_WINDOW (window), sit_widget_get_display (do_widget));
     sit_window_set_title (SIT_WINDOW (window), "Constraints — VFL");
     sit_window_set_default_size (SIT_WINDOW (window), 260, -1);
     g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

     box = sit_box_new (SIT_ORIENTATION_VERTICAL, 12);
     sit_window_set_child (SIT_WINDOW (window), box);

     grid = g_object_new (vfl_grid_get_type (), NULL);
     sit_widget_set_hexpand (grid, TRUE);
     sit_widget_set_vexpand (grid, TRUE);
     sit_box_append (SIT_BOX (box), grid);
   }

 if (!sit_widget_get_visible (window))
   sit_widget_set_visible (window, TRUE);
 else
   sit_window_destroy (SIT_WINDOW (window));

 return window;
}
