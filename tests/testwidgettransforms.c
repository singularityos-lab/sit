

#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static const char *css =
"test>button {"
"  all: unset; "
"  background-color: white;"
"  border: 30px solid teal;"
"  margin: 40px;"
"  padding: 40px;"
"}"
"test>button:hover {"
"  background-color: blue;"
"}"
"test image {"
"  background-color: purple;"
"}"
;

/* Just so we can avoid a signal */
SitWidget *transform_tester;
SitWidget *test_widget;
SitWidget *test_child;
float scale = 1;
gboolean do_picking = TRUE;

static const SitRGBA RED   = {1, 0, 0, 0.4};
static const SitRGBA GREEN = {0, 1, 0, 0.7};
static const SitRGBA BLUE  = {0, 0, 1, 0.4};
static const SitRGBA BLACK = {0, 0, 0, 1  };



/* ######################################################################### */
/* ############################## MatrixChooser ############################ */
/* ######################################################################### */


#define SIT_TYPE_MATRIX_CHOOSER (sit_matrix_chooser_get_type ())
G_DECLARE_FINAL_TYPE (SitMatrixChooser, sit_matrix_chooser, SIT, MATRIX_CHOOSER, SitWidget)

struct _SitMatrixChooser
{
  SitWidget parent_instance;
};

G_DEFINE_TYPE (SitMatrixChooser, sit_matrix_chooser, SIT_TYPE_WIDGET)

static void
sit_matrix_chooser_init (SitMatrixChooser *self)
{
}

static void
sit_matrix_chooser_class_init (SitMatrixChooserClass *klass)
{

}


/* ######################################################################### */
/* ############################# TransformTester ########################### */
/* ######################################################################### */

#define TEST_WIDGET_MIN_SIZE 100

#define SIT_TYPE_TRANSFORM_TESTER (sit_transform_tester_get_type ())
G_DECLARE_FINAL_TYPE (SitTransformTester, sit_transform_tester, SIT, TRANSFORM_TESTER, SitWidget);

struct _SitTransformTester
{
  SitWidget parent_instance;

  SitWidget *test_widget;
  int pick_increase;
};

G_DEFINE_TYPE (SitTransformTester, sit_transform_tester, SIT_TYPE_WIDGET);

static void
sit_transform_tester_measure (SitWidget      *widget,
                              SitOrientation  orientation,
                              int             for_size,
                              int            *minimum,
                              int            *natural,
                              int            *minimum_baseline,
                              int            *natural_baseline)
{
  SitTransformTester *self = (SitTransformTester *)widget;

  if (self->test_widget)
    {
      sit_widget_measure (self->test_widget, orientation, for_size,
                          minimum, natural, NULL, NULL);
    }
}

static void
sit_transform_tester_size_allocate (SitWidget  *widget,
                                    int         width,
                                    int         height,
                                    int         baseline)
{
  SitTransformTester *self = (SitTransformTester *)widget;
  SitTransform *global_transform;
  int w, h;

  if (!self->test_widget)
    return;

  scale += 2.5f;

  sit_widget_measure (self->test_widget, SIT_ORIENTATION_HORIZONTAL, -1,
                      &w, NULL, NULL, NULL);
  sit_widget_measure (self->test_widget, SIT_ORIENTATION_VERTICAL, w,
                      &h, NULL, NULL, NULL);

  g_message ("%s: %d, %d", __FUNCTION__, w, h);

  global_transform = NULL;

  global_transform = sit_transform_translate (global_transform, &GRAPHENE_POINT_INIT (width / 2.0f, height / 2.0f));
  global_transform = sit_transform_rotate (global_transform, scale);
  global_transform = sit_transform_translate (global_transform, &GRAPHENE_POINT_INIT (-w / 2.0f, -h / 2.0f));

  sit_widget_allocate (self->test_widget,
                       w, h,
                       -1,
                       global_transform);
}

static void
sit_transform_tester_snapshot (SitWidget   *widget,
                               SitSnapshot *snapshot)
{
  SitTransformTester *self = (SitTransformTester *)widget;
  const int width = sit_widget_get_width (widget);
  const int height = sit_widget_get_height (widget);
  const int inc = self->pick_increase;
  graphene_rect_t child_bounds;
  graphene_rect_t self_bounds;
  int x, y;

  SIT_WIDGET_CLASS (sit_transform_tester_parent_class)->snapshot (widget, snapshot);

  if (!do_picking ||
      !sit_widget_compute_bounds (self->test_widget, widget, &child_bounds) ||
      !sit_widget_compute_bounds (self->test_widget, self->test_widget, &self_bounds))
    return;

  {
    const struct {
      graphene_point_t coords;
      SitRGBA color;
    } points[4] = {
      { self_bounds.origin, {1, 0, 0, 1} },
      { GRAPHENE_POINT_INIT (self_bounds.origin.x + self_bounds.size.width, self_bounds.origin.y), {0, 1, 0, 1} },
      { GRAPHENE_POINT_INIT (self_bounds.origin.x + self_bounds.size.width, self_bounds.origin.y + self_bounds.size.height), {0, 0, 1, 1} },
      { GRAPHENE_POINT_INIT (self_bounds.origin.x, self_bounds.origin.y + self_bounds.size.height), {1, 0, 1, 1} }
    };

    for (x = 0; x < G_N_ELEMENTS (points); x ++)
      {
        double px, py;

        sit_widget_translate_coordinates (self->test_widget, widget,
                                          points[x].coords.x, points[x].coords.y,
                                          &px, &py);

        sit_snapshot_append_color (snapshot, &points[x].color,
                                   &GRAPHENE_RECT_INIT (px, py,
                                                        4,
                                                        4));
      }
  }

  /* Now add custom drawing */
  for (x = 0; x < width; x += inc)
    {
      for (y = 0; y < height; y += inc)
        {
          const float px = x;
          const float py = y;
          SitWidget *picked;
#if 1
          picked = sit_widget_pick (widget, px, py, SIT_PICK_DEFAULT);
#else
          {
            int dx, dy;
            sit_widget_translate_coordinates (widget, self->test_widget, px, py, &dx, &dy);
            picked = sit_widget_pick (self->test_widget, dx, dy, SIT_PICK_DEFAULT);
          }
#endif

          if (picked == self->test_widget)
            sit_snapshot_append_color (snapshot, &GREEN,
                                       &GRAPHENE_RECT_INIT (px - (inc / 2), py - (inc / 2), inc, inc));
          else if (picked == test_child)
            sit_snapshot_append_color (snapshot, &BLUE,
                                       &GRAPHENE_RECT_INIT (px - (inc / 2), py - (inc / 2), inc, inc));

          else
            sit_snapshot_append_color (snapshot, &RED,
                                       &GRAPHENE_RECT_INIT (px - (inc / 2), py - (inc / 2), inc, inc));
        }
    }

  sit_snapshot_append_color (snapshot, &BLACK,
                             &GRAPHENE_RECT_INIT (child_bounds.origin.x,
                                                  child_bounds.origin.y,
                                                  child_bounds.size.width,
                                                  1));

  sit_snapshot_append_color (snapshot, &BLACK,
                             &GRAPHENE_RECT_INIT (child_bounds.origin.x + child_bounds.size.width,
                                                  child_bounds.origin.y,
                                                  1,
                                                  child_bounds.size.height));

  sit_snapshot_append_color (snapshot, &BLACK,
                             &GRAPHENE_RECT_INIT (child_bounds.origin.x,
                                                  child_bounds.origin.y + child_bounds.size.height,
                                                  child_bounds.size.width,
                                                  1));

  sit_snapshot_append_color (snapshot, &BLACK,
                             &GRAPHENE_RECT_INIT (child_bounds.origin.x,
                                                  child_bounds.origin.y,
                                                  1,
                                                  child_bounds.size.height));
}

static void
sit_transform_tester_init (SitTransformTester *self)
{
  self->pick_increase = 4;
}

static void
sit_transform_tester_class_init (SitTransformTesterClass *klass)
{
  SitWidgetClass *widget_class = (SitWidgetClass *)klass;

  widget_class->measure = sit_transform_tester_measure;
  widget_class->size_allocate = sit_transform_tester_size_allocate;
  widget_class->snapshot = sit_transform_tester_snapshot;

  sit_widget_class_set_css_name (widget_class, "test");
}

static gboolean
tick_cb (SitWidget     *widget,
         SitFrameClock *frame_clock,
         gpointer       user_data)
{
  sit_widget_queue_allocate (widget);

  return G_SOURCE_CONTINUE;
}

static void
sit_transform_tester_set_test_widget (SitTransformTester *self,
                                      SitWidget          *widget)
{
  g_assert (!self->test_widget);

  self->test_widget = widget;
  sit_widget_set_parent (widget, (SitWidget *)self);

  sit_widget_add_tick_callback (SIT_WIDGET (self), tick_cb, NULL, NULL);
}

static void
toggled_cb (SitToggleButton *source,
            gpointer         user_data)
{
  do_picking = sit_toggle_button_get_active (source);
}

static void
quit_cb (SitWidget *widget,
         gpointer   data)
{
  gboolean *done = data;

  *done = TRUE;

  g_main_context_wakeup (NULL);
}

int
main (int argc, char **argv)
{
  SitWidget *window;
  SitWidget *matrix_chooser;
  SitWidget *box;
  SitWidget *titlebar;
  SitWidget *toggle_button;
  SitCssProvider *provider;
  gboolean done = FALSE;

  sit_init ();

  provider = sit_css_provider_new ();
  sit_css_provider_load_from_data (provider, css, -1);
  sit_style_context_add_provider_for_display (sit_display_get_default (),
                                              SIT_STYLE_PROVIDER (provider),
                                              SIT_STYLE_PROVIDER_PRIORITY_APPLICATION);

  window = sit_window_new ();
  matrix_chooser = g_object_new (SIT_TYPE_MATRIX_CHOOSER, NULL);
  transform_tester = g_object_new (SIT_TYPE_TRANSFORM_TESTER, NULL);
  box = sit_box_new (SIT_ORIENTATION_VERTICAL, 12);
  titlebar = sit_header_bar_new ();

  sit_window_set_titlebar (SIT_WINDOW (window), titlebar);

  toggle_button = sit_toggle_button_new ();
  sit_button_set_label (SIT_BUTTON (toggle_button), "Picking");
  sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (toggle_button), do_picking);
  g_signal_connect (toggle_button, "toggled", G_CALLBACK (toggled_cb), NULL);
  sit_header_bar_pack_start (SIT_HEADER_BAR (titlebar), toggle_button);

  test_widget = sit_button_new ();
  sit_widget_set_size_request (test_widget, TEST_WIDGET_MIN_SIZE, TEST_WIDGET_MIN_SIZE);
  sit_widget_set_halign (test_widget, SIT_ALIGN_CENTER);
  sit_widget_set_valign (test_widget, SIT_ALIGN_CENTER);


  test_child = sit_image_new_from_icon_name ("weather-clear");
  sit_widget_set_halign (test_child, SIT_ALIGN_CENTER);
  sit_widget_set_valign (test_child, SIT_ALIGN_CENTER);
  sit_widget_set_size_request (test_child, TEST_WIDGET_MIN_SIZE / 2, TEST_WIDGET_MIN_SIZE / 2);
  sit_button_set_child (SIT_BUTTON (test_widget), test_child);


  sit_transform_tester_set_test_widget (SIT_TRANSFORM_TESTER (transform_tester), test_widget);

  sit_widget_set_vexpand (transform_tester, TRUE);
  sit_box_append (SIT_BOX (box), transform_tester);
  sit_box_append (SIT_BOX (box), matrix_chooser);
  sit_window_set_child (SIT_WINDOW (window), box);

  sit_window_set_default_size ((SitWindow *)window, 200, 200);
  g_signal_connect (window, "close-request", G_CALLBACK (quit_cb), &done);
  sit_window_present (SIT_WINDOW (window));

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
