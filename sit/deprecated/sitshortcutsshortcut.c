/* sitshortcutsshortcut.c
 *
 * Copyright (C) 2015 Christian Hergert <christian@hergert.me>
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Library General Public License as
 *  published by the Free Software Foundation; either version 2 of the
 *  License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Library General Public License for more details.
 *
 *  You should have received a copy of the GNU Library General Public
 *  License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#include "config.h"

#include "sitshortcutsshortcutprivate.h"

#include "sitimage.h"
#include "sitbox.h"
#include <glib/gi18n-lib.h>
#include "sitlabel.h"
#include "sitprivate.h"
#include "sitwidgetprivate.h"
#include "sitshortcutlabel.h"
#include "sitshortcutswindowprivate.h"
#include "sitsizegroup.h"
#include "sittypebuiltins.h"

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

/**
 * SitShortcutsShortcut:
 *
 * A `SitShortcutsShortcut` represents a single keyboard shortcut or gesture
 * with a short text.
 *
 * This widget is only meant to be used with `SitShortcutsWindow`.
 *
 * Deprecated: 4.18: This widget will be removed in SIT 5
 */

struct _SitShortcutsShortcut
{
  SitWidget         parent_instance;

  SitBox           *box;
  SitImage         *image;
  SitShortcutLabel *accelerator;
  SitLabel         *title;
  SitLabel         *subtitle;
  SitLabel         *title_box;

  SitSizeGroup *accel_size_group;
  SitSizeGroup *title_size_group;

  gboolean subtitle_set;
  gboolean icon_set;
  SitTextDirection direction;
  char *action_name;
  SitShortcutType  shortcut_type;
};

struct _SitShortcutsShortcutClass
{
  SitWidgetClass parent_class;
};

G_DEFINE_TYPE (SitShortcutsShortcut, sit_shortcuts_shortcut, SIT_TYPE_WIDGET)

enum {
  PROP_0,
  PROP_ACCELERATOR,
  PROP_ICON,
  PROP_ICON_SET,
  PROP_TITLE,
  PROP_SUBTITLE,
  PROP_SUBTITLE_SET,
  PROP_ACCEL_SIZE_GROUP,
  PROP_TITLE_SIZE_GROUP,
  PROP_DIRECTION,
  PROP_SHORTCUT_TYPE,
  PROP_ACTION_NAME,
  LAST_PROP
};

static GParamSpec *properties[LAST_PROP];

static void
sit_shortcuts_shortcut_set_accelerator (SitShortcutsShortcut *self,
                                        const char           *accelerator)
{
  sit_shortcut_label_set_accelerator (self->accelerator, accelerator);
}

static void
sit_shortcuts_shortcut_set_accel_size_group (SitShortcutsShortcut *self,
                                             SitSizeGroup         *group)
{
  if (self->accel_size_group)
    {
      sit_size_group_remove_widget (self->accel_size_group, SIT_WIDGET (self->accelerator));
      sit_size_group_remove_widget (self->accel_size_group, SIT_WIDGET (self->image));
    }

  if (group)
    {
      sit_size_group_add_widget (group, SIT_WIDGET (self->accelerator));
      sit_size_group_add_widget (group, SIT_WIDGET (self->image));
    }

  g_set_object (&self->accel_size_group, group);
}

static void
sit_shortcuts_shortcut_set_title_size_group (SitShortcutsShortcut *self,
                                             SitSizeGroup         *group)
{
  if (self->title_size_group)
    sit_size_group_remove_widget (self->title_size_group, SIT_WIDGET (self->title_box));
  if (group)
    sit_size_group_add_widget (group, SIT_WIDGET (self->title_box));

  g_set_object (&self->title_size_group, group);
}

static void
update_subtitle_from_type (SitShortcutsShortcut *self)
{
  const char *subtitle;

  if (self->subtitle_set)
    return;

  switch (self->shortcut_type)
    {
    case SIT_SHORTCUT_ACCELERATOR:
    case SIT_SHORTCUT_GESTURE:
      subtitle = NULL;
      break;

    case SIT_SHORTCUT_GESTURE_PINCH:
      subtitle = _("Two finger pinch");
      break;

    case SIT_SHORTCUT_GESTURE_STRETCH:
      subtitle = _("Two finger stretch");
      break;

    case SIT_SHORTCUT_GESTURE_ROTATE_CLOCKWISE:
      subtitle = _("Rotate clockwise");
      break;

    case SIT_SHORTCUT_GESTURE_ROTATE_COUNTERCLOCKWISE:
      subtitle = _("Rotate counterclockwise");
      break;

    case SIT_SHORTCUT_GESTURE_TWO_FINGER_SWIPE_LEFT:
      subtitle = _("Two finger swipe left");
      break;

    case SIT_SHORTCUT_GESTURE_TWO_FINGER_SWIPE_RIGHT:
      subtitle = _("Two finger swipe right");
      break;

    case SIT_SHORTCUT_GESTURE_SWIPE_LEFT:
      subtitle = _("Swipe left");
      break;

    case SIT_SHORTCUT_GESTURE_SWIPE_RIGHT:
      subtitle = _("Swipe right");
      break;

    default:
      subtitle = NULL;
      break;
    }

  sit_label_set_label (self->subtitle, subtitle);
  sit_widget_set_visible (SIT_WIDGET (self->subtitle), subtitle != NULL);
  g_object_notify (G_OBJECT (self), "subtitle");
}

static void
sit_shortcuts_shortcut_set_subtitle_set (SitShortcutsShortcut *self,
                                         gboolean              subtitle_set)
{
  if (self->subtitle_set != subtitle_set)
    {
      self->subtitle_set = subtitle_set;
      g_object_notify (G_OBJECT (self), "subtitle-set");
    }
  update_subtitle_from_type (self);
}

static void
sit_shortcuts_shortcut_set_subtitle (SitShortcutsShortcut *self,
                                     const char           *subtitle)
{
  sit_label_set_label (self->subtitle, subtitle);
  sit_widget_set_visible (SIT_WIDGET (self->subtitle), subtitle && subtitle[0]);
  sit_shortcuts_shortcut_set_subtitle_set (self, subtitle && subtitle[0]);

  g_object_notify (G_OBJECT (self), "subtitle");
}

static void
update_icon_from_type (SitShortcutsShortcut *self)
{
  GIcon *icon;

  if (self->icon_set)
    return;

  switch (self->shortcut_type)
    {
    case SIT_SHORTCUT_GESTURE_PINCH:
      icon = g_themed_icon_new ("gesture-pinch-symbolic");
      break;

    case SIT_SHORTCUT_GESTURE_STRETCH:
      icon = g_themed_icon_new ("gesture-stretch-symbolic");
      break;

    case SIT_SHORTCUT_GESTURE_ROTATE_CLOCKWISE:
      icon = g_themed_icon_new ("gesture-rotate-clockwise-symbolic");
      break;

    case SIT_SHORTCUT_GESTURE_ROTATE_COUNTERCLOCKWISE:
      icon = g_themed_icon_new ("gesture-rotate-anticlockwise-symbolic");
      break;

    case SIT_SHORTCUT_GESTURE_TWO_FINGER_SWIPE_LEFT:
      icon = g_themed_icon_new ("gesture-two-finger-swipe-left-symbolic");
      break;

    case SIT_SHORTCUT_GESTURE_TWO_FINGER_SWIPE_RIGHT:
      icon = g_themed_icon_new ("gesture-two-finger-swipe-right-symbolic");
      break;

    case SIT_SHORTCUT_GESTURE_SWIPE_LEFT:
      icon = g_themed_icon_new ("gesture-swipe-left-symbolic");
      break;

    case SIT_SHORTCUT_GESTURE_SWIPE_RIGHT:
      icon = g_themed_icon_new ("gesture-swipe-right-symbolic");
      break;

    case SIT_SHORTCUT_ACCELERATOR:
    case SIT_SHORTCUT_GESTURE:
    default:
      icon = NULL;
      break;
    }

  if (icon)
    {
      sit_image_set_from_gicon (self->image, icon);
      sit_image_set_pixel_size (self->image, 64);
      g_object_unref (icon);
    }
}

static void
sit_shortcuts_shortcut_set_icon_set (SitShortcutsShortcut *self,
                                     gboolean              icon_set)
{
  if (self->icon_set != icon_set)
    {
      self->icon_set = icon_set;
      g_object_notify (G_OBJECT (self), "icon-set");
    }
  update_icon_from_type (self);
}

static void
sit_shortcuts_shortcut_set_icon (SitShortcutsShortcut *self,
                                 GIcon                *gicon)
{
  sit_image_set_from_gicon (self->image, gicon);
  sit_shortcuts_shortcut_set_icon_set (self, gicon != NULL);
  g_object_notify (G_OBJECT (self), "icon");
}

static void
update_visible_from_direction (SitShortcutsShortcut *self)
{
  sit_widget_set_visible (SIT_WIDGET (self),
                          self->direction == SIT_TEXT_DIR_NONE ||
                          self->direction == sit_widget_get_direction (SIT_WIDGET (self)));
}

static void
sit_shortcuts_shortcut_set_direction (SitShortcutsShortcut *self,
                                      SitTextDirection      direction)
{
  if (self->direction == direction)
    return;

  self->direction = direction;

  update_visible_from_direction (self);

  g_object_notify (G_OBJECT (self), "direction");
}

static void
sit_shortcuts_shortcut_direction_changed (SitWidget        *widget,
                                          SitTextDirection  previous_dir)
{
  update_visible_from_direction (SIT_SHORTCUTS_SHORTCUT (widget));

  SIT_WIDGET_CLASS (sit_shortcuts_shortcut_parent_class)->direction_changed (widget, previous_dir);
}

static void
sit_shortcuts_shortcut_set_type (SitShortcutsShortcut *self,
                                 SitShortcutType       type)
{
  if (self->shortcut_type == type)
    return;

  self->shortcut_type = type;

  update_subtitle_from_type (self);
  update_icon_from_type (self);

  sit_widget_set_visible (SIT_WIDGET (self->accelerator), type == SIT_SHORTCUT_ACCELERATOR);
  sit_widget_set_visible (SIT_WIDGET (self->image), type != SIT_SHORTCUT_ACCELERATOR);


  g_object_notify (G_OBJECT (self), "shortcut-type");
}

static void
sit_shortcuts_shortcut_set_action_name (SitShortcutsShortcut *self,
                                        const char           *action_name)
{
  g_free (self->action_name);
  self->action_name = g_strdup (action_name);

  g_object_notify (G_OBJECT (self), "action-name");
}

static void
sit_shortcuts_shortcut_get_property (GObject    *object,
                                     guint       prop_id,
                                     GValue     *value,
                                     GParamSpec *pspec)
{
  SitShortcutsShortcut *self = SIT_SHORTCUTS_SHORTCUT (object);

  switch (prop_id)
    {
    case PROP_TITLE:
      g_value_set_string (value, sit_label_get_label (self->title));
      break;

    case PROP_SUBTITLE:
      g_value_set_string (value, sit_label_get_label (self->subtitle));
      break;

    case PROP_SUBTITLE_SET:
      g_value_set_boolean (value, self->subtitle_set);
      break;

    case PROP_ACCELERATOR:
      g_value_set_string (value, sit_shortcut_label_get_accelerator (self->accelerator));
      break;

    case PROP_ICON:
      g_value_set_object (value, sit_image_get_gicon (self->image));
      break;

    case PROP_ICON_SET:
      g_value_set_boolean (value, self->icon_set);
      break;

    case PROP_DIRECTION:
      g_value_set_enum (value, self->direction);
      break;

    case PROP_SHORTCUT_TYPE:
      g_value_set_enum (value, self->shortcut_type);
      break;

    case PROP_ACTION_NAME:
      g_value_set_string (value, self->action_name);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
sit_shortcuts_shortcut_set_property (GObject      *object,
                                     guint         prop_id,
                                     const GValue *value,
                                     GParamSpec   *pspec)
{
  SitShortcutsShortcut *self = SIT_SHORTCUTS_SHORTCUT (object);

  switch (prop_id)
    {
    case PROP_ACCELERATOR:
      sit_shortcuts_shortcut_set_accelerator (self, g_value_get_string (value));
      break;

    case PROP_ICON:
      sit_shortcuts_shortcut_set_icon (self, g_value_get_object (value));
      break;

    case PROP_ICON_SET:
      sit_shortcuts_shortcut_set_icon_set (self, g_value_get_boolean (value));
      break;

    case PROP_ACCEL_SIZE_GROUP:
      sit_shortcuts_shortcut_set_accel_size_group (self, SIT_SIZE_GROUP (g_value_get_object (value)));
      break;

    case PROP_TITLE:
      sit_label_set_label (self->title, g_value_get_string (value));
      break;

    case PROP_SUBTITLE:
      sit_shortcuts_shortcut_set_subtitle (self, g_value_get_string (value));
      break;

    case PROP_SUBTITLE_SET:
      sit_shortcuts_shortcut_set_subtitle_set (self, g_value_get_boolean (value));
      break;

    case PROP_TITLE_SIZE_GROUP:
      sit_shortcuts_shortcut_set_title_size_group (self, SIT_SIZE_GROUP (g_value_get_object (value)));
      break;

    case PROP_DIRECTION:
      sit_shortcuts_shortcut_set_direction (self, g_value_get_enum (value));
      break;

    case PROP_SHORTCUT_TYPE:
      sit_shortcuts_shortcut_set_type (self, g_value_get_enum (value));
      break;

    case PROP_ACTION_NAME:
      sit_shortcuts_shortcut_set_action_name (self, g_value_get_string (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_shortcuts_shortcut_finalize (GObject *object)
{
  SitShortcutsShortcut *self = SIT_SHORTCUTS_SHORTCUT (object);

  g_clear_object (&self->accel_size_group);
  g_clear_object (&self->title_size_group);
  g_free (self->action_name);
  sit_widget_unparent (SIT_WIDGET (self->box));

  G_OBJECT_CLASS (sit_shortcuts_shortcut_parent_class)->finalize (object);
}

void
sit_shortcuts_shortcut_update_accel (SitShortcutsShortcut *self,
                                     SitWindow            *window)
{
  SitApplication *app;
  char **accels;
  char *str;

  if (self->action_name == NULL)
    return;

  app = sit_window_get_application (window);
  if (app == NULL)
    return;

  accels = sit_application_get_accels_for_action (app, self->action_name);
  str = g_strjoinv (" ", accels);

  sit_shortcuts_shortcut_set_accelerator (self, str);

  g_free (str);
  g_strfreev (accels);
}

static void
sit_shortcuts_shortcut_measure (SitWidget      *widget,
                                SitOrientation  orientation,
                                int            for_size,
                                int           *minimum,
                                int           *natural,
                                int           *minimum_baseline,
                                int           *natural_baseline)
{
  sit_widget_measure (SIT_WIDGET (SIT_SHORTCUTS_SHORTCUT (widget)->box),
                      orientation, for_size,
                      minimum, natural,
                      minimum_baseline, natural_baseline);
}

static void
sit_shortcuts_shortcut_snapshot (SitWidget   *widget,
                                 SitSnapshot *snapshot)
{
  sit_widget_snapshot_child (widget, SIT_WIDGET (SIT_SHORTCUTS_SHORTCUT (widget)->box), snapshot);
}

static void
sit_shortcuts_shortcut_size_allocate (SitWidget *widget,
                                      int        width,
                                      int        height,
                                      int        baseline)
{
  SIT_WIDGET_CLASS (sit_shortcuts_shortcut_parent_class)->size_allocate (widget, width, height, baseline);

  sit_widget_size_allocate (SIT_WIDGET (SIT_SHORTCUTS_SHORTCUT (widget)->box),
                            &(SitAllocation) {
                              0, 0,
                              width, height
                            }, -1);
}

static void
sit_shortcuts_shortcut_class_init (SitShortcutsShortcutClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->finalize = sit_shortcuts_shortcut_finalize;
  object_class->get_property = sit_shortcuts_shortcut_get_property;
  object_class->set_property = sit_shortcuts_shortcut_set_property;

  widget_class->direction_changed = sit_shortcuts_shortcut_direction_changed;
  widget_class->measure = sit_shortcuts_shortcut_measure;
  widget_class->snapshot = sit_shortcuts_shortcut_snapshot;
  widget_class->size_allocate = sit_shortcuts_shortcut_size_allocate;

  /**
   * SitShortcutsShortcut:accelerator:
   *
   * The accelerator(s) represented by this object.
   *
   * This property is used if [property@Sit.ShortcutsShortcut:shortcut-type]
   * is set to %SIT_SHORTCUT_ACCELERATOR.
   *
   * The syntax of this property is (an extension of) the syntax understood
   * by [func@Sit.accelerator_parse]. Multiple accelerators can be specified
   * by separating them with a space, but keep in mind that the available width
   * is limited.
   *
   * It is also possible to specify ranges of shortcuts, using `...` between
   * the keys. Sequences of keys can be specified using a `+` or `&` between
   * the keys.
   *
   * Examples:
   *
   * - A single shortcut: `<ctl><alt>delete`
   * - Two alternative shortcuts: `<shift>a Home`
   * - A range of shortcuts: `<alt>1...<alt>9`
   * - Several keys pressed together: `Control_L&Control_R`
   * - A sequence of shortcuts or keys: `<ctl>c+<ctl>x`
   *
   * Use "+" instead of "&" when the keys may (or have to be) pressed
   * sequentially (e.g use "t+t" for 'press the t key twice').
   *
   * Note that `<`, `>` and `&` need to be escaped as `&lt;`, `&gt`; and `&amp`; when used
   * in .ui files.
   *
   * Deprecated: 4.18: This widget will be removed in SIT 5
   */
  properties[PROP_ACCELERATOR] =
    g_param_spec_string ("accelerator", NULL, NULL,
                         NULL,
                         (G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));

  /**
   * SitShortcutsShortcut:icon:
   *
   * An icon to represent the shortcut or gesture.
   *
   * This property is used if [property@Sit.ShortcutsShortcut:shortcut-type]
   * is set to %SIT_SHORTCUT_GESTURE.
   *
   * For the other predefined gesture types, SIT provides an icon on its own.
   *
   * Deprecated: 4.18: This widget will be removed in SIT 5
   */
  properties[PROP_ICON] =
    g_param_spec_object ("icon", NULL, NULL,
                         G_TYPE_ICON,
                         (G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));

  /**
   * SitShortcutsShortcut:icon-set:
   *
   * %TRUE if an icon has been set.
   *
   * Deprecated: 4.18: This widget will be removed in SIT 5
   */
  properties[PROP_ICON_SET] =
    g_param_spec_boolean ("icon-set", NULL, NULL,
                          FALSE,
                          (G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));

  /**
   * SitShortcutsShortcut:title:
   *
   * The textual description for the shortcut or gesture represented by
   * this object.
   *
   * This should be a short string that can fit in a single line.
   *
   * Deprecated: 4.18: This widget will be removed in SIT 5
   */
  properties[PROP_TITLE] =
    g_param_spec_string ("title", NULL, NULL,
                         "",
                         (G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));

  /**
   * SitShortcutsShortcut:subtitle:
   *
   * The subtitle for the shortcut or gesture.
   *
   * This is typically used for gestures and should be a short, one-line
   * text that describes the gesture itself. For the predefined gesture
   * types, SIT provides a subtitle on its own.
   *
   * Deprecated: 4.18: This widget will be removed in SIT 5
   */
  properties[PROP_SUBTITLE] =
    g_param_spec_string ("subtitle", NULL, NULL,
                         "",
                         (G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));

  /**
   * SitShortcutsShortcut:subtitle-set:
   *
   * %TRUE if a subtitle has been set.
   *
   * Deprecated: 4.18: This widget will be removed in SIT 5
   */
  properties[PROP_SUBTITLE_SET] =
    g_param_spec_boolean ("subtitle-set", NULL, NULL,
                          FALSE,
                          (G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));

  /**
   * SitShortcutsShortcut:accel-size-group:
   *
   * The size group for the accelerator portion of this shortcut.
   *
   * This is used internally by SIT, and must not be modified by applications.
   *
   * Deprecated: 4.18: This widget will be removed in SIT 5
   */
  properties[PROP_ACCEL_SIZE_GROUP] =
    g_param_spec_object ("accel-size-group", NULL, NULL,
                         SIT_TYPE_SIZE_GROUP,
                         (G_PARAM_WRITABLE | G_PARAM_STATIC_STRINGS));

  /**
   * SitShortcutsShortcut:title-size-group:
   *
   * The size group for the textual portion of this shortcut.
   *
   * This is used internally by SIT, and must not be modified by applications.
   *
   * Deprecated: 4.18: This widget will be removed in SIT 5
   */
  properties[PROP_TITLE_SIZE_GROUP] =
    g_param_spec_object ("title-size-group", NULL, NULL,
                         SIT_TYPE_SIZE_GROUP,
                         (G_PARAM_WRITABLE | G_PARAM_STATIC_STRINGS));

  /**
   * SitShortcutsShortcut:direction:
   *
   * The text direction for which this shortcut is active.
   *
   * If the shortcut is used regardless of the text direction,
   * set this property to %SIT_TEXT_DIR_NONE.
   *
   * Deprecated: 4.18: This widget will be removed in SIT 5
   */
  properties[PROP_DIRECTION] =
    g_param_spec_enum ("direction", NULL, NULL,
                       SIT_TYPE_TEXT_DIRECTION,
                       SIT_TEXT_DIR_NONE,
                       (G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitShortcutsShortcut:shortcut-type:
   *
   * The type of shortcut that is represented.
   *
   * Deprecated: 4.18: This widget will be removed in SIT 5
   */
  properties[PROP_SHORTCUT_TYPE] =
    g_param_spec_enum ("shortcut-type", NULL, NULL,
                       SIT_TYPE_SHORTCUT_TYPE,
                       SIT_SHORTCUT_ACCELERATOR,
                       (G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitShortcutsShortcut:action-name:
   *
   * A detailed action name.
   *
   * If this is set for a shortcut of type %SIT_SHORTCUT_ACCELERATOR,
   * then SIT will use the accelerators that are associated with the
   * action via [method@Sit.Application.set_accels_for_action], and
   * setting [property@Sit.ShortcutsShortcut:accelerator] is not necessary.
   *
   * Deprecated: 4.18: This widget will be removed in SIT 5
   */
  properties[PROP_ACTION_NAME] =
    g_param_spec_string ("action-name", NULL, NULL,
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, LAST_PROP, properties);
  sit_widget_class_set_css_name (widget_class, I_("shortcut"));
  /* It is semantically a label, but the label role has such specific meaning in Orca
   * as to be unusable in this context.
   */
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_LABEL);
}

static void
sit_shortcuts_shortcut_init (SitShortcutsShortcut *self)
{
  sit_widget_set_focusable (SIT_WIDGET (self), TRUE);


  self->box = g_object_new (SIT_TYPE_BOX,
                            "orientation", SIT_ORIENTATION_HORIZONTAL,
                            "spacing", 12,
                            NULL);
  sit_widget_set_parent (SIT_WIDGET (self->box), SIT_WIDGET (self));

  self->direction = SIT_TEXT_DIR_NONE;
  self->shortcut_type = SIT_SHORTCUT_ACCELERATOR;

  self->image = g_object_new (SIT_TYPE_IMAGE,
                              "visible", FALSE,
                              "valign", SIT_ALIGN_CENTER,
                              "accessible-role", SIT_ACCESSIBLE_ROLE_PRESENTATION,
                              NULL);
  sit_box_append (SIT_BOX (self->box), SIT_WIDGET (self->image));

  self->accelerator = g_object_new (SIT_TYPE_SHORTCUT_LABEL,
                                    "visible", TRUE,
                                    "valign", SIT_ALIGN_CENTER,
                                    NULL);
  sit_box_append (SIT_BOX (self->box), SIT_WIDGET (self->accelerator));

  self->title_box = g_object_new (SIT_TYPE_BOX,
                                  "visible", TRUE,
                                  "valign", SIT_ALIGN_CENTER,
                                  "hexpand", TRUE,
                                  "orientation", SIT_ORIENTATION_VERTICAL,
                                  NULL);
  sit_box_append (SIT_BOX (self->box), SIT_WIDGET (self->title_box));

  self->title = g_object_new (SIT_TYPE_LABEL,
                              "visible", TRUE,
                              "xalign", 0.0f,
                              NULL);
  sit_box_append (SIT_BOX (self->title_box), SIT_WIDGET (self->title));

  self->subtitle = g_object_new (SIT_TYPE_LABEL,
                                 "visible", FALSE,
                                 "xalign", 0.0f,
                                 NULL);
  sit_widget_add_css_class (SIT_WIDGET (self->subtitle), "dim-label");
  sit_box_append (SIT_BOX (self->title_box), SIT_WIDGET (self->subtitle));

#if 0
  sit_accessible_update_relation (SIT_ACCESSIBLE (self),
                                  SIT_ACCESSIBLE_RELATION_LABELLED_BY, self->accelerator, self->title, NULL,
                                  -1);
#endif

  sit_accessible_update_property (SIT_ACCESSIBLE (self),
                                  SIT_ACCESSIBLE_PROPERTY_DESCRIPTION, "",
                                  -1);
}
