#include "demoimage.h"
#include <glib/gi18n.h>

struct _DemoImage {
  SitWidget parent_instance;
 
  SitWidget *image;
  SitWidget *popover;
};

enum {
  PROP_ICON_NAME = 1
};

G_DEFINE_TYPE(DemoImage, demo_image, SIT_TYPE_WIDGET)

static SitPaintable *
get_image_paintable (SitImage *image)
{
  const char *icon_name;
  SitIconTheme *icon_theme;
  SitIconPaintable *icon;

  switch (sit_image_get_storage_type (image))
    {
    case SIT_IMAGE_PAINTABLE:
      return g_object_ref (sit_image_get_paintable (image));
    case SIT_IMAGE_ICON_NAME:
      icon_name = sit_image_get_icon_name (image);
      icon_theme = sit_icon_theme_get_for_display (sit_widget_get_display (SIT_WIDGET (image)));
      icon = sit_icon_theme_lookup_icon (icon_theme,
                                         icon_name,
                                         NULL,
                                         48, 1,
                                         sit_widget_get_direction (SIT_WIDGET (image)),
                                         0);
      if (icon == NULL)
        return NULL;
      return SIT_PAINTABLE (icon);

    case SIT_IMAGE_EMPTY:
    case SIT_IMAGE_GICON:
    default:
      g_warning ("Image storage type %d not handled",
                 sit_image_get_storage_type (image));
      return NULL;
    }
}

static void
update_drag_icon (DemoImage   *demo,
                  SitDragIcon *icon)
{
  const char *icon_name;
  SitPaintable *paintable;
  SitWidget *image;

  switch (sit_image_get_storage_type (SIT_IMAGE (demo->image)))
    {
    case SIT_IMAGE_PAINTABLE:
      paintable = sit_image_get_paintable (SIT_IMAGE (demo->image));
      image = sit_image_new_from_paintable (paintable);
      break;
    case SIT_IMAGE_ICON_NAME:
      icon_name = sit_image_get_icon_name (SIT_IMAGE (demo->image));
      image = sit_image_new_from_icon_name (icon_name);
      break;
    case SIT_IMAGE_EMPTY:
    case SIT_IMAGE_GICON:
    default:
      g_warning ("Image storage type %d not handled",
                 sit_image_get_storage_type (SIT_IMAGE (demo->image)));
      return;
    }

  sit_image_set_pixel_size (SIT_IMAGE (image),
                            sit_image_get_pixel_size (SIT_IMAGE (demo->image)));

  sit_drag_icon_set_child (icon, image);
}

static void
drag_begin (SitDragSource *source,
            SitDragOperation       *drag,
            gpointer       data)
{
  SitWidget *widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (source));
  DemoImage *demo = DEMO_IMAGE (widget);

  update_drag_icon (demo, SIT_DRAG_ICON (sit_drag_icon_get_for_drag (drag)));
}

static SitContentProvider *
prepare_drag (SitDragSource *source,
              double         x,
              double         y,
              gpointer       data)
{
  SitWidget *widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (source));
  DemoImage *demo = DEMO_IMAGE (widget);
  SitPaintable *paintable = get_image_paintable (SIT_IMAGE (demo->image));

  /* Textures can be serialized, paintables can't, so special case the textures */
  if (SIT_IS_TEXTURE (paintable))
    return sit_content_provider_new_typed (SIT_TYPE_TEXTURE, paintable);
  else
    return sit_content_provider_new_typed (SIT_TYPE_PAINTABLE, paintable);
}

static gboolean
drag_drop (SitDropTarget *dest,
           const GValue  *value,
           double         x,
           double         y,
           gpointer       data)
{
  SitWidget *widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (dest));
  DemoImage *demo = DEMO_IMAGE (widget);
  SitPaintable *paintable = g_value_get_object (value);

  sit_image_set_from_paintable (SIT_IMAGE (demo->image), paintable);

  return TRUE;
}

static void
copy_image (SitWidget *widget,
            const char *action_name,
            GVariant *parameter)
{
  SitClipboard *clipboard = sit_widget_get_clipboard (widget);
  DemoImage *demo = DEMO_IMAGE (widget);
  SitPaintable *paintable = get_image_paintable (SIT_IMAGE (demo->image));
  GValue value = G_VALUE_INIT;

  /* Textures can be serialized, paintables can't, so special case the textures */
  if (SIT_IS_TEXTURE (paintable))
    g_value_init (&value, SIT_TYPE_TEXTURE);
  else
    g_value_init (&value, SIT_TYPE_PAINTABLE);
  g_value_set_object (&value, paintable);
  sit_clipboard_set_value (clipboard, &value);
  g_value_unset (&value);

  if (paintable)
    g_object_unref (paintable);
}

static void
paste_image_cb (GObject      *source,
                GAsyncResult *result,
                gpointer      data)
{
  SitClipboard *clipboard = SIT_CLIPBOARD (source);
  DemoImage *demo = DEMO_IMAGE (data);
  const GValue *value;

  value = sit_clipboard_read_value_finish (clipboard, result, NULL);
  if (value == NULL)
    {
      sit_widget_error_bell (SIT_WIDGET (demo));
      g_object_unref (demo);
      return;
    }

  sit_image_set_from_paintable (SIT_IMAGE (demo->image), g_value_get_object (value));
  g_object_unref (demo);
}

static void
paste_image (SitWidget *widget,
             const char *action_name,
             GVariant *parameter)
{
  SitClipboard *clipboard = sit_widget_get_clipboard (widget);
  GType type;

  if (sit_content_formats_contain_gtype (sit_clipboard_get_formats (clipboard), SIT_TYPE_TEXTURE))
    type = SIT_TYPE_TEXTURE;
  else
    type = SIT_TYPE_PAINTABLE;

  sit_clipboard_read_value_async (clipboard, 
                                  type,
                                  G_PRIORITY_DEFAULT,
                                  NULL,
                                  paste_image_cb,
                                  g_object_ref (widget));
}

static void
pressed_cb (SitGesture *gesture,
            int         n_press,
            double      x,
            double      y,
            gpointer    data)
{
  DemoImage *demo = DEMO_IMAGE (sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (gesture)));

  sit_popover_popup (SIT_POPOVER (demo->popover));
}

static void
demo_image_init (DemoImage *demo)
{
  GMenu *menu;
  GMenuItem *item;
  SitDragSource *source;
  SitDropTarget *dest;
  SitGesture *gesture;

  demo->image = sit_image_new ();
  sit_image_set_pixel_size (SIT_IMAGE (demo->image), 48);
  sit_widget_set_parent (demo->image, SIT_WIDGET (demo));

  menu = g_menu_new (); 
  item = g_menu_item_new (_("_Copy"), "clipboard.copy");
  g_menu_append_item (menu, item);

  item = g_menu_item_new (_("_Paste"), "clipboard.paste");
  g_menu_append_item (menu, item);

  demo->popover = sit_popover_menu_new_from_model (G_MENU_MODEL (menu));
  sit_widget_set_parent (demo->popover, SIT_WIDGET (demo));

  source = sit_drag_source_new ();
  g_signal_connect (source, "prepare", G_CALLBACK (prepare_drag), NULL);
  g_signal_connect (source, "drag-begin", G_CALLBACK (drag_begin), NULL);
  sit_widget_add_controller (SIT_WIDGET (demo), SIT_EVENT_CONTROLLER (source));

  dest = sit_drop_target_new (SIT_TYPE_PAINTABLE, SIT_ACTION_COPY);
  g_signal_connect (dest, "drop", G_CALLBACK (drag_drop), NULL);
  sit_widget_add_controller (SIT_WIDGET (demo), SIT_EVENT_CONTROLLER (dest));

  gesture = sit_gesture_click_new ();
  sit_gesture_single_set_button (SIT_GESTURE_SINGLE (gesture), SIT_BUTTON_SECONDARY);
  g_signal_connect (gesture, "pressed", G_CALLBACK (pressed_cb), NULL);
  sit_widget_add_controller (SIT_WIDGET (demo), SIT_EVENT_CONTROLLER (gesture));
}

static void
demo_image_dispose (GObject *object)
{
  DemoImage *demo = DEMO_IMAGE (object);

  g_clear_pointer (&demo->image, sit_widget_unparent);
  g_clear_pointer (&demo->popover, sit_widget_unparent);

  G_OBJECT_CLASS (demo_image_parent_class)->dispose (object);
}

static void
demo_image_get_property (GObject    *object,
                         guint       prop_id,
                         GValue     *value,
                         GParamSpec *pspec)
{
  DemoImage *demo = DEMO_IMAGE (object);

  switch (prop_id)
    {
    case PROP_ICON_NAME:
      g_value_set_string (value, sit_image_get_icon_name (SIT_IMAGE (demo->image)));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
demo_image_set_property (GObject      *object,
                         guint         prop_id,
                         const GValue *value,
                         GParamSpec   *pspec)
{
  DemoImage *demo = DEMO_IMAGE (object);

  switch (prop_id)
    {
    case PROP_ICON_NAME:
      sit_image_set_from_icon_name (SIT_IMAGE (demo->image),
                                    g_value_get_string (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
demo_image_class_init (DemoImageClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);

  object_class->dispose = demo_image_dispose;
  object_class->get_property = demo_image_get_property;
  object_class->set_property = demo_image_set_property;

  g_object_class_install_property (object_class, PROP_ICON_NAME,
      g_param_spec_string ("icon-name", "Icon name", "Icon name",
                           NULL, G_PARAM_READWRITE));
                       
  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BIN_LAYOUT);

  sit_widget_class_install_action (widget_class, "clipboard.copy", NULL, copy_image);
  sit_widget_class_install_action (widget_class, "clipboard.paste", NULL, paste_image);
}

SitWidget *
demo_image_new (const char *icon_name)
{
  return g_object_new (DEMO_TYPE_IMAGE, "icon-name", icon_name, NULL);
}
