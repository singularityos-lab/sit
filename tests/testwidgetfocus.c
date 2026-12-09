#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

typedef struct _SitFocusWidget      SitFocusWidget;
typedef struct _SitFocusWidgetClass SitFocusWidgetClass;

#define SIT_TYPE_FOCUS_WIDGET           (sit_focus_widget_get_type ())
#define SIT_FOCUS_WIDGET(obj)           (G_TYPE_CHECK_INSTANCE_CAST(obj, SIT_TYPE_FOCUS_WIDGET, SitFocusWidget))
#define SIT_FOCUS_WIDGET_CLASS(cls)     (G_TYPE_CHECK_CLASS_CAST(cls, SIT_TYPE_FOCUS_WIDGET, SitFocusWidgetClass))
#define SIT_IS_FOCUS_WIDGET(obj)        (G_TYPE_CHECK_INSTANCE_TYPE(obj, SIT_TYPE_FOCUS_WIDGET))
#define SIT_IS_FOCUS_WIDGET_CLASS(cls)   (G_TYPE_CHECK_CLASS_TYPE(cls, SIT_TYPE_FOCUS_WIDGET))
#define SIT_FOCUS_WIDGET_GET_CLASS(obj) (G_TYPE_INSTANCE_GET_CLASS(obj, SIT_TYPE_FOCUS_WIDGET, SitFocusWidgetClass))

const char *css =
"* {"
"  transition: none; "
"}"
"focuswidget {"
"  padding: 30px;"
"  font-size: 70%;"
"}"
"focuswidget button:nth-child(1) {"
"  margin-right: 15px;"
"  margin-bottom: 15px;"
"}"
"focuswidget button:nth-child(2) {"
"  margin-left: 15px;"
"  margin-bottom: 15px;"
"}"
"focuswidget button:nth-child(3) {"
"  margin-right: 15px;"
"  margin-top: 15px;"
"}"
"focuswidget button:nth-child(4) {"
"  margin-left: 15px;"
"  margin-top: 15px;"
"}"
"focuswidget button {"
"  min-width: 80px;"
"  min-height: 80px;"
"  margin: 0px;"
"  border: 5px solid green;"
"  border-radius: 0px;"
"  padding: 10px;"
"  background-image: none;"
"  background-color: white;"
"  box-shadow: none;"
"}"
"focuswidget button:focus-visible {"
"  outline-width: 4px;"
"  outline-color: yellow;"
"}"
"focuswidget button:hover {"
"  background-color: black;"
"  color: white;"
"}"
"focuswidget button label:hover {"
"  background-color: green;"
"}"
;

struct _SitFocusWidget
{
  SitWidget parent_instance;
  double mouse_x;
  double mouse_y;

  union {
    struct {
      SitWidget *child1;
      SitWidget *child2;
      SitWidget *child3;
      SitWidget *child4;
    };
    SitWidget* children[4];
  };
};

struct _SitFocusWidgetClass
{
  SitWidgetClass parent_class;
};

GType sit_focus_widget_get_type (void) G_GNUC_CONST;


G_DEFINE_TYPE(SitFocusWidget, sit_focus_widget, SIT_TYPE_WIDGET)

static void
sit_focus_widget_size_allocate (SitWidget *widget,
                                int        width,
                                int        height,
                                int        baseline)
{
  SitFocusWidget *self = SIT_FOCUS_WIDGET (widget);
  int child_width  = width  / 2;
  int child_height = height / 2;
  SitAllocation child_alloc;

  child_alloc.x = 0;
  child_alloc.y = 0;
  child_alloc.width = child_width;
  child_alloc.height = child_height;

  sit_widget_size_allocate (self->child1, &child_alloc, -1);

  child_alloc.x += child_width;

  sit_widget_size_allocate (self->child2, &child_alloc, -1);

  child_alloc.y += child_height;

  sit_widget_size_allocate (self->child4, &child_alloc, -1);

  child_alloc.x -= child_width;

  sit_widget_size_allocate (self->child3, &child_alloc, -1);
}

static void
sit_focus_widget_measure (SitWidget      *widget,
                          SitOrientation  orientation,
                          int             for_size,
                          int            *minimum,
                          int            *natural,
                          int            *minimum_baseline,
                          int            *natural_baseline)
{
  SitFocusWidget *self = SIT_FOCUS_WIDGET (widget);
  int min, nat;
  int i;

  *minimum = 0;
  *natural = 0;

  for (i = 0; i < 4; i ++)
    {
      sit_widget_measure (self->children[i], orientation, for_size,
                          &min, &nat, NULL, NULL);

      *minimum = MAX (*minimum, min);
      *natural = MAX (*natural, nat);
    }

  *minimum *= 2;
  *natural *= 2;
}

static void
sit_focus_widget_snapshot (SitWidget *widget, SitSnapshot *snapshot)
{
  SitFocusWidget *self = SIT_FOCUS_WIDGET (widget);

  sit_widget_snapshot_child (widget, self->child1, snapshot);
  sit_widget_snapshot_child (widget, self->child2, snapshot);
  sit_widget_snapshot_child (widget, self->child3, snapshot);
  sit_widget_snapshot_child (widget, self->child4, snapshot);

  if (self->mouse_x != G_MININT && self->mouse_y != G_MININT)
    {
      PangoLayout *layout;
      char *text;
      SitAllocation alloc;
      graphene_rect_t bounds;
      SitRGBA black = {0, 0, 0, 1};

      sit_widget_get_allocation (widget, &alloc);

      /* Since event coordinates and drawing is supposed to happen in the
       * same coordinates space, this should all work out just fine. */
      bounds.origin.x = self->mouse_x;
      bounds.origin.y = -30;
      bounds.size.width = 1;
      bounds.size.height = alloc.height;
      sit_snapshot_append_color (snapshot,
                                 &black,
                                 &bounds);

      bounds.origin.x = -30;
      bounds.origin.y = self->mouse_y;
      bounds.size.width = alloc.width;
      bounds.size.height = 1;
      sit_snapshot_append_color (snapshot,
                                 &black,
                                 &bounds);

      layout = sit_widget_create_pango_layout (widget, NULL);
      text = g_strdup_printf ("%.2f×%.2f", self->mouse_x, self->mouse_y);
      pango_layout_set_text (layout, text, -1);

      sit_snapshot_render_layout (snapshot,
                                  sit_widget_get_style_context (widget),
                                  self->mouse_x + 2,
                                  self->mouse_y - 15, /* *shrug* */
                                  layout);

      g_free (text);
      g_object_unref (layout);
    }
}

static void
motion_cb (SitEventControllerMotion *controller,
           double                    x,
           double                    y,
           SitWidget                *widget)
{
  SitFocusWidget *self = SIT_FOCUS_WIDGET (widget);

  self->mouse_x = x;
  self->mouse_y = y;

  sit_widget_queue_draw (widget);
}

static void
sit_focus_widget_finalize (GObject *object)
{
  SitFocusWidget *self = SIT_FOCUS_WIDGET (object);

  sit_widget_unparent (self->child1);
  sit_widget_unparent (self->child2);
  sit_widget_unparent (self->child3);
  sit_widget_unparent (self->child4);

  G_OBJECT_CLASS (sit_focus_widget_parent_class)->finalize (object);
}

static void
sit_focus_widget_init (SitFocusWidget *self)
{
  SitEventController *controller;

  self->child1 = sit_button_new_with_label ("1");
  sit_widget_set_parent (self->child1, SIT_WIDGET (self));
  self->child2 = sit_button_new_with_label ("2");
  sit_widget_set_parent (self->child2, SIT_WIDGET (self));
  self->child3 = sit_button_new_with_label ("3");
  sit_widget_set_parent (self->child3, SIT_WIDGET (self));
  self->child4 = sit_button_new_with_label ("4");
  sit_widget_set_parent (self->child4, SIT_WIDGET (self));

  self->mouse_x = G_MININT;
  self->mouse_y = G_MININT;

  controller = sit_event_controller_motion_new ();
  g_signal_connect (controller, "motion",
		    G_CALLBACK (motion_cb), self);
  sit_widget_add_controller (SIT_WIDGET (self), controller);
}

static void
sit_focus_widget_class_init (SitFocusWidgetClass *klass)
{
  GObjectClass   *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->finalize = sit_focus_widget_finalize;

  widget_class->snapshot = sit_focus_widget_snapshot;
  widget_class->measure = sit_focus_widget_measure;
  widget_class->size_allocate = sit_focus_widget_size_allocate;

  sit_widget_class_set_css_name (widget_class, "focuswidget");
}

static void
quit_cb (SitWidget *widget,
         gpointer   user_data)
{
  gboolean *is_done = user_data;

  *is_done = TRUE;

  g_main_context_wakeup (NULL);
}

int
main(int argc, char **argv)
{
  SitWidget *window;
  SitWidget *widget;
  SitCssProvider *provider;
  gboolean done = FALSE;

  sit_init ();

  provider = sit_css_provider_new ();
  sit_css_provider_load_from_data (provider, css, -1);
  sit_style_context_add_provider_for_display (sit_display_get_default (),
                                              SIT_STYLE_PROVIDER (provider),
                                              SIT_STYLE_PROVIDER_PRIORITY_APPLICATION);

  window = sit_window_new ();
  widget = g_object_new (SIT_TYPE_FOCUS_WIDGET, NULL);

  sit_window_set_decorated (SIT_WINDOW (window), FALSE);

  sit_window_set_child (SIT_WINDOW (window), widget);
  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done);

  sit_window_present (SIT_WINDOW (window));

  while (!done)
    g_main_context_iteration (NULL, TRUE);
}
