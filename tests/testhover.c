#include <sit/sit.h>

#if 0
#define sit_event_controller_motion_new sit_drop_controller_motion_new
#define sit_event_controller_motion_contains_pointer sit_drop_controller_motion_contains_pointer
#define sit_event_controller_motion_is_pointer sit_drop_controller_motion_is_pointer
#undef SIT_EVENT_CONTROLLER_MOTION
#define SIT_EVENT_CONTROLLER_MOTION SIT_DROP_CONTROLLER_MOTION
#endif

static void
quit_cb (SitWidget *widget,
         gpointer   unused)
{
  g_main_context_wakeup (NULL);
}

static void
enter_annoy_cb (SitEventController *controller,
                double              x,
                double              y)
{
  SitWidget *widget = sit_event_controller_get_widget (controller);
  SitWindow *window = SIT_WINDOW (sit_widget_get_root (widget));

  g_print ("%15s ENTER %s %g, %g\n",
           sit_window_get_title (window),
           sit_event_controller_motion_contains_pointer (SIT_EVENT_CONTROLLER_MOTION (controller))
           ? sit_event_controller_motion_is_pointer (SIT_EVENT_CONTROLLER_MOTION (controller))
             ? "IS     "
             : "CONTAIN"
             : "       ",
           x, y);
}

static void
motion_annoy_cb (SitEventController *controller,
                 double              x,
                 double              y)
{
  SitWidget *widget = sit_event_controller_get_widget (controller);
  SitWindow *window = SIT_WINDOW (sit_widget_get_root (widget));

  g_print ("%15s MOVE  %s %g, %g\n",
           sit_window_get_title (window),
           sit_event_controller_motion_contains_pointer (SIT_EVENT_CONTROLLER_MOTION (controller))
           ? sit_event_controller_motion_is_pointer (SIT_EVENT_CONTROLLER_MOTION (controller))
             ? "IS     "
             : "CONTAIN"
             : "       ",
           x, y);
}

static void
leave_annoy_cb (SitEventController *controller)
{
  SitWidget *widget = sit_event_controller_get_widget (controller);
  SitWindow *window = SIT_WINDOW (sit_widget_get_root (widget));

  g_print ("%15s LEAVE %s\n",
           sit_window_get_title (window),
           sit_event_controller_motion_contains_pointer (SIT_EVENT_CONTROLLER_MOTION (controller))
           ? sit_event_controller_motion_is_pointer (SIT_EVENT_CONTROLLER_MOTION (controller))
             ? "IS     "
             : "CONTAIN"
             : "       ");
}

static SitEventController *
annoying_event_controller_motion_new (void)
{
  SitEventController *controller = sit_event_controller_motion_new ();

  g_signal_connect (controller, "enter", G_CALLBACK (enter_annoy_cb), NULL);
  g_signal_connect (controller, "motion", G_CALLBACK (motion_annoy_cb), NULL);
  g_signal_connect (controller, "leave", G_CALLBACK (leave_annoy_cb), NULL);

  return controller;
}

/*** TEST 1: remove()/add() ***/

static void
enter1_cb (SitEventController *controller)
{
  SitWidget *box = sit_event_controller_get_widget (controller);

  sit_box_remove (SIT_BOX (box), sit_widget_get_first_child (box));
  sit_box_append (SIT_BOX (box), sit_label_new ("HOVER!"));
}

static void
leave1_cb (SitEventController *controller)
{
  SitWidget *box = sit_event_controller_get_widget (controller);

  sit_box_remove (SIT_BOX (box), sit_widget_get_first_child (box));
  sit_box_append (SIT_BOX (box), sit_image_new_from_icon_name ("start-here"));
}

static void
test1 (void)
{
  SitWidget *win;
  SitWidget *box;
  SitEventController *controller;
  win = sit_window_new ();
  sit_window_set_default_size (SIT_WINDOW (win), 400, 300);
  sit_window_set_title (SIT_WINDOW (win), "add/remove");

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, FALSE);
  sit_window_set_child (SIT_WINDOW (win), box);
  controller = annoying_event_controller_motion_new ();
  g_signal_connect (controller, "enter", G_CALLBACK (enter1_cb), NULL);
  g_signal_connect (controller, "leave", G_CALLBACK (leave1_cb), NULL);
  sit_widget_add_controller (box, controller);

  sit_box_append (SIT_BOX (box), sit_image_new_from_icon_name ("start-here"));

  sit_window_present (SIT_WINDOW (win));

  g_signal_connect (win, "destroy", G_CALLBACK (quit_cb), NULL);
}

/*** TEST 2: hide()/show() ***/

static void
enter2_cb (SitEventController *controller)
{
  SitWidget *box = sit_event_controller_get_widget (controller);

  sit_widget_set_visible (sit_widget_get_first_child (box), FALSE);
  sit_widget_set_visible (sit_widget_get_last_child (box), TRUE);
}

static void
leave2_cb (SitEventController *controller)
{
  SitWidget *box = sit_event_controller_get_widget (controller);

  sit_widget_set_visible (sit_widget_get_first_child (box), TRUE);
  sit_widget_set_visible (sit_widget_get_last_child (box), FALSE);
}

static void
test2 (void)
{
  SitWidget *win;
  SitWidget *box;
  SitEventController *controller;
  win = sit_window_new ();
  sit_window_set_default_size (SIT_WINDOW (win), 400, 300);
  sit_window_set_title (SIT_WINDOW (win), "show/hide");

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, FALSE);
  sit_window_set_child (SIT_WINDOW (win), box);
  controller = annoying_event_controller_motion_new ();
  g_signal_connect (controller, "enter", G_CALLBACK (enter2_cb), NULL);
  g_signal_connect (controller, "leave", G_CALLBACK (leave2_cb), NULL);
  sit_widget_add_controller (box, controller);

  sit_box_append (SIT_BOX (box), sit_image_new_from_icon_name ("start-here"));
  sit_box_append (SIT_BOX (box), sit_label_new ("HOVER!"));
  sit_widget_set_visible (sit_widget_get_last_child (box), FALSE);

  sit_window_present (SIT_WINDOW (win));

  g_signal_connect (win, "destroy", G_CALLBACK (quit_cb), NULL);
}

/*** TEST 3: set_child_visible() ***/

static void
enter3_cb (SitEventController *controller)
{
  SitWidget *stack = sit_event_controller_get_widget (controller);

  sit_stack_set_visible_child_name (SIT_STACK (stack), "enter");
}

static void
leave3_cb (SitEventController *controller)
{
  SitWidget *stack = sit_event_controller_get_widget (controller);

  sit_stack_set_visible_child_name (SIT_STACK (stack), "leave");
}

static void
test3 (void)
{
  SitWidget *win;
  SitWidget *stack;
  SitEventController *controller;
  win = sit_window_new ();
  sit_window_set_default_size (SIT_WINDOW (win), 400, 300);
  sit_window_set_title (SIT_WINDOW (win), "child-visible");

  stack = sit_stack_new ();
  sit_window_set_child (SIT_WINDOW (win), stack);
  controller = annoying_event_controller_motion_new ();
  g_signal_connect (controller, "enter", G_CALLBACK (enter3_cb), NULL);
  g_signal_connect (controller, "leave", G_CALLBACK (leave3_cb), NULL);
  sit_widget_add_controller (stack, controller);

  sit_stack_add_named (SIT_STACK (stack), sit_image_new_from_icon_name ("start-here"), "leave");
  sit_stack_add_named (SIT_STACK (stack), sit_label_new ("HOVER!"), "enter");
  sit_stack_set_visible_child_name (SIT_STACK (stack), "leave");

  sit_window_present (SIT_WINDOW (win));

  g_signal_connect (win, "destroy", G_CALLBACK (quit_cb), NULL);
}

/*** TEST 4: move ***/

static void
enter4_cb (SitEventController *controller)
{
  SitWidget *fixed = sit_event_controller_get_widget (controller);

  sit_fixed_move (SIT_FIXED (fixed), sit_widget_get_first_child (fixed), -1000, -1000);
  sit_fixed_move (SIT_FIXED (fixed), sit_widget_get_last_child (fixed), 0, 0);
}

static void
leave4_cb (SitEventController *controller)
{
  SitWidget *fixed = sit_event_controller_get_widget (controller);

  sit_fixed_move (SIT_FIXED (fixed), sit_widget_get_first_child (fixed), 0, 0);
  sit_fixed_move (SIT_FIXED (fixed), sit_widget_get_last_child (fixed), -1000, -1000);
}

static void
test4 (void)
{
  SitWidget *win;
  SitWidget *fixed;
  SitEventController *controller;
  win = sit_window_new ();
  sit_window_set_default_size (SIT_WINDOW (win), 400, 300);
  sit_window_set_title (SIT_WINDOW (win), "move");

  fixed = sit_fixed_new ();
  sit_window_set_child (SIT_WINDOW (win), fixed);
  controller = annoying_event_controller_motion_new ();
  g_signal_connect (controller, "enter", G_CALLBACK (enter4_cb), NULL);
  g_signal_connect (controller, "leave", G_CALLBACK (leave4_cb), NULL);
  sit_widget_add_controller (fixed, controller);

  sit_fixed_put (SIT_FIXED (fixed), sit_image_new_from_icon_name ("start-here"), 0, 0);
  sit_fixed_put (SIT_FIXED (fixed), sit_label_new ("HOVER!"), -1000, -1000);

  sit_window_present (SIT_WINDOW (win));

  g_signal_connect (win, "destroy", G_CALLBACK (quit_cb), NULL);
}

int
main (int argc, char *argv[])
{
  SitCssProvider *provider;

  sit_init ();

  provider = sit_css_provider_new ();
  sit_css_provider_load_from_string (provider,
      ":hover {"
      "   box-shadow: inset 0px 0px 0px 1px red;"
      " }"
      " window :not(.title):hover {"
      "   background: yellow;"
      " }"
      " window :not(.title):hover * {"
      "   background: goldenrod;"
      " }");
  sit_style_context_add_provider_for_display (sit_display_get_default (), SIT_STYLE_PROVIDER (provider), 800);
  g_object_unref (provider);

  test1();
  test2();
  test3();
  test4();

  while (sit_window_list_toplevels ())
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
