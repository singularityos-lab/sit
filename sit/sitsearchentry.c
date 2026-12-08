/* GTK - The GIMP Toolkit
 * Copyright (C) 2012 Red Hat, Inc.
 *
 * Authors:
 * - Bastien Nocera <bnocera@redhat.com>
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
 * Modified by the GTK+ Team and others 2012.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/.
 */

#include "config.h"

#include "sitsearchentryprivate.h"

#include "sitaccessibleprivate.h"
#include "siteditable.h"
#include "sitboxlayout.h"
#include "sitgestureclick.h"
#include "sittextprivate.h"
#include "sitimage.h"
#include <glib/gi18n-lib.h>
#include "sitprivate.h"
#include "sitmarshalers.h"
#include "siteventcontrollerkey.h"
#include "sittypebuiltins.h"
#include "sitwidgetprivate.h"
#include "sitcssnodeprivate.h"
#include "sitcsspositionvalueprivate.h"

/**
 * SitSearchEntry:
 *
 * A single-line text entry widget for use as a search entry.
 *
 * The main API for interacting with a `SitSearchEntry` as entry
 * is the `SitEditable` interface.
 *
 * <picture>
 *   <source srcset="search-entry-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitSearchEntry" src="search-entry.png">
 * </picture>
 *
 * It will show an inactive symbolic “find” icon when the search
 * entry is empty, and a symbolic “clear” icon when there is text.
 * Clicking on the “clear” icon will empty the search entry.
 *
 * To make filtering appear more reactive, it is a good idea to
 * not react to every change in the entry text immediately, but
 * only after a short delay. To support this, `SitSearchEntry`
 * emits the [signal@Sit.SearchEntry::search-changed] signal which
 * can be used instead of the [signal@Sit.Editable::changed] signal.
 *
 * The [signal@Sit.SearchEntry::previous-match],
 * [signal@Sit.SearchEntry::next-match] and
 * [signal@Sit.SearchEntry::stop-search] signals can be used to
 * implement moving between search results and ending the search.
 *
 * Often, `SitSearchEntry` will be fed events by means of being
 * placed inside a [class@Sit.SearchBar]. If that is not the case,
 * you can use [method@Sit.SearchEntry.set_key_capture_widget] to
 * let it capture key input from another widget.
 *
 * `SitSearchEntry` provides only minimal API and should be used with
 * the [iface@Sit.Editable] API.
 *
 * ## Shortcuts and Gestures
 *
 * The following signals have default keybindings:
 *
 * - [signal@Sit.SearchEntry::activate]
 * - [signal@Sit.SearchEntry::next-match]
 * - [signal@Sit.SearchEntry::previous-match]
 * - [signal@Sit.SearchEntry::stop-search]
 *
 * ## CSS Nodes
 *
 * ```
 * entry.search
 * ╰── text
 * ```
 *
 * `SitSearchEntry` has a single CSS node with name entry that carries
 * a `.search` style class, and the text node is a child of that.
 *
 * ## Accessibility
 *
 * `SitSearchEntry` uses the [enum@Sit.AccessibleRole.search_box] role.
 */

enum {
  ACTIVATE,
  SEARCH_CHANGED,
  NEXT_MATCH,
  PREVIOUS_MATCH,
  STOP_SEARCH,
  SEARCH_STARTED,
  LAST_SIGNAL
};

enum {
  PROP_0,
  PROP_PLACEHOLDER_TEXT,
  PROP_INPUT_PURPOSE,
  PROP_INPUT_HINTS,
  PROP_ACTIVATES_DEFAULT,
  PROP_SEARCH_DELAY,
  PROP_KEY_CAPTURE_WIDGET,
  NUM_PROPERTIES,
};

static guint signals[LAST_SIGNAL] = { 0 };

static GParamSpec *props[NUM_PROPERTIES] = { NULL, };

typedef struct _SitSearchEntryClass  SitSearchEntryClass;

struct _SitSearchEntry
{
  SitWidget parent;

  SitWidget *capture_widget;
  SitEventController *capture_widget_controller;

  guint search_delay;

  SitWidget *search_icon;
  SitWidget *entry;
  SitWidget *clear_icon;

  guint delayed_changed_id;
  gboolean content_changed;
  gboolean search_stopped;
};

struct _SitSearchEntryClass
{
  SitWidgetClass parent_class;

  void (* activate)       (SitSearchEntry *entry);
  void (* search_changed) (SitSearchEntry *entry);
  void (* next_match)     (SitSearchEntry *entry);
  void (* previous_match) (SitSearchEntry *entry);
  void (* stop_search)    (SitSearchEntry *entry);
};

static void sit_search_entry_editable_init (SitEditableInterface *iface);
static void sit_search_entry_accessible_init (SitAccessibleInterface *iface);

G_DEFINE_TYPE_WITH_CODE (SitSearchEntry, sit_search_entry, SIT_TYPE_WIDGET,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_ACCESSIBLE,
                                                sit_search_entry_accessible_init)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_EDITABLE,
                                                sit_search_entry_editable_init))

static void
text_changed (SitSearchEntry *entry)
{
  entry->content_changed = TRUE;
}

static void
sit_search_entry_finalize (GObject *object)
{
  SitSearchEntry *entry = SIT_SEARCH_ENTRY (object);

  sit_editable_finish_delegate (SIT_EDITABLE (entry));

  g_clear_pointer (&entry->search_icon, sit_widget_unparent);
  g_clear_pointer (&entry->entry, sit_widget_unparent);
  g_clear_pointer (&entry->clear_icon, sit_widget_unparent);

  if (entry->delayed_changed_id > 0)
    g_source_remove (entry->delayed_changed_id);

  sit_search_entry_set_key_capture_widget (SIT_SEARCH_ENTRY (object), NULL);

  G_OBJECT_CLASS (sit_search_entry_parent_class)->finalize (object);
}

static void
sit_search_entry_stop_search (SitSearchEntry *entry)
{
  entry->search_stopped = TRUE;
}

static void
sit_search_entry_set_property (GObject      *object,
                               guint         prop_id,
                               const GValue *value,
                               GParamSpec   *pspec)
{
  SitSearchEntry *entry = SIT_SEARCH_ENTRY (object);
  const char *text;

  if (sit_editable_delegate_set_property (object, prop_id, value, pspec))
    {
      if (prop_id == NUM_PROPERTIES + SIT_EDITABLE_PROP_EDITABLE)
        {
          sit_accessible_update_property (SIT_ACCESSIBLE (entry),
                                          SIT_ACCESSIBLE_PROPERTY_READ_ONLY, !g_value_get_boolean (value),
                                          -1);
        }

      return;
    }

  switch (prop_id)
    {
    case PROP_PLACEHOLDER_TEXT:
      text = g_value_get_string (value);
      sit_text_set_placeholder_text (SIT_TEXT (entry->entry), text);
      sit_accessible_update_property (SIT_ACCESSIBLE (entry),
                                      SIT_ACCESSIBLE_PROPERTY_PLACEHOLDER, text,
                                      -1);
      break;

    case PROP_INPUT_PURPOSE:
      sit_search_entry_set_input_purpose (entry, g_value_get_enum (value));
      break;

    case PROP_INPUT_HINTS:
      sit_search_entry_set_input_hints (entry, g_value_get_flags (value));
      break;

    case PROP_ACTIVATES_DEFAULT:
      if (sit_text_get_activates_default (SIT_TEXT (entry->entry)) != g_value_get_boolean (value))
        {
          sit_text_set_activates_default (SIT_TEXT (entry->entry), g_value_get_boolean (value));
          g_object_notify_by_pspec (object, pspec);
        }
      break;

    case PROP_SEARCH_DELAY:
      sit_search_entry_set_search_delay (entry, g_value_get_uint (value));
      break;

    case PROP_KEY_CAPTURE_WIDGET:
      sit_search_entry_set_key_capture_widget (entry, g_value_get_object (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
sit_search_entry_get_property (GObject    *object,
                               guint       prop_id,
                               GValue     *value,
                               GParamSpec *pspec)
{
  SitSearchEntry *entry = SIT_SEARCH_ENTRY (object);

  if (sit_editable_delegate_get_property (object, prop_id, value, pspec))
    return;

  switch (prop_id)
    {
    case PROP_PLACEHOLDER_TEXT:
      g_value_set_string (value, sit_text_get_placeholder_text (SIT_TEXT (entry->entry)));
      break;

    case PROP_INPUT_PURPOSE:
      g_value_set_enum (value, sit_text_get_input_purpose (SIT_TEXT (entry->entry)));
      break;

    case PROP_INPUT_HINTS:
      g_value_set_flags (value, sit_text_get_input_hints (SIT_TEXT (entry->entry)));
      break;

    case PROP_ACTIVATES_DEFAULT:
      g_value_set_boolean (value, sit_text_get_activates_default (SIT_TEXT (entry->entry)));
      break;

    case PROP_SEARCH_DELAY:
      g_value_set_uint (value, entry->search_delay);
      break;

    case PROP_KEY_CAPTURE_WIDGET:
      g_value_set_object (value, entry->capture_widget);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static gboolean
sit_search_entry_grab_focus (SitWidget *widget)
{
  SitSearchEntry *entry = SIT_SEARCH_ENTRY (widget);

  return sit_text_grab_focus_without_selecting (SIT_TEXT (entry->entry));
}

static gboolean
sit_search_entry_mnemonic_activate (SitWidget *widget,
                                    gboolean   group_cycling)
{
  SitSearchEntry *entry = SIT_SEARCH_ENTRY (widget);

  sit_widget_grab_focus (entry->entry);

  return TRUE;
}

static int
get_spacing (SitWidget *widget)
{
  SitCssNode *node = sit_widget_get_css_node (widget);
  SitCssStyle *style = sit_css_node_get_style (node);

  return _sit_css_position_value_get_x (style->size->border_spacing, 100);
}

static void
sit_search_entry_measure (SitWidget      *widget,
                          SitOrientation  orientation,
                          int             for_size,
                          int             *minimum,
                          int             *natural,
                          int             *minimum_baseline,
                          int             *natural_baseline)
{
  SitSearchEntry *entry = SIT_SEARCH_ENTRY (widget);
  int text_min, text_nat;
  int icon_min, icon_nat;
  int spacing;

  spacing = get_spacing (widget);

  sit_widget_measure (entry->entry,
                      orientation,
                      for_size,
                      &text_min, &text_nat,
                      minimum_baseline, natural_baseline);

  *minimum = text_min;
  *natural = text_nat;

  sit_widget_measure (entry->search_icon,
                      SIT_ORIENTATION_HORIZONTAL,
                      -1,
                      &icon_min, &icon_nat,
                      NULL, NULL);

  if (orientation == SIT_ORIENTATION_HORIZONTAL)
    {
      *minimum += icon_min + spacing;
      *natural += icon_nat + spacing;
    }
  else
    {
      *minimum = MAX (*minimum, icon_min);
      *natural = MAX (*natural, icon_nat);
    }

  sit_widget_measure (entry->clear_icon,
                      SIT_ORIENTATION_HORIZONTAL,
                      -1,
                      &icon_min, &icon_nat,
                      NULL, NULL);

  if (orientation == SIT_ORIENTATION_HORIZONTAL)
    {
      *minimum += icon_min + spacing;
      *natural += icon_nat + spacing;
    }
  else
    {
      *minimum = MAX (*minimum, icon_min);
      *natural = MAX (*natural, icon_nat);

      if (G_LIKELY (*minimum_baseline >= 0))
        *minimum_baseline += (*minimum - text_min) / 2;
      if (G_LIKELY (*natural_baseline >= 0))
        *natural_baseline += (*natural - text_nat) / 2;
    }
}

static void
sit_search_entry_size_allocate (SitWidget *widget,
                                int        width,
                                int        height,
                                int        baseline)
{
  SitSearchEntry *entry = SIT_SEARCH_ENTRY (widget);
  gboolean is_rtl;
  SitAllocation text_alloc;
  SitAllocation icon_alloc;
  int icon_width;
  int spacing;

  spacing = get_spacing (widget);

  is_rtl = sit_widget_get_direction (widget) == SIT_TEXT_DIR_RTL;

  text_alloc.x = 0;
  text_alloc.y = 0;
  text_alloc.width = width;
  text_alloc.height = height;

  if (sit_widget_get_valign (widget) != SIT_ALIGN_BASELINE_FILL &&
      sit_widget_get_valign (widget) != SIT_ALIGN_BASELINE_CENTER)
    baseline = -1;

  sit_widget_measure (entry->search_icon,
                      SIT_ORIENTATION_HORIZONTAL,
                      -1,
                      NULL, &icon_width,
                      NULL, NULL);

  icon_alloc.x = is_rtl ? width - icon_width : 0;
  icon_alloc.y = 0;
  icon_alloc.width = icon_width;
  icon_alloc.height = height;

  sit_widget_size_allocate (entry->search_icon, &icon_alloc, baseline);

  text_alloc.width -= icon_width + spacing;
  text_alloc.x += is_rtl ? 0 : icon_width + spacing;

  if (sit_widget_get_child_visible (entry->clear_icon))
    {
      sit_widget_measure (entry->clear_icon,
                          SIT_ORIENTATION_HORIZONTAL,
                          -1,
                          NULL, &icon_width,
                          NULL, NULL);

      icon_alloc.x = is_rtl ? 0 : width - icon_width;
      icon_alloc.y = 0;
      icon_alloc.width = icon_width;
      icon_alloc.height = height;

      sit_widget_size_allocate (entry->clear_icon, &icon_alloc, baseline);

      text_alloc.width -= icon_width + spacing;
      text_alloc.x += is_rtl ? icon_width + spacing : 0;
    }

  sit_widget_size_allocate (entry->entry, &text_alloc, baseline);
}

static void
sit_search_entry_class_init (SitSearchEntryClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->finalize = sit_search_entry_finalize;
  object_class->get_property = sit_search_entry_get_property;
  object_class->set_property = sit_search_entry_set_property;

  widget_class->grab_focus = sit_search_entry_grab_focus;
  widget_class->focus = sit_widget_focus_child;
  widget_class->mnemonic_activate = sit_search_entry_mnemonic_activate;
  widget_class->measure = sit_search_entry_measure;
  widget_class->size_allocate = sit_search_entry_size_allocate;

  klass->stop_search = sit_search_entry_stop_search;

  /**
   * SitSearchEntry:placeholder-text:
   *
   * The text that will be displayed in the `SitSearchEntry`
   * when it is empty and unfocused.
   */
  props[PROP_PLACEHOLDER_TEXT] =
      g_param_spec_string ("placeholder-text", NULL, NULL,
                           NULL,
                           SIT_PARAM_READWRITE);

  /**
   * SitSearchEntry:input-purpose:
   *
   * The purpose for the `SitSearchEntry` input used to alter the
   * behaviour of input methods.
   *
   * Since: 4.14
   */
  props[PROP_INPUT_PURPOSE] =
      g_param_spec_enum ("input-purpose", NULL, NULL,
                         SIT_TYPE_INPUT_PURPOSE,
                         SIT_INPUT_PURPOSE_FREE_FORM,
                         SIT_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitSearchEntry:input-hints:
   *
   * The hints about input for the `SitSearchEntry` used to alter the
   * behaviour of input methods.
   *
   * Since: 4.14
   */
  props[PROP_INPUT_HINTS] =
      g_param_spec_flags ("input-hints", NULL, NULL,
                          SIT_TYPE_INPUT_HINTS,
                          SIT_INPUT_HINT_NONE,
                          SIT_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitSearchEntry:activates-default:
   *
   * Whether to activate the default widget when Enter is pressed.
   */
  props[PROP_ACTIVATES_DEFAULT] =
      g_param_spec_boolean ("activates-default", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitSearchEntry:search-delay:
   *
   * The delay in milliseconds from last keypress to the search
   * changed signal.
   *
   * Since: 4.8
   */
  props[PROP_SEARCH_DELAY] =
      g_param_spec_uint ("search-delay", NULL, NULL,
                         0, G_MAXUINT, 150,
                         SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitSearchEntry:key-capture-widget:
   *
   * The widget that the entry will use to capture key events.
   *
   * Key events are consumed by the search entry to start or continue a search.
   *
   * Since: 4.22
   */
  props[PROP_KEY_CAPTURE_WIDGET] =
      g_param_spec_object ("key-capture-widget", NULL, NULL,
                           SIT_TYPE_WIDGET,
                           SIT_PARAM_READWRITE|G_PARAM_CONSTRUCT|G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, NUM_PROPERTIES, props);
  sit_editable_install_properties (object_class, NUM_PROPERTIES);

  /**
   * SitSearchEntry::activate:
   * @self: The widget on which the signal is emitted
   *
   * Emitted when the entry is activated.
   *
   * The keybindings for this signal are all forms of the <kbd>Enter</kbd> key.
   */
  signals[ACTIVATE] =
    g_signal_new (I_("activate"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitSearchEntryClass, activate),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

  /**
   * SitSearchEntry::search-changed:
   * @entry: the entry on which the signal was emitted
   *
   * Emitted with a delay. The length of the delay can be
   * changed with the [property@Sit.SearchEntry:search-delay]
   * property.
   */
  signals[SEARCH_CHANGED] =
    g_signal_new (I_("search-changed"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitSearchEntryClass, search_changed),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

  /**
   * SitSearchEntry::next-match:
   * @entry: the entry on which the signal was emitted
   *
   * Emitted when the user initiates a move to the next match
   * for the current search string.
   *
   * This is a [keybinding signal](class.SignalAction.html).
   *
   * Applications should connect to it, to implement moving
   * between matches.
   *
   * The default bindings for this signal is <kbd>Ctrl</kbd>+<kbd>g</kbd>.
   */
  signals[NEXT_MATCH] =
    g_signal_new (I_("next-match"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitSearchEntryClass, next_match),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

  /**
   * SitSearchEntry::previous-match:
   * @entry: the entry on which the signal was emitted
   *
   * Emitted when the user initiates a move to the previous match
   * for the current search string.
   *
   * This is a [keybinding signal](class.SignalAction.html).
   *
   * Applications should connect to it, to implement moving
   * between matches.
   *
   * The default bindings for this signal is
   * <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>g</kbd>.
   */
  signals[PREVIOUS_MATCH] =
    g_signal_new (I_("previous-match"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitSearchEntryClass, previous_match),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

  /**
   * SitSearchEntry::stop-search:
   * @entry: the entry on which the signal was emitted
   *
   * Emitted when the user stops a search via keyboard input.
   *
   * This is a [keybinding signal](class.SignalAction.html).
   *
   * Applications should connect to it, to implement hiding
   * the search entry in this case.
   *
   * The default bindings for this signal is <kbd>Escape</kbd>.
   */
  signals[STOP_SEARCH] =
    g_signal_new (I_("stop-search"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitSearchEntryClass, stop_search),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

  /**
   * SitSearchEntry::search-started:
   * @entry: the entry on which the signal was emitted
   *
   * Emitted when the user initiated a search on the entry.
   */
  signals[SEARCH_STARTED] =
    g_signal_new (I_("search-started"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST, 0,
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

#ifdef __APPLE__
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_g, GDK_META_MASK,
                                       "next-match",
                                       NULL);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_g, GDK_SHIFT_MASK | GDK_META_MASK,
                                       "previous-match",
                                       NULL);
#else
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_g, GDK_CONTROL_MASK,
                                       "next-match",
                                       NULL);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_g, GDK_SHIFT_MASK | GDK_CONTROL_MASK,
                                       "previous-match",
                                       NULL);
#endif

  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_Escape, 0,
                                       "stop-search",
                                       NULL);

  sit_widget_class_set_css_name (widget_class, I_("entry"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_SEARCH_BOX);
}

static SitEditable *
sit_search_entry_get_delegate (SitEditable *editable)
{
  return SIT_EDITABLE (SIT_SEARCH_ENTRY (editable)->entry);
}

static void
sit_search_entry_editable_init (SitEditableInterface *iface)
{
  iface->get_delegate = sit_search_entry_get_delegate;
}

static gboolean
sit_search_entry_accessible_get_platform_state (SitAccessible              *self,
                                                SitAccessiblePlatformState  state)
{
  return sit_editable_delegate_get_accessible_platform_state (SIT_EDITABLE (self), state);
}

static void
sit_search_entry_accessible_init (SitAccessibleInterface *iface)
{
  SitAccessibleInterface *parent_iface = g_type_interface_peek_parent (iface);
  iface->get_at_context = parent_iface->get_at_context;
  iface->get_platform_state = sit_search_entry_accessible_get_platform_state;
}

static void
sit_search_entry_icon_press (SitGestureClick *press,
                             int              n_press,
                             double           x,
                             double           y,
                             SitSearchEntry  *entry)
{
  sit_gesture_set_state (SIT_GESTURE (press), SIT_EVENT_SEQUENCE_CLAIMED);
}

static void
sit_search_entry_icon_release (SitGestureClick *press,
                               int              n_press,
                               double           x,
                               double           y,
                               SitSearchEntry  *entry)
{
  sit_editable_set_text (SIT_EDITABLE (entry->entry), "");
}

static gboolean
sit_search_entry_changed_timeout_cb (gpointer user_data)
{
  SitSearchEntry *entry = user_data;

  g_signal_emit (entry, signals[SEARCH_CHANGED], 0);
  entry->delayed_changed_id = 0;

  return G_SOURCE_REMOVE;
}

static void
reset_timeout (SitSearchEntry *entry)
{
  if (entry->delayed_changed_id > 0)
    g_source_remove (entry->delayed_changed_id);
  entry->delayed_changed_id = g_timeout_add (entry->search_delay,
                                            sit_search_entry_changed_timeout_cb,
                                            entry);
  gdk_source_set_static_name_by_id (entry->delayed_changed_id, "[gtk] sit_search_entry_changed_timeout_cb");
}

static void
sit_search_entry_changed (SitEditable    *editable,
                          SitSearchEntry *entry)
{
  const char *str;

  /* Update the icons first */
  str = sit_editable_get_text (SIT_EDITABLE (entry->entry));

  if (str == NULL || *str == '\0')
    {
      sit_widget_set_child_visible (entry->clear_icon, FALSE);
      sit_widget_queue_allocate (SIT_WIDGET (entry));

      if (entry->delayed_changed_id > 0)
        {
          g_source_remove (entry->delayed_changed_id);
          entry->delayed_changed_id = 0;
        }
      g_signal_emit (entry, signals[SEARCH_CHANGED], 0);
    }
  else
    {
      sit_widget_set_child_visible (entry->clear_icon, TRUE);
      sit_widget_queue_allocate (SIT_WIDGET (entry));

      /* Queue up the timeout */
      reset_timeout (entry);
    }
}

static void
notify_cb (GObject    *object,
           GParamSpec *pspec,
           gpointer    data)
{
  /* The editable interface properties are already forwarded by the editable delegate setup */
  if (g_str_equal (pspec->name, "placeholder-text") ||
      g_str_equal (pspec->name, "activates-default"))
    g_object_notify (data, pspec->name);
}

static void
activate_cb (SitText  *text,
             gpointer  data)
{
  g_signal_emit (data, signals[ACTIVATE], 0);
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
sit_search_entry_init (SitSearchEntry *entry)
{
  SitGesture *press, *catchall;

  entry->search_delay = 150;

  /* The search icon is purely presentational */
  entry->search_icon = g_object_new (SIT_TYPE_IMAGE,
                                     "accessible-role", SIT_ACCESSIBLE_ROLE_PRESENTATION,
                                     "icon-name", "system-search-symbolic",
                                     NULL);
  sit_widget_set_parent (entry->search_icon, SIT_WIDGET (entry));

  entry->entry = sit_text_new ();
  sit_widget_set_parent (entry->entry, SIT_WIDGET (entry));
  sit_widget_set_hexpand (entry->entry, TRUE);
  sit_editable_init_delegate (SIT_EDITABLE (entry));
  g_signal_connect_swapped (entry->entry, "changed", G_CALLBACK (text_changed), entry);
  g_signal_connect_after (entry->entry, "changed", G_CALLBACK (sit_search_entry_changed), entry);
  g_signal_connect_swapped (entry->entry, "preedit-changed", G_CALLBACK (text_changed), entry);
  g_signal_connect (entry->entry, "notify", G_CALLBACK (notify_cb), entry);
  g_signal_connect (entry->entry, "activate", G_CALLBACK (activate_cb), entry);

  entry->clear_icon = g_object_new (SIT_TYPE_IMAGE,
                                    "accessible-role", SIT_ACCESSIBLE_ROLE_PRESENTATION,
                                    "icon-name", "edit-clear-symbolic",
                                    NULL);
  sit_widget_set_tooltip_text (entry->clear_icon, _("Clear Entry"));
  sit_widget_set_parent (entry->clear_icon, SIT_WIDGET (entry));
  sit_widget_set_child_visible (entry->clear_icon, FALSE);

  press = sit_gesture_click_new ();
  g_signal_connect (press, "pressed", G_CALLBACK (sit_search_entry_icon_press), entry);
  g_signal_connect (press, "released", G_CALLBACK (sit_search_entry_icon_release), entry);
  sit_widget_add_controller (entry->clear_icon, SIT_EVENT_CONTROLLER (press));

  catchall = sit_gesture_click_new ();
  g_signal_connect (catchall, "pressed",
                    G_CALLBACK (catchall_click_press), entry);
  sit_widget_add_controller (SIT_WIDGET (entry),
                             SIT_EVENT_CONTROLLER (catchall));

  sit_widget_add_css_class (SIT_WIDGET (entry), I_("search"));
}

/**
 * sit_search_entry_new:
 *
 * Creates a `SitSearchEntry`.
 *
 * Returns: a new `SitSearchEntry`
 */
SitWidget *
sit_search_entry_new (void)
{
  return SIT_WIDGET (g_object_new (SIT_TYPE_SEARCH_ENTRY, NULL));
}

gboolean
sit_search_entry_is_keynav (guint           keyval,
                            GdkModifierType state)
{
  if (keyval == GDK_KEY_Tab       || keyval == GDK_KEY_KP_Tab ||
      keyval == GDK_KEY_Up        || keyval == GDK_KEY_KP_Up ||
      keyval == GDK_KEY_Down      || keyval == GDK_KEY_KP_Down ||
      keyval == GDK_KEY_Left      || keyval == GDK_KEY_KP_Left ||
      keyval == GDK_KEY_Right     || keyval == GDK_KEY_KP_Right ||
      keyval == GDK_KEY_Home      || keyval == GDK_KEY_KP_Home ||
      keyval == GDK_KEY_End       || keyval == GDK_KEY_KP_End ||
      keyval == GDK_KEY_Page_Up   || keyval == GDK_KEY_KP_Page_Up ||
      keyval == GDK_KEY_Page_Down || keyval == GDK_KEY_KP_Page_Down ||
      ((state & (GDK_CONTROL_MASK | GDK_ALT_MASK)) != 0))
        return TRUE;

  /* Other navigation events should get automatically
   * ignored as they will not change the content of the entry
   */
  return FALSE;
}

static gboolean
capture_widget_key_handled (SitEventControllerKey *controller,
                            guint                  keyval,
                            guint                  keycode,
                            GdkModifierType        state,
                            SitWidget             *widget)
{
  SitSearchEntry *entry = SIT_SEARCH_ENTRY (widget);
  gboolean handled, was_empty;

  if (sit_search_entry_is_keynav (keyval, state) ||
      keyval == GDK_KEY_space ||
      keyval == GDK_KEY_Menu ||
      keyval == GDK_KEY_Return ||
      keyval == GDK_KEY_KP_Enter ||
      keyval == GDK_KEY_ISO_Enter)
    return FALSE;

  entry->content_changed = FALSE;
  entry->search_stopped = FALSE;
  was_empty = (sit_text_get_text_length (SIT_TEXT (entry->entry)) == 0);

  handled = sit_event_controller_key_forward (controller, entry->entry);

  if (handled)
    {
      if (was_empty && entry->content_changed && !entry->search_stopped)
        g_signal_emit (entry, signals[SEARCH_STARTED], 0);

      return GDK_EVENT_STOP;
    }

  return GDK_EVENT_PROPAGATE;
}

/**
 * sit_search_entry_set_key_capture_widget:
 * @entry: a `SitSearchEntry`
 * @widget: (nullable) (transfer none): a `SitWidget`
 *
 * Sets @widget as the widget that @entry will capture key
 * events from.
 *
 * Key events are consumed by the search entry to start or
 * continue a search.
 *
 * If the entry is part of a `SitSearchBar`, it is preferable
 * to call [method@Sit.SearchBar.set_key_capture_widget] instead,
 * which will reveal the entry in addition to triggering the
 * search entry.
 *
 * Note that despite the name of this function, the events
 * are only 'captured' in the bubble phase, which means that
 * editable child widgets of @widget will receive text input
 * before it gets captured. If that is not desired, you can
 * capture and forward the events yourself with
 * [method@Sit.EventControllerKey.forward].
 */
void
sit_search_entry_set_key_capture_widget (SitSearchEntry *entry,
                                         SitWidget      *widget)
{
  g_return_if_fail (SIT_IS_SEARCH_ENTRY (entry));
  g_return_if_fail (!widget || SIT_IS_WIDGET (widget));

  if (entry->capture_widget == widget)
    return;

  if (entry->capture_widget)
    {
      sit_widget_remove_controller (entry->capture_widget,
                                    entry->capture_widget_controller);
      g_object_remove_weak_pointer (G_OBJECT (entry->capture_widget),
                                    (gpointer *) &entry->capture_widget);
    }

  entry->capture_widget = widget;

  if (widget)
    {
      g_object_add_weak_pointer (G_OBJECT (entry->capture_widget),
                                 (gpointer *) &entry->capture_widget);

      entry->capture_widget_controller = sit_event_controller_key_new ();
      sit_event_controller_set_propagation_phase (entry->capture_widget_controller,
                                                  SIT_PHASE_BUBBLE);
      g_signal_connect (entry->capture_widget_controller, "key-pressed",
                        G_CALLBACK (capture_widget_key_handled), entry);
      g_signal_connect (entry->capture_widget_controller, "key-released",
                        G_CALLBACK (capture_widget_key_handled), entry);
      sit_widget_add_controller (widget, entry->capture_widget_controller);
    }

  g_object_notify_by_pspec (G_OBJECT (entry), props[PROP_KEY_CAPTURE_WIDGET]);
}

/**
 * sit_search_entry_get_key_capture_widget:
 * @entry: a `SitSearchEntry`
 *
 * Gets the widget that @entry is capturing key events from.
 *
 * Returns: (nullable) (transfer none): The key capture widget.
 */
SitWidget *
sit_search_entry_get_key_capture_widget (SitSearchEntry *entry)
{
  g_return_val_if_fail (SIT_IS_SEARCH_ENTRY (entry), NULL);

  return entry->capture_widget;
}

/**
 * sit_search_entry_set_search_delay:
 * @entry: a `SitSearchEntry`
 * @delay: a delay in milliseconds
 *
 * Set the delay to be used between the last keypress and the
 * [signal@Sit.SearchEntry::search-changed] signal being emitted.
 *
 * Since: 4.8
 */
void
sit_search_entry_set_search_delay (SitSearchEntry *entry,
                                   guint delay)
{
  g_return_if_fail (SIT_IS_SEARCH_ENTRY (entry));

  if (entry->search_delay == delay)
    return;

  entry->search_delay = delay;

  /* Apply the updated timeout */
  reset_timeout (entry);

  g_object_notify_by_pspec (G_OBJECT (entry), props[PROP_SEARCH_DELAY]);
}

/**
 * sit_search_entry_get_search_delay:
 * @entry: a `SitSearchEntry`
 *
 * Get the delay to be used between the last keypress and the
 * [signal@Sit.SearchEntry::search-changed] signal being emitted.
 *
 * Returns: a delay in milliseconds.
 *
 * Since: 4.8
 */
guint
sit_search_entry_get_search_delay (SitSearchEntry *entry)
{
  g_return_val_if_fail (SIT_IS_SEARCH_ENTRY (entry), 0);

  return entry->search_delay;
}

SitEventController *
sit_search_entry_get_key_controller (SitSearchEntry *entry)
{
  return sit_text_get_key_controller (SIT_TEXT (entry->entry));
}

/**
 * sit_search_entry_get_placeholder_text:
 * @entry: a `SitSearchEntry`
 *
 * Gets the placeholder text associated with @entry.
 *
 * Returns: (nullable): The placeholder text.
 *
 * Since: 4.10
 */
const char *
sit_search_entry_get_placeholder_text (SitSearchEntry *entry)
{
  g_return_val_if_fail (SIT_IS_SEARCH_ENTRY (entry), NULL);

  return sit_text_get_placeholder_text (SIT_TEXT (entry->entry));
}

/**
 * sit_search_entry_set_placeholder_text:
 * @entry: a `SitSearchEntry`
 * @text: (nullable): the text to set as a placeholder
 *
 * Sets the placeholder text associated with @entry.
 *
 * Since: 4.10
 */
void
sit_search_entry_set_placeholder_text (SitSearchEntry *entry,
                                       const char     *text)
{
  g_return_if_fail (SIT_IS_SEARCH_ENTRY (entry));

  sit_text_set_placeholder_text (SIT_TEXT (entry->entry), text);
}

/**
 * sit_search_entry_get_input_purpose:
 * @entry: a `SitSearchEntry`
 *
 * Gets the input purpose of @entry.
 *
 * Returns: The input hints
 *
 * Since: 4.14
 */
SitInputPurpose
sit_search_entry_get_input_purpose (SitSearchEntry *entry)
{
  g_return_val_if_fail (SIT_IS_SEARCH_ENTRY (entry), SIT_INPUT_PURPOSE_FREE_FORM);

  return sit_text_get_input_purpose (SIT_TEXT (entry->entry));
}

/**
 * sit_search_entry_set_input_purpose:
 * @entry: a `SitSearchEntry`
 * @purpose: the new input purpose
 *
 * Sets the input purpose of @entry.
 *
 * Since: 4.14
 */
void
sit_search_entry_set_input_purpose (SitSearchEntry  *entry,
                                    SitInputPurpose  purpose)
{
  g_return_if_fail (SIT_IS_SEARCH_ENTRY (entry));

  if (purpose != sit_search_entry_get_input_purpose (entry))
    {
      sit_text_set_input_purpose (SIT_TEXT (entry->entry), purpose);

      g_object_notify_by_pspec (G_OBJECT (entry), props[PROP_INPUT_PURPOSE]);
    }
}

/**
 * sit_search_entry_get_input_hints:
 * @entry: a `SitSearchEntry`
 *
 * Gets the input purpose for @entry.
 *
 * Returns: The input hints
 *
 * Since: 4.14
 */
SitInputHints
sit_search_entry_get_input_hints (SitSearchEntry *entry)
{
  g_return_val_if_fail (SIT_IS_SEARCH_ENTRY (entry), SIT_INPUT_HINT_NONE);

  return sit_text_get_input_hints (SIT_TEXT (entry->entry));
}

/**
 * sit_search_entry_set_input_hints:
 * @entry: a `SitSearchEntry`
 * @hints: the new input hints
 *
 * Sets the input hints for @entry.
 *
 * Since: 4.14
 */
void
sit_search_entry_set_input_hints (SitSearchEntry *entry,
                                  SitInputHints   hints)
{
  g_return_if_fail (SIT_IS_SEARCH_ENTRY (entry));

  if (hints != sit_search_entry_get_input_hints (entry))
    {
      sit_text_set_input_hints (SIT_TEXT (entry->entry), hints);

      g_object_notify_by_pspec (G_OBJECT (entry), props[PROP_INPUT_HINTS]);
    }
}

SitText *
sit_search_entry_get_text_widget (SitSearchEntry *entry)
{
  return SIT_TEXT (entry->entry);
}
