/* Constraints/Interactive Constraints
 * #Keywords: SitConstraintLayout
 *
 * This example shows how constraints can be updated during user interaction.
 * The vertical edge between the buttons can be dragged with the mouse.
 */

#include <glib/gi18n.h>
#include <sit/sit.h>

G_DECLARE_FINAL_TYPE (InteractiveGrid, interactive_grid, INTERACTIVE, GRID, SitWidget)

struct _InteractiveGrid
{
  SitWidget parent_instance;

  SitWidget *button1, *button2;
  SitWidget *button3;
  SitConstraintGuide *guide;
  SitConstraint *constraint;
};

G_DEFINE_TYPE (InteractiveGrid, interactive_grid, SIT_TYPE_WIDGET)

static void
interactive_grid_dispose (GObject *object)
{
  InteractiveGrid *self = INTERACTIVE_GRID (object);

  g_clear_pointer (&self->button1, sit_widget_unparent);
  g_clear_pointer (&self->button2, sit_widget_unparent);
  g_clear_pointer (&self->button3, sit_widget_unparent);

  G_OBJECT_CLASS (interactive_grid_parent_class)->dispose (object);
}

static void
interactive_grid_class_init (InteractiveGridClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->dispose = interactive_grid_dispose;

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_CONSTRAINT_LAYOUT);
}

static void
build_constraints (InteractiveGrid          *self,
                   SitConstraintLayout *manager)
{
  self->guide = g_object_new (SIT_TYPE_CONSTRAINT_GUIDE, NULL);
  sit_constraint_layout_add_guide (manager, self->guide);

  sit_constraint_layout_add_constraint (manager,
    sit_constraint_new_constant (SIT_CONSTRAINT_TARGET (self->guide),
                        SIT_CONSTRAINT_ATTRIBUTE_WIDTH,
                        SIT_CONSTRAINT_RELATION_EQ,
                        0.0,
                        SIT_CONSTRAINT_STRENGTH_REQUIRED));

  sit_constraint_layout_add_constraint (manager,
    sit_constraint_new (NULL,
                        SIT_CONSTRAINT_ATTRIBUTE_START,
                        SIT_CONSTRAINT_RELATION_EQ,
                        SIT_CONSTRAINT_TARGET (self->button1),
                        SIT_CONSTRAINT_ATTRIBUTE_START,
                        1.0,
                        -8.0,
                        SIT_CONSTRAINT_STRENGTH_REQUIRED));
  sit_constraint_layout_add_constraint (manager,
    sit_constraint_new (SIT_CONSTRAINT_TARGET (self->button1),
                        SIT_CONSTRAINT_ATTRIBUTE_END,
                        SIT_CONSTRAINT_RELATION_EQ,
                        SIT_CONSTRAINT_TARGET (self->guide),
                        SIT_CONSTRAINT_ATTRIBUTE_START,
                        1.0,
                        0.0,
                        SIT_CONSTRAINT_STRENGTH_REQUIRED));
  sit_constraint_layout_add_constraint (manager,
    sit_constraint_new (SIT_CONSTRAINT_TARGET (self->button2),
                        SIT_CONSTRAINT_ATTRIBUTE_START,
                        SIT_CONSTRAINT_RELATION_EQ,
                        SIT_CONSTRAINT_TARGET (self->guide),
                        SIT_CONSTRAINT_ATTRIBUTE_END,
                        1.0,
                        0.0,
                        SIT_CONSTRAINT_STRENGTH_REQUIRED));
  sit_constraint_layout_add_constraint (manager,
    sit_constraint_new (SIT_CONSTRAINT_TARGET (self->button2),
                        SIT_CONSTRAINT_ATTRIBUTE_END,
                        SIT_CONSTRAINT_RELATION_EQ,
                        NULL,
                        SIT_CONSTRAINT_ATTRIBUTE_END,
                        1.0,
                        -8.0,
                        SIT_CONSTRAINT_STRENGTH_REQUIRED));
  sit_constraint_layout_add_constraint (manager,
    sit_constraint_new (NULL,
                        SIT_CONSTRAINT_ATTRIBUTE_START,
                        SIT_CONSTRAINT_RELATION_EQ,
                        SIT_CONSTRAINT_TARGET (self->button3),
                        SIT_CONSTRAINT_ATTRIBUTE_START,
                        1.0,
                        -8.0,
                        SIT_CONSTRAINT_STRENGTH_REQUIRED));

  sit_constraint_layout_add_constraint (manager,
    sit_constraint_new (SIT_CONSTRAINT_TARGET (self->button3),
                        SIT_CONSTRAINT_ATTRIBUTE_END,
                        SIT_CONSTRAINT_RELATION_EQ,
                        SIT_CONSTRAINT_TARGET (self->guide),
                        SIT_CONSTRAINT_ATTRIBUTE_START,
                        1.0,
                        0.0,
                        SIT_CONSTRAINT_STRENGTH_REQUIRED));

  sit_constraint_layout_add_constraint (manager,
    sit_constraint_new (NULL,
                        SIT_CONSTRAINT_ATTRIBUTE_TOP,
                        SIT_CONSTRAINT_RELATION_EQ,
                        SIT_CONSTRAINT_TARGET (self->button1),
                        SIT_CONSTRAINT_ATTRIBUTE_TOP,
                        1.0,
                        -8.0,
                        SIT_CONSTRAINT_STRENGTH_REQUIRED));
  sit_constraint_layout_add_constraint (manager,
    sit_constraint_new (SIT_CONSTRAINT_TARGET (self->button2),
                        SIT_CONSTRAINT_ATTRIBUTE_TOP,
                        SIT_CONSTRAINT_RELATION_EQ,
                        SIT_CONSTRAINT_TARGET (self->button1),
                        SIT_CONSTRAINT_ATTRIBUTE_BOTTOM,
                        1.0,
                        0.0,
                        SIT_CONSTRAINT_STRENGTH_REQUIRED));
  sit_constraint_layout_add_constraint (manager,
    sit_constraint_new (SIT_CONSTRAINT_TARGET (self->button3),
                        SIT_CONSTRAINT_ATTRIBUTE_TOP,
                        SIT_CONSTRAINT_RELATION_EQ,
                        SIT_CONSTRAINT_TARGET (self->button2),
                        SIT_CONSTRAINT_ATTRIBUTE_BOTTOM,
                        1.0,
                        0.0,
                        SIT_CONSTRAINT_STRENGTH_REQUIRED));
  sit_constraint_layout_add_constraint (manager,
    sit_constraint_new (SIT_CONSTRAINT_TARGET (self->button3),
                        SIT_CONSTRAINT_ATTRIBUTE_BOTTOM,
                        SIT_CONSTRAINT_RELATION_EQ,
                        NULL,
                        SIT_CONSTRAINT_ATTRIBUTE_BOTTOM,
                        1.0,
                        -8.0,
                        SIT_CONSTRAINT_STRENGTH_REQUIRED));
}

static void
drag_cb (SitGestureDrag  *drag,
         double           offset_x,
         double           offset_y,
         InteractiveGrid *self)
{
  SitConstraintLayout *layout = SIT_CONSTRAINT_LAYOUT (sit_widget_get_layout_manager (SIT_WIDGET (self)));
  double x, y;

  if (self->constraint)
    {
      sit_constraint_layout_remove_constraint (layout, self->constraint);
      g_clear_object (&self->constraint);
    }

  sit_gesture_drag_get_start_point (drag, &x, &y);
  self->constraint = sit_constraint_new_constant (SIT_CONSTRAINT_TARGET (self->guide),
                                                  SIT_CONSTRAINT_ATTRIBUTE_LEFT,
                                                  SIT_CONSTRAINT_RELATION_EQ,
                                                  x + offset_x,
                                                  SIT_CONSTRAINT_STRENGTH_REQUIRED);
  sit_constraint_layout_add_constraint (layout, g_object_ref (self->constraint));
  sit_widget_queue_allocate (SIT_WIDGET (self));
}

static void
interactive_grid_init (InteractiveGrid *self)
{
  SitWidget *widget = SIT_WIDGET (self);
  SitGesture *drag;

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

  drag = sit_gesture_drag_new ();
  g_signal_connect (drag, "drag-update", G_CALLBACK (drag_cb), self);
  sit_widget_add_controller (SIT_WIDGET (self), SIT_EVENT_CONTROLLER (drag));
}

SitWidget *
do_constraints_interactive (SitWidget *do_widget)
{
 static SitWidget *window;

 if (!window)
   {
     SitWidget *box, *grid;

     window = sit_window_new ();
     sit_window_set_display (SIT_WINDOW (window), sit_widget_get_display (do_widget));
     sit_window_set_title (SIT_WINDOW (window), "Interactive Constraints");
     sit_window_set_default_size (SIT_WINDOW (window), 260, -1);
     g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

     box = sit_box_new (SIT_ORIENTATION_VERTICAL, 12);
     sit_window_set_child (SIT_WINDOW (window), box);

     grid = g_object_new (interactive_grid_get_type (), NULL);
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
