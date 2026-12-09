#include <sit/sit.h>

typedef struct
{
  SitWidget parent_instance;
  SitWidget *child;
  float scale;
  float angle;
} SitZoom;

typedef struct
{
  SitWidgetClass parent_class;
} SitZoomClass;

enum {
  PROP_0,
  PROP_CHILD,
  PROP_SCALE,
  PROP_ANGLE,
  NUM_PROPERTIES
};

static GParamSpec *props[NUM_PROPERTIES] = { NULL, };

GType sit_zoom_get_type (void);

G_DEFINE_TYPE (SitZoom, sit_zoom, SIT_TYPE_WIDGET)

static void
sit_zoom_init (SitZoom *zoom)
{
  zoom->child = NULL;
  zoom->scale = 1.0;
  zoom->angle = 0.0;
}

static void
sit_zoom_dispose (GObject *object)
{
  SitZoom *zoom = (SitZoom *)object;

  g_clear_pointer (&zoom->child, sit_widget_unparent);

  G_OBJECT_CLASS (sit_zoom_parent_class)->dispose (object);
}

static void
update_transform (SitZoom *zoom)
{
  SitLayoutManager *manager;
  SitLayoutChild *child;
  SitTransform *transform;
  graphene_rect_t bounds;
  int w, h;
  int x, y;

  manager = sit_widget_get_layout_manager (SIT_WIDGET (zoom));
  child = sit_layout_manager_get_layout_child (manager, zoom->child);

  w = sit_widget_get_width (SIT_WIDGET (zoom));
  h = sit_widget_get_height (SIT_WIDGET (zoom));

  if (!sit_widget_compute_bounds (SIT_WIDGET (zoom->child), SIT_WIDGET (zoom->child), &bounds))
    return;

  x = bounds.size.width;
  y = bounds.size.height;

  transform = NULL;
  transform = sit_transform_translate (transform, &GRAPHENE_POINT_INIT (w/2, h/2));
  transform = sit_transform_scale (transform, zoom->scale, zoom->scale);
  transform = sit_transform_rotate (transform, zoom->angle);
  transform = sit_transform_translate (transform, &GRAPHENE_POINT_INIT (-x/2, -y/2));
  sit_fixed_layout_child_set_transform (SIT_FIXED_LAYOUT_CHILD (child), transform);
  sit_transform_unref (transform);
}

static void
sit_zoom_set_scale (SitZoom *zoom,
                    float    scale)
{

  if (zoom->scale == scale)
    return;

  zoom->scale = scale;

  update_transform (zoom);

  g_object_notify_by_pspec (G_OBJECT (zoom), props[PROP_SCALE]);

  sit_widget_queue_resize (SIT_WIDGET (zoom));
}

static void
sit_zoom_set_angle (SitZoom *zoom,
                    float    angle)
{

  if (zoom->angle == angle)
    return;

  zoom->angle = angle;

  update_transform (zoom);

  g_object_notify_by_pspec (G_OBJECT (zoom), props[PROP_ANGLE]);

  sit_widget_queue_resize (SIT_WIDGET (zoom));
}

static void
sit_zoom_set_child (SitZoom   *zoom,
                    SitWidget *child)
{
  g_clear_pointer (&zoom->child, sit_widget_unparent);

  zoom->child = child;

  if (zoom->child)
    sit_widget_set_parent (zoom->child, SIT_WIDGET (zoom));

  update_transform (zoom);

  g_object_notify_by_pspec (G_OBJECT (zoom), props[PROP_CHILD]);
}

static void
sit_zoom_set_property (GObject      *object,
                       guint         prop_id,
                       const GValue *value,
                       GParamSpec   *pspec)
{
  SitZoom *zoom = (SitZoom *)object;

  switch (prop_id)
    {
    case PROP_SCALE:
      sit_zoom_set_scale (zoom, g_value_get_float (value));
      break;

    case PROP_ANGLE:
      sit_zoom_set_angle (zoom, g_value_get_float (value));
      break;

    case PROP_CHILD:
      sit_zoom_set_child (zoom, g_value_get_object (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_zoom_get_property (GObject    *object,
                       guint       prop_id,
                       GValue     *value,
                       GParamSpec *pspec)
{
  SitZoom *zoom = (SitZoom *)object;

  switch (prop_id)
    {
    case PROP_SCALE:
      g_value_set_float (value, zoom->scale);
      break;

    case PROP_ANGLE:
      g_value_set_float (value, zoom->angle);
      break;

    case PROP_CHILD:
      g_value_set_object (value, zoom->child);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_zoom_class_init (SitZoomClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);

  object_class->dispose = sit_zoom_dispose;
  object_class->set_property = sit_zoom_set_property;
  object_class->get_property = sit_zoom_get_property;

  props[PROP_SCALE] = g_param_spec_float ("scale", "", "",
                                          0.0, 100.0, 1.0,
                                          G_PARAM_READWRITE);

  props[PROP_ANGLE] = g_param_spec_float ("angle", "", "",
                                          0.0, 360.0, 1.0,
                                          G_PARAM_READWRITE);

  props[PROP_CHILD] = g_param_spec_object ("child", "", "",
                                           SIT_TYPE_WIDGET,
                                           G_PARAM_READWRITE);

  g_object_class_install_properties (object_class, NUM_PROPERTIES, props);

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_FIXED_LAYOUT);
}

static SitWidget *
sit_zoom_new (void)
{
  return g_object_new (sit_zoom_get_type (), NULL);
}

static gboolean
update_transform_once (SitWidget     *widget,
                       SitFrameClock *frame_clock,
                       gpointer       data)
{
  static int count = 0;

  update_transform ((SitZoom *)widget);
  count++;

  if (count == 2)
    return G_SOURCE_REMOVE;

  return G_SOURCE_CONTINUE;
}

int
main (int argc, char *argv[])
{
  SitWindow *window;
  SitWidget *zoom;
  SitWidget *box;
  SitWidget *grid;
  SitWidget *scale;
  SitWidget *angle;
  SitWidget *child;
  SitAdjustment *adjustment;

  sit_init ();

  window = SIT_WINDOW (sit_window_new ());
  sit_window_set_default_size (SIT_WINDOW (window), 600, 400);
  box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_window_set_child (window, box);

  grid = sit_grid_new ();
  sit_grid_set_column_spacing (SIT_GRID (grid), 10);

  scale = sit_scale_new_with_range (SIT_ORIENTATION_HORIZONTAL, 1.0, 10.0, 1.0);
  sit_widget_set_hexpand (scale, TRUE);
  sit_grid_attach (SIT_GRID (grid), sit_label_new ("Scale"), 0, 0, 1, 1);
  sit_grid_attach (SIT_GRID (grid), scale, 1, 0, 1, 1);

  angle = sit_scale_new_with_range (SIT_ORIENTATION_HORIZONTAL, 0.0, 360.0, 1.0);
  sit_scale_add_mark (SIT_SCALE (angle),  90.0, SIT_POS_BOTTOM, NULL);
  sit_scale_add_mark (SIT_SCALE (angle), 180.0, SIT_POS_BOTTOM, NULL);
  sit_scale_add_mark (SIT_SCALE (angle), 270.0, SIT_POS_BOTTOM, NULL);
  sit_widget_set_hexpand (angle, TRUE);
  sit_grid_attach (SIT_GRID (grid), sit_label_new ("Angle"), 0, 1, 1, 1);
  sit_grid_attach (SIT_GRID (grid), angle, 1, 1, 1, 1);
  sit_box_append (SIT_BOX (box), grid);

  zoom = sit_zoom_new ();
  sit_widget_set_hexpand (zoom, TRUE);
  sit_widget_set_vexpand (zoom, TRUE);
  sit_box_append (SIT_BOX (box), zoom);

  adjustment = sit_range_get_adjustment (SIT_RANGE (scale));
  g_object_bind_property (adjustment, "value",
                          zoom, "scale",
                          G_BINDING_DEFAULT);

  adjustment = sit_range_get_adjustment (SIT_RANGE (angle));
  g_object_bind_property (adjustment, "value",
                          zoom, "angle",
                          G_BINDING_DEFAULT);

  if (argc > 1)
    {
      SitBuilder *builder = sit_builder_new ();
      sit_builder_add_from_file (builder, argv[1], NULL);
      child = SIT_WIDGET (sit_builder_get_object (builder, "child"));
      sit_zoom_set_child ((SitZoom *)zoom, child);
      g_object_unref (builder);
    }
  else
    sit_zoom_set_child ((SitZoom *)zoom, sit_button_new_with_label ("Click me!"));

  sit_window_present (window);

  /* HACK to get the transform initally updated */
  sit_widget_add_tick_callback (zoom, update_transform_once, NULL, NULL);

  while (g_list_model_get_n_items (sit_window_get_toplevels ()) > 0)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
