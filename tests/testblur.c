
#include <sit/sit.h>



struct _SitBlurBox
{
  SitBox parent_instance;

  double radius;
};
typedef struct _SitBlurBox SitBlurBox;

struct _SitBlurBoxClass
{
  SitBoxClass parent_class;
};
typedef struct _SitBlurBoxClass SitBlurBoxClass;

static GType sit_blur_box_get_type (void);
G_DEFINE_TYPE (SitBlurBox, sit_blur_box, SIT_TYPE_BOX)


static void
snapshot_blur (SitWidget   *widget,
               SitSnapshot *snapshot)
{
  SitBlurBox *box = (SitBlurBox *) widget;

  sit_snapshot_push_blur (snapshot, box->radius);

  SIT_WIDGET_CLASS (sit_blur_box_parent_class)->snapshot (widget, snapshot);

  sit_snapshot_pop (snapshot);
}


static void
sit_blur_box_init (SitBlurBox *box) {
  box->radius = 0;
}

static void
sit_blur_box_class_init (SitBlurBoxClass *klass)
{
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  widget_class->snapshot = snapshot_blur;
}

static void
value_changed_cb (SitRange *range,
                  gpointer  user_data)
{
  SitBlurBox *box = user_data;
  double value = sit_range_get_value (range);

  box->radius = value;
  sit_widget_queue_draw (SIT_WIDGET (box));
}

static void
value_changed_cb2 (SitRange *range,
                   gpointer  user_data)
{
  SitLabel *label = user_data;
  double value = sit_range_get_value (range);
  char *text;

  text = g_strdup_printf ("%.2f", value);
  sit_label_set_label (label, text);
  g_free (text);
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
  SitWidget *blur_box;
  SitWidget *scale;
  SitWidget *value_label;
  gboolean done = FALSE;

  sit_init ();

  window = sit_window_new ();
  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done);

  blur_box = g_object_new (sit_blur_box_get_type (),
                           "orientation", SIT_ORIENTATION_VERTICAL,
                           "spacing", 32,
                           NULL);

  value_label = sit_label_new ("FF");
  sit_widget_set_margin_top (value_label, 32);
  {
    PangoAttrList *attrs;

    attrs = pango_attr_list_new ();
    pango_attr_list_insert (attrs, pango_attr_scale_new (6.0));
    sit_label_set_attributes (SIT_LABEL (value_label), attrs);
    pango_attr_list_unref (attrs);
  }
  sit_box_append (SIT_BOX (blur_box), value_label);


  scale = sit_scale_new_with_range (SIT_ORIENTATION_HORIZONTAL, 0, 10, 0.05);
  sit_widget_set_size_request (scale, 200, -1);
  sit_widget_set_halign (scale, SIT_ALIGN_CENTER);
  sit_widget_set_valign (scale, SIT_ALIGN_CENTER);
  sit_widget_set_hexpand (scale, TRUE);
  g_signal_connect (scale, "value-changed", G_CALLBACK (value_changed_cb), blur_box);
  g_signal_connect (scale, "value-changed", G_CALLBACK (value_changed_cb2), value_label);

  sit_box_append (SIT_BOX (blur_box), scale);
  sit_window_set_child (SIT_WINDOW (window), blur_box);

  sit_window_present (SIT_WINDOW (window));

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
