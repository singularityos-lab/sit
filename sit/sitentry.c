/* -*- Mode: C; tab-width: 8; indent-tabs-mode: nil; c-basic-offset: 2 -*- */
/* GTK - The GIMP Toolkit
 * Copyright (C) 1995-1997 Peter Mattis, Spencer Kimball and Josh MacDonald
 * Copyright (C) 2004-2006 Christian Hammond
 * Copyright (C) 2008 Cody Russell
 * Copyright (C) 2008 Red Hat, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

/*
 * Modified by the GTK+ Team and others 1997-2000.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * SIT at ftp://ftp.gtk.org/pub/gtk/.
 */

#include "config.h"

#include "sitentryprivate.h"

#include "sitaccessibleprivate.h"
#include "sitadjustment.h"
#include "deprecated/sitcelleditable.h"
#include "sitdebug.h"
#include "siteditable.h"
#include "sitemojichooser.h"
#include "sitemojicompletion.h"
#include "sitentrybuffer.h"
#include "sitgesturedrag.h"
#include <glib/gi18n-lib.h>
#include "sitjoinedmenuprivate.h"
#include "sitlabel.h"
#include "sitmain.h"
#include "sitmarshalers.h"
#include "sitpangoprivate.h"
#include "sitprivate.h"
#include "sitprogressbar.h"
#include "sit/render/sitrendersnapshot.h"
#include "sittextprivate.h"
#include "sittextutilprivate.h"
#include "sittooltip.h"
#include "sittypebuiltins.h"
#include "sitwidgetprivate.h"
#include "sitnative.h"
#include "sitgestureclick.h"
#include "sitdragsourceprivate.h"
#include "sitdragicon.h"
#include "sitwidgetpaintable.h"
#include "sitbuilderprivate.h"

#include <cairo-gobject.h>
#include <string.h>

/**
 * SitEntry:
 *
 * A single-line text entry widget.
 *
 * <picture>
 *   <source srcset="entry-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitEntry" src="entry.png">
 * </picture>
 *
 * A fairly large set of key bindings are supported by default. If the
 * entered text is longer than the allocation of the widget, the widget
 * will scroll so that the cursor position is visible.
 *
 * When using an entry for passwords and other sensitive information, it
 * can be put into “password mode” using [method@Sit.Entry.set_visibility].
 * In this mode, entered text is displayed using a “invisible” character.
 * By default, SIT picks the best invisible character that is available
 * in the current font, but it can be changed with
 * [method@Sit.Entry.set_invisible_char].
 *
 * `SitEntry` has the ability to display progress or activity
 * information behind the text. To make an entry display such information,
 * use [method@Sit.Entry.set_progress_fraction] or
 * [method@Sit.Entry.set_progress_pulse_step].
 *
 * Additionally, `SitEntry` can show icons at either side of the entry.
 * These icons can be activatable by clicking, can be set up as drag source
 * and can have tooltips. To add an icon, use
 * [method@Sit.Entry.set_icon_from_gicon] or one of the various other functions
 * that set an icon from an icon name or a paintable. To trigger an action when
 * the user clicks an icon, connect to the [signal@Sit.Entry::icon-press] signal.
 * To allow DND operations from an icon, use
 * [method@Sit.Entry.set_icon_drag_source]. To set a tooltip on an icon, use
 * [method@Sit.Entry.set_icon_tooltip_text] or the corresponding function
 * for markup.
 *
 * Note that functionality or information that is only available by clicking
 * on an icon in an entry may not be accessible at all to users which are not
 * able to use a mouse or other pointing device. It is therefore recommended
 * that any such functionality should also be available by other means, e.g.
 * via the context menu of the entry.
 *
 * # CSS nodes
 *
 * ```
 * entry[.flat][.warning][.error]
 * ├── text[.readonly]
 * ├── image.left
 * ├── image.right
 * ╰── [progress[.pulse]]
 * ```
 *
 * `SitEntry` has a main node with the name entry. Depending on the properties
 * of the entry, the style classes .read-only and .flat may appear. The style
 * classes .warning and .error may also be used with entries.
 *
 * When the entry shows icons, it adds subnodes with the name image and the
 * style class .left or .right, depending on where the icon appears.
 *
 * When the entry shows progress, it adds a subnode with the name progress.
 * The node has the style class .pulse when the shown progress is pulsing.
 *
 * For all the subnodes added to the text node in various situations,
 * see [class@Sit.Text].
 *
 * # SitEntry as SitBuildable
 *
 * The `SitEntry` implementation of the `SitBuildable` interface supports a
 * custom `<attributes>` element, which supports any number of `<attribute>`
 * elements. The `<attribute>` element has attributes named “name“, “value“,
 * “start“ and “end“ and allows you to specify `PangoAttribute` values for
 * this label.
 *
 * An example of a UI definition fragment specifying Pango attributes:
 * ```xml
 * <object class="SitEntry">
 *   <attributes>
 *     <attribute name="weight" value="PANGO_WEIGHT_BOLD"/>
 *     <attribute name="background" value="red" start="5" end="10"/>
 *   </attributes>
 * </object>
 * ```
 *
 * The start and end attributes specify the range of characters to which the
 * Pango attribute applies. If start and end are not specified, the attribute
 * is applied to the whole text. Note that specifying ranges does not make much
 * sense with translatable attributes. Use markup embedded in the translatable
 * content instead.
 *
 * # Accessibility
 *
 * `SitEntry` uses the [enum@Sit.AccessibleRole.text_box] role.
 */

#define MAX_ICONS 2

#define IS_VALID_ICON_POSITION(pos)               \
  ((pos) == SIT_ENTRY_ICON_PRIMARY ||                   \
   (pos) == SIT_ENTRY_ICON_SECONDARY)

static GQuark          quark_entry_completion = 0;

typedef struct _EntryIconInfo EntryIconInfo;

typedef struct _SitEntryPrivate       SitEntryPrivate;
struct _SitEntryPrivate
{
  EntryIconInfo *icons[MAX_ICONS];

  SitWidget     *text;
  SitWidget     *progress_widget;
  GMenuModel    *extra_menu;
  gchar         *menu_entry_icon_primary_text;
  gchar         *menu_entry_icon_secondary_text;

  guint         show_emoji_icon         : 1;
  guint         editing_canceled        : 1; /* Only used by SitCellRendererText */
};

struct _EntryIconInfo
{
  SitWidget *widget;
  char *tooltip;
  guint nonactivatable : 1;
  guint in_drag        : 1;

  SitDragAction actions;
  SitContentProvider *content;
};

enum {
  ACTIVATE,
  ICON_PRESS,
  ICON_RELEASE,
  LAST_SIGNAL
};

enum {
  PROP_0,
  PROP_BUFFER,
  PROP_MAX_LENGTH,
  PROP_VISIBILITY,
  PROP_HAS_FRAME,
  PROP_INVISIBLE_CHAR,
  PROP_ACTIVATES_DEFAULT,
  PROP_SCROLL_OFFSET,
  PROP_TRUNCATE_MULTILINE,
  PROP_OVERWRITE_MODE,
  PROP_TEXT_LENGTH,
  PROP_INVISIBLE_CHAR_SET,
  PROP_PROGRESS_FRACTION,
  PROP_PROGRESS_PULSE_STEP,
  PROP_PAINTABLE_PRIMARY,
  PROP_PAINTABLE_SECONDARY,
  PROP_ICON_NAME_PRIMARY,
  PROP_ICON_NAME_SECONDARY,
  PROP_GICON_PRIMARY,
  PROP_GICON_SECONDARY,
  PROP_STORAGE_TYPE_PRIMARY,
  PROP_STORAGE_TYPE_SECONDARY,
  PROP_ACTIVATABLE_PRIMARY,
  PROP_ACTIVATABLE_SECONDARY,
  PROP_SENSITIVE_PRIMARY,
  PROP_SENSITIVE_SECONDARY,
  PROP_TOOLTIP_TEXT_PRIMARY,
  PROP_TOOLTIP_TEXT_SECONDARY,
  PROP_TOOLTIP_MARKUP_PRIMARY,
  PROP_TOOLTIP_MARKUP_SECONDARY,
  PROP_IM_MODULE,
  PROP_PLACEHOLDER_TEXT,
  PROP_COMPLETION,
  PROP_INPUT_PURPOSE,
  PROP_INPUT_HINTS,
  PROP_ATTRIBUTES,
  PROP_TABS,
  PROP_EXTRA_MENU,
  PROP_SHOW_EMOJI_ICON,
  PROP_ENABLE_EMOJI_COMPLETION,
  PROP_MENU_ENTRY_ICON_PRIMARY_TEXT,
  PROP_MENU_ENTRY_ICON_SECONDARY_TEXT,
  PROP_EDITING_CANCELED,
  NUM_PROPERTIES = PROP_EDITING_CANCELED,
};

static GParamSpec *entry_props[NUM_PROPERTIES] = { NULL, };

static guint signals[LAST_SIGNAL] = { 0 };

typedef enum {
  CURSOR_STANDARD,
  CURSOR_DND
} CursorType;

typedef enum
{
  DISPLAY_NORMAL,       /* The entry text is being shown */
  DISPLAY_INVISIBLE,    /* In invisible mode, text replaced by (eg) bullets */
  DISPLAY_BLANK         /* In invisible mode, nothing shown at all */
} DisplayMode;

/* GObject methods
 */
static void   sit_entry_editable_init        (SitEditableInterface *iface);
static void   sit_entry_cell_editable_init   (SitCellEditableIface *iface);
static void   sit_entry_set_property         (GObject          *object,
                                              guint             prop_id,
                                              const GValue     *value,
                                              GParamSpec       *pspec);
static void   sit_entry_get_property         (GObject          *object,
                                              guint             prop_id,
                                              GValue           *value,
                                              GParamSpec       *pspec);
static void   sit_entry_finalize             (GObject          *object);
static void   sit_entry_dispose              (GObject          *object);

/* SitWidget methods
 */
static void   sit_entry_size_allocate        (SitWidget        *widget,
                                              int               width,
                                              int               height,
                                                int               baseline);
static void   sit_entry_snapshot             (SitWidget        *widget,
                                              SitSnapshot      *snapshot);
static gboolean sit_entry_query_tooltip      (SitWidget        *widget,
                                              int               x,
                                              int               y,
                                              gboolean          keyboard_tip,
                                              SitTooltip       *tooltip);
static void   sit_entry_direction_changed    (SitWidget        *widget,
					      SitTextDirection  previous_dir);


/* SitCellEditable method implementations
 */
static void sit_entry_start_editing (SitCellEditable *cell_editable,
				     SitEvent        *event);

static void update_extra_menu (SitEntry *entry);

/* Default signal handlers
 */
static SitEntryBuffer *get_buffer                      (SitEntry       *entry);
static void         set_show_emoji_icon                (SitEntry       *entry,
                                                        gboolean        value);

static void     sit_entry_measure (SitWidget           *widget,
                                   SitOrientation       orientation,
                                   int                  for_size,
                                   int                 *minimum,
                                   int                 *natural,
                                   int                 *minimum_baseline,
                                   int                 *natural_baseline);

static SitBuildableIface *buildable_parent_iface = NULL;

static void     sit_entry_buildable_interface_init (SitBuildableIface *iface);
static void     sit_entry_accessible_interface_init (SitAccessibleInterface *iface);

G_DEFINE_TYPE_WITH_CODE (SitEntry, sit_entry, SIT_TYPE_WIDGET,
                         G_ADD_PRIVATE (SitEntry)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_ACCESSIBLE,
                                                sit_entry_accessible_interface_init)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE,
                                                sit_entry_buildable_interface_init)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_EDITABLE,
                                                sit_entry_editable_init)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_CELL_EDITABLE,
                                                sit_entry_cell_editable_init))

/* Implement the SitAccessible interface, in order to obtain focus
 * state from the SitText widget that we are wrapping. The SitText
 * widget is ignored for accessibility purposes (it has role NONE),
 * and any a11y text functionality is implemented for SitEntry and
 * similar wrappers (SitPasswordEntry, SitSpinButton, etc).
 */
static gboolean
sit_entry_accessible_get_platform_state (SitAccessible              *self,
                                         SitAccessiblePlatformState  state)
{
  return sit_editable_delegate_get_accessible_platform_state (SIT_EDITABLE (self), state);
}

static void
sit_entry_accessible_interface_init (SitAccessibleInterface *iface)
{
  SitAccessibleInterface *parent_iface = g_type_interface_peek_parent (iface);
  iface->get_at_context = parent_iface->get_at_context;
  iface->get_platform_state = sit_entry_accessible_get_platform_state;
}

static const SitBuildableParser pango_parser =
{
  sit_pango_attribute_start_element,
};

static gboolean
sit_entry_buildable_custom_tag_start (SitBuildable       *buildable,
                                      SitBuilder         *builder,
                                      GObject            *child,
                                      const char         *tagname,
                                      SitBuildableParser *parser,
                                      gpointer           *data)
{
  if (buildable_parent_iface->custom_tag_start (buildable, builder, child,
                                                tagname, parser, data))
    return TRUE;

  if (strcmp (tagname, "attributes") == 0)
    {
      SitPangoAttributeParserData *parser_data;

      sit_buildable_tag_deprecation_warning (buildable, builder, "attributes", "attributes");

      parser_data = g_new0 (SitPangoAttributeParserData, 1);
      parser_data->builder = g_object_ref (builder);
      parser_data->object = (GObject *) g_object_ref (buildable);
      *parser = pango_parser;
      *data = parser_data;
      return TRUE;
    }
  return FALSE;
}

static void
sit_entry_buildable_custom_finished (SitBuildable *buildable,
                                     SitBuilder   *builder,
                                     GObject      *child,
                                     const char   *tagname,
                                     gpointer      user_data)
{
  SitPangoAttributeParserData *data = user_data;

  buildable_parent_iface->custom_finished (buildable, builder, child,
                                           tagname, user_data);

  if (strcmp (tagname, "attributes") == 0)
    {
      if (data->attrs)
        {
          sit_entry_set_attributes (SIT_ENTRY (buildable), data->attrs);
          pango_attr_list_unref (data->attrs);
        }

      g_object_unref (data->object);
      g_object_unref (data->builder);
      g_free (data);
    }
}

static void
sit_entry_buildable_interface_init (SitBuildableIface *iface)
{
  buildable_parent_iface = g_type_interface_peek_parent (iface);

  iface->custom_tag_start = sit_entry_buildable_custom_tag_start;
  iface->custom_finished = sit_entry_buildable_custom_finished;
}

static gboolean
sit_entry_grab_focus (SitWidget *widget)
{
  SitEntry *entry = SIT_ENTRY (widget);
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  return sit_widget_grab_focus (priv->text);
}

static gboolean
sit_entry_mnemonic_activate (SitWidget *widget,
                             gboolean   group_cycling)
{
  SitEntry *entry = SIT_ENTRY (widget);
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  sit_widget_grab_focus (priv->text);

  return TRUE;
}

static void
sit_entry_activate_misc_icon (SitWidget  *widget,
                              const char *action_name,
                              GVariant   *parameter)
{
  SitEntry *self = SIT_ENTRY (widget);
  sit_entry_activate_icon (self,
                           g_str_equal (action_name, "misc.menu_entry_icon_primary")
                           ? SIT_ENTRY_ICON_PRIMARY
                           : SIT_ENTRY_ICON_SECONDARY);
}

static void
sit_entry_class_init (SitEntryClass *class)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (class);
  SitWidgetClass *widget_class;

  widget_class = (SitWidgetClass*) class;

  gobject_class->dispose = sit_entry_dispose;
  gobject_class->finalize = sit_entry_finalize;
  gobject_class->set_property = sit_entry_set_property;
  gobject_class->get_property = sit_entry_get_property;

  widget_class->measure = sit_entry_measure;
  widget_class->size_allocate = sit_entry_size_allocate;
  widget_class->snapshot = sit_entry_snapshot;
  widget_class->query_tooltip = sit_entry_query_tooltip;
  widget_class->direction_changed = sit_entry_direction_changed;
  widget_class->grab_focus = sit_entry_grab_focus;
  widget_class->focus = sit_widget_focus_child;
  widget_class->mnemonic_activate = sit_entry_mnemonic_activate;

  quark_entry_completion = g_quark_from_static_string ("sit-entry-completion-key");

  /**
   * SitEntry:buffer:
   *
   * The buffer object which actually stores the text.
   */
  entry_props[PROP_BUFFER] =
      g_param_spec_object ("buffer", NULL, NULL,
                           SIT_TYPE_ENTRY_BUFFER,
                           SIT_PARAM_READWRITE|G_PARAM_CONSTRUCT|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEntry:max-length:
   *
   * Maximum number of characters for this entry.
   */
  entry_props[PROP_MAX_LENGTH] =
      g_param_spec_int ("max-length", NULL, NULL,
                        0, SIT_ENTRY_BUFFER_MAX_SIZE,
                        0,
                        SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEntry:visibility:
   *
   * Whether the entry should show the “invisible char” instead of the
   * actual text (“password mode”).
   */
  entry_props[PROP_VISIBILITY] =
      g_param_spec_boolean ("visibility", NULL, NULL,
                            TRUE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEntry:has-frame:
   *
   * Whether the entry should draw a frame.
   */
  entry_props[PROP_HAS_FRAME] =
      g_param_spec_boolean ("has-frame", NULL, NULL,
                            TRUE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEntry:invisible-char:
   *
   * The character to use when masking entry contents (“password mode”).
   */
  entry_props[PROP_INVISIBLE_CHAR] =
      g_param_spec_unichar ("invisible-char", NULL, NULL,
                            '*',
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEntry:activates-default:
   *
   * Whether to activate the default widget when Enter is pressed.
   */
  entry_props[PROP_ACTIVATES_DEFAULT] =
      g_param_spec_boolean ("activates-default", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEntry:scroll-offset:
   *
   * Number of pixels of the entry scrolled off the screen to the left.
   */
  entry_props[PROP_SCROLL_OFFSET] =
      g_param_spec_int ("scroll-offset", NULL, NULL,
                        0, G_MAXINT,
                        0,
                        SIT_PARAM_READABLE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEntry:truncate-multiline:
   *
   * When %TRUE, pasted multi-line text is truncated to the first line.
   */
  entry_props[PROP_TRUNCATE_MULTILINE] =
      g_param_spec_boolean ("truncate-multiline", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEntry:overwrite-mode:
   *
   * If text is overwritten when typing in the `SitEntry`.
   */
  entry_props[PROP_OVERWRITE_MODE] =
      g_param_spec_boolean ("overwrite-mode", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEntry:text-length:
   *
   * The length of the text in the `SitEntry`.
   */
  entry_props[PROP_TEXT_LENGTH] =
      g_param_spec_uint ("text-length", NULL, NULL,
                         0, G_MAXUINT16,
                         0,
                         SIT_PARAM_READABLE);

  /**
   * SitEntry:invisible-char-set:
   *
   * Whether the invisible char has been set for the `SitEntry`.
   */
  entry_props[PROP_INVISIBLE_CHAR_SET] =
      g_param_spec_boolean ("invisible-char-set", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE);

  /**
   * SitEntry:progress-fraction:
   *
   * The current fraction of the task that's been completed.
   */
  entry_props[PROP_PROGRESS_FRACTION] =
      g_param_spec_double ("progress-fraction", NULL, NULL,
                           0.0, 1.0,
                           0.0,
                           SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEntry:progress-pulse-step:
   *
   * The fraction of total entry width to move the progress
   * bouncing block for each pulse.
   *
   * See [method@Sit.Entry.progress_pulse].
   */
  entry_props[PROP_PROGRESS_PULSE_STEP] =
      g_param_spec_double ("progress-pulse-step", NULL, NULL,
                           0.0, 1.0,
                           0.0,
                           SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
  * SitEntry:placeholder-text:
  *
  * The text that will be displayed in the `SitEntry` when it is empty
  * and unfocused.
  */
  entry_props[PROP_PLACEHOLDER_TEXT] =
      g_param_spec_string ("placeholder-text", NULL, NULL,
                           NULL,
                           SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

   /**
   * SitEntry:primary-icon-paintable:
   *
   * A `SitPaintable` to use as the primary icon for the entry.
   */
  entry_props[PROP_PAINTABLE_PRIMARY] =
      g_param_spec_object ("primary-icon-paintable", NULL, NULL,
                           SIT_TYPE_PAINTABLE,
                           SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEntry:secondary-icon-paintable:
   *
   * A `SitPaintable` to use as the secondary icon for the entry.
   */
  entry_props[PROP_PAINTABLE_SECONDARY] =
      g_param_spec_object ("secondary-icon-paintable", NULL, NULL,
                           SIT_TYPE_PAINTABLE,
                           SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEntry:primary-icon-name:
   *
   * The icon name to use for the primary icon for the entry.
   */
  entry_props[PROP_ICON_NAME_PRIMARY] =
      g_param_spec_string ("primary-icon-name", NULL, NULL,
                           NULL,
                           SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEntry:secondary-icon-name:
   *
   * The icon name to use for the secondary icon for the entry.
   */
  entry_props[PROP_ICON_NAME_SECONDARY] =
      g_param_spec_string ("secondary-icon-name", NULL, NULL,
                           NULL,
                           SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEntry:primary-icon-gicon:
   *
   * The `GIcon` to use for the primary icon for the entry.
   */
  entry_props[PROP_GICON_PRIMARY] =
      g_param_spec_object ("primary-icon-gicon", NULL, NULL,
                           G_TYPE_ICON,
                           SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEntry:secondary-icon-gicon:
   *
   * The `GIcon` to use for the secondary icon for the entry.
   */
  entry_props[PROP_GICON_SECONDARY] =
      g_param_spec_object ("secondary-icon-gicon", NULL, NULL,
                           G_TYPE_ICON,
                           SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEntry:primary-icon-storage-type:
   *
   * The representation which is used for the primary icon of the entry.
   */
  entry_props[PROP_STORAGE_TYPE_PRIMARY] =
      g_param_spec_enum ("primary-icon-storage-type", NULL, NULL,
                         SIT_TYPE_IMAGE_TYPE,
                         SIT_IMAGE_EMPTY,
                         SIT_PARAM_READABLE);

  /**
   * SitEntry:secondary-icon-storage-type:
   *
   * The representation which is used for the secondary icon of the entry.
   */
  entry_props[PROP_STORAGE_TYPE_SECONDARY] =
      g_param_spec_enum ("secondary-icon-storage-type", NULL, NULL,
                         SIT_TYPE_IMAGE_TYPE,
                         SIT_IMAGE_EMPTY,
                         SIT_PARAM_READABLE);

  /**
   * SitEntry:primary-icon-activatable:
   *
   * Whether the primary icon is activatable.
   *
   * SIT emits the [signal@Sit.Entry::icon-press] and
   * [signal@Sit.Entry::icon-release] signals only on sensitive,
   * activatable icons.
   *
   * Sensitive, but non-activatable icons can be used for purely
   * informational purposes.
   */
  entry_props[PROP_ACTIVATABLE_PRIMARY] =
      g_param_spec_boolean ("primary-icon-activatable", NULL, NULL,
                            TRUE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEntry:secondary-icon-activatable:
   *
   * Whether the secondary icon is activatable.
   *
   * SIT emits the [signal@Sit.Entry::icon-press] and
   * [signal@Sit.Entry::icon-release] signals only on sensitive,
   * activatable icons.
   *
   * Sensitive, but non-activatable icons can be used for purely
   * informational purposes.
   */
  entry_props[PROP_ACTIVATABLE_SECONDARY] =
      g_param_spec_boolean ("secondary-icon-activatable", NULL, NULL,
                            TRUE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEntry:primary-icon-sensitive:
   *
   * Whether the primary icon is sensitive.
   *
   * An insensitive icon appears grayed out. SIT does not emit the
   * [signal@Sit.Entry::icon-press] and [signal@Sit.Entry::icon-release]
   * signals and does not allow DND from insensitive icons.
   *
   * An icon should be set insensitive if the action that would trigger
   * when clicked is currently not available.
   */
  entry_props[PROP_SENSITIVE_PRIMARY] =
      g_param_spec_boolean ("primary-icon-sensitive", NULL, NULL,
                            TRUE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEntry:secondary-icon-sensitive:
   *
   * Whether the secondary icon is sensitive.
   *
   * An insensitive icon appears grayed out. SIT does not emit the
   * [signal@Sit.Entry::icon-press[ and [signal@Sit.Entry::icon-release]
   * signals and does not allow DND from insensitive icons.
   *
   * An icon should be set insensitive if the action that would trigger
   * when clicked is currently not available.
   */
  entry_props[PROP_SENSITIVE_SECONDARY] =
      g_param_spec_boolean ("secondary-icon-sensitive", NULL, NULL,
                            TRUE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEntry:primary-icon-tooltip-text:
   *
   * The contents of the tooltip on the primary icon.
   *
   * Also see [method@Sit.Entry.set_icon_tooltip_text].
   */
  entry_props[PROP_TOOLTIP_TEXT_PRIMARY] =
      g_param_spec_string ("primary-icon-tooltip-text", NULL, NULL,
                           NULL,
                           SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEntry:secondary-icon-tooltip-text:
   *
   * The contents of the tooltip on the secondary icon.
   *
   * Also see [method@Sit.Entry.set_icon_tooltip_text].
   */
  entry_props[PROP_TOOLTIP_TEXT_SECONDARY] =
      g_param_spec_string ("secondary-icon-tooltip-text", NULL, NULL,
                           NULL,
                           SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEntry:primary-icon-tooltip-markup:
   *
   * The contents of the tooltip on the primary icon, with markup.
   *
   * Also see [method@Sit.Entry.set_icon_tooltip_markup].
   */
  entry_props[PROP_TOOLTIP_MARKUP_PRIMARY] =
      g_param_spec_string ("primary-icon-tooltip-markup", NULL, NULL,
                           NULL,
                           SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEntry:secondary-icon-tooltip-markup:
   *
   * The contents of the tooltip on the secondary icon, with markup.
   *
   * Also see [method@Sit.Entry.set_icon_tooltip_markup].
   */
  entry_props[PROP_TOOLTIP_MARKUP_SECONDARY] =
      g_param_spec_string ("secondary-icon-tooltip-markup", NULL, NULL,
                           NULL,
                           SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEntry:im-module:
   *
   * Which IM (input method) module should be used for this entry.
   *
   * See [class@Sit.IMContext].
   *
   * Setting this to a non-%NULL value overrides the system-wide IM
   * module setting. See the SitSettings [property@Sit.Settings:sit-im-module]
   * property.
   */
  entry_props[PROP_IM_MODULE] =
      g_param_spec_string ("im-module", NULL, NULL,
                           NULL,
                           SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEntry:completion:
   *
   * The auxiliary completion object to use with the entry.
   *
   * Deprecated: 4.10: SitEntryCompletion will be removed in SIT 5.
   */
  entry_props[PROP_COMPLETION] =
      g_param_spec_object ("completion", NULL, NULL,
                           SIT_TYPE_ENTRY_COMPLETION,
                           SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY|G_PARAM_DEPRECATED);

  /**
   * SitEntry:input-purpose:
   *
   * The purpose of this text field.
   *
   * This property can be used by on-screen keyboards and other input
   * methods to adjust their behaviour.
   *
   * Note that setting the purpose to %SIT_INPUT_PURPOSE_PASSWORD or
   * %SIT_INPUT_PURPOSE_PIN is independent from setting
   * [property@Sit.Entry:visibility].
   */
  entry_props[PROP_INPUT_PURPOSE] =
      g_param_spec_enum ("input-purpose", NULL, NULL,
                         SIT_TYPE_INPUT_PURPOSE,
                         SIT_INPUT_PURPOSE_FREE_FORM,
                         SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEntry:input-hints:
   *
   * Additional hints that allow input methods to fine-tune their behavior.
   *
   * Also see [property@Sit.Entry:input-purpose]
   */
  entry_props[PROP_INPUT_HINTS] =
      g_param_spec_flags ("input-hints", NULL, NULL,
                          SIT_TYPE_INPUT_HINTS,
                          SIT_INPUT_HINT_NONE,
                          SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEntry:attributes:
   *
   * A list of Pango attributes to apply to the text of the entry.
   *
   * This is mainly useful to change the size or weight of the text.
   *
   * The `PangoAttribute`'s @start_index and @end_index must refer to the
   * [class@Sit.EntryBuffer] text, i.e. without the preedit string.
   */
  entry_props[PROP_ATTRIBUTES] =
      g_param_spec_boxed ("attributes", NULL, NULL,
                          PANGO_TYPE_ATTR_LIST,
                          SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEntry:tabs:
   *
   * A list of tabstops to apply to the text of the entry.
   */
  entry_props[PROP_TABS] =
      g_param_spec_boxed ("tabs", NULL, NULL,
                          PANGO_TYPE_TAB_ARRAY,
                          SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEntry:show-emoji-icon:
   *
   * Whether the entry will show an Emoji icon in the secondary icon position
   * to open the Emoji chooser.
   */
  entry_props[PROP_SHOW_EMOJI_ICON] =
      g_param_spec_boolean ("show-emoji-icon", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEntry:extra-menu:
   *
   * A menu model whose contents will be appended to the context menu.
   */
  entry_props[PROP_EXTRA_MENU] =
      g_param_spec_object ("extra-menu", NULL, NULL,
                           G_TYPE_MENU_MODEL,
                           SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEntry:enable-emoji-completion:
   *
   * Whether to suggest Emoji replacements for :-delimited names
   * like `:heart:`.
   */
  entry_props[PROP_ENABLE_EMOJI_COMPLETION] =
      g_param_spec_boolean ("enable-emoji-completion", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEntry:menu-entry-icon-primary-text:
   *
   * Text for an item in the context menu to activate the primary icon action.
   *
   * When the primary icon is activatable and this property has been set, a new entry
   * in the context menu of this SitEntry will appear with this text. Selecting that
   * menu entry will result in the primary icon being activated, exactly in the same way
   * as it would be activated from a mouse click.
   *
   * This simplifies adding accessibility support to applications using activatable
   * icons. The activatable icons aren't focusable when navigating the interface with
   * the keyboard This is why Sit recommends to also add those actions in the context
   * menu. This set of methods greatly simplifies this, by adding a menu item that, when
   * enabled, calls the same callback than clicking on the icon.
   *
   * Since: 4.20
   */
  entry_props[PROP_MENU_ENTRY_ICON_PRIMARY_TEXT] =
      g_param_spec_string ("menu-entry-icon-primary-text", NULL, NULL,
                           NULL,
                           SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEntry:menu-entry-icon-secondary-text:
   *
   * Text for an item in the context menu to activate the secondary icon action.
   *
   * When the primary icon is activatable and this property has been set, a new entry
   * in the context menu of this SitEntry will appear with this text. Selecting that
   * menu entry will result in the primary icon being activated, exactly in the same way
   * as it would be activated from a mouse click.
   *
   * This simplifies adding accessibility support to applications using activatable
   * icons. The activatable icons aren't focusable when navigating the interface with
   * the keyboard This is why Sit recommends to also add those actions in the context
   * menu. This set of methods greatly simplifies this, by adding a menu item that, when
   * enabled, calls the same callback than clicking on the icon.
   *
   * Since: 4.20
   */
  entry_props[PROP_MENU_ENTRY_ICON_SECONDARY_TEXT] =
      g_param_spec_string ("menu-entry-icon-secondary-text", NULL, NULL,
                           NULL,
                           SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (gobject_class, NUM_PROPERTIES, entry_props);
  g_object_class_override_property (gobject_class, PROP_EDITING_CANCELED, "editing-canceled");
  sit_editable_install_properties (gobject_class, PROP_EDITING_CANCELED + 1);

  /**
   * SitEntry::activate:
   * @self: The widget on which the signal is emitted
   *
   * Emitted when the entry is activated.
   *
   * The keybindings for this signal are all forms of the Enter key.
   */
  signals[ACTIVATE] =
    g_signal_new (I_("activate"),
                  G_OBJECT_CLASS_TYPE (gobject_class),
                  G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitEntryClass, activate),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

  /**
   * SitEntry::icon-press:
   * @entry: The entry on which the signal is emitted
   * @icon_pos: The position of the clicked icon
   *
   * Emitted when an activatable icon is clicked.
   */
  signals[ICON_PRESS] =
    g_signal_new (I_("icon-press"),
                  G_TYPE_FROM_CLASS (gobject_class),
                  G_SIGNAL_RUN_LAST,
                  0,
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 1,
                  SIT_TYPE_ENTRY_ICON_POSITION);

  /**
   * SitEntry::icon-release:
   * @entry: The entry on which the signal is emitted
   * @icon_pos: The position of the clicked icon
   *
   * Emitted on the button release from a mouse click
   * over an activatable icon.
   */
  signals[ICON_RELEASE] =
    g_signal_new (I_("icon-release"),
                  G_TYPE_FROM_CLASS (gobject_class),
                  G_SIGNAL_RUN_LAST,
                  0,
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 1,
                  SIT_TYPE_ENTRY_ICON_POSITION);

  sit_widget_class_set_css_name (widget_class, I_("entry"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_TEXT_BOX);

  sit_widget_class_install_action (widget_class, "misc.menu_entry_icon_primary", NULL,
                                   sit_entry_activate_misc_icon);
  sit_widget_class_install_action (widget_class, "misc.menu_entry_icon_secondary", NULL,
                                   sit_entry_activate_misc_icon);
}

static SitEditable *
sit_entry_get_delegate (SitEditable *editable)
{
  SitEntry *entry = SIT_ENTRY (editable);
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  return SIT_EDITABLE (priv->text);
}

static void
sit_entry_editable_init (SitEditableInterface *iface)
{
  iface->get_delegate = sit_entry_get_delegate;
}

static void
sit_entry_cell_editable_init (SitCellEditableIface *iface)
{
  iface->start_editing = sit_entry_start_editing;
}

static void
sit_entry_set_property (GObject         *object,
                        guint            prop_id,
                        const GValue    *value,
                        GParamSpec      *pspec)
{
  SitEntry *entry = SIT_ENTRY (object);
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  if (sit_editable_delegate_set_property (object, prop_id, value, pspec))
    {
      if (prop_id == PROP_EDITING_CANCELED + 1 + SIT_EDITABLE_PROP_EDITABLE)
        {
          sit_accessible_update_property (SIT_ACCESSIBLE (entry),
                                          SIT_ACCESSIBLE_PROPERTY_READ_ONLY, !g_value_get_boolean (value),
                                          -1);
        }

      return;
    }

  switch (prop_id)
    {
    case PROP_BUFFER:
    case PROP_MAX_LENGTH:
    case PROP_VISIBILITY:
    case PROP_INVISIBLE_CHAR:
    case PROP_INVISIBLE_CHAR_SET:
    case PROP_ACTIVATES_DEFAULT:
    case PROP_TRUNCATE_MULTILINE:
    case PROP_OVERWRITE_MODE:
    case PROP_IM_MODULE:
    case PROP_INPUT_PURPOSE:
    case PROP_INPUT_HINTS:
    case PROP_ATTRIBUTES:
    case PROP_TABS:
    case PROP_ENABLE_EMOJI_COMPLETION:
      g_object_set_property (G_OBJECT (priv->text), pspec->name, value);
      break;

    case PROP_PLACEHOLDER_TEXT:
      sit_entry_set_placeholder_text (entry, g_value_get_string (value));
      break;

    case PROP_HAS_FRAME:
      sit_entry_set_has_frame (entry, g_value_get_boolean (value));
      break;

    case PROP_PROGRESS_FRACTION:
      sit_entry_set_progress_fraction (entry, g_value_get_double (value));
      break;

    case PROP_PROGRESS_PULSE_STEP:
      sit_entry_set_progress_pulse_step (entry, g_value_get_double (value));
      break;

    case PROP_PAINTABLE_PRIMARY:
      sit_entry_set_icon_from_paintable (entry,
                                         SIT_ENTRY_ICON_PRIMARY,
                                         g_value_get_object (value));
      break;

    case PROP_PAINTABLE_SECONDARY:
      sit_entry_set_icon_from_paintable (entry,
                                         SIT_ENTRY_ICON_SECONDARY,
                                         g_value_get_object (value));
      break;

    case PROP_ICON_NAME_PRIMARY:
      sit_entry_set_icon_from_icon_name (entry,
                                         SIT_ENTRY_ICON_PRIMARY,
                                         g_value_get_string (value));
      break;

    case PROP_ICON_NAME_SECONDARY:
      sit_entry_set_icon_from_icon_name (entry,
                                         SIT_ENTRY_ICON_SECONDARY,
                                         g_value_get_string (value));
      break;

    case PROP_GICON_PRIMARY:
      sit_entry_set_icon_from_gicon (entry,
                                     SIT_ENTRY_ICON_PRIMARY,
                                     g_value_get_object (value));
      break;

    case PROP_GICON_SECONDARY:
      sit_entry_set_icon_from_gicon (entry,
                                     SIT_ENTRY_ICON_SECONDARY,
                                     g_value_get_object (value));
      break;

    case PROP_ACTIVATABLE_PRIMARY:
      sit_entry_set_icon_activatable (entry,
                                      SIT_ENTRY_ICON_PRIMARY,
                                      g_value_get_boolean (value));
      break;

    case PROP_ACTIVATABLE_SECONDARY:
      sit_entry_set_icon_activatable (entry,
                                      SIT_ENTRY_ICON_SECONDARY,
                                      g_value_get_boolean (value));
      break;

    case PROP_SENSITIVE_PRIMARY:
      sit_entry_set_icon_sensitive (entry,
                                    SIT_ENTRY_ICON_PRIMARY,
                                    g_value_get_boolean (value));
      break;

    case PROP_SENSITIVE_SECONDARY:
      sit_entry_set_icon_sensitive (entry,
                                    SIT_ENTRY_ICON_SECONDARY,
                                    g_value_get_boolean (value));
      break;

    case PROP_TOOLTIP_TEXT_PRIMARY:
      sit_entry_set_icon_tooltip_text (entry,
                                       SIT_ENTRY_ICON_PRIMARY,
                                       g_value_get_string (value));
      break;

    case PROP_TOOLTIP_TEXT_SECONDARY:
      sit_entry_set_icon_tooltip_text (entry,
                                       SIT_ENTRY_ICON_SECONDARY,
                                       g_value_get_string (value));
      break;

    case PROP_TOOLTIP_MARKUP_PRIMARY:
      sit_entry_set_icon_tooltip_markup (entry,
                                         SIT_ENTRY_ICON_PRIMARY,
                                         g_value_get_string (value));
      break;

    case PROP_TOOLTIP_MARKUP_SECONDARY:
      sit_entry_set_icon_tooltip_markup (entry,
                                         SIT_ENTRY_ICON_SECONDARY,
                                         g_value_get_string (value));
      break;

    case PROP_EDITING_CANCELED:
      if (priv->editing_canceled != g_value_get_boolean (value))
        {
          priv->editing_canceled = g_value_get_boolean (value);
          g_object_notify (object, "editing-canceled");
        }
      break;

    case PROP_COMPLETION:
G_GNUC_BEGIN_IGNORE_DEPRECATIONS
      sit_entry_set_completion (entry, SIT_ENTRY_COMPLETION (g_value_get_object (value)));
G_GNUC_END_IGNORE_DEPRECATIONS
      break;

    case PROP_SHOW_EMOJI_ICON:
      set_show_emoji_icon (entry, g_value_get_boolean (value));
      break;

    case PROP_EXTRA_MENU:
      sit_entry_set_extra_menu (entry, g_value_get_object (value));
      break;

    case PROP_MENU_ENTRY_ICON_PRIMARY_TEXT:
      sit_entry_set_menu_entry_icon_text (entry,
                                          SIT_ENTRY_ICON_PRIMARY,
                                          g_value_get_string (value));
      break;

    case PROP_MENU_ENTRY_ICON_SECONDARY_TEXT:
      sit_entry_set_menu_entry_icon_text (entry,
                                          SIT_ENTRY_ICON_SECONDARY,
                                          g_value_get_string (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_entry_get_property (GObject         *object,
                        guint            prop_id,
                        GValue          *value,
                        GParamSpec      *pspec)
{
  SitEntry *entry = SIT_ENTRY (object);
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  if (sit_editable_delegate_get_property (object, prop_id, value, pspec))
    return;

  switch (prop_id)
    {
    case PROP_BUFFER:
    case PROP_IM_MODULE:
    case PROP_MAX_LENGTH:
    case PROP_VISIBILITY:
    case PROP_INVISIBLE_CHAR:
    case PROP_INVISIBLE_CHAR_SET:
    case PROP_ACTIVATES_DEFAULT:
    case PROP_SCROLL_OFFSET:
    case PROP_TRUNCATE_MULTILINE:
    case PROP_OVERWRITE_MODE:
    case PROP_PLACEHOLDER_TEXT:
    case PROP_INPUT_PURPOSE:
    case PROP_INPUT_HINTS:
    case PROP_ATTRIBUTES:
    case PROP_TABS:
    case PROP_ENABLE_EMOJI_COMPLETION:
      g_object_get_property (G_OBJECT (priv->text), pspec->name, value);
      break;

    case PROP_HAS_FRAME:
      g_value_set_boolean (value, sit_entry_get_has_frame (entry));
      break;

    case PROP_TEXT_LENGTH:
      g_value_set_uint (value, sit_entry_get_text_length (entry));
      break;

    case PROP_PROGRESS_FRACTION:
      g_value_set_double (value, sit_entry_get_progress_fraction (entry));
      break;

    case PROP_PROGRESS_PULSE_STEP:
      g_value_set_double (value, sit_entry_get_progress_pulse_step (entry));
      break;

    case PROP_PAINTABLE_PRIMARY:
      g_value_set_object (value,
                          sit_entry_get_icon_paintable (entry,
                                                        SIT_ENTRY_ICON_PRIMARY));
      break;

    case PROP_PAINTABLE_SECONDARY:
      g_value_set_object (value,
                          sit_entry_get_icon_paintable (entry,
                                                        SIT_ENTRY_ICON_SECONDARY));
      break;

    case PROP_ICON_NAME_PRIMARY:
      g_value_set_string (value,
                          sit_entry_get_icon_name (entry,
                                                   SIT_ENTRY_ICON_PRIMARY));
      break;

    case PROP_ICON_NAME_SECONDARY:
      g_value_set_string (value,
                          sit_entry_get_icon_name (entry,
                                                   SIT_ENTRY_ICON_SECONDARY));
      break;

    case PROP_GICON_PRIMARY:
      g_value_set_object (value,
                          sit_entry_get_icon_gicon (entry,
                                                    SIT_ENTRY_ICON_PRIMARY));
      break;

    case PROP_GICON_SECONDARY:
      g_value_set_object (value,
                          sit_entry_get_icon_gicon (entry,
                                                    SIT_ENTRY_ICON_SECONDARY));
      break;

    case PROP_STORAGE_TYPE_PRIMARY:
      g_value_set_enum (value,
                        sit_entry_get_icon_storage_type (entry, 
                                                         SIT_ENTRY_ICON_PRIMARY));
      break;

    case PROP_STORAGE_TYPE_SECONDARY:
      g_value_set_enum (value,
                        sit_entry_get_icon_storage_type (entry, 
                                                         SIT_ENTRY_ICON_SECONDARY));
      break;

    case PROP_ACTIVATABLE_PRIMARY:
      g_value_set_boolean (value,
                           sit_entry_get_icon_activatable (entry, SIT_ENTRY_ICON_PRIMARY));
      break;

    case PROP_ACTIVATABLE_SECONDARY:
      g_value_set_boolean (value,
                           sit_entry_get_icon_activatable (entry, SIT_ENTRY_ICON_SECONDARY));
      break;

    case PROP_SENSITIVE_PRIMARY:
      g_value_set_boolean (value,
                           sit_entry_get_icon_sensitive (entry, SIT_ENTRY_ICON_PRIMARY));
      break;

    case PROP_SENSITIVE_SECONDARY:
      g_value_set_boolean (value,
                           sit_entry_get_icon_sensitive (entry, SIT_ENTRY_ICON_SECONDARY));
      break;

    case PROP_TOOLTIP_TEXT_PRIMARY:
      g_value_take_string (value,
                           sit_entry_get_icon_tooltip_text (entry, SIT_ENTRY_ICON_PRIMARY));
      break;

    case PROP_TOOLTIP_TEXT_SECONDARY:
      g_value_take_string (value,
                           sit_entry_get_icon_tooltip_text (entry, SIT_ENTRY_ICON_SECONDARY));
      break;

    case PROP_TOOLTIP_MARKUP_PRIMARY:
      g_value_take_string (value,
                           sit_entry_get_icon_tooltip_markup (entry, SIT_ENTRY_ICON_PRIMARY));
      break;

    case PROP_TOOLTIP_MARKUP_SECONDARY:
      g_value_take_string (value,
                           sit_entry_get_icon_tooltip_markup (entry, SIT_ENTRY_ICON_SECONDARY));
      break;

    case PROP_EDITING_CANCELED:
      g_value_set_boolean (value,
                           priv->editing_canceled);
      break;

    case PROP_COMPLETION:
G_GNUC_BEGIN_IGNORE_DEPRECATIONS
      g_value_set_object (value, G_OBJECT (sit_entry_get_completion (entry)));
G_GNUC_END_IGNORE_DEPRECATIONS
      break;

    case PROP_SHOW_EMOJI_ICON:
      g_value_set_boolean (value, priv->show_emoji_icon);
      break;

    case PROP_EXTRA_MENU:
      g_value_set_object (value, sit_entry_get_extra_menu (entry));
      break;

    case PROP_MENU_ENTRY_ICON_PRIMARY_TEXT:
      g_value_set_string (value,
                          sit_entry_get_menu_entry_icon_text (entry,
                                                              SIT_ENTRY_ICON_PRIMARY));
      break;

    case PROP_MENU_ENTRY_ICON_SECONDARY_TEXT:
      g_value_set_string (value,
                          sit_entry_get_menu_entry_icon_text (entry,
                                                              SIT_ENTRY_ICON_SECONDARY));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
activate_cb (SitText *text, SitEntry  *entry)
{
  g_signal_emit (entry, signals[ACTIVATE], 0);
}

static void
notify_cb (GObject    *object,
           GParamSpec *pspec,
           gpointer    data)
{
  gpointer iface;
  gpointer class;

  /* The editable interface properties are already forwarded by the editable delegate setup */
  iface = g_type_interface_peek (g_type_class_peek (G_OBJECT_TYPE (object)), sit_editable_get_type ());
  class = g_type_class_peek (SIT_TYPE_ENTRY);
  if (!g_object_interface_find_property (iface, pspec->name) &&
      g_object_class_find_property (class, pspec->name))
    g_object_notify (data, pspec->name);
}

static void
connect_text_signals (SitEntry *entry)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_signal_connect (priv->text, "activate", G_CALLBACK (activate_cb), entry);
  g_signal_connect (priv->text, "notify", G_CALLBACK (notify_cb), entry);
}

static void
disconnect_text_signals (SitEntry *entry)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_signal_handlers_disconnect_by_func (priv->text, activate_cb, entry);
  g_signal_handlers_disconnect_by_func (priv->text, notify_cb, entry);
}

static void
catchall_click_press (SitGestureClick *gesture,
                      int              n_press,
                      double           x,
                      double           y,
                      gpointer         user_data)
{
  sit_gesture_set_state (SIT_GESTURE (gesture), SIT_EVENT_SEQUENCE_CLAIMED);
}

static void
sit_entry_init (SitEntry *entry)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  SitGesture *catchall;

  priv->text = sit_text_new ();
  sit_widget_set_parent (priv->text, SIT_WIDGET (entry));
  sit_editable_init_delegate (SIT_EDITABLE (entry));
  connect_text_signals (entry);

  catchall = sit_gesture_click_new ();
  g_signal_connect (catchall, "pressed",
                    G_CALLBACK (catchall_click_press), entry);
  sit_widget_add_controller (SIT_WIDGET (entry),
                             SIT_EVENT_CONTROLLER (catchall));

  priv->editing_canceled = FALSE;

  sit_accessible_update_property (SIT_ACCESSIBLE (entry),
                                  SIT_ACCESSIBLE_PROPERTY_HAS_POPUP, TRUE,
                                  -1);
}

static void
sit_entry_dispose (GObject *object)
{
  SitEntry *entry = SIT_ENTRY (object);
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  sit_entry_set_icon_from_paintable (entry, SIT_ENTRY_ICON_PRIMARY, NULL);
  sit_entry_set_icon_tooltip_markup (entry, SIT_ENTRY_ICON_PRIMARY, NULL);
  sit_entry_set_icon_from_paintable (entry, SIT_ENTRY_ICON_SECONDARY, NULL);
  sit_entry_set_icon_tooltip_markup (entry, SIT_ENTRY_ICON_SECONDARY, NULL);

G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  sit_entry_set_completion (entry, NULL);
G_GNUC_END_IGNORE_DEPRECATIONS

  if (priv->text)
    {
      disconnect_text_signals (entry);
      sit_editable_finish_delegate (SIT_EDITABLE (entry));
    }
  g_clear_pointer (&priv->text, sit_widget_unparent);
  g_clear_object (&priv->extra_menu);
  g_clear_pointer (&priv->menu_entry_icon_primary_text, g_free);
  g_clear_pointer (&priv->menu_entry_icon_secondary_text, g_free);

  G_OBJECT_CLASS (sit_entry_parent_class)->dispose (object);
}

static void
sit_entry_finalize (GObject *object)
{
  SitEntry *entry = SIT_ENTRY (object);
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  EntryIconInfo *icon_info = NULL;
  int i;

  for (i = 0; i < MAX_ICONS; i++)
    {
      icon_info = priv->icons[i];
      if (icon_info == NULL)
        continue;

      g_clear_object (&icon_info->content);

      sit_widget_unparent (icon_info->widget);

      g_free (icon_info);
    }

  g_clear_pointer (&priv->progress_widget, sit_widget_unparent);

  G_OBJECT_CLASS (sit_entry_parent_class)->finalize (object);
}

static void
update_icon_style (SitWidget            *widget,
                   SitEntryIconPosition  icon_pos)
{
  SitEntry *entry = SIT_ENTRY (widget);
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  EntryIconInfo *icon_info = priv->icons[icon_pos];
  const char *sides[2] = { "left", "right" };

  if (icon_info == NULL)
    return;

  if (sit_widget_get_direction (widget) == SIT_TEXT_DIR_RTL)
    icon_pos = 1 - icon_pos;

  sit_widget_add_css_class (icon_info->widget, sides[icon_pos]);
  sit_widget_remove_css_class (icon_info->widget, sides[1 - icon_pos]);
}

static void
update_node_ordering (SitEntry *entry)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  EntryIconInfo *icon_info;
  SitEntryIconPosition first_icon_pos, second_icon_pos;

  if (priv->progress_widget)
    sit_widget_insert_before (priv->progress_widget, SIT_WIDGET (entry), NULL);

  if (sit_widget_get_direction (SIT_WIDGET (entry)) == SIT_TEXT_DIR_RTL)
    {
      first_icon_pos = SIT_ENTRY_ICON_SECONDARY;
      second_icon_pos = SIT_ENTRY_ICON_PRIMARY;
    }
  else
    {
      first_icon_pos = SIT_ENTRY_ICON_PRIMARY;
      second_icon_pos = SIT_ENTRY_ICON_SECONDARY;
    }

  icon_info = priv->icons[first_icon_pos];
  if (icon_info)
    sit_widget_insert_after (icon_info->widget, SIT_WIDGET (entry), NULL);

  icon_info = priv->icons[second_icon_pos];
  if (icon_info)
    sit_widget_insert_before (icon_info->widget, SIT_WIDGET (entry), NULL);
}

static SitEntryIconPosition
get_icon_position_from_controller (SitEntry           *entry,
                                   SitEventController *controller)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  SitWidget *widget = sit_event_controller_get_widget (controller);

  if (priv->icons[SIT_ENTRY_ICON_PRIMARY] &&
      priv->icons[SIT_ENTRY_ICON_PRIMARY]->widget == widget)
    return SIT_ENTRY_ICON_PRIMARY;
  else if (priv->icons[SIT_ENTRY_ICON_SECONDARY] &&
           priv->icons[SIT_ENTRY_ICON_SECONDARY]->widget == widget)
    return SIT_ENTRY_ICON_SECONDARY;

  g_assert_not_reached ();
  return -1;
}

static void
icon_pressed_cb (SitGestureClick *gesture,
                 int                   n_press,
                 double                x,
                 double                y,
                 SitEntry             *entry)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  SitEntryIconPosition pos;
  EntryIconInfo *icon_info;

  pos = get_icon_position_from_controller (entry, SIT_EVENT_CONTROLLER (gesture));
  icon_info = priv->icons[pos];

  if (!icon_info->nonactivatable)
    g_signal_emit (entry, signals[ICON_PRESS], 0, pos);

  sit_gesture_set_state (SIT_GESTURE (gesture), SIT_EVENT_SEQUENCE_CLAIMED);
}

static void
icon_released_cb (SitGestureClick *gesture,
                  int              n_press,
                  double           x,
                  double           y,
                  SitEntry        *entry)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  SitEntryIconPosition pos;
  EntryIconInfo *icon_info;

  pos = get_icon_position_from_controller (entry, SIT_EVENT_CONTROLLER (gesture));
  icon_info = priv->icons[pos];

  if (!icon_info->nonactivatable)
    g_signal_emit (entry, signals[ICON_RELEASE], 0, pos);
}

static void
icon_drag_update_cb (SitGestureDrag *gesture,
                     double          offset_x,
                     double          offset_y,
                     SitEntry       *entry)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  SitEntryIconPosition pos;
  EntryIconInfo *icon_info;

  pos = get_icon_position_from_controller (entry, SIT_EVENT_CONTROLLER (gesture));
  icon_info = priv->icons[pos];

  if (icon_info->content != NULL &&
      sit_drag_check_threshold_double (icon_info->widget, 0, 0, offset_x, offset_y))
    {
      SitPaintable *paintable;
      SitSurface *surface;
      SitDevice *device;
      SitDragOperation *drag;
      double start_x, start_y;

      icon_info->in_drag = TRUE;

      surface = sit_native_get_surface (sit_widget_get_native (SIT_WIDGET (entry)));
      device = sit_gesture_get_device (SIT_GESTURE (gesture));

      sit_gesture_drag_get_start_point (gesture, &start_x, &start_y);

      drag = sit_drag_operation_begin (surface, device, icon_info->content, icon_info->actions, start_x, start_y);
      paintable = sit_widget_paintable_new (icon_info->widget);
      sit_drag_icon_set_from_paintable (drag, paintable, -2, -2);
      g_object_unref (paintable);

      g_object_unref (drag);
    }
}

static EntryIconInfo*
construct_icon_info (SitWidget            *widget,
                     SitEntryIconPosition  icon_pos)
{
  SitEntry *entry = SIT_ENTRY (widget);
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  EntryIconInfo *icon_info;
  SitGesture *drag, *press;

  g_return_val_if_fail (priv->icons[icon_pos] == NULL, NULL);

  icon_info = g_new0 (EntryIconInfo, 1);
  priv->icons[icon_pos] = icon_info;

  icon_info->widget = sit_image_new ();
  sit_widget_set_cursor_from_name (icon_info->widget, "default");
  if (icon_pos == SIT_ENTRY_ICON_PRIMARY)
    sit_widget_insert_before (icon_info->widget, widget, priv->text);
  else
    sit_widget_insert_after (icon_info->widget, widget, priv->text);

  update_icon_style (widget, icon_pos);
  update_node_ordering (entry);

  press = sit_gesture_click_new ();
  g_signal_connect (press, "pressed", G_CALLBACK (icon_pressed_cb), entry);
  g_signal_connect (press, "released", G_CALLBACK (icon_released_cb), entry);
  sit_widget_add_controller (icon_info->widget, SIT_EVENT_CONTROLLER (press));

  drag = sit_gesture_drag_new ();
  g_signal_connect (drag, "drag-update",
                    G_CALLBACK (icon_drag_update_cb), entry);
  sit_widget_add_controller (icon_info->widget, SIT_EVENT_CONTROLLER (drag));

  sit_gesture_group (press, drag);

  return icon_info;
}

static void
sit_entry_measure (SitWidget      *widget,
                   SitOrientation  orientation,
                   int             for_size,
                   int             *minimum,
                   int             *natural,
                   int             *minimum_baseline,
                   int             *natural_baseline)
{
  SitEntry *entry = SIT_ENTRY (widget);
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  int text_min, text_nat;
  int i;

  sit_widget_measure (priv->text,
                      orientation,
                      for_size,
                      &text_min, &text_nat,
                      minimum_baseline, natural_baseline);

  *minimum = text_min;
  *natural = text_nat;

  for (i = 0; i < MAX_ICONS; i++)
    {
      EntryIconInfo *icon_info = priv->icons[i];
      int icon_min, icon_nat;

      if (!icon_info)
        continue;

      sit_widget_measure (icon_info->widget,
                          SIT_ORIENTATION_HORIZONTAL,
                          -1, &icon_min, &icon_nat, NULL, NULL);

      if (orientation == SIT_ORIENTATION_HORIZONTAL)
        {
          *minimum += icon_min;
          *natural += icon_nat;
        }
      else
        {
          *minimum = MAX (*minimum, icon_min);
          *natural = MAX (*natural, icon_nat);
        }
    }

  if (priv->progress_widget && sit_widget_get_visible (priv->progress_widget))
    {
      int prog_min, prog_nat;

      sit_widget_measure (priv->progress_widget,
                          orientation,
                          for_size,
                          &prog_min, &prog_nat,
                          NULL, NULL);

      *minimum = MAX (*minimum, prog_min);
      *natural = MAX (*natural, prog_nat);
    }

  if (orientation == SIT_ORIENTATION_VERTICAL)
    {
      if (G_LIKELY (*minimum_baseline >= 0))
        *minimum_baseline += (*minimum - text_min) / 2;
      if (G_LIKELY (*natural_baseline >= 0))
        *natural_baseline += (*natural - text_nat) / 2;
    }
}

static void
sit_entry_size_allocate (SitWidget *widget,
                         int        width,
                         int        height,
                         int        baseline)
{
  const gboolean is_rtl = sit_widget_get_direction (widget) == SIT_TEXT_DIR_RTL;
  SitEntry *entry = SIT_ENTRY (widget);
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  int i;
  SitAllocation text_alloc;

  text_alloc.x = 0;
  text_alloc.y = 0;
  text_alloc.width = width;
  text_alloc.height = height;

  if (sit_widget_get_valign (widget) != SIT_ALIGN_BASELINE_FILL &&
      sit_widget_get_valign (widget) != SIT_ALIGN_BASELINE_CENTER)
    baseline = -1;

  for (i = 0; i < MAX_ICONS; i++)
    {
      EntryIconInfo *icon_info = priv->icons[i];
      SitAllocation icon_alloc;
      int icon_width;

      if (!icon_info)
        continue;

      sit_widget_measure (icon_info->widget,
                          SIT_ORIENTATION_HORIZONTAL,
                          -1,
                          NULL, &icon_width,
                          NULL, NULL);

      if ((is_rtl  && i == SIT_ENTRY_ICON_PRIMARY) ||
          (!is_rtl && i == SIT_ENTRY_ICON_SECONDARY))
        icon_alloc.x = width - icon_width;
      else
        icon_alloc.x = 0;
      icon_alloc.y = 0;
      icon_alloc.width = icon_width;
      icon_alloc.height = height;

      sit_widget_size_allocate (icon_info->widget, &icon_alloc, baseline);

      text_alloc.width -= icon_width;

      if ((!is_rtl  && i == SIT_ENTRY_ICON_PRIMARY) ||
          (is_rtl && i == SIT_ENTRY_ICON_SECONDARY))
        text_alloc.x += icon_width;
    }

  sit_widget_size_allocate (priv->text, &text_alloc, baseline);

  if (priv->progress_widget && sit_widget_get_visible (priv->progress_widget))
    {
      SitAllocation progress_alloc;
      int min, nat;

      sit_widget_measure (priv->progress_widget,
                          SIT_ORIENTATION_VERTICAL,
                          -1,
                          &min, &nat,
                          NULL, NULL);
      progress_alloc.x = 0;
      progress_alloc.y = height - nat;
      progress_alloc.width = width;
      progress_alloc.height = nat;

      sit_widget_size_allocate (priv->progress_widget, &progress_alloc, -1);
    }

  /* Do this here instead of sit_entry_size_allocate() so it works
   * inside spinbuttons, which don't chain up.
   */
  if (sit_widget_get_realized (widget))
    {
G_GNUC_BEGIN_IGNORE_DEPRECATIONS
      SitEntryCompletion *completion;

      completion = sit_entry_get_completion (entry);
      if (completion)
        _sit_entry_completion_resize_popup (completion);
G_GNUC_END_IGNORE_DEPRECATIONS
    }
}

static void
sit_entry_snapshot (SitWidget   *widget,
                    SitSnapshot *snapshot)
{
  SitEntry *entry = SIT_ENTRY (widget);
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  int i;

  /* Draw progress */
  if (priv->progress_widget && sit_widget_get_visible (priv->progress_widget))
    sit_widget_snapshot_child (widget, priv->progress_widget, snapshot);

  sit_widget_snapshot_child (widget, priv->text, snapshot);

  /* Draw icons */
  for (i = 0; i < MAX_ICONS; i++)
    {
      EntryIconInfo *icon_info = priv->icons[i];

      if (icon_info != NULL)
        sit_widget_snapshot_child (widget, icon_info->widget, snapshot);
    }
}

/**
 * sit_entry_grab_focus_without_selecting:
 * @entry: a `SitEntry`
 *
 * Causes @entry to have keyboard focus.
 *
 * It behaves like [method@Sit.Widget.grab_focus], except that it doesn't
 * select the contents of the entry. You only want to call this on some
 * special entries which the user usually doesn't want to replace all text
 * in, such as search-as-you-type entries.
 *
 * Returns: %TRUE if focus is now inside @self
 */
gboolean
sit_entry_grab_focus_without_selecting (SitEntry *entry)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_val_if_fail (SIT_IS_ENTRY (entry), FALSE);

  return sit_text_grab_focus_without_selecting (SIT_TEXT (priv->text));
}

static void
sit_entry_direction_changed (SitWidget        *widget,
                             SitTextDirection  previous_dir)
{
  SitEntry *entry = SIT_ENTRY (widget);

  update_icon_style (widget, SIT_ENTRY_ICON_PRIMARY);
  update_icon_style (widget, SIT_ENTRY_ICON_SECONDARY);

  update_node_ordering (entry);

  SIT_WIDGET_CLASS (sit_entry_parent_class)->direction_changed (widget, previous_dir);
}

/* SitCellEditable method implementations
 */

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static void
sit_cell_editable_entry_activated (SitEntry *entry, gpointer data)
{
  sit_cell_editable_editing_done (SIT_CELL_EDITABLE (entry));
  sit_cell_editable_remove_widget (SIT_CELL_EDITABLE (entry));
}

static gboolean
sit_cell_editable_entry_key_pressed (SitEventControllerKey *key,
                                     guint                  keyval,
                                     guint                  keycode,
                                     SitModifierType        modifiers,
                                     SitEntry              *entry)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  if (keyval == SIT_KEY_Escape)
    {
      priv->editing_canceled = TRUE;
      sit_cell_editable_editing_done (SIT_CELL_EDITABLE (entry));
      sit_cell_editable_remove_widget (SIT_CELL_EDITABLE (entry));

      return SIT_EVENT_STOP;
    }

  /* override focus */
  if (keyval == SIT_KEY_Up || keyval == SIT_KEY_Down)
    {
      sit_cell_editable_editing_done (SIT_CELL_EDITABLE (entry));
      sit_cell_editable_remove_widget (SIT_CELL_EDITABLE (entry));

      return SIT_EVENT_STOP;
    }

  return SIT_EVENT_PROPAGATE;
}

static void
sit_entry_start_editing (SitCellEditable *cell_editable,
			 SitEvent        *event)
{
  g_signal_connect (cell_editable, "activate",
		    G_CALLBACK (sit_cell_editable_entry_activated), NULL);
  g_signal_connect (sit_entry_get_key_controller (SIT_ENTRY (cell_editable)),
                    "key-pressed",
                    G_CALLBACK (sit_cell_editable_entry_key_pressed),
                    cell_editable);
}

G_GNUC_END_IGNORE_DEPRECATIONS

/* Internal functions
 */

/**
 * sit_entry_reset_im_context:
 * @entry: a `SitEntry`
 *
 * Reset the input method context of the entry if needed.
 *
 * This can be necessary in the case where modifying the buffer
 * would confuse on-going input method behavior.
 */
void
sit_entry_reset_im_context (SitEntry *entry)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_if_fail (SIT_IS_ENTRY (entry));

  sit_text_reset_im_context (SIT_TEXT (priv->text));
}

static void
sit_entry_clear_icon (SitEntry             *entry,
                      SitEntryIconPosition  icon_pos)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  EntryIconInfo *icon_info = priv->icons[icon_pos];
  SitImageType storage_type;

  if (icon_info == NULL)
    return;

  storage_type = sit_image_get_storage_type (SIT_IMAGE (icon_info->widget));

  if (storage_type == SIT_IMAGE_EMPTY)
    return;

  g_object_freeze_notify (G_OBJECT (entry));

  switch (storage_type)
    {
    case SIT_IMAGE_PAINTABLE:
      g_object_notify_by_pspec (G_OBJECT (entry),
                                entry_props[icon_pos == SIT_ENTRY_ICON_PRIMARY
                                            ? PROP_PAINTABLE_PRIMARY
                                            : PROP_PAINTABLE_SECONDARY]);
      break;

    case SIT_IMAGE_ICON_NAME:
      g_object_notify_by_pspec (G_OBJECT (entry),
                                entry_props[icon_pos == SIT_ENTRY_ICON_PRIMARY
                                            ? PROP_ICON_NAME_PRIMARY
                                            : PROP_ICON_NAME_SECONDARY]);
      break;

    case SIT_IMAGE_GICON:
      g_object_notify_by_pspec (G_OBJECT (entry),
                                entry_props[icon_pos == SIT_ENTRY_ICON_PRIMARY
                                            ? PROP_GICON_PRIMARY
                                            : PROP_GICON_SECONDARY]);
      break;

    case SIT_IMAGE_EMPTY:
    default:
      g_assert_not_reached ();
      break;
    }

  sit_image_clear (SIT_IMAGE (icon_info->widget));

  g_object_notify_by_pspec (G_OBJECT (entry),
                            entry_props[icon_pos == SIT_ENTRY_ICON_PRIMARY
                            ? PROP_STORAGE_TYPE_PRIMARY
                            : PROP_STORAGE_TYPE_SECONDARY]);

  g_object_thaw_notify (G_OBJECT (entry));
}

/* Public API
 */

/**
 * sit_entry_new:
 *
 * Creates a new entry.
 *
 * Returns: a new `SitEntry`.
 */
SitWidget*
sit_entry_new (void)
{
  return g_object_new (SIT_TYPE_ENTRY, NULL);
}

/**
 * sit_entry_new_with_buffer:
 * @buffer: The buffer to use for the new `SitEntry`.
 *
 * Creates a new entry with the specified text buffer.
 *
 * Returns: a new `SitEntry`
 */
SitWidget*
sit_entry_new_with_buffer (SitEntryBuffer *buffer)
{
  g_return_val_if_fail (SIT_IS_ENTRY_BUFFER (buffer), NULL);

  return g_object_new (SIT_TYPE_ENTRY, "buffer", buffer, NULL);
}

static SitEntryBuffer*
get_buffer (SitEntry *entry)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  return sit_text_get_buffer (SIT_TEXT (priv->text));
}

/**
 * sit_entry_get_buffer:
 * @entry: a `SitEntry`
 *
 * Get the `SitEntryBuffer` object which holds the text for
 * this widget.
 *
 * Returns: (transfer none): A `SitEntryBuffer` object.
 */
SitEntryBuffer*
sit_entry_get_buffer (SitEntry *entry)
{
  g_return_val_if_fail (SIT_IS_ENTRY (entry), NULL);

  return get_buffer (entry);
}

/**
 * sit_entry_set_buffer:
 * @entry: a `SitEntry`
 * @buffer: a `SitEntryBuffer`
 *
 * Set the `SitEntryBuffer` object which holds the text for
 * this widget.
 */
void
sit_entry_set_buffer (SitEntry       *entry,
                      SitEntryBuffer *buffer)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_if_fail (SIT_IS_ENTRY (entry));

  sit_text_set_buffer (SIT_TEXT (priv->text), buffer);
}

/**
 * sit_entry_set_visibility:
 * @entry: a `SitEntry`
 * @visible: %TRUE if the contents of the entry are displayed as plaintext
 *
 * Sets whether the contents of the entry are visible or not.
 *
 * When visibility is set to %FALSE, characters are displayed
 * as the invisible char, and will also appear that way when
 * the text in the entry widget is copied elsewhere.
 *
 * By default, SIT picks the best invisible character available
 * in the current font, but it can be changed with
 * [method@Sit.Entry.set_invisible_char].
 *
 * Note that you probably want to set [property@Sit.Entry:input-purpose]
 * to %SIT_INPUT_PURPOSE_PASSWORD or %SIT_INPUT_PURPOSE_PIN to
 * inform input methods about the purpose of this entry,
 * in addition to setting visibility to %FALSE.
 */
void
sit_entry_set_visibility (SitEntry *entry,
			  gboolean  visible)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_if_fail (SIT_IS_ENTRY (entry));

  sit_text_set_visibility (SIT_TEXT (priv->text), visible);
}

/**
 * sit_entry_get_visibility:
 * @entry: a `SitEntry`
 *
 * Retrieves whether the text in @entry is visible.
 *
 * See [method@Sit.Entry.set_visibility].
 *
 * Returns: %TRUE if the text is currently visible
 */
gboolean
sit_entry_get_visibility (SitEntry *entry)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_val_if_fail (SIT_IS_ENTRY (entry), FALSE);

  return sit_text_get_visibility (SIT_TEXT (priv->text));
}

/**
 * sit_entry_set_invisible_char:
 * @entry: a `SitEntry`
 * @ch: a Unicode character
 *
 * Sets the character to use in place of the actual text
 * in “password mode”.
 *
 * See [method@Sit.Entry.set_visibility] for how to enable
 * “password mode”.
 *
 * By default, SIT picks the best invisible char available in
 * the current font. If you set the invisible char to 0, then
 * the user will get no feedback at all; there will be no text
 * on the screen as they type.
 */
void
sit_entry_set_invisible_char (SitEntry *entry,
                              gunichar  ch)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_if_fail (SIT_IS_ENTRY (entry));

  sit_text_set_invisible_char (SIT_TEXT (priv->text), ch);
}

/**
 * sit_entry_get_invisible_char:
 * @entry: a `SitEntry`
 *
 * Retrieves the character displayed in place of the actual text
 * in “password mode”.
 *
 * Returns: the current invisible char, or 0, if the entry does not
 *   show invisible text at all.
 */
gunichar
sit_entry_get_invisible_char (SitEntry *entry)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_val_if_fail (SIT_IS_ENTRY (entry), 0);

  return sit_text_get_invisible_char (SIT_TEXT (priv->text));
}

/**
 * sit_entry_unset_invisible_char:
 * @entry: a `SitEntry`
 *
 * Unsets the invisible char, so that the default invisible char
 * is used again. See [method@Sit.Entry.set_invisible_char].
 */
void
sit_entry_unset_invisible_char (SitEntry *entry)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_if_fail (SIT_IS_ENTRY (entry));

  sit_text_unset_invisible_char (SIT_TEXT (priv->text));
}

/**
 * sit_entry_set_overwrite_mode:
 * @entry: a `SitEntry`
 * @overwrite: new value
 *
 * Sets whether the text is overwritten when typing in the `SitEntry`.
 */
void
sit_entry_set_overwrite_mode (SitEntry *entry,
                              gboolean  overwrite)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_if_fail (SIT_IS_ENTRY (entry));

  sit_text_set_overwrite_mode (SIT_TEXT (priv->text), overwrite);
}

/**
 * sit_entry_get_overwrite_mode:
 * @entry: a `SitEntry`
 *
 * Gets whether the `SitEntry` is in overwrite mode.
 *
 * Returns: whether the text is overwritten when typing.
 */
gboolean
sit_entry_get_overwrite_mode (SitEntry *entry)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_val_if_fail (SIT_IS_ENTRY (entry), FALSE);

  return sit_text_get_overwrite_mode (SIT_TEXT (priv->text));

}

/**
 * sit_entry_set_max_length:
 * @entry: a `SitEntry`
 * @max: the maximum length of the entry, or 0 for no maximum.
 *   (other than the maximum length of entries.) The value passed in will
 *   be clamped to the range 0-65536.
 *
 * Sets the maximum allowed length of the contents of the widget.
 *
 * If the current contents are longer than the given length, then
 * they will be truncated to fit. The length is in characters.
 *
 * This is equivalent to getting @entry's `SitEntryBuffer` and
 * calling [method@Sit.EntryBuffer.set_max_length] on it.
 */
void
sit_entry_set_max_length (SitEntry     *entry,
                          int           max)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_if_fail (SIT_IS_ENTRY (entry));

  sit_text_set_max_length (SIT_TEXT (priv->text), max);
}

/**
 * sit_entry_get_max_length:
 * @entry: a `SitEntry`
 *
 * Retrieves the maximum allowed length of the text in @entry.
 *
 * See [method@Sit.Entry.set_max_length].
 *
 * Returns: the maximum allowed number of characters
 *   in `SitEntry`, or 0 if there is no maximum.
 */
int
sit_entry_get_max_length (SitEntry *entry)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_val_if_fail (SIT_IS_ENTRY (entry), 0);

  return sit_text_get_max_length (SIT_TEXT (priv->text));
}

/**
 * sit_entry_get_text_length:
 * @entry: a `SitEntry`
 *
 * Retrieves the current length of the text in @entry.
 *
 * This is equivalent to getting @entry's `SitEntryBuffer`
 * and calling [method@Sit.EntryBuffer.get_length] on it.
 *
 * Returns: the current number of characters
 *   in `SitEntry`, or 0 if there are none.
 */
guint16
sit_entry_get_text_length (SitEntry *entry)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_val_if_fail (SIT_IS_ENTRY (entry), 0);

  return sit_text_get_text_length (SIT_TEXT (priv->text));
}

/**
 * sit_entry_set_activates_default:
 * @entry: a `SitEntry`
 * @setting: %TRUE to activate window’s default widget on Enter keypress
 *
 * Sets whether pressing Enter in the @entry will activate the default
 * widget for the window containing the entry.
 *
 * This usually means that the dialog containing the entry will be closed,
 * since the default widget is usually one of the dialog buttons.
 */
void
sit_entry_set_activates_default (SitEntry *entry,
                                 gboolean  setting)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_if_fail (SIT_IS_ENTRY (entry));

  sit_text_set_activates_default (SIT_TEXT (priv->text), setting);
}

/**
 * sit_entry_get_activates_default:
 * @entry: a `SitEntry`
 *
 * Retrieves the value set by sit_entry_set_activates_default().
 *
 * Returns: %TRUE if the entry will activate the default widget
 */
gboolean
sit_entry_get_activates_default (SitEntry *entry)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_val_if_fail (SIT_IS_ENTRY (entry), FALSE);

  return sit_text_get_activates_default (SIT_TEXT (priv->text));
}

/**
 * sit_entry_set_has_frame:
 * @entry: a `SitEntry`
 * @setting: new value
 *
 * Sets whether the entry has a beveled frame around it.
 */
void
sit_entry_set_has_frame (SitEntry *entry,
                         gboolean  setting)
{
  g_return_if_fail (SIT_IS_ENTRY (entry));

  setting = (setting != FALSE);

  if (setting == sit_entry_get_has_frame (entry))
    return;

  if (setting)
    sit_widget_remove_css_class (SIT_WIDGET (entry), "flat");
  else
    sit_widget_add_css_class (SIT_WIDGET (entry), "flat");

  g_object_notify_by_pspec (G_OBJECT (entry), entry_props[PROP_HAS_FRAME]);
}

/**
 * sit_entry_get_has_frame:
 * @entry: a `SitEntry`
 *
 * Gets the value set by sit_entry_set_has_frame().
 *
 * Returns: whether the entry has a beveled frame
 */
gboolean
sit_entry_get_has_frame (SitEntry *entry)
{
  g_return_val_if_fail (SIT_IS_ENTRY (entry), FALSE);

  return !sit_widget_has_css_class (SIT_WIDGET (entry), "flat");
}

/**
 * sit_entry_set_alignment:
 * @entry: a `SitEntry`
 * @xalign: The horizontal alignment, from 0 (left) to 1 (right).
 *   Reversed for RTL layouts
 *
 * Sets the alignment for the contents of the entry.
 *
 * This controls the horizontal positioning of the contents when
 * the displayed text is shorter than the width of the entry.
 *
 * See also: [property@Sit.Editable:xalign]
 */
void
sit_entry_set_alignment (SitEntry *entry,
                         float     xalign)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_if_fail (SIT_IS_ENTRY (entry));

  sit_editable_set_alignment (SIT_EDITABLE (priv->text), xalign);
}

/**
 * sit_entry_get_alignment:
 * @entry: a `SitEntry`
 *
 * Gets the value set by sit_entry_set_alignment().
 *
 * See also: [property@Sit.Editable:xalign]
 *
 * Returns: the alignment
 */
float
sit_entry_get_alignment (SitEntry *entry)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_val_if_fail (SIT_IS_ENTRY (entry), 0.0);

  return sit_editable_get_alignment (SIT_EDITABLE (priv->text));
}

/**
 * sit_entry_set_icon_from_paintable:
 * @entry: a `SitEntry`
 * @icon_pos: Icon position
 * @paintable: (nullable): A `SitPaintable`
 *
 * Sets the icon shown in the specified position using a `SitPaintable`.
 *
 * If @paintable is %NULL, no icon will be shown in the specified position.
 */
void
sit_entry_set_icon_from_paintable (SitEntry             *entry,
                                 SitEntryIconPosition  icon_pos,
                                 SitPaintable           *paintable)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_if_fail (SIT_IS_ENTRY (entry));
  g_return_if_fail (IS_VALID_ICON_POSITION (icon_pos));

  g_object_freeze_notify (G_OBJECT (entry));

  if (paintable)
    {
      EntryIconInfo *icon_info;

      if ((icon_info = priv->icons[icon_pos]) == NULL)
        icon_info = construct_icon_info (SIT_WIDGET (entry), icon_pos);

      g_object_ref (paintable);

      sit_image_set_from_paintable (SIT_IMAGE (icon_info->widget), paintable);

      if (icon_pos == SIT_ENTRY_ICON_PRIMARY)
        {
          g_object_notify_by_pspec (G_OBJECT (entry), entry_props[PROP_PAINTABLE_PRIMARY]);
          g_object_notify_by_pspec (G_OBJECT (entry), entry_props[PROP_STORAGE_TYPE_PRIMARY]);
        }
      else
        {
          g_object_notify_by_pspec (G_OBJECT (entry), entry_props[PROP_PAINTABLE_SECONDARY]);
          g_object_notify_by_pspec (G_OBJECT (entry), entry_props[PROP_STORAGE_TYPE_SECONDARY]);
        }

      g_object_unref (paintable);
    }
  else
    sit_entry_clear_icon (entry, icon_pos);

  if (sit_widget_get_visible (SIT_WIDGET (entry)))
    sit_widget_queue_resize (SIT_WIDGET (entry));

  g_object_thaw_notify (G_OBJECT (entry));
}

/**
 * sit_entry_set_icon_from_icon_name:
 * @entry: A `SitEntry`
 * @icon_pos: The position at which to set the icon
 * @icon_name: (nullable): An icon name
 *
 * Sets the icon shown in the entry at the specified position
 * from the current icon theme.
 *
 * If the icon name isn’t known, a “broken image” icon will be
 * displayed instead.
 *
 * If @icon_name is %NULL, no icon will be shown in the
 * specified position.
 */
void
sit_entry_set_icon_from_icon_name (SitEntry             *entry,
                                   SitEntryIconPosition  icon_pos,
                                   const char           *icon_name)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  EntryIconInfo *icon_info;

  g_return_if_fail (SIT_IS_ENTRY (entry));
  g_return_if_fail (IS_VALID_ICON_POSITION (icon_pos));

  if ((icon_info = priv->icons[icon_pos]) == NULL)
    icon_info = construct_icon_info (SIT_WIDGET (entry), icon_pos);

  g_object_freeze_notify (G_OBJECT (entry));


  if (icon_name != NULL)
    {
      sit_image_set_from_icon_name (SIT_IMAGE (icon_info->widget), icon_name);

      if (icon_pos == SIT_ENTRY_ICON_PRIMARY)
        {
          g_object_notify_by_pspec (G_OBJECT (entry), entry_props[PROP_ICON_NAME_PRIMARY]);
          g_object_notify_by_pspec (G_OBJECT (entry), entry_props[PROP_STORAGE_TYPE_PRIMARY]);
        }
      else
        {
          g_object_notify_by_pspec (G_OBJECT (entry), entry_props[PROP_ICON_NAME_SECONDARY]);
          g_object_notify_by_pspec (G_OBJECT (entry), entry_props[PROP_STORAGE_TYPE_SECONDARY]);
        }
    }
  else
    sit_entry_clear_icon (entry, icon_pos);

  if (sit_widget_get_visible (SIT_WIDGET (entry)))
    sit_widget_queue_resize (SIT_WIDGET (entry));

  g_object_thaw_notify (G_OBJECT (entry));
}

/**
 * sit_entry_set_icon_from_gicon:
 * @entry: A `SitEntry`
 * @icon_pos: The position at which to set the icon
 * @icon: (nullable): The icon to set
 *
 * Sets the icon shown in the entry at the specified position
 * from the current icon theme.
 *
 * If the icon isn’t known, a “broken image” icon will be
 * displayed instead.
 *
 * If @icon is %NULL, no icon will be shown in the
 * specified position.
 */
void
sit_entry_set_icon_from_gicon (SitEntry             *entry,
                               SitEntryIconPosition  icon_pos,
                               GIcon                *icon)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  EntryIconInfo *icon_info;

  g_return_if_fail (SIT_IS_ENTRY (entry));
  g_return_if_fail (IS_VALID_ICON_POSITION (icon_pos));

  if ((icon_info = priv->icons[icon_pos]) == NULL)
    icon_info = construct_icon_info (SIT_WIDGET (entry), icon_pos);

  g_object_freeze_notify (G_OBJECT (entry));

  if (icon)
    {
      sit_image_set_from_gicon (SIT_IMAGE (icon_info->widget), icon);

      if (icon_pos == SIT_ENTRY_ICON_PRIMARY)
        {
          g_object_notify_by_pspec (G_OBJECT (entry), entry_props[PROP_GICON_PRIMARY]);
          g_object_notify_by_pspec (G_OBJECT (entry), entry_props[PROP_STORAGE_TYPE_PRIMARY]);
        }
      else
        {
          g_object_notify_by_pspec (G_OBJECT (entry), entry_props[PROP_GICON_SECONDARY]);
          g_object_notify_by_pspec (G_OBJECT (entry), entry_props[PROP_STORAGE_TYPE_SECONDARY]);
        }
    }
  else
    sit_entry_clear_icon (entry, icon_pos);

  if (sit_widget_get_visible (SIT_WIDGET (entry)))
    sit_widget_queue_resize (SIT_WIDGET (entry));

  g_object_thaw_notify (G_OBJECT (entry));
}

/**
 * sit_entry_set_icon_activatable:
 * @entry: A `SitEntry`
 * @icon_pos: Icon position
 * @activatable: %TRUE if the icon should be activatable
 *
 * Sets whether the icon is activatable.
 */
void
sit_entry_set_icon_activatable (SitEntry             *entry,
                                SitEntryIconPosition  icon_pos,
                                gboolean              activatable)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  EntryIconInfo *icon_info;

  g_return_if_fail (SIT_IS_ENTRY (entry));
  g_return_if_fail (IS_VALID_ICON_POSITION (icon_pos));

  if ((icon_info = priv->icons[icon_pos]) == NULL)
    icon_info = construct_icon_info (SIT_WIDGET (entry), icon_pos);

  activatable = activatable != FALSE;

  if (icon_info->nonactivatable != !activatable)
    {
      icon_info->nonactivatable = !activatable;

      g_object_notify_by_pspec (G_OBJECT (entry),
                                entry_props[icon_pos == SIT_ENTRY_ICON_PRIMARY
                                            ? PROP_ACTIVATABLE_PRIMARY
                                            : PROP_ACTIVATABLE_SECONDARY]);
    }
  update_extra_menu (entry);
}

/**
 * sit_entry_get_icon_activatable:
 * @entry: a `SitEntry`
 * @icon_pos: Icon position
 *
 * Returns whether the icon is activatable.
 *
 * Returns: %TRUE if the icon is activatable.
 */
gboolean
sit_entry_get_icon_activatable (SitEntry             *entry,
                                SitEntryIconPosition  icon_pos)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  EntryIconInfo *icon_info;

  g_return_val_if_fail (SIT_IS_ENTRY (entry), FALSE);
  g_return_val_if_fail (IS_VALID_ICON_POSITION (icon_pos), FALSE);

  icon_info = priv->icons[icon_pos];

  return (!icon_info || !icon_info->nonactivatable);
}

/**
 * sit_entry_get_icon_paintable:
 * @entry: A `SitEntry`
 * @icon_pos: Icon position
 *
 * Retrieves the `SitPaintable` used for the icon.
 *
 * If no `SitPaintable` was used for the icon, %NULL is returned.
 *
 * Returns: (transfer none) (nullable): A `SitPaintable`
 *   if no icon is set for this position or the icon set is not
 *   a `SitPaintable`.
 */
SitPaintable *
sit_entry_get_icon_paintable (SitEntry             *entry,
                              SitEntryIconPosition  icon_pos)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  EntryIconInfo *icon_info;

  g_return_val_if_fail (SIT_IS_ENTRY (entry), NULL);
  g_return_val_if_fail (IS_VALID_ICON_POSITION (icon_pos), NULL);

  icon_info = priv->icons[icon_pos];

  if (!icon_info)
    return NULL;

  return sit_image_get_paintable (SIT_IMAGE (icon_info->widget));
}

/**
 * sit_entry_get_icon_gicon:
 * @entry: A `SitEntry`
 * @icon_pos: Icon position
 *
 * Retrieves the `GIcon` used for the icon.
 *
 * %NULL will be returned if there is no icon or if the icon was
 * set by some other method (e.g., by `SitPaintable` or icon name).
 *
 * Returns: (transfer none) (nullable): A `GIcon`
 */
GIcon *
sit_entry_get_icon_gicon (SitEntry             *entry,
                          SitEntryIconPosition  icon_pos)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  EntryIconInfo *icon_info;

  g_return_val_if_fail (SIT_IS_ENTRY (entry), NULL);
  g_return_val_if_fail (IS_VALID_ICON_POSITION (icon_pos), NULL);

  icon_info = priv->icons[icon_pos];

  if (!icon_info)
    return NULL;

  return sit_image_get_gicon (SIT_IMAGE (icon_info->widget));
}

/**
 * sit_entry_get_icon_name:
 * @entry: A `SitEntry`
 * @icon_pos: Icon position
 *
 * Retrieves the icon name used for the icon.
 *
 * %NULL is returned if there is no icon or if the icon was set
 * by some other method (e.g., by `SitPaintable` or gicon).
 *
 * Returns: (nullable): An icon name
 */
const char *
sit_entry_get_icon_name (SitEntry             *entry,
                         SitEntryIconPosition  icon_pos)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  EntryIconInfo *icon_info;

  g_return_val_if_fail (SIT_IS_ENTRY (entry), NULL);
  g_return_val_if_fail (IS_VALID_ICON_POSITION (icon_pos), NULL);

  icon_info = priv->icons[icon_pos];

  if (!icon_info)
    return NULL;

  return sit_image_get_icon_name (SIT_IMAGE (icon_info->widget));
}

/**
 * sit_entry_set_icon_sensitive:
 * @entry: A `SitEntry`
 * @icon_pos: Icon position
 * @sensitive: Specifies whether the icon should appear
 *   sensitive or insensitive
 *
 * Sets the sensitivity for the specified icon.
 */
void
sit_entry_set_icon_sensitive (SitEntry             *entry,
                              SitEntryIconPosition  icon_pos,
                              gboolean              sensitive)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  EntryIconInfo *icon_info;

  g_return_if_fail (SIT_IS_ENTRY (entry));
  g_return_if_fail (IS_VALID_ICON_POSITION (icon_pos));

  if ((icon_info = priv->icons[icon_pos]) == NULL)
    icon_info = construct_icon_info (SIT_WIDGET (entry), icon_pos);

  if (sit_widget_get_sensitive (icon_info->widget) != sensitive)
    {
      sit_widget_set_sensitive (icon_info->widget, sensitive);

      g_object_notify_by_pspec (G_OBJECT (entry),
                                entry_props[icon_pos == SIT_ENTRY_ICON_PRIMARY
                                            ? PROP_SENSITIVE_PRIMARY
                                            : PROP_SENSITIVE_SECONDARY]);
    }
  update_extra_menu (entry);
}

/**
 * sit_entry_get_icon_sensitive:
 * @entry: a `SitEntry`
 * @icon_pos: Icon position
 *
 * Returns whether the icon appears sensitive or insensitive.
 *
 * Returns: %TRUE if the icon is sensitive.
 */
gboolean
sit_entry_get_icon_sensitive (SitEntry             *entry,
                              SitEntryIconPosition  icon_pos)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  EntryIconInfo *icon_info;

  g_return_val_if_fail (SIT_IS_ENTRY (entry), TRUE);
  g_return_val_if_fail (IS_VALID_ICON_POSITION (icon_pos), TRUE);

  icon_info = priv->icons[icon_pos];

  if (!icon_info)
    return TRUE; /* Default of the property */

  return sit_widget_get_sensitive (icon_info->widget);
}

/**
 * sit_entry_get_icon_storage_type:
 * @entry: a `SitEntry`
 * @icon_pos: Icon position
 *
 * Gets the type of representation being used by the icon
 * to store image data.
 *
 * If the icon has no image data, the return value will
 * be %SIT_IMAGE_EMPTY.
 *
 * Returns: image representation being used
 */
SitImageType
sit_entry_get_icon_storage_type (SitEntry             *entry,
                                 SitEntryIconPosition  icon_pos)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  EntryIconInfo *icon_info;

  g_return_val_if_fail (SIT_IS_ENTRY (entry), SIT_IMAGE_EMPTY);
  g_return_val_if_fail (IS_VALID_ICON_POSITION (icon_pos), SIT_IMAGE_EMPTY);

  icon_info = priv->icons[icon_pos];

  if (!icon_info)
    return SIT_IMAGE_EMPTY;

  return sit_image_get_storage_type (SIT_IMAGE (icon_info->widget));
}

/**
 * sit_entry_get_icon_at_pos:
 * @entry: a `SitEntry`
 * @x: the x coordinate of the position to find, relative to @entry
 * @y: the y coordinate of the position to find, relative to @entry
 *
 * Finds the icon at the given position and return its index.
 *
 * The position’s coordinates are relative to the @entry’s
 * top left corner. If @x, @y doesn’t lie inside an icon,
 * -1 is returned. This function is intended for use in a
 * [signal@Sit.Widget::query-tooltip] signal handler.
 *
 * Returns: the index of the icon at the given position, or -1
 */
int
sit_entry_get_icon_at_pos (SitEntry *entry,
                           int       x,
                           int       y)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  guint i;

  g_return_val_if_fail (SIT_IS_ENTRY (entry), -1);

  for (i = 0; i < MAX_ICONS; i++)
    {
      EntryIconInfo *icon_info = priv->icons[i];
      graphene_point_t p;

      if (icon_info == NULL)
        continue;

      if (!sit_widget_compute_point (SIT_WIDGET (entry), icon_info->widget,
                                     &GRAPHENE_POINT_INIT (x, y), &p))
        continue;

      if (sit_widget_contains (icon_info->widget, p.x, p.y))
        return i;
    }

  return -1;
}

/**
 * sit_entry_set_icon_drag_source:
 * @entry: a `SitEntry`
 * @icon_pos: icon position
 * @provider: a `SitContentProvider`
 * @actions: a bitmask of the allowed drag actions
 *
 * Sets up the icon at the given position as drag source.
 *
 * This makes it so that SIT will start a drag
 * operation when the user clicks and drags the icon.
 */
void
sit_entry_set_icon_drag_source (SitEntry             *entry,
                                SitEntryIconPosition  icon_pos,
                                SitContentProvider   *provider,
                                SitDragAction         actions)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  EntryIconInfo *icon_info;

  g_return_if_fail (SIT_IS_ENTRY (entry));
  g_return_if_fail (IS_VALID_ICON_POSITION (icon_pos));

  if ((icon_info = priv->icons[icon_pos]) == NULL)
    icon_info = construct_icon_info (SIT_WIDGET (entry), icon_pos);

  g_set_object (&icon_info->content, provider);
  icon_info->actions = actions;
}

/**
 * sit_entry_get_current_icon_drag_source:
 * @entry: a `SitEntry`
 *
 * Returns the index of the icon which is the source of the
 * current  DND operation, or -1.
 *
 * Returns: index of the icon which is the source of the
 *   current DND operation, or -1.
 */
int
sit_entry_get_current_icon_drag_source (SitEntry *entry)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  EntryIconInfo *icon_info = NULL;
  int i;

  g_return_val_if_fail (SIT_IS_ENTRY (entry), -1);

  for (i = 0; i < MAX_ICONS; i++)
    {
      if ((icon_info = priv->icons[i]))
        {
          if (icon_info->in_drag)
            return i;
        }
    }

  return -1;
}

/**
 * sit_entry_get_icon_area:
 * @entry: A `SitEntry`
 * @icon_pos: Icon position
 * @icon_area: (out): Return location for the icon’s area
 *
 * Gets the area where entry’s icon at @icon_pos is drawn.
 *
 * This function is useful when drawing something to the
 * entry in a draw callback.
 *
 * If the entry is not realized or has no icon at the given
 * position, @icon_area is filled with zeros. Otherwise,
 * @icon_area will be filled with the icon's allocation,
 * relative to @entry's allocation.
 */
void
sit_entry_get_icon_area (SitEntry             *entry,
                         SitEntryIconPosition  icon_pos,
                         SitRectangle         *icon_area)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  EntryIconInfo *icon_info;
  graphene_rect_t r;

  g_return_if_fail (SIT_IS_ENTRY (entry));
  g_return_if_fail (icon_area != NULL);

  icon_info = priv->icons[icon_pos];

  if (icon_info &&
      sit_widget_compute_bounds (icon_info->widget, SIT_WIDGET (entry), &r))
    {
      *icon_area = (SitRectangle){
        floorf (r.origin.x),
        floorf (r.origin.y),
        ceilf (r.size.width),
        ceilf (r.size.height),
      };
    }
  else
    {
      icon_area->x = 0;
      icon_area->y = 0;
      icon_area->width = 0;
      icon_area->height = 0;
    }
}

static void
ensure_has_tooltip (SitEntry *entry)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  const char *text = sit_widget_get_tooltip_text (SIT_WIDGET (entry));
  gboolean has_tooltip = text != NULL;

  if (!has_tooltip)
    {
      int i;

      for (i = 0; i < MAX_ICONS; i++)
        {
          EntryIconInfo *icon_info = priv->icons[i];

          if (icon_info != NULL && icon_info->tooltip != NULL)
            {
              has_tooltip = TRUE;
              break;
            }
        }
    }

  sit_widget_set_has_tooltip (SIT_WIDGET (entry), has_tooltip);
}

/**
 * sit_entry_get_icon_tooltip_text:
 * @entry: a `SitEntry`
 * @icon_pos: the icon position
 *
 * Gets the contents of the tooltip on the icon at the specified
 * position in @entry.
 *
 * Returns: (nullable) (transfer full): the tooltip text
 */
char *
sit_entry_get_icon_tooltip_text (SitEntry             *entry,
                                 SitEntryIconPosition  icon_pos)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  EntryIconInfo *icon_info;
  char *text = NULL;

  g_return_val_if_fail (SIT_IS_ENTRY (entry), NULL);
  g_return_val_if_fail (IS_VALID_ICON_POSITION (icon_pos), NULL);

  icon_info = priv->icons[icon_pos];

  if (!icon_info)
    return NULL;
 
  if (icon_info->tooltip && 
      !pango_parse_markup (icon_info->tooltip, -1, 0, NULL, &text, NULL, NULL))
    g_assert (NULL == text); /* text should still be NULL in case of markup errors */

  return text;
}

/**
 * sit_entry_set_icon_tooltip_text:
 * @entry: a `SitEntry`
 * @icon_pos: the icon position
 * @tooltip: (nullable): the contents of the tooltip for the icon
 *
 * Sets @tooltip as the contents of the tooltip for the icon
 * at the specified position.
 *
 * Use %NULL for @tooltip to remove an existing tooltip.
 *
 * See also [method@Sit.Widget.set_tooltip_text] and
 * [method@Sit.Entry.set_icon_tooltip_markup].
 *
 * If you unset the widget tooltip via
 * [method@Sit.Widget.set_tooltip_text] or
 * [method@Sit.Widget.set_tooltip_markup], this sets
 * [property@Sit.Widget:has-tooltip] to %FALSE, which suppresses
 * icon tooltips too. You can resolve this by then calling
 * [method@Sit.Widget.set_has_tooltip] to set
 * [property@Sit.Widget:has-tooltip] back to %TRUE, or
 * setting at least one non-empty tooltip on any icon
 * achieves the same result.
 */
void
sit_entry_set_icon_tooltip_text (SitEntry             *entry,
                                 SitEntryIconPosition  icon_pos,
                                 const char           *tooltip)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  EntryIconInfo *icon_info;

  g_return_if_fail (SIT_IS_ENTRY (entry));
  g_return_if_fail (IS_VALID_ICON_POSITION (icon_pos));

  if ((icon_info = priv->icons[icon_pos]) == NULL)
    icon_info = construct_icon_info (SIT_WIDGET (entry), icon_pos);

  g_free (icon_info->tooltip);

  /* Treat an empty string as a NULL string,
   * because an empty string would be useless for a tooltip:
   */
  if (tooltip && tooltip[0] == '\0')
    tooltip = NULL;

  icon_info->tooltip = tooltip ? g_markup_escape_text (tooltip, -1) : NULL;

  ensure_has_tooltip (entry);

  g_object_notify_by_pspec (G_OBJECT (entry),
                            entry_props[icon_pos == SIT_ENTRY_ICON_PRIMARY
                                        ? PROP_TOOLTIP_TEXT_PRIMARY
                                        : PROP_TOOLTIP_TEXT_SECONDARY]);
}

/**
 * sit_entry_get_icon_tooltip_markup:
 * @entry: a `SitEntry`
 * @icon_pos: the icon position
 *
 * Gets the contents of the tooltip on the icon at the specified
 * position in @entry.
 *
 * Returns: (nullable) (transfer full): the tooltip text
 */
char *
sit_entry_get_icon_tooltip_markup (SitEntry             *entry,
                                   SitEntryIconPosition  icon_pos)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  EntryIconInfo *icon_info;

  g_return_val_if_fail (SIT_IS_ENTRY (entry), NULL);
  g_return_val_if_fail (IS_VALID_ICON_POSITION (icon_pos), NULL);

  icon_info = priv->icons[icon_pos];

  if (!icon_info)
    return NULL;
 
  return g_strdup (icon_info->tooltip);
}

/**
 * sit_entry_set_icon_tooltip_markup:
 * @entry: a `SitEntry`
 * @icon_pos: the icon position
 * @tooltip: (nullable): the contents of the tooltip for the icon
 *
 * Sets @tooltip as the contents of the tooltip for the icon at
 * the specified position.
 *
 * @tooltip is assumed to be marked up with Pango Markup.
 *
 * Use %NULL for @tooltip to remove an existing tooltip.
 *
 * See also [method@Sit.Widget.set_tooltip_markup] and
 * [method@Sit.Entry.set_icon_tooltip_text].
 */
void
sit_entry_set_icon_tooltip_markup (SitEntry             *entry,
                                   SitEntryIconPosition  icon_pos,
                                   const char           *tooltip)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  EntryIconInfo *icon_info;

  g_return_if_fail (SIT_IS_ENTRY (entry));
  g_return_if_fail (IS_VALID_ICON_POSITION (icon_pos));

  if ((icon_info = priv->icons[icon_pos]) == NULL)
    icon_info = construct_icon_info (SIT_WIDGET (entry), icon_pos);

  g_free (icon_info->tooltip);

  /* Treat an empty string as a NULL string,
   * because an empty string would be useless for a tooltip:
   */
  if (tooltip && tooltip[0] == '\0')
    tooltip = NULL;

  icon_info->tooltip = g_strdup (tooltip);

  ensure_has_tooltip (entry);

  g_object_notify_by_pspec (G_OBJECT (entry),
                            entry_props[icon_pos == SIT_ENTRY_ICON_PRIMARY
                                        ? PROP_TOOLTIP_MARKUP_PRIMARY
                                        : PROP_TOOLTIP_MARKUP_SECONDARY]);
}

static gboolean
sit_entry_query_tooltip (SitWidget  *widget,
                         int         x,
                         int         y,
                         gboolean    keyboard_tip,
                         SitTooltip *tooltip)
{
  SitEntry *entry = SIT_ENTRY (widget);
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  EntryIconInfo *icon_info;
  int icon_pos;

  if (!keyboard_tip)
    {
      icon_pos = sit_entry_get_icon_at_pos (entry, x, y);
      if (icon_pos != -1)
        {
          if ((icon_info = priv->icons[icon_pos]) != NULL)
            {
              if (icon_info->tooltip)
                {
                  sit_tooltip_set_markup (tooltip, icon_info->tooltip);
                  return TRUE;
                }

              return FALSE;
            }
        }
    }

  return SIT_WIDGET_CLASS (sit_entry_parent_class)->query_tooltip (widget,
                                                                   x, y,
                                                                   keyboard_tip,
                                                                   tooltip);
}

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

/**
 * sit_entry_set_completion:
 * @entry: A `SitEntry`
 * @completion: (nullable): The `SitEntryCompletion`
 *
 * Sets @completion to be the auxiliary completion object
 * to use with @entry.
 *
 * All further configuration of the completion mechanism is
 * done on @completion using the `SitEntryCompletion` API.
 * Completion is disabled if @completion is set to %NULL.
 *
 * Deprecated: 4.10: SitEntryCompletion will be removed in SIT 5.
 */
void
sit_entry_set_completion (SitEntry           *entry,
                          SitEntryCompletion *completion)
{
  SitEntryCompletion *old;

  g_return_if_fail (SIT_IS_ENTRY (entry));
  g_return_if_fail (!completion || SIT_IS_ENTRY_COMPLETION (completion));

  old = sit_entry_get_completion (entry);

  if (old == completion)
    return;
  
  if (old)
    {
      _sit_entry_completion_disconnect (old);
      g_object_unref (old);
    }

  if (!completion)
    {
      g_object_set_qdata (G_OBJECT (entry), quark_entry_completion, NULL);
      return;
    }

  /* hook into the entry */
  g_object_ref (completion);

  _sit_entry_completion_connect (completion, entry);

  g_object_set_qdata (G_OBJECT (entry), quark_entry_completion, completion);

  g_object_notify_by_pspec (G_OBJECT (entry), entry_props[PROP_COMPLETION]);
}

/**
 * sit_entry_get_completion:
 * @entry: A `SitEntry`
 *
 * Returns the auxiliary completion object currently
 * in use by @entry.
 *
 * Returns: (nullable) (transfer none): The auxiliary
 *   completion object currently in use by @entry
 *
 * Deprecated: 4.10: SitEntryCompletion will be removed in SIT 5.
 */
SitEntryCompletion *
sit_entry_get_completion (SitEntry *entry)
{
  SitEntryCompletion *completion;

  g_return_val_if_fail (SIT_IS_ENTRY (entry), NULL);

  completion = SIT_ENTRY_COMPLETION (g_object_get_qdata (G_OBJECT (entry), quark_entry_completion));

  return completion;
}

G_GNUC_END_IGNORE_DEPRECATIONS

static void
sit_entry_ensure_progress_widget (SitEntry *entry)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  if (priv->progress_widget)
    return;

  priv->progress_widget = g_object_new (SIT_TYPE_PROGRESS_BAR,
                                        "css-name", "progress",
                                        NULL);
  sit_widget_set_can_target (priv->progress_widget, FALSE);

  sit_widget_set_parent (priv->progress_widget, SIT_WIDGET (entry));

  update_node_ordering (entry);
}

/**
 * sit_entry_set_progress_fraction:
 * @entry: a `SitEntry`
 * @fraction: fraction of the task that’s been completed
 *
 * Causes the entry’s progress indicator to “fill in” the given
 * fraction of the bar.
 *
 * The fraction should be between 0.0 and 1.0, inclusive.
 */
void
sit_entry_set_progress_fraction (SitEntry *entry,
                                 double    fraction)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  double           old_fraction;

  g_return_if_fail (SIT_IS_ENTRY (entry));

  sit_entry_ensure_progress_widget (entry);
  old_fraction = sit_progress_bar_get_fraction (SIT_PROGRESS_BAR (priv->progress_widget));
  fraction = CLAMP (fraction, 0.0, 1.0);

  if (fraction != old_fraction)
    {
      sit_progress_bar_set_fraction (SIT_PROGRESS_BAR (priv->progress_widget), fraction);
      sit_widget_set_visible (priv->progress_widget, fraction > 0);

      g_object_notify_by_pspec (G_OBJECT (entry), entry_props[PROP_PROGRESS_FRACTION]);
    }
}

/**
 * sit_entry_get_progress_fraction:
 * @entry: a `SitEntry`
 *
 * Returns the current fraction of the task that’s been completed.
 *
 * See [method@Sit.Entry.set_progress_fraction].
 *
 * Returns: a fraction from 0.0 to 1.0
 */
double
sit_entry_get_progress_fraction (SitEntry *entry)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_val_if_fail (SIT_IS_ENTRY (entry), 0.0);

  if (priv->progress_widget)
    return sit_progress_bar_get_fraction (SIT_PROGRESS_BAR (priv->progress_widget));

  return 0.0;
}

/**
 * sit_entry_set_progress_pulse_step:
 * @entry: a `SitEntry`
 * @fraction: fraction between 0.0 and 1.0
 *
 * Sets the fraction of total entry width to move the progress
 * bouncing block for each pulse.
 *
 * Use [method@Sit.Entry.progress_pulse] to pulse
 * the progress.
 */
void
sit_entry_set_progress_pulse_step (SitEntry *entry,
                                   double    fraction)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_if_fail (SIT_IS_ENTRY (entry));

  fraction = CLAMP (fraction, 0.0, 1.0);
  sit_entry_ensure_progress_widget (entry);


  if (fraction != sit_progress_bar_get_pulse_step (SIT_PROGRESS_BAR (priv->progress_widget)))
    {
      sit_progress_bar_set_pulse_step (SIT_PROGRESS_BAR (priv->progress_widget), fraction);
      g_object_notify_by_pspec (G_OBJECT (entry), entry_props[PROP_PROGRESS_PULSE_STEP]);
    }
}

/**
 * sit_entry_get_progress_pulse_step:
 * @entry: a `SitEntry`
 *
 * Retrieves the pulse step set with
 * sit_entry_set_progress_pulse_step().
 *
 * Returns: a fraction from 0.0 to 1.0
 */
double
sit_entry_get_progress_pulse_step (SitEntry *entry)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_val_if_fail (SIT_IS_ENTRY (entry), 0.0);

  if (priv->progress_widget)
    return sit_progress_bar_get_pulse_step (SIT_PROGRESS_BAR (priv->progress_widget));

  return 0.0;
}

/**
 * sit_entry_progress_pulse:
 * @entry: a `SitEntry`
 *
 * Indicates that some progress is made, but you don’t
 * know how much.
 *
 * Causes the entry’s progress indicator to enter “activity
 * mode”, where a block bounces back and forth. Each call to
 * sit_entry_progress_pulse() causes the block to move by a
 * little bit (the amount of movement per pulse is determined
 * by [method@Sit.Entry.set_progress_pulse_step]).
 */
void
sit_entry_progress_pulse (SitEntry *entry)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_if_fail (SIT_IS_ENTRY (entry));

  if (priv->progress_widget)
    sit_progress_bar_pulse (SIT_PROGRESS_BAR (priv->progress_widget));
}

/**
 * sit_entry_set_placeholder_text:
 * @entry: a `SitEntry`
 * @text: (nullable): a string to be displayed when @entry is empty and unfocused
 *
 * Sets text to be displayed in @entry when it is empty.
 *
 * This can be used to give a visual hint of the expected
 * contents of the `SitEntry`.
 */
void
sit_entry_set_placeholder_text (SitEntry    *entry,
                                const char *text)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_if_fail (SIT_IS_ENTRY (entry));

  sit_text_set_placeholder_text (SIT_TEXT (priv->text), text);

  sit_accessible_update_property (SIT_ACCESSIBLE (entry),
                                  SIT_ACCESSIBLE_PROPERTY_PLACEHOLDER, text,
                                  -1);
}

/**
 * sit_entry_get_placeholder_text:
 * @entry: a `SitEntry`
 *
 * Retrieves the text that will be displayed when @entry
 * is empty and unfocused
 *
 * Returns: (nullable) (transfer none):a pointer to the
 *   placeholder text as a string. This string points to
 *   internally allocated storage in the widget and must
 *   not be freed, modified or stored. If no placeholder
 *   text has been set, %NULL will be returned.
 */
const char *
sit_entry_get_placeholder_text (SitEntry *entry)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_val_if_fail (SIT_IS_ENTRY (entry), NULL);

  return sit_text_get_placeholder_text (SIT_TEXT (priv->text));
}

/**
 * sit_entry_set_input_purpose:
 * @entry: a `SitEntry`
 * @purpose: the purpose
 *
 * Sets the input purpose which can be used by input methods
 * to adjust their behavior.
 */
void
sit_entry_set_input_purpose (SitEntry        *entry,
                             SitInputPurpose  purpose)

{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_if_fail (SIT_IS_ENTRY (entry));

  sit_text_set_input_purpose (SIT_TEXT (priv->text), purpose);
}

/**
 * sit_entry_get_input_purpose:
 * @entry: a `SitEntry`
 *
 * Gets the input purpose of the `SitEntry`.
 *
 * Returns: the input purpose
 */
SitInputPurpose
sit_entry_get_input_purpose (SitEntry *entry)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_val_if_fail (SIT_IS_ENTRY (entry), SIT_INPUT_PURPOSE_FREE_FORM);

  return sit_text_get_input_purpose (SIT_TEXT (priv->text));
}

/**
 * sit_entry_set_input_hints:
 * @entry: a `SitEntry`
 * @hints: the hints
 *
 * Set additional hints which allow input methods to
 * fine-tune their behavior.
 */
void
sit_entry_set_input_hints (SitEntry      *entry,
                           SitInputHints  hints)

{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_if_fail (SIT_IS_ENTRY (entry));

  sit_text_set_input_hints (SIT_TEXT (priv->text), hints);
}

/**
 * sit_entry_get_input_hints:
 * @entry: a `SitEntry`
 *
 * Gets the input hints of this `SitEntry`.
 *
 * Returns: the input hints
 */
SitInputHints
sit_entry_get_input_hints (SitEntry *entry)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_val_if_fail (SIT_IS_ENTRY (entry), SIT_INPUT_HINT_NONE);

  return sit_text_get_input_hints (SIT_TEXT (priv->text));
}

/**
 * sit_entry_set_attributes:
 * @entry: a `SitEntry`
 * @attrs: a `PangoAttrList`
 *
 * Sets a `PangoAttrList`.
 *
 * The attributes in the list are applied to the entry text.
 *
 * Since the attributes will be applied to text that changes
 * as the user types, it makes most sense to use attributes
 * with unlimited extent.
 */
void
sit_entry_set_attributes (SitEntry      *entry,
                          PangoAttrList *attrs)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_if_fail (SIT_IS_ENTRY (entry));

  sit_text_set_attributes (SIT_TEXT (priv->text), attrs);
}

/**
 * sit_entry_get_attributes:
 * @entry: a `SitEntry`
 *
 * Gets the attribute list of the `SitEntry`.
 *
 * See [method@Sit.Entry.set_attributes].
 *
 * Returns: (transfer none) (nullable): the attribute list
 */
PangoAttrList *
sit_entry_get_attributes (SitEntry *entry)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_val_if_fail (SIT_IS_ENTRY (entry), NULL);

  return sit_text_get_attributes (SIT_TEXT (priv->text));
}

/**
 * sit_entry_set_tabs:
 * @entry: a `SitEntry`
 * @tabs: (nullable): a `PangoTabArray`
 *
 * Sets a `PangoTabArray`.
 *
 * The tabstops in the array are applied to the entry text.
 */

void
sit_entry_set_tabs (SitEntry      *entry,
                    PangoTabArray *tabs)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_if_fail (SIT_IS_ENTRY (entry));

  sit_text_set_tabs (SIT_TEXT (priv->text), tabs);
}

/**
 * sit_entry_get_tabs:
 * @entry: a `SitEntry`
 *
 * Gets the tabstops of the `SitEntry`.
 *
 * See [method@Sit.Entry.set_tabs].
 *
 * Returns: (nullable) (transfer none): the tabstops
 */

PangoTabArray *
sit_entry_get_tabs (SitEntry *entry)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_val_if_fail (SIT_IS_ENTRY (entry), NULL);

  return sit_text_get_tabs (SIT_TEXT (priv->text));
}

static void
pick_emoji (SitEntry *entry,
            int       icon,
            SitEvent *event,
            gpointer  data)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  if (sit_widget_get_ancestor (SIT_WIDGET (entry), SIT_TYPE_EMOJI_CHOOSER) != NULL)
    return;

  if (icon == SIT_ENTRY_ICON_SECONDARY)
    g_signal_emit_by_name (priv->text, "insert-emoji");
}

static void
set_show_emoji_icon (SitEntry *entry,
                     gboolean  value)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  if (priv->show_emoji_icon == value)
    return;

  priv->show_emoji_icon = value;

  if (priv->show_emoji_icon)
    {
      sit_entry_set_icon_from_icon_name (entry,
                                         SIT_ENTRY_ICON_SECONDARY,
                                         "face-smile-symbolic");

      sit_entry_set_icon_sensitive (entry,
                                    SIT_ENTRY_ICON_SECONDARY,
                                    TRUE);

      sit_entry_set_icon_activatable (entry,
                                      SIT_ENTRY_ICON_SECONDARY,
                                      TRUE);

      sit_entry_set_icon_tooltip_text (entry,
                                       SIT_ENTRY_ICON_SECONDARY,
                                       _("Insert Emoji"));

      g_signal_connect (entry, "icon-press", G_CALLBACK (pick_emoji), NULL);
    }
  else
    {
      g_signal_handlers_disconnect_by_func (entry, pick_emoji, NULL);

      sit_entry_set_icon_from_icon_name (entry,
                                         SIT_ENTRY_ICON_SECONDARY,
                                         NULL);

      sit_entry_set_icon_tooltip_text (entry,
                                       SIT_ENTRY_ICON_SECONDARY,
                                       NULL);
    }

  g_object_notify_by_pspec (G_OBJECT (entry), entry_props[PROP_SHOW_EMOJI_ICON]);
  sit_widget_queue_resize (SIT_WIDGET (entry));
}

SitEventController *
sit_entry_get_key_controller (SitEntry *entry)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  return sit_text_get_key_controller (SIT_TEXT (priv->text));
}

SitText *
sit_entry_get_text_widget (SitEntry *entry)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  return SIT_TEXT (priv->text);
}

/**
 * sit_entry_get_menu_entry_icon_text:
 * @entry: a `SitEntry`
 * @icon_pos: either @SIT_ENTRY_ICON_PRIMARY or @SIT_ENTRY_ICON_SECONDARY
 *
 * Gets the text that will be used in the context menu of the `SitEntry`
 * when the specified icon is activatable. Selecting this item in the menu
 * results, from all aspects, the same than clicking on the specified icon.
 * This greatly simplifies making accessible applications, because the icons
 * aren't focusable when using keyboard navigation. This is why Sit recommends
 * to add the same action to the context menu.
 *
 * Returns: (nullable) (transfer none): the text that will be used in the menu item,
 *   or NULL if no menu item is desired.
 *
 * Since: 4.20
 */
const char *
sit_entry_get_menu_entry_icon_text (SitEntry             *entry,
                                    SitEntryIconPosition  icon_pos)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  g_return_val_if_fail (SIT_IS_ENTRY (entry), NULL);

  switch (icon_pos)
    {
    case SIT_ENTRY_ICON_PRIMARY:
      return priv->menu_entry_icon_primary_text;
    case SIT_ENTRY_ICON_SECONDARY:
      return priv->menu_entry_icon_secondary_text;
    default:
      g_assert_not_reached ();
      return NULL;
    }
}

/**
 * sit_entry_set_menu_entry_icon_text:
 * @entry: a `SitEntry`
 * @icon_pos: either @SIT_ENTRY_ICON_PRIMARY or @SIT_ENTRY_ICON_SECONDARY
 * @text: the text used for the menu item in the context menu, or NULL to not add a menu item.
 *
 * Sets the text that will be used in the context menu of the `SitEntry`
 * when the specified icon is activatable. Selecting this item in the menu
 * results, from all aspects, the same than clicking on the specified icon.
 * This greatly simplifies making accessible applications, because the icons
 * aren't focusable when using keyboard navigation. This is why Sit recommends
 * to add the same action to the context menu.
 *
 * Since: 4.20
 */
void
sit_entry_set_menu_entry_icon_text (SitEntry             *entry,
                                    SitEntryIconPosition  icon_pos,
                                    const gchar          *text)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  char **text_p = NULL;
  guint prop_id = 0;

  g_return_if_fail (SIT_IS_ENTRY (entry));

  switch (icon_pos)
    {
    case SIT_ENTRY_ICON_PRIMARY:
      text_p = &priv->menu_entry_icon_primary_text;
      prop_id = PROP_MENU_ENTRY_ICON_PRIMARY_TEXT;
      break;

    case SIT_ENTRY_ICON_SECONDARY:
      text_p = &priv->menu_entry_icon_secondary_text;
      prop_id = PROP_MENU_ENTRY_ICON_SECONDARY_TEXT;
      break;

    default:
      g_assert_not_reached ();
      return;
    }

  if (!g_set_str (text_p, text))
    return;

  update_extra_menu (entry);

  g_object_notify_by_pspec (G_OBJECT (entry), entry_props[prop_id]);
}

static GMenuItem *
create_icon_menu_entry (SitEntry             *entry,
                        SitEntryIconPosition  icon_pos,
                        const gchar          *menu_entry_text)
{
  GMenuItem *item;
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  const gchar *action_name = (icon_pos == SIT_ENTRY_ICON_PRIMARY)
                             ? "misc.menu_entry_icon_primary"
                             : "misc.menu_entry_icon_secondary";
  EntryIconInfo *icon_info = priv->icons[icon_pos];

  if (icon_info == NULL)
    return NULL;

  if (icon_info->nonactivatable)
    return NULL;

  if (menu_entry_text == NULL)
    return NULL;

  item = g_menu_item_new (menu_entry_text, action_name);
  sit_widget_action_set_enabled (SIT_WIDGET (entry), action_name,
                                 sit_widget_get_sensitive (icon_info->widget));
  return item;
}

static void
update_extra_menu (SitEntry *entry)
{
  SitJoinedMenu *joined;
  GMenu *menu;
  GMenu *section;
  GMenuItem *item;
  gboolean has_icon_entries = FALSE;
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  joined = sit_joined_menu_new ();
  menu = g_menu_new ();
  section = g_menu_new ();

  item = create_icon_menu_entry (entry,
                                 SIT_ENTRY_ICON_PRIMARY,
                                 priv->menu_entry_icon_primary_text);
  if (item != NULL)
    {
      has_icon_entries = TRUE;
      g_menu_append_item (section, item);
      g_clear_object (&item);
    }

  item = create_icon_menu_entry (entry,
                                 SIT_ENTRY_ICON_SECONDARY,
                                 priv->menu_entry_icon_secondary_text);
  if (item != NULL)
    {
      has_icon_entries = TRUE;
      g_menu_append_item (section, item);
      g_clear_object (&item);
    }

  if (has_icon_entries)
    {
      g_menu_append_section (menu, NULL, G_MENU_MODEL (section));
      sit_joined_menu_append_menu (joined, G_MENU_MODEL (menu));
      if (priv->extra_menu != NULL)
        sit_joined_menu_append_menu (joined, G_MENU_MODEL (priv->extra_menu));
      sit_text_set_extra_menu (SIT_TEXT (priv->text), G_MENU_MODEL (joined));
    }
  else
    {
      sit_text_set_extra_menu (SIT_TEXT (priv->text), priv->extra_menu);
    }

  g_object_unref (joined);
  g_object_unref (menu);
  g_object_unref (section);
}

/**
 * sit_entry_set_extra_menu:
 * @entry: a `SitEntry`
 * @model: (nullable): a `GMenuModel`
 *
 * Sets a menu model to add when constructing
 * the context menu for @entry.
 */
void
sit_entry_set_extra_menu (SitEntry   *entry,
                          GMenuModel *model)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_if_fail (SIT_IS_ENTRY (entry));

  g_clear_object (&priv->extra_menu);
  priv->extra_menu = g_object_ref (model);

  update_extra_menu (entry);

  g_object_notify_by_pspec (G_OBJECT (entry), entry_props[PROP_EXTRA_MENU]);
}

/**
 * sit_entry_get_extra_menu:
 * @entry: a `SitEntry`
 *
 * Gets the menu model set with sit_entry_set_extra_menu().
 *
 * Returns: (transfer none) (nullable): the menu model
 */
GMenuModel *
sit_entry_get_extra_menu (SitEntry *entry)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);

  g_return_val_if_fail (SIT_IS_ENTRY (entry), NULL);

  return priv->extra_menu;
}

/*< private >
 * sit_entry_activate_icon:
 * @entry: a `SitEntry`
 * @pos: the icon position
 *
 * Activates an icon.
 *
 * This causes the [signal@Sit.Entry::icon-press] and
 * [signal@Sit.Entry::icon-release] signals to be emitted
 * on the @entry icon at the given @pos, if the icon is
 * set and activatable.
 *
 * Returns: %TRUE if the signal was emitted
 */
gboolean
sit_entry_activate_icon (SitEntry             *entry,
                         SitEntryIconPosition  pos)
{
  SitEntryPrivate *priv = sit_entry_get_instance_private (entry);
  EntryIconInfo *icon_info;

  g_return_val_if_fail (SIT_IS_ENTRY (entry), FALSE);

  icon_info = priv->icons[pos];

  if (icon_info != NULL &&
      sit_image_get_storage_type (SIT_IMAGE (icon_info->widget)) != SIT_IMAGE_EMPTY &&
      !icon_info->nonactivatable)
    {
      g_signal_emit (entry, signals[ICON_PRESS], 0, pos);
      g_signal_emit (entry, signals[ICON_RELEASE], 0, pos);
      return TRUE;
    }

  return FALSE;
}
