/* Drag-and-Drop
 * #Keywords: dnd, menu, popover, gesture
 *
 * This demo shows dragging colors and widgets.
 * The items in this demo can be moved, recolored
 * and rotated.
 *
 * The demo also has an example for creating a
 * menu-like popover without using a menu model.
 */

#include <sit/sit.h>


G_DECLARE_FINAL_TYPE (CanvasItem, canvas_item, CANVAS, ITEM, SitWidget)

struct _CanvasItem {
  SitWidget parent;

  SitWidget *fixed;
  SitWidget *label;

  double r;
  double angle;
  double delta;

  SitWidget *editor;

  SitStyleProvider *provider;
  char *css_class;
};

struct _CanvasItemClass {
  SitWidgetClass parent_class;
};

G_DEFINE_TYPE (CanvasItem, canvas_item, SIT_TYPE_WIDGET)

static int n_items = 0;

static void
unstyle_item (CanvasItem *item)
{
  if (item->provider)
    {
      sit_style_context_remove_provider_for_display (sit_widget_get_display (item->label), item->provider);
      g_clear_object (&item->provider);
    }

  if (item->css_class)
    {
      sit_widget_remove_css_class (item->label, item->css_class);
      g_clear_pointer (&item->css_class, g_free);
    }
}

static void
set_color (CanvasItem *item,
           SitRGBA    *color)
{
  char *css;
  char *str;
  SitCssProvider *provider;
  const char *name;

  unstyle_item (item);

  str = sit_rgba_to_string (color);
  name = sit_widget_get_name (item->label);
  css = g_strdup_printf ("#%s { background: %s; }", name, str);

  provider = sit_css_provider_new ();
  sit_css_provider_load_from_string (provider, css);
  sit_style_context_add_provider_for_display (sit_widget_get_display (item->label), SIT_STYLE_PROVIDER (provider), 700);
  item->provider = SIT_STYLE_PROVIDER (provider);

  g_free (str);
  g_free (css);
}

static void
set_css (CanvasItem *item,
         const char *class)
{
  unstyle_item (item);

  sit_widget_add_css_class (item->label, class);
  item->css_class = g_strdup (class);
}

static gboolean
item_drag_drop (SitDropTarget *dest,
                const GValue  *value,
                double         x,
                double         y)
{
  SitWidget *label = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (dest));
  CanvasItem *item = CANVAS_ITEM (sit_widget_get_parent (sit_widget_get_parent (label)));

  if (G_VALUE_TYPE (value) == SIT_TYPE_RGBA)
    set_color (item, g_value_get_boxed (value));
  else if (G_VALUE_TYPE (value) == G_TYPE_STRING)
    set_css (item, g_value_get_string (value));

  return TRUE;
}

static void
apply_transform (CanvasItem *item)
{
  SitTransform *transform;
  graphene_rect_t bounds;
  double x, y;

  /* Add css padding and margin */
  if (!sit_widget_compute_bounds (item->label, item->label, &bounds))
    return;

  x = bounds.size.width / 2.;
  y = bounds.size.height / 2.;

  item->r = sqrt (x * x + y * y);

  transform = sit_transform_translate (NULL, &(graphene_point_t) { item->r, item->r });
  transform = sit_transform_rotate (transform, item->angle + item->delta);
  transform = sit_transform_translate (transform, &GRAPHENE_POINT_INIT (-x, -y));

  sit_fixed_set_child_transform (SIT_FIXED (item->fixed), item->label, transform);
  sit_transform_unref (transform);
}

static void
angle_changed (SitGestureRotate *gesture,
               double            angle,
               double            delta)
{
  CanvasItem *item = CANVAS_ITEM (sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (gesture)));

  item->delta = angle / M_PI * 180.0;

  apply_transform (item);
}

static void
rotate_done (SitGesture *gesture)
{
  CanvasItem *item = CANVAS_ITEM (sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (gesture)));

  item->angle = item->angle + item->delta;
  item->delta = 0;
}

static void
click_done (SitGesture *gesture)
{
  SitWidget *item = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (gesture));
  SitWidget *canvas = sit_widget_get_parent (item);
  SitWidget *last_child;

  last_child = sit_widget_get_last_child (canvas);
  if (item != last_child)
    sit_widget_insert_after (item, canvas, last_child);
}

/* SitSettings treats `SIT_THEME=foo:dark` as theme name `foo`, variant `dark`,
 * and our embedded CSS files let `foo-dark` work as an alias for `foo:dark`. */
static gboolean
has_dark_suffix (const char *theme)
{
  return g_str_has_suffix (theme, ":dark") ||
         g_str_has_suffix (theme, "-dark");
}

/* So we can make a good guess whether the current theme is dark by checking for
 * either: it is suffixed `[:-]dark`, or Settings:…prefer-dark-theme is TRUE. */
static gboolean
theme_is_dark (void)
{
  const char *env_theme;
  SitSettings *settings;
  char *theme;
  gboolean prefer_dark;
  gboolean dark;

  /* Like SitSettings, 1st see if theme is overridden by environment variable */
  env_theme = g_getenv ("SIT_THEME");
  if (env_theme != NULL)
    return has_dark_suffix (env_theme);

  /* If not, test Settings:…theme-name in the same way OR :…prefer-dark-theme */
  settings = sit_settings_get_default ();
  g_object_get (settings,
                "sit-theme-name", &theme,
                "sit-application-prefer-dark-theme", &prefer_dark,
                NULL);
  dark = prefer_dark || has_dark_suffix (theme);
  g_free (theme);
  return dark;
}

static void
canvas_item_init (CanvasItem *item)
{
  char *text;
  char *id;
  SitRGBA rgba;
  SitDropTarget *dest;
  SitGesture *gesture;
  GType types[2] = { SIT_TYPE_RGBA, G_TYPE_STRING };

  n_items++;

  text = g_strdup_printf ("Item %d", n_items);
  item->label = sit_label_new (text);
  sit_widget_add_css_class (item->label, "canvasitem");
  g_free (text);

  item->fixed = sit_fixed_new ();
  sit_widget_set_parent (item->fixed, SIT_WIDGET (item));
  sit_fixed_put (SIT_FIXED (item->fixed), item->label, 0, 0);

  sit_widget_add_css_class (item->label, "frame");

  id = g_strdup_printf ("item%d", n_items);
  sit_widget_set_name (item->label, id);
  g_free (id);

  if (theme_is_dark ())
    sit_rgba_parse (&rgba, "blue");
  else
    sit_rgba_parse (&rgba, "yellow");

  set_color (item, &rgba);

  item->angle = 0;

  dest = sit_drop_target_new (G_TYPE_INVALID, SIT_ACTION_COPY);
  sit_drop_target_set_gtypes (dest, types, G_N_ELEMENTS (types));
  g_signal_connect (dest, "drop", G_CALLBACK (item_drag_drop), NULL);
  sit_widget_add_controller (SIT_WIDGET (item->label), SIT_EVENT_CONTROLLER (dest));

  gesture = sit_gesture_rotate_new ();
  g_signal_connect (gesture, "angle-changed", G_CALLBACK (angle_changed), NULL);
  g_signal_connect (gesture, "end", G_CALLBACK (rotate_done), NULL);
  sit_widget_add_controller (SIT_WIDGET (item), SIT_EVENT_CONTROLLER (gesture));

  gesture = sit_gesture_click_new ();
  g_signal_connect (gesture, "released", G_CALLBACK (click_done), NULL);
  sit_widget_add_controller (SIT_WIDGET (item), SIT_EVENT_CONTROLLER (gesture));
}

static void
canvas_item_dispose (GObject *object)
{
  CanvasItem *item = CANVAS_ITEM (object);

  g_clear_pointer (&item->fixed, sit_widget_unparent);
  g_clear_pointer (&item->editor, sit_widget_unparent);

  G_OBJECT_CLASS (canvas_item_parent_class)->dispose (object);
}

static void
canvas_item_map (SitWidget *widget)
{
  CanvasItem *item = CANVAS_ITEM (widget);

  SIT_WIDGET_CLASS (canvas_item_parent_class)->map (widget);

  apply_transform (item);
}

static void
canvas_item_class_init (CanvasItemClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);

  object_class->dispose = canvas_item_dispose;

  widget_class->map = canvas_item_map;

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BIN_LAYOUT);
  sit_widget_class_set_css_name (widget_class, "item");
}

static SitWidget *
canvas_item_new (void)
{
  CanvasItem *item = g_object_new (canvas_item_get_type (), NULL);

  return SIT_WIDGET (item);
}

static SitPaintable *
canvas_item_get_drag_icon (CanvasItem *item)
{
  return sit_widget_paintable_new (item->fixed);
}

static gboolean
canvas_item_is_editing (CanvasItem *item)
{
  return item->editor != NULL;
}

static void
scale_changed (SitRange   *range,
               CanvasItem *item)
{
  item->angle = sit_range_get_value (range);
  apply_transform (item);
}

static void
text_changed (SitEditable *editable,
              GParamSpec  *pspec,
              CanvasItem  *item)
{
  sit_label_set_text (SIT_LABEL (item->label), sit_editable_get_text (editable));
  apply_transform (item);
}

static void
canvas_item_stop_editing (CanvasItem *item)
{
  SitWidget *scale;

  if (!item->editor)
    return;

  scale = sit_widget_get_last_child (item->editor);
  g_signal_handlers_disconnect_by_func (scale, scale_changed, item);

  sit_fixed_remove (SIT_FIXED (sit_widget_get_parent (item->editor)), item->editor);
  item->editor = NULL;
}

static void
canvas_item_start_editing (CanvasItem *item)
{
  SitWidget *canvas = sit_widget_get_parent (SIT_WIDGET (item));
  SitWidget *entry;
  SitWidget *scale;
  graphene_point_t p;

  if (item->editor)
    return;

  item->editor = sit_box_new (SIT_ORIENTATION_VERTICAL, 12);

  entry = sit_entry_new ();

  sit_editable_set_text (SIT_EDITABLE (entry),
                         sit_label_get_text (SIT_LABEL (item->label)));

  sit_editable_set_width_chars (SIT_EDITABLE (entry), 12);
  g_signal_connect (entry, "notify::text", G_CALLBACK (text_changed), item);
  g_signal_connect_swapped (entry, "activate", G_CALLBACK (canvas_item_stop_editing), item);

  sit_box_append (SIT_BOX (item->editor), entry);

  scale = sit_scale_new_with_range (SIT_ORIENTATION_HORIZONTAL, 0, 360, 1);
  sit_scale_set_draw_value (SIT_SCALE (scale), FALSE);
  sit_range_set_value (SIT_RANGE (scale), fmod (item->angle, 360));

  g_signal_connect (scale, "value-changed", G_CALLBACK (scale_changed), item);

  sit_box_append (SIT_BOX (item->editor), scale);

  if (!sit_widget_compute_point (SIT_WIDGET (item), canvas, &GRAPHENE_POINT_INIT (0, 0), &p))
    graphene_point_init (&p, 0, 0);
  sit_fixed_put (SIT_FIXED (canvas), item->editor, p.x, p.y + 2 * item->r);
  sit_widget_grab_focus (entry);

}

typedef struct {
  double x, y;
} Hotspot;

static SitContentProvider *
prepare (SitDragSource *source,
         double         x,
         double         y)
{
  SitWidget *canvas;
  SitWidget *item;
  Hotspot *hotspot;
  graphene_point_t p;

  canvas = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (source));
  item = sit_widget_pick (canvas, x, y, SIT_PICK_DEFAULT);

  item = sit_widget_get_ancestor (item, canvas_item_get_type ());
  if (!item)
    return NULL;

  g_object_set_data (G_OBJECT (canvas), "dragged-item", item);

  hotspot = g_new (Hotspot, 1);
  if (!sit_widget_compute_point (canvas, item, &GRAPHENE_POINT_INIT (x, y), &p))
    graphene_point_init (&p, x, y);
  hotspot->x = p.x;
  hotspot->y = p.y;
  g_object_set_data_full (G_OBJECT (canvas), "hotspot", hotspot, g_free);

  return sit_content_provider_new_typed (SIT_TYPE_WIDGET, item);
}

static void
drag_begin (SitDragSource *source,
            SitDragOperation       *drag)
{
  SitWidget *canvas;
  CanvasItem *item;
  SitPaintable *paintable;
  Hotspot *hotspot;
  SitWidget *trash;
  SitSvg *trash_paintable;

  canvas = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (source));
  item = CANVAS_ITEM (g_object_get_data (G_OBJECT (canvas), "dragged-item"));
  hotspot = (Hotspot *) g_object_get_data (G_OBJECT (canvas), "hotspot");

  trash = g_object_get_data (G_OBJECT (canvas), "trash");
  trash_paintable = SIT_SVG (sit_image_get_paintable (SIT_IMAGE (trash)));
  sit_svg_set_state (trash_paintable, 0);
  sit_widget_set_visible (trash, TRUE);

  paintable = canvas_item_get_drag_icon (item);
  sit_drag_source_set_icon (source, paintable, hotspot->x, hotspot->y);
  g_object_unref (paintable);

  sit_widget_set_opacity (SIT_WIDGET (item), 0.3);
}

static void
drag_end (SitDragSource *source,
          SitDragOperation       *drag)
{
  SitWidget *canvas;
  SitWidget *item;
  SitWidget *trash;

  canvas = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (source));
  item = g_object_get_data (G_OBJECT (canvas), "dragged-item");
  g_object_set_data (G_OBJECT (canvas), "dragged-item", NULL);

  sit_widget_set_opacity (item, 1.0);

  trash = g_object_get_data (G_OBJECT (canvas), "trash");
  sit_widget_set_visible (trash, FALSE);
}

static gboolean
drag_cancel (SitDragSource       *source,
             SitDragOperation             *drag,
             SitDragCancelReason  reason)
{
  SitWidget *canvas;
  SitWidget *trash;

  canvas = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (source));
  trash = g_object_get_data (G_OBJECT (canvas), "trash");
  sit_widget_set_visible (trash, FALSE);

  return FALSE;
}

static gboolean
drag_drop (SitDropTarget *target,
           const GValue  *value,
           double         x,
           double         y)
{
  CanvasItem *item;
  SitWidget *canvas;
  SitWidget *last_child;

  item = g_value_get_object (value);

  canvas = sit_widget_get_parent (SIT_WIDGET (item));
  last_child = sit_widget_get_last_child (canvas);
  if (SIT_WIDGET (item) != last_child)
    sit_widget_insert_after (SIT_WIDGET (item), canvas, last_child);

  sit_fixed_move (SIT_FIXED (canvas), SIT_WIDGET (item), x - item->r, y - item->r);

  return TRUE;
}

static gboolean
drop_in_trash (SitDropTarget *target,
               const GValue  *value,
               double         x,
               double         y,
               SitSvg        *trash_paintable)
{
  SitWidget *item;
  SitWidget *canvas;
  SitWidget *trash;

  trash = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (target));
  item = g_value_get_object (value);
  canvas = sit_widget_get_parent (item);

  sit_svg_set_state (trash_paintable, 0);

  sit_fixed_remove (SIT_FIXED (canvas), item);

  sit_widget_set_visible (trash, FALSE);

  return TRUE;
}

static SitDragAction
enter_trash (SitDropTarget *target,
             double         x,
             double         y,
             SitSvg        *trash_paintable)
{
  SitWidget *widget;

  widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (target));

  sit_svg_set_frame_clock (trash_paintable, sit_widget_get_frame_clock (widget));
  sit_svg_set_state (trash_paintable, 1);
  return SIT_ACTION_MOVE;
}

static void
leave_trash (SitDropTarget *target,
             SitSvg        *trash_paintable)
{
  sit_svg_set_state (trash_paintable, 0);
}

static void
new_item_cb (SitWidget *button, gpointer data)
{
  SitWidget *canvas = data;
  SitWidget *popover;
  SitWidget *item;
  SitRectangle rect;

  popover = sit_widget_get_ancestor (button, SIT_TYPE_POPOVER);
  sit_popover_get_pointing_to (SIT_POPOVER (popover), &rect);

  item = canvas_item_new ();
  sit_fixed_put (SIT_FIXED (canvas), item, rect.x, rect.y);
  apply_transform (CANVAS_ITEM (item));

  sit_popover_popdown (SIT_POPOVER (sit_widget_get_ancestor (button, SIT_TYPE_POPOVER)));
}

static void
edit_cb (SitWidget *button, SitWidget *child)
{
  CanvasItem *item = CANVAS_ITEM (child);

  if (button)
    sit_popover_popdown (SIT_POPOVER (sit_widget_get_ancestor (button, SIT_TYPE_POPOVER)));

  if (!canvas_item_is_editing (item))
    canvas_item_start_editing (item);
}

static void
delete_cb (SitWidget *button, SitWidget *child)
{
  SitWidget *canvas = sit_widget_get_parent (child);

  sit_fixed_remove (SIT_FIXED (canvas), child);

  sit_popover_popdown (SIT_POPOVER (sit_widget_get_ancestor (button, SIT_TYPE_POPOVER)));
}

static void
show_context_menu (SitWidget *widget,
                   SitWidget *child,
		   int        x,
		   int        y)
{
  SitWidget *menu;
  SitWidget *box;
  SitWidget *item;

  menu = sit_popover_new ();
  sit_widget_set_parent (menu, widget);
  sit_popover_set_has_arrow (SIT_POPOVER (menu), FALSE);
  sit_popover_set_pointing_to (SIT_POPOVER (menu), &(SitRectangle){ x, y, 1, 1});
  box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_popover_set_child (SIT_POPOVER (menu), box);

  item = sit_button_new_with_label ("New");
  sit_button_set_has_frame (SIT_BUTTON (item), FALSE);
  g_signal_connect (item, "clicked", G_CALLBACK (new_item_cb), widget);
  sit_box_append (SIT_BOX (box), item);

  item = sit_separator_new (SIT_ORIENTATION_HORIZONTAL);
  sit_box_append (SIT_BOX (box), item);

  item = sit_button_new_with_label ("Edit");
  sit_button_set_has_frame (SIT_BUTTON (item), FALSE);
  sit_widget_set_sensitive (item, child != NULL && child != widget);
  g_signal_connect (item, "clicked", G_CALLBACK (edit_cb), child);
  sit_box_append (SIT_BOX (box), item);

  item = sit_separator_new (SIT_ORIENTATION_HORIZONTAL);
  sit_box_append (SIT_BOX (box), item);

  item = sit_button_new_with_label ("Delete");
  sit_button_set_has_frame (SIT_BUTTON (item), FALSE);
  sit_widget_set_sensitive (item, child != NULL && child != widget);
  g_signal_connect (item, "clicked", G_CALLBACK (delete_cb), child);
  sit_box_append (SIT_BOX (box), item);

  sit_popover_popup (SIT_POPOVER (menu));
}

static void
pressed_cb (SitGesture *gesture,
            int         n_press,
            double      x,
            double      y,
            gpointer    data)
{
  SitWidget *widget;
  SitWidget *child;

  widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (gesture));
  child = sit_widget_pick (widget, x, y, SIT_PICK_DEFAULT);
  child = sit_widget_get_ancestor (child, canvas_item_get_type ());

  if (sit_event_triggers_context_menu (sit_event_controller_get_current_event (SIT_EVENT_CONTROLLER (gesture))))
    {
      show_context_menu (widget, child, x, y);
    }
}

static void
released_cb (SitGesture *gesture,
             int         n_press,
             double      x,
             double      y,
             gpointer    data)
{
  SitWidget *widget;
  SitWidget *child;
  CanvasItem *item;

  widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (gesture));
  child = sit_widget_pick (widget, x, y, 0);

  if (!child)
    return;

  item = (CanvasItem *)sit_widget_get_ancestor (child, canvas_item_get_type ());
  if (!item)
    {
      SitEvent *event = sit_event_controller_get_current_event (SIT_EVENT_CONTROLLER (gesture));

      if (sit_event_get_event_type (event) == SIT_TOUCH_END)
        {
          show_context_menu (widget, NULL, x, y);
        }

      return;
    }

  if (sit_gesture_single_get_current_button (SIT_GESTURE_SINGLE (gesture)) == SIT_BUTTON_PRIMARY)
    {
      if (canvas_item_is_editing (item))
        canvas_item_stop_editing (item);
      else
        canvas_item_start_editing (item);
    }
}

static SitWidget *
canvas_new (void)
{
  SitWidget *canvas;
  SitDragSource *source;
  SitDropTarget *dest;
  SitGesture *gesture;
  SitSvg *trash_paintable;
  SitWidget *trash;

  canvas = sit_fixed_new ();
  sit_widget_set_hexpand (canvas, TRUE);
  sit_widget_set_vexpand (canvas, TRUE);

  source = sit_drag_source_new ();
  sit_drag_source_set_actions (source, SIT_ACTION_MOVE);
  g_signal_connect (source, "prepare", G_CALLBACK (prepare), NULL);
  g_signal_connect (source, "drag-begin", G_CALLBACK (drag_begin), NULL);
  g_signal_connect (source, "drag-end", G_CALLBACK (drag_end), NULL);
  g_signal_connect (source, "drag-cancel", G_CALLBACK (drag_cancel), NULL);
  sit_widget_add_controller (canvas, SIT_EVENT_CONTROLLER (source));

  dest = sit_drop_target_new (SIT_TYPE_WIDGET, SIT_ACTION_MOVE);
  g_signal_connect (dest, "drop", G_CALLBACK (drag_drop), NULL);
  sit_widget_add_controller (canvas, SIT_EVENT_CONTROLLER (dest));

  gesture = sit_gesture_click_new ();
  sit_gesture_single_set_button (SIT_GESTURE_SINGLE (gesture), 0);
  g_signal_connect (gesture, "pressed", G_CALLBACK (pressed_cb), NULL);
  g_signal_connect (gesture, "released", G_CALLBACK (released_cb), NULL);
  sit_widget_add_controller (canvas, SIT_EVENT_CONTROLLER (gesture));

  trash_paintable = sit_svg_new_from_resource ("/dnd/user-trash-opening.gpa");
  sit_svg_play (trash_paintable);
  trash = sit_image_new_from_paintable (SIT_PAINTABLE (trash_paintable));
  g_object_unref (trash_paintable);
  sit_image_set_pixel_size (SIT_IMAGE (trash), 64);
  sit_widget_add_css_class (trash, "trash");

  sit_fixed_put (SIT_FIXED (canvas), trash, 20, 20);
  sit_widget_set_visible (trash, FALSE);

  dest = sit_drop_target_new (SIT_TYPE_WIDGET, SIT_ACTION_MOVE);

  g_signal_connect (dest, "enter", G_CALLBACK (enter_trash), trash_paintable);
  g_signal_connect (dest, "leave", G_CALLBACK (leave_trash), trash_paintable);

  g_signal_connect (dest, "drop", G_CALLBACK (drop_in_trash), trash_paintable);
  sit_widget_add_controller (trash, SIT_EVENT_CONTROLLER (dest));
  g_object_set_data (G_OBJECT (canvas), "trash", trash);

  return canvas;
}

static SitContentProvider *
css_drag_prepare (SitDragSource *source,
                  double         x,
                  double         y,
                  SitWidget     *button)
{
  const char *class;
  SitPaintable *paintable;

  class = (const char *)g_object_get_data (G_OBJECT (button), "css-class");

  paintable = sit_widget_paintable_new (button);
  sit_drag_source_set_icon (source, paintable, 0, 0);
  g_object_unref (paintable);

  return sit_content_provider_new_typed (G_TYPE_STRING, class);
}

static SitWidget *
css_button_new (const char *class)
{
  SitWidget *button;
  SitDragSource *source;

  button = sit_image_new ();
  sit_widget_set_size_request (button, 48, 32);
  sit_widget_add_css_class (button, class);
  g_object_set_data (G_OBJECT (button), "css-class", (gpointer)class);

  source = sit_drag_source_new ();
  g_signal_connect (source, "prepare", G_CALLBACK (css_drag_prepare), button);
  sit_widget_add_controller (button, SIT_EVENT_CONTROLLER (source));

  return button;
}

typedef struct
{
  SitWidget parent_instance;
  SitRGBA color;
} ColorSwatch;

typedef struct
{
  SitWidgetClass parent_class;
} ColorSwatchClass;

G_DEFINE_TYPE (ColorSwatch, color_swatch, SIT_TYPE_WIDGET)

static SitContentProvider *
color_swatch_drag_prepare (SitDragSource  *source,
                           double          x,
                           double          y,
                           ColorSwatch    *swatch)
{
  return sit_content_provider_new_typed (SIT_TYPE_RGBA, &swatch->color);
}

static void
color_swatch_init (ColorSwatch *swatch)
{
  SitDragSource *source = sit_drag_source_new ();
  g_signal_connect (source, "prepare", G_CALLBACK (color_swatch_drag_prepare), swatch);
  sit_widget_add_controller (SIT_WIDGET (swatch), SIT_EVENT_CONTROLLER (source));
}

static void
color_swatch_snapshot (SitWidget   *widget,
                       SitSnapshot *snapshot)
{
  ColorSwatch *swatch = (ColorSwatch *)widget;
  float w = sit_widget_get_width (widget);
  float h = sit_widget_get_height (widget);

  sit_snapshot_append_color (snapshot, &swatch->color,
                             &GRAPHENE_RECT_INIT(0, 0, w, h));
}

void
color_swatch_measure (SitWidget      *widget,
                      SitOrientation  orientation,
                      int             for_size,
                      int            *minimum_size,
                      int            *natural_size,
                      int            *minimum_baseline,
                      int            *natural_baseline)
{
  if (orientation == SIT_ORIENTATION_HORIZONTAL)
    *minimum_size = *natural_size = 48;
  else
    *minimum_size = *natural_size = 32;
}

static void
color_swatch_class_init (ColorSwatchClass *class)
{
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);

  widget_class->snapshot = color_swatch_snapshot;
  widget_class->measure = color_swatch_measure;
  sit_widget_class_set_css_name (widget_class, "colorswatch");
}

static SitWidget *
color_swatch_new (const char *color)
{
  ColorSwatch *swatch = g_object_new (color_swatch_get_type (), NULL);

  sit_rgba_parse (&swatch->color, color);

  return SIT_WIDGET (swatch);
}

static SitWidget *window = NULL;

SitWidget *
do_dnd (SitWidget *do_widget)
{
  if (!window)
    {
      SitWidget *button;
      SitWidget *sw;
      SitWidget *canvas;
      SitWidget *box, *box2, *box3;
      const char *colors[] = {
        "red", "green", "blue", "magenta", "orange", "gray", "black", "yellow",
        "white", "gray", "brown", "pink",  "cyan", "bisque", "gold", "maroon",
        "navy", "orchid", "olive", "peru", "salmon", "silver", "wheat",
        NULL
      };
      int i;
      int x, y;
      SitCssProvider *provider;
      GString *css;

      button = sit_color_dialog_button_new (sit_color_dialog_new ());
      g_object_unref (g_object_ref_sink (button));

      provider = sit_css_provider_new ();
      sit_css_provider_load_from_resource (provider, "/dnd/dnd.css");
      sit_style_context_add_provider_for_display (sit_display_get_default (),
                                                  SIT_STYLE_PROVIDER (provider),
                                                  800);
      g_object_unref (provider);

      css = g_string_new ("");
      for (i = 0; colors[i]; i++)
        g_string_append_printf (css, ".canvasitem.%s { background: %s; }\n", colors[i], colors[i]);

      provider = sit_css_provider_new ();
      sit_css_provider_load_from_string (provider, css->str);
      sit_style_context_add_provider_for_display (sit_display_get_default (),
                                                  SIT_STYLE_PROVIDER (provider),
                                                  800);
      g_object_unref (provider);
      g_string_free (css, TRUE);

      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      sit_window_set_title (SIT_WINDOW (window), "Drag-and-Drop");
      sit_window_set_default_size (SIT_WINDOW (window), 640, 480);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_window_set_child (SIT_WINDOW (window), box);

      box2 = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
      sit_box_append (SIT_BOX (box), box2);

      canvas = canvas_new ();
      sit_box_append (SIT_BOX (box2), canvas);

      n_items = 0;

      x = 150;
      y = 100;
      for (i = 0; i < 3; i++)
        {
          SitWidget *item;

          item = canvas_item_new ();
          sit_fixed_put (SIT_FIXED (canvas), item, x, y);
          apply_transform (CANVAS_ITEM (item));

          x += 150;
          y += 100;
        }

      sit_box_append (SIT_BOX (box), sit_separator_new (SIT_ORIENTATION_HORIZONTAL));

      sw = sit_scrolled_window_new ();
      sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (sw),
                                      SIT_POLICY_AUTOMATIC,
                                      SIT_POLICY_NEVER);
      sit_box_append (SIT_BOX (box), sw);

      box3 = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
      sit_widget_add_css_class (box3, "linked");
      sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), box3);

      for (i = 0; colors[i]; i++)
        sit_box_append (SIT_BOX (box3), color_swatch_new (colors[i]));

      sit_box_append (SIT_BOX (box3), css_button_new ("rainbow1"));
      sit_box_append (SIT_BOX (box3), css_button_new ("rainbow2"));
      sit_box_append (SIT_BOX (box3), css_button_new ("rainbow3"));
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
