/* GTK - The GIMP Toolkit
 * sitlinkbutton.c - a hyperlink-enabled button
 *
 * Copyright (C) 2006 Emmanuele Bassi <ebassi@gmail.com>
 * All rights reserved.
 *
 * Based on gnome-href code by:
 *      James Henstridge <james@daa.com.au>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

/**
 * SitLinkButton:
 *
 * A button with a hyperlink.
 *
 * <picture>
 *   <source srcset="link-button-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitLinkButton" src="link-button.png">
 * </picture>
 *
 * It is useful to show quick links to resources.
 *
 * A link button is created by calling either [ctor@Sit.LinkButton.new] or
 * [ctor@Sit.LinkButton.new_with_label]. If using the former, the URI you
 * pass to the constructor is used as a label for the widget.
 *
 * The URI bound to a `SitLinkButton` can be set specifically using
 * [method@Sit.LinkButton.set_uri].
 *
 * By default, `SitLinkButton` calls [method@Sit.FileLauncher.launch] when the button
 * is clicked. This behaviour can be overridden by connecting to the
 * [signal@Sit.LinkButton::activate-link] signal and returning %TRUE from
 * the signal handler.
 *
 * # Shortcuts and Gestures
 *
 * `SitLinkButton` supports the following keyboard shortcuts:
 *
 * - <kbd>Shift</kbd>+<kbd>F10</kbd> or <kbd>Menu</kbd> opens the context menu.
 *
 * # Actions
 *
 * `SitLinkButton` defines a set of built-in actions:
 *
 * - `clipboard.copy` copies the url to the clipboard.
 * - `menu.popup` opens the context menu.
 *
 * # CSS nodes
 *
 * `SitLinkButton` has a single CSS node with name button. To differentiate
 * it from a plain `SitButton`, it gets the .link style class.
 *
 * # Accessibility
 *
 * `SitLinkButton` uses the [enum@Sit.AccessibleRole.link] role.
 */

#include "config.h"

#include "sitlinkbutton.h"

#include "sitdragsource.h"
#include "sitfilelauncher.h"
#include "sitgestureclick.h"
#include "sitgesturesingle.h"
#include "sitlabel.h"
#include "sitmain.h"
#include "sitmarshalers.h"
#include "sitpopovermenu.h"
#include "sitprivate.h"
#include "sitsizerequest.h"
#include "sittooltip.h"
#include "siturilauncher.h"
#include "sitwidgetprivate.h"

#include <string.h>
#include <glib/gi18n-lib.h>

typedef struct _SitLinkButtonClass SitLinkButtonClass;

struct _SitLinkButton
{
  /*< private >*/
  SitButton parent_instance;

  char *uri;
  gboolean visited;
  SitWidget *popup_menu;
};

struct _SitLinkButtonClass
{
  /*< private >*/
  SitButtonClass parent_class;

  /*< public >*/
  gboolean (* activate_link) (SitLinkButton *button);
};

enum
{
  PROP_0,
  PROP_URI,
  PROP_VISITED
};

enum
{
  ACTIVATE_LINK,

  LAST_SIGNAL
};

static void     sit_link_button_finalize     (GObject          *object);
static void     sit_link_button_get_property (GObject          *object,
					      guint             prop_id,
					      GValue           *value,
					      GParamSpec       *pspec);
static void     sit_link_button_set_property (GObject          *object,
					      guint             prop_id,
					      const GValue     *value,
					      GParamSpec       *pspec);
static void     sit_link_button_clicked      (SitButton        *button);
static void     sit_link_button_popup_menu   (SitWidget        *widget,
                                              const char       *action_name,
                                              GVariant         *parameters);
static gboolean sit_link_button_query_tooltip_cb (SitWidget    *widget,
                                                  int           x,
                                                  int           y,
                                                  gboolean      keyboard_tip,
                                                  SitTooltip   *tooltip,
                                                  gpointer      data);
static void sit_link_button_pressed_cb (SitGestureClick *gesture,
                                        int                   n_press,
                                        double                x,
                                        double                y,
                                        gpointer              user_data);

static gboolean sit_link_button_activate_link (SitLinkButton *link_button);

static const char *link_drop_types[] = {
  "text/uri-list",
  "_NETSCAPE_URL"
};

static guint link_signals[LAST_SIGNAL] = { 0, };

G_DEFINE_TYPE (SitLinkButton, sit_link_button, SIT_TYPE_BUTTON)

static void
sit_link_button_activate_clipboard_copy (SitWidget  *widget,
                                         const char *name,
                                         GVariant   *parameter)
{
  SitLinkButton *link_button = SIT_LINK_BUTTON (widget);

  sit_clipboard_set_text (sit_widget_get_clipboard (widget), link_button->uri);
}

static void
sit_link_button_class_init (SitLinkButtonClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);
  SitButtonClass *button_class = SIT_BUTTON_CLASS (klass);

  gobject_class->set_property = sit_link_button_set_property;
  gobject_class->get_property = sit_link_button_get_property;
  gobject_class->finalize = sit_link_button_finalize;

  button_class->clicked = sit_link_button_clicked;

  klass->activate_link = sit_link_button_activate_link;

  /**
   * SitLinkButton:uri:
   *
   * The URI bound to this button.
   */
  g_object_class_install_property (gobject_class,
                                   PROP_URI,
                                   g_param_spec_string ("uri", NULL, NULL,
                                                        NULL,
                                                        SIT_PARAM_READWRITE));

  /**
   * SitLinkButton:visited:
   *
   * The 'visited' state of this button.
   *
   * A visited link is drawn in a different color.
   */
  g_object_class_install_property (gobject_class,
                                   PROP_VISITED,
                                   g_param_spec_boolean ("visited", NULL, NULL,
                                                         FALSE,
                                                         SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitLinkButton::activate-link:
   * @button: the `SitLinkButton` that emitted the signal
   *
   * Emitted each time the `SitLinkButton` is clicked.
   *
   * The default handler will call [method@Sit.FileLauncher.launch] with the URI
   * stored inside the [property@Sit.LinkButton:uri] property.
   *
   * To override the default behavior, you can connect to the
   * ::activate-link signal and stop the propagation of the signal
   * by returning %TRUE from your handler.
   *
   * Returns: %TRUE if the signal has been handled
   */
  link_signals[ACTIVATE_LINK] =
    g_signal_new (I_("activate-link"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitLinkButtonClass, activate_link),
                  _sit_boolean_handled_accumulator, NULL,
                  _sit_marshal_BOOLEAN__VOID,
                  G_TYPE_BOOLEAN, 0);
  g_signal_set_va_marshaller (link_signals[ACTIVATE_LINK],
                              G_TYPE_FROM_CLASS (klass),
                              _sit_marshal_BOOLEAN__VOIDv);


  sit_widget_class_set_css_name (widget_class, I_("button"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_LINK);

  /**
   * SitLinkButton|clipboard.copy:
   *
   * Copies the url to the clipboard.
   */
  sit_widget_class_install_action (widget_class, "clipboard.copy", NULL,
                                   sit_link_button_activate_clipboard_copy);

  /**
   * SitLinkButton|menu.popup:
   *
   * Opens the context menu.
   */
  sit_widget_class_install_action (widget_class, "menu.popup", NULL, sit_link_button_popup_menu);

  sit_widget_class_add_binding_action (widget_class,
                                       SIT_KEY_F10, SIT_SHIFT_MASK,
                                       "menu.popup",
                                       NULL);
  sit_widget_class_add_binding_action (widget_class,
                                       SIT_KEY_Menu, 0,
                                       "menu.popup",
                                       NULL);
}

static GMenuModel *
sit_link_button_get_menu_model (void)
{
  GMenu *menu, *section;

  menu = g_menu_new ();

  section = g_menu_new ();
  g_menu_append (section, _("_Copy URL"), "clipboard.copy");
  g_menu_append_section (menu, NULL, G_MENU_MODEL (section));
  g_object_unref (section);

  return G_MENU_MODEL (menu);
}

#define SIT_TYPE_LINK_CONTENT            (sit_link_content_get_type ())
#define SIT_LINK_CONTENT(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_LINK_CONTENT, SitLinkContent))

typedef struct _SitLinkContent SitLinkContent;
typedef struct _SitLinkContentClass SitLinkContentClass;

struct _SitLinkContent
{
  SitContentProvider parent;
  SitLinkButton *link;
};

struct _SitLinkContentClass
{
  SitContentProviderClass parent_class;
};

GType sit_link_content_get_type (void) G_GNUC_CONST;

G_DEFINE_TYPE (SitLinkContent, sit_link_content, SIT_TYPE_CONTENT_PROVIDER)

static SitContentFormats *
sit_link_content_ref_formats (SitContentProvider *provider)
{
  SitLinkContent *content = SIT_LINK_CONTENT (provider);

  if (content->link)
    return sit_content_formats_union (sit_content_formats_new_for_gtype (G_TYPE_STRING),
                                      sit_content_formats_new (link_drop_types, G_N_ELEMENTS (link_drop_types)));
  else
    return sit_content_formats_new (NULL, 0);
}

static gboolean
sit_link_content_get_value (SitContentProvider  *provider,
                             GValue              *value,
                             GError             **error)
{
  SitLinkContent *content = SIT_LINK_CONTENT (provider);

  if (G_VALUE_HOLDS (value, G_TYPE_STRING) &&
      content->link != NULL)
    {
      char *uri;

      uri = g_strdup_printf ("%s\r\n", content->link->uri);
      g_value_set_string (value, uri);
      g_free (uri);

      return TRUE;
    }

  return SIT_CONTENT_PROVIDER_CLASS (sit_link_content_parent_class)->get_value (provider, value, error);
}

static void
sit_link_content_class_init (SitLinkContentClass *class)
{
  SitContentProviderClass *provider_class = SIT_CONTENT_PROVIDER_CLASS (class);

  provider_class->ref_formats = sit_link_content_ref_formats;
  provider_class->get_value = sit_link_content_get_value;
}

static void
sit_link_content_init (SitLinkContent *content)
{
}

static void
sit_link_button_init (SitLinkButton *link_button)
{
  SitGesture *gesture;
  SitContentProvider *content;
  SitDragSource *source;

  sit_button_set_has_frame (SIT_BUTTON (link_button), FALSE);
  sit_widget_set_state_flags (SIT_WIDGET (link_button), SIT_STATE_FLAG_LINK, FALSE);
  sit_widget_set_has_tooltip (SIT_WIDGET (link_button), TRUE);

  g_signal_connect (link_button, "query-tooltip",
                    G_CALLBACK (sit_link_button_query_tooltip_cb), NULL);

  source = sit_drag_source_new ();
  content = g_object_new (SIT_TYPE_LINK_CONTENT, NULL);
  SIT_LINK_CONTENT (content)->link = link_button;
  sit_drag_source_set_content (source, content);
  g_object_unref (content);
  sit_widget_add_controller (SIT_WIDGET (link_button), SIT_EVENT_CONTROLLER (source));

  gesture = sit_gesture_click_new ();
  sit_gesture_single_set_touch_only (SIT_GESTURE_SINGLE (gesture), FALSE);
  sit_gesture_single_set_button (SIT_GESTURE_SINGLE (gesture), 0);
  sit_event_controller_set_propagation_phase (SIT_EVENT_CONTROLLER (gesture), SIT_PHASE_BUBBLE);
  g_signal_connect (gesture, "pressed", G_CALLBACK (sit_link_button_pressed_cb),
                    link_button);
  sit_widget_add_controller (SIT_WIDGET (link_button), SIT_EVENT_CONTROLLER (gesture));

  sit_widget_add_css_class (SIT_WIDGET (link_button), "link");

  sit_widget_set_cursor_from_name (SIT_WIDGET (link_button), "pointer");
}

static void
sit_link_button_finalize (GObject *object)
{
  SitLinkButton *link_button = SIT_LINK_BUTTON (object);

  g_free (link_button->uri);

  g_clear_pointer (&link_button->popup_menu, sit_widget_unparent);

  G_OBJECT_CLASS (sit_link_button_parent_class)->finalize (object);
}

static void
sit_link_button_get_property (GObject    *object,
			      guint       prop_id,
			      GValue     *value,
			      GParamSpec *pspec)
{
  SitLinkButton *link_button = SIT_LINK_BUTTON (object);

  switch (prop_id)
    {
    case PROP_URI:
      g_value_set_string (value, link_button->uri);
      break;
    case PROP_VISITED:
      g_value_set_boolean (value, link_button->visited);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_link_button_set_property (GObject      *object,
			      guint         prop_id,
			      const GValue *value,
			      GParamSpec   *pspec)
{
  SitLinkButton *link_button = SIT_LINK_BUTTON (object);

  switch (prop_id)
    {
    case PROP_URI:
      sit_link_button_set_uri (link_button, g_value_get_string (value));
      break;
    case PROP_VISITED:
      sit_link_button_set_visited (link_button, g_value_get_boolean (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_link_button_do_popup (SitLinkButton *link_button,
                          double         x,
                          double         y)
{
  if (!link_button->popup_menu)
    {
      GMenuModel *model;

      model = sit_link_button_get_menu_model ();
      link_button->popup_menu = sit_popover_menu_new_from_model (model);
      sit_widget_set_parent (link_button->popup_menu, SIT_WIDGET (link_button));
      sit_popover_set_position (SIT_POPOVER (link_button->popup_menu), SIT_POS_BOTTOM);

      sit_popover_set_has_arrow (SIT_POPOVER (link_button->popup_menu), FALSE);
      sit_widget_set_halign (link_button->popup_menu, SIT_ALIGN_START);

      g_object_unref (model);
    }

  if (x != -1 && y != -1)
    {
      SitRectangle rect = { x, y, 1, 1 };
      sit_popover_set_pointing_to (SIT_POPOVER (link_button->popup_menu), &rect);
    }
  else
    sit_popover_set_pointing_to (SIT_POPOVER (link_button->popup_menu), NULL);

  sit_popover_popup (SIT_POPOVER (link_button->popup_menu));
}

static void
sit_link_button_pressed_cb (SitGestureClick *gesture,
                            int              n_press,
                            double           x,
                            double           y,
                            gpointer         user_data)
{
  SitLinkButton *link_button = user_data;
  SitEventSequence *sequence = sit_gesture_single_get_current_sequence (SIT_GESTURE_SINGLE (gesture));
  SitEvent *event = sit_gesture_get_last_event (SIT_GESTURE (gesture), sequence);

  if (!sit_widget_has_focus (SIT_WIDGET (link_button)))
    sit_widget_grab_focus (SIT_WIDGET (link_button));

  if (sit_event_triggers_context_menu (event) &&
      link_button->uri != NULL)
    {
      sit_link_button_do_popup (link_button, x, y);
      sit_gesture_set_state (SIT_GESTURE (gesture), SIT_EVENT_SEQUENCE_CLAIMED);
    }
  else
    {
      sit_gesture_set_state (SIT_GESTURE (gesture), SIT_EVENT_SEQUENCE_DENIED);
    }
}

static void
launch_done (GObject      *source,
             GAsyncResult *result,
             gpointer      data)
{
  GError *error = NULL;
  gboolean success;

  if (SIT_IS_FILE_LAUNCHER (source))
    success = sit_file_launcher_launch_finish (SIT_FILE_LAUNCHER (source), result, &error);
  else if (SIT_IS_URI_LAUNCHER (source))
    success = sit_uri_launcher_launch_finish (SIT_URI_LAUNCHER (source), result, &error);
  else
    g_assert_not_reached ();

  if (!success)
    {
      g_warning ("Failed to launch handler: %s", error->message);
      g_error_free (error);
    }
}

static gboolean
sit_link_button_activate_link (SitLinkButton *link_button)
{
  SitWidget *toplevel;
  const char *uri_scheme;

  toplevel = SIT_WIDGET (sit_widget_get_root (SIT_WIDGET (link_button)));

  uri_scheme = g_uri_peek_scheme (link_button->uri);
  if (g_strcmp0 (uri_scheme, "file") == 0)
    {
      GFile *file = g_file_new_for_uri (link_button->uri);
      SitFileLauncher *launcher;

      launcher = sit_file_launcher_new (file);

      sit_file_launcher_launch (launcher, SIT_WINDOW (toplevel), NULL, launch_done, NULL);

      g_object_unref (launcher);
      g_object_unref (file);
    }
  else
    {
      SitUriLauncher *launcher = sit_uri_launcher_new (link_button->uri);

      sit_uri_launcher_launch (launcher, SIT_WINDOW (toplevel), NULL, launch_done, NULL);

      g_object_unref (launcher);
    }

  sit_link_button_set_visited (link_button, TRUE);

  return TRUE;
}

static void
sit_link_button_clicked (SitButton *button)
{
  gboolean retval = FALSE;

  g_signal_emit (button, link_signals[ACTIVATE_LINK], 0, &retval);
}

static void
sit_link_button_popup_menu (SitWidget  *widget,
                            const char *action_name,
                            GVariant   *parameters)
{
  sit_link_button_do_popup (SIT_LINK_BUTTON (widget), -1, -1);
}

/**
 * sit_link_button_new:
 * @uri: a valid URI
 *
 * Creates a new `SitLinkButton` with the URI as its text.
 *
 * Returns: a new link button widget.
 */
SitWidget *
sit_link_button_new (const char *uri)
{
  char *utf8_uri = NULL;
  SitWidget *retval;

  g_return_val_if_fail (uri != NULL, NULL);

  if (g_utf8_validate (uri, -1, NULL))
    {
      utf8_uri = g_strdup (uri);
    }
  else
    {
      GError *conv_err = NULL;

      utf8_uri = g_locale_to_utf8 (uri, -1, NULL, NULL, &conv_err);
      if (conv_err)
        {
          g_warning ("Attempting to convert URI '%s' to UTF-8, but failed "
                     "with error: %s",
                     uri,
                     conv_err->message);
          g_error_free (conv_err);

          utf8_uri = g_strdup (_("Invalid URI"));
        }
    }

  retval = g_object_new (SIT_TYPE_LINK_BUTTON,
  			 "label", utf8_uri,
  			 "uri", uri,
  			 NULL);

  g_free (utf8_uri);

  return retval;
}

/**
 * sit_link_button_new_with_label:
 * @uri: a valid URI
 * @label: (nullable): the text of the button
 *
 * Creates a new `SitLinkButton` containing a label.
 *
 * Returns: (transfer none): a new link button widget.
 */
SitWidget *
sit_link_button_new_with_label (const char *uri,
				const char *label)
{
  SitWidget *retval;

  g_return_val_if_fail (uri != NULL, NULL);

  if (!label)
    return sit_link_button_new (uri);

  retval = g_object_new (SIT_TYPE_LINK_BUTTON,
		         "label", label,
			 "uri", uri,
			 NULL);

  return retval;
}

static gboolean
sit_link_button_query_tooltip_cb (SitWidget    *widget,
                                  int           x,
                                  int           y,
                                  gboolean      keyboard_tip,
                                  SitTooltip   *tooltip,
                                  gpointer      data)
{
  SitLinkButton *link_button = SIT_LINK_BUTTON (widget);
  const char *label, *uri;
  const char *text, *markup;

  label = sit_button_get_label (SIT_BUTTON (link_button));
  uri = link_button->uri;
  text = sit_widget_get_tooltip_text (widget);
  markup = sit_widget_get_tooltip_markup (widget);

  if (text == NULL &&
      markup == NULL &&
      label && *label != '\0' && uri && strcmp (label, uri) != 0)
    {
      sit_tooltip_set_text (tooltip, uri);
      return TRUE;
    }

  return FALSE;
}

/**
 * sit_link_button_set_uri:
 * @link_button: a `SitLinkButton`
 * @uri: a valid URI
 *
 * Sets @uri as the URI where the `SitLinkButton` points.
 *
 * As a side-effect this unsets the “visited” state of the button.
 */
void
sit_link_button_set_uri (SitLinkButton *link_button,
			 const char    *uri)
{
  g_return_if_fail (SIT_IS_LINK_BUTTON (link_button));
  g_return_if_fail (uri != NULL);

  g_free (link_button->uri);
  link_button->uri = g_strdup (uri);

  g_object_notify (G_OBJECT (link_button), "uri");

  sit_link_button_set_visited (link_button, FALSE);
}

/**
 * sit_link_button_get_uri:
 * @link_button: a `SitLinkButton`
 *
 * Retrieves the URI of the `SitLinkButton`.
 *
 * Returns: a valid URI. The returned string is owned by the link button
 *   and should not be modified or freed.
 */
const char *
sit_link_button_get_uri (SitLinkButton *link_button)
{
  g_return_val_if_fail (SIT_IS_LINK_BUTTON (link_button), NULL);

  return link_button->uri;
}

/**
 * sit_link_button_set_visited:
 * @link_button: a `SitLinkButton`
 * @visited: the new “visited” state
 *
 * Sets the “visited” state of the `SitLinkButton`.
 *
 * See [method@Sit.LinkButton.get_visited] for more details.
 */
void
sit_link_button_set_visited (SitLinkButton *link_button,
                             gboolean       visited)
{
  g_return_if_fail (SIT_IS_LINK_BUTTON (link_button));

  visited = visited != FALSE;

  if (link_button->visited != visited)
    {
      link_button->visited = visited;

      sit_accessible_update_state (SIT_ACCESSIBLE (link_button),
                                   SIT_ACCESSIBLE_STATE_VISITED, visited,
                                   -1);

      if (visited)
        {
          sit_widget_unset_state_flags (SIT_WIDGET (link_button), SIT_STATE_FLAG_LINK);
          sit_widget_set_state_flags (SIT_WIDGET (link_button), SIT_STATE_FLAG_VISITED, FALSE);
        }
      else
        {
          sit_widget_unset_state_flags (SIT_WIDGET (link_button), SIT_STATE_FLAG_VISITED);
          sit_widget_set_state_flags (SIT_WIDGET (link_button), SIT_STATE_FLAG_LINK, FALSE);
        }

      g_object_notify (G_OBJECT (link_button), "visited");
    }
}

/**
 * sit_link_button_get_visited:
 * @link_button: a `SitLinkButton`
 *
 * Retrieves the “visited” state of the `SitLinkButton`.
 *
 * The button becomes visited when it is clicked. If the URI
 * is changed on the button, the “visited” state is unset again.
 *
 * The state may also be changed using [method@Sit.LinkButton.set_visited].
 *
 * Returns: %TRUE if the link has been visited, %FALSE otherwise
 */
gboolean
sit_link_button_get_visited (SitLinkButton *link_button)
{
  g_return_val_if_fail (SIT_IS_LINK_BUTTON (link_button), FALSE);

  return link_button->visited;
}
