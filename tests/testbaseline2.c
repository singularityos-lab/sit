#include <sit/sit.h>

#define BASELINE_TYPE_WIDGET (baseline_widget_get_type ())
G_DECLARE_FINAL_TYPE (BaselineWidget, baseline_widget, BASELINE, WIDGET, SitWidget)

enum
{
  PROP_ABOVE = 1,
  PROP_BELOW,
  PROP_ACROSS
};

struct _BaselineWidget
{
  SitWidget parent_instance;

  int above, below, across;
};

struct _BaselineWidgetClass
{
  SitWidgetClass parent_class;
};

G_DEFINE_TYPE (BaselineWidget, baseline_widget, SIT_TYPE_WIDGET)

static void
baseline_widget_init (BaselineWidget *self)
{
}

static void
baseline_widget_set_property (GObject      *object,
                              guint         prop_id,
                              const GValue *value,
                              GParamSpec   *pspec)
{
  BaselineWidget *self = BASELINE_WIDGET (object);

  switch (prop_id)
    {
    case PROP_ABOVE:
      self->above = g_value_get_int (value);
      sit_widget_queue_resize (SIT_WIDGET (object));
      break;

    case PROP_BELOW:
      self->below = g_value_get_int (value);
      sit_widget_queue_resize (SIT_WIDGET (object));
      break;

    case PROP_ACROSS:
      self->across = g_value_get_int (value);
      sit_widget_queue_resize (SIT_WIDGET (object));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
baseline_widget_get_property (GObject     *object,
                              guint        prop_id,
                              GValue      *value,
                              GParamSpec  *pspec)
{
  BaselineWidget *self = BASELINE_WIDGET (object);

  switch (prop_id)
    {
    case PROP_ABOVE:
      g_value_set_int (value, self->above);
      break;

    case PROP_BELOW:
      g_value_set_int (value, self->below);
      break;

    case PROP_ACROSS:
      g_value_set_int (value, self->across);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
baseline_widget_measure (SitWidget      *widget,
                         SitOrientation  orientation,
                         int             for_size,
                         int            *minimum,
                         int            *natural,
                         int            *minimum_baseline,
                         int            *natural_baseline)
{
  BaselineWidget *self = BASELINE_WIDGET (widget);

  if (orientation == SIT_ORIENTATION_VERTICAL)
    {
      if (self->below >= 0)
        {
          *minimum = *natural = self->above + self->below;
          *minimum_baseline = *natural_baseline = self->above;
        }
      else
        {
          *minimum = *natural = self->above;
          *minimum_baseline = *natural_baseline = -1;
        }
    }
  else
    {
      *minimum = *natural = self->across;
      *minimum_baseline = *natural_baseline = -1;
    }
}

static void
baseline_widget_snapshot (SitWidget   *widget,
                          SitSnapshot *snapshot)
{
  BaselineWidget *self = BASELINE_WIDGET (widget);
  int height, baseline;
  graphene_rect_t bounds;
  float widths[4];
  GdkRGBA colors[4];
  GskRoundedRect outline;

  height = sit_widget_get_height (widget);
  baseline = sit_widget_get_baseline (widget);

  sit_snapshot_save (snapshot);

  if (baseline > -1)
    {
      int y;
      if (self->below >= 0)
        y = MAX (baseline - self->above, 0);
      else
        y = CLAMP (baseline - self->above / 2, 0, height - self->above);
      sit_snapshot_translate (snapshot, &GRAPHENE_POINT_INIT (0, y));
    }

  bounds.origin.x = 0;
  bounds.origin.y = 0;
  bounds.size.width = self->across;
  bounds.size.height = self->above;

  if (self->below >= 0)
    sit_snapshot_append_color (snapshot, &(GdkRGBA){1, 1, 0, 0.2}, &bounds);
  else
    sit_snapshot_append_color (snapshot, &(GdkRGBA){0, 1, 0, 0.2}, &bounds);

  outline = GSK_ROUNDED_RECT_INIT (0, 0, self->across, self->above);
  for (int i = 0; i < 4; i++)
    {
      widths[i] = 1.;
      gdk_rgba_parse (&colors[i], "black");
    }

  sit_snapshot_append_border (snapshot, &outline, widths, colors);

  sit_snapshot_restore (snapshot);

  if (self->below >= 0)
    {
      sit_snapshot_save (snapshot);

      if (baseline > -1)
        sit_snapshot_translate (snapshot, &GRAPHENE_POINT_INIT (0, baseline));
      else
        sit_snapshot_translate (snapshot, &GRAPHENE_POINT_INIT (0, self->above));
      bounds.origin.x = 0;
      bounds.origin.y = 0;
      bounds.size.width = self->across;
      bounds.size.height = self->below;
      sit_snapshot_append_color (snapshot, &(GdkRGBA){0, 0, 1, 0.2}, &bounds);

      outline = GSK_ROUNDED_RECT_INIT (0, 0, self->across, self->below);
      for (int i = 0; i < 4; i++)
        {
          widths[i] = 1.;
          gdk_rgba_parse (&colors[i], "black");
        }

      sit_snapshot_append_border (snapshot, &outline, widths, colors);

      sit_snapshot_restore (snapshot);
    }
}


static void
baseline_widget_class_init (BaselineWidgetClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);

  object_class->set_property = baseline_widget_set_property;
  object_class->get_property = baseline_widget_get_property;

  widget_class->snapshot = baseline_widget_snapshot;
  widget_class->measure = baseline_widget_measure;

  g_object_class_install_property (object_class, PROP_ABOVE,
    g_param_spec_int ("above", NULL, NULL, 0, G_MAXINT, 0, G_PARAM_READWRITE));
  g_object_class_install_property (object_class, PROP_BELOW,
    g_param_spec_int ("below", NULL, NULL, -1, G_MAXINT, 0, G_PARAM_READWRITE));
  g_object_class_install_property (object_class, PROP_ACROSS,
    g_param_spec_int ("across", NULL, NULL, 0, G_MAXINT, 0, G_PARAM_READWRITE));
}

static SitWidget *
baseline_widget_new (int above, int below, int across)
{
  return g_object_new (BASELINE_TYPE_WIDGET,
                       "above", above,
                       "below", below,
                       "across", across,
                       "valign", SIT_ALIGN_BASELINE_CENTER,
                       NULL);
}

int
main (int argc, char *argv[])
{
  SitWidget *window, *header;
  SitWidget *stack, *switcher;
  SitWidget *box, *box1;
  SitWidget *grid;
  SitWidget *child;

  sit_init ();

  window = sit_window_new ();

  header = sit_header_bar_new ();
  sit_window_set_titlebar (SIT_WINDOW (window), header);

  stack = sit_stack_new ();
  sit_window_set_child (SIT_WINDOW (window), stack);

  switcher = sit_stack_switcher_new ();
  sit_stack_switcher_set_stack (SIT_STACK_SWITCHER (switcher), SIT_STACK (stack));

  sit_header_bar_set_title_widget (SIT_HEADER_BAR (header), switcher);

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 20);
  sit_widget_set_margin_top (box, 20);
  sit_widget_set_margin_bottom (box, 20);
  sit_widget_set_margin_start (box, 20);
  sit_widget_set_margin_end (box, 20);
  sit_widget_set_valign (box, SIT_ALIGN_BASELINE_CENTER);

  sit_stack_add_titled (SIT_STACK (stack), box, "boxes", "Boxes");

  box1 = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_widget_set_halign (box1, SIT_ALIGN_FILL);
  sit_widget_set_valign (box1, SIT_ALIGN_BASELINE_CENTER);
  sit_widget_set_hexpand (box1, TRUE);

  child = baseline_widget_new (20, 10, 20);
  sit_box_append (SIT_BOX (box1), child);

  child = baseline_widget_new (5, 20, 20);
  sit_box_append (SIT_BOX (box1), child);

  child = baseline_widget_new (25, -1, 20);
  sit_box_append (SIT_BOX (box1), child);

  child = baseline_widget_new (25, 20, 30);
  sit_box_append (SIT_BOX (box1), child);

  sit_box_append (SIT_BOX (box), box1);

  box1 = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_widget_set_halign (box1, SIT_ALIGN_FILL);
  sit_widget_set_valign (box1, SIT_ALIGN_BASELINE_CENTER);
  sit_widget_set_hexpand (box1, TRUE);

  child = baseline_widget_new (10, 15, 10);
  sit_box_append (SIT_BOX (box1), child);

  child = baseline_widget_new (80, -1, 20);
  sit_box_append (SIT_BOX (box1), child);

  child = baseline_widget_new (60, 15, 20);
  sit_box_append (SIT_BOX (box1), child);

  child = baseline_widget_new (5, 10, 30);
  sit_box_append (SIT_BOX (box1), child);

  sit_box_append (SIT_BOX (box), box1);

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 20);
  sit_widget_set_margin_top (box, 20);
  sit_widget_set_margin_bottom (box, 20);
  sit_widget_set_margin_start (box, 20);
  sit_widget_set_margin_end (box, 20);
  sit_widget_set_valign (box, SIT_ALIGN_BASELINE_CENTER);

  grid = sit_grid_new ();
  sit_widget_set_valign (grid, SIT_ALIGN_BASELINE_CENTER);
  sit_widget_set_hexpand (grid, TRUE);

  child = baseline_widget_new (20, 10, 20);
  sit_grid_attach (SIT_GRID (grid), child, 0, 0, 1, 1);

  child = baseline_widget_new (5, 20, 20);
  sit_grid_attach (SIT_GRID (grid), child, 1, 0, 1, 1);

  child = baseline_widget_new (25, -1, 20);
  sit_grid_attach (SIT_GRID (grid), child, 0, 1, 1, 1);

  child = baseline_widget_new (25, 20, 30);
  sit_grid_attach (SIT_GRID (grid), child, 1, 1, 1, 1);

  sit_box_append (SIT_BOX (box), grid);

  grid = sit_grid_new ();
  sit_widget_set_valign (grid, SIT_ALIGN_BASELINE_CENTER);
  sit_widget_set_hexpand (grid, TRUE);

  child = baseline_widget_new (10, 15, 10);
  sit_grid_attach (SIT_GRID (grid), child, 0, 0, 1, 1);

  child = baseline_widget_new (80, -1, 20);
  sit_grid_attach (SIT_GRID (grid), child, 1, 0, 1, 1);

  child = baseline_widget_new (60, 15, 20);
  sit_grid_attach (SIT_GRID (grid), child, 0, 1, 1, 1);

  child = baseline_widget_new (5, 10, 30);
  sit_grid_attach (SIT_GRID (grid), child, 1, 1, 1, 1);

  sit_box_append (SIT_BOX (box), grid);

  sit_stack_add_titled (SIT_STACK (stack), box, "grids", "Grids");

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 20);
  sit_widget_set_margin_top (box, 20);
  sit_widget_set_margin_bottom (box, 20);
  sit_widget_set_margin_start (box, 20);
  sit_widget_set_margin_end (box, 20);
  sit_widget_set_valign (box, SIT_ALIGN_BASELINE_CENTER);

  child = baseline_widget_new (60, 15, 20);
  sit_box_append (SIT_BOX (box), child);

  child = sit_label_new ("Label");
  sit_widget_set_valign (child, SIT_ALIGN_BASELINE_CENTER);
  sit_box_append (SIT_BOX (box), child);

  child = sit_entry_new ();
  sit_editable_set_text (SIT_EDITABLE (child), "Entry");
  sit_editable_set_width_chars (SIT_EDITABLE (child), 10);
  sit_widget_set_valign (child, SIT_ALIGN_BASELINE_CENTER);
  sit_box_append (SIT_BOX (box), child);

  child = sit_password_entry_new ();
  sit_editable_set_text (SIT_EDITABLE (child), "Password");
  sit_editable_set_width_chars (SIT_EDITABLE (child), 10);
  sit_widget_set_valign (child, SIT_ALIGN_BASELINE_CENTER);
  sit_box_append (SIT_BOX (box), child);

  child = sit_spin_button_new_with_range (0, 100, 1);
  sit_widget_set_valign (child, SIT_ALIGN_BASELINE_CENTER);
  sit_box_append (SIT_BOX (box), child);

  child = sit_spin_button_new_with_range (0, 100, 1);
  sit_orientable_set_orientation (SIT_ORIENTABLE (child), SIT_ORIENTATION_VERTICAL);
  sit_widget_set_valign (child, SIT_ALIGN_BASELINE_CENTER);
  sit_box_append (SIT_BOX (box), child);

  child = sit_switch_new ();
  sit_widget_set_valign (child, SIT_ALIGN_BASELINE_CENTER);
  sit_box_append (SIT_BOX (box), child);

  child = sit_scale_new_with_range (SIT_ORIENTATION_HORIZONTAL, 0, 100, 1);
  sit_widget_set_size_request (child, 100, -1);
  //sit_scale_add_mark (SIT_SCALE (child), 50, SIT_POS_BOTTOM, "50");
  sit_widget_set_valign (child, SIT_ALIGN_BASELINE_CENTER);
  sit_box_append (SIT_BOX (box), child);

  sit_stack_add_titled (SIT_STACK (stack), box, "controls", "Controls");

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 20);
  sit_widget_set_margin_top (box, 20);
  sit_widget_set_margin_bottom (box, 20);
  sit_widget_set_margin_start (box, 20);
  sit_widget_set_margin_end (box, 20);
  sit_widget_set_valign (box, SIT_ALIGN_BASELINE_CENTER);

  child = baseline_widget_new (60, 15, 20);
  sit_widget_set_hexpand (child, TRUE);
  sit_box_append (SIT_BOX (box), child);

  child = sit_label_new ("Label");
  sit_widget_set_hexpand (child, TRUE);
  sit_widget_set_valign (child, SIT_ALIGN_BASELINE_CENTER);
  sit_box_append (SIT_BOX (box), child);

  child = sit_label_new ("Two\nlines");
  sit_widget_set_hexpand (child, TRUE);
  sit_widget_set_valign (child, SIT_ALIGN_BASELINE_CENTER);
  sit_box_append (SIT_BOX (box), child);

  child = sit_label_new ("<span size='large'>Large</span>");
  sit_widget_set_hexpand (child, TRUE);
  sit_label_set_use_markup (SIT_LABEL (child), TRUE);
  sit_widget_set_valign (child, SIT_ALIGN_BASELINE_CENTER);
  sit_box_append (SIT_BOX (box), child);

  child = sit_label_new ("<span size='xx-large'>Huge</span>");
  sit_widget_set_hexpand (child, TRUE);
  sit_label_set_use_markup (SIT_LABEL (child), TRUE);
  sit_widget_set_valign (child, SIT_ALIGN_BASELINE_CENTER);
  sit_box_append (SIT_BOX (box), child);

  child = sit_label_new ("<span underline='double'>Underlined</span>");
  sit_widget_set_hexpand (child, TRUE);
  sit_label_set_use_markup (SIT_LABEL (child), TRUE);
  sit_widget_set_valign (child, SIT_ALIGN_BASELINE_CENTER);
  sit_box_append (SIT_BOX (box), child);

  child = sit_label_new ("♥️");
  sit_widget_set_hexpand (child, TRUE);
  sit_widget_set_valign (child, SIT_ALIGN_BASELINE_CENTER);
  sit_box_append (SIT_BOX (box), child);

  child = sit_image_new_from_icon_name ("edit-copy-symbolic");
  sit_widget_set_hexpand (child, TRUE);
  sit_widget_set_valign (child, SIT_ALIGN_BASELINE_CENTER);
  sit_box_append (SIT_BOX (box), child);

  sit_stack_add_titled (SIT_STACK (stack), box, "labels", "Labels");

  sit_window_present (SIT_WINDOW (window));

  while (g_list_model_get_n_items (sit_window_get_toplevels ()) > 0)
    g_main_context_iteration (NULL, FALSE);

  return 0;
}
