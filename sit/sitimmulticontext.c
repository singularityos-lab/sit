/* GTK - The GIMP Toolkit
 * Copyright (C) 2000 Red Hat, Inc.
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

#include "config.h"

#include <string.h>
#include <locale.h>

#include "sitimmulticontext.h"
#include "sitimmoduleprivate.h"
#include "sitlabel.h"
#include "sitmain.h"
#include "sitprivate.h"
#include "sitsettings.h"


/**
 * SitIMMulticontext:
 *
 * Supports switching between multiple input methods.
 *
 * Text widgets such as `SitText` or `SitTextView` use a `SitIMMultiContext`
 * to implement their `im-module` property for switching between different
 * input methods.
 */


struct _SitIMMulticontextPrivate
{
  SitIMContext          *delegate;

  SitWidget             *client_widget;
  GdkRectangle           cursor_location;

  char                  *context_id;
  char                  *context_id_aux;

  guint                  use_preedit          : 1;
  guint                  have_cursor_location : 1;
  guint                  focus_in             : 1;
};

static void     sit_im_multicontext_notify             (GObject                 *object,
                                                        GParamSpec              *pspec);
static void     sit_im_multicontext_finalize           (GObject                 *object);

static void     sit_im_multicontext_set_delegate       (SitIMMulticontext       *multicontext,
							SitIMContext            *delegate,
							gboolean                 finalizing);

static void     sit_im_multicontext_set_client_widget  (SitIMContext            *context,
							SitWidget               *widget);
static void     sit_im_multicontext_get_preedit_string (SitIMContext            *context,
							char                   **str,
							PangoAttrList          **attrs,
							int                    *cursor_pos);
static gboolean sit_im_multicontext_filter_keypress    (SitIMContext            *context,
							GdkEvent                *event);
static void     sit_im_multicontext_focus_in           (SitIMContext            *context);
static void     sit_im_multicontext_focus_out          (SitIMContext            *context);
static void     sit_im_multicontext_reset              (SitIMContext            *context);
static void     sit_im_multicontext_set_cursor_location (SitIMContext            *context,
							GdkRectangle		*area);
static void     sit_im_multicontext_set_use_preedit    (SitIMContext            *context,
							gboolean                 use_preedit);
static gboolean sit_im_multicontext_get_surrounding_with_selection
                                                       (SitIMContext            *context,
                                                        char                   **text,
                                                        int                     *cursor_index,
                                                        int                     *anchor_index);
static void     sit_im_multicontext_set_surrounding_with_selection
                                                       (SitIMContext            *context,
                                                        const char              *text,
                                                        int                      len,
                                                        int                      cursor_index,
                                                        int                      anchor_index);

static void     sit_im_multicontext_preedit_start_cb        (SitIMContext      *delegate,
							     SitIMMulticontext *multicontext);
static void     sit_im_multicontext_preedit_end_cb          (SitIMContext      *delegate,
							     SitIMMulticontext *multicontext);
static void     sit_im_multicontext_preedit_changed_cb      (SitIMContext      *delegate,
							     SitIMMulticontext *multicontext);
static void     sit_im_multicontext_commit_cb               (SitIMContext      *delegate,
							     const char        *str,
							     SitIMMulticontext *multicontext);
static gboolean sit_im_multicontext_retrieve_surrounding_cb (SitIMContext      *delegate,
							     SitIMMulticontext *multicontext);
static gboolean sit_im_multicontext_delete_surrounding_cb   (SitIMContext      *delegate,
							     int                offset,
							     int                n_chars,
							     SitIMMulticontext *multicontext);
static gboolean sit_im_multicontext_activate_osk_with_event (SitIMContext *context,
                                                             GdkEvent     *event);

static void propagate_purpose (SitIMMulticontext *context);

G_DEFINE_TYPE_WITH_PRIVATE (SitIMMulticontext, sit_im_multicontext, SIT_TYPE_IM_CONTEXT)

static void
sit_im_multicontext_class_init (SitIMMulticontextClass *class)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (class);
  SitIMContextClass *im_context_class = SIT_IM_CONTEXT_CLASS (class);

  gobject_class->notify = sit_im_multicontext_notify;

  im_context_class->set_client_widget = sit_im_multicontext_set_client_widget;
  im_context_class->get_preedit_string = sit_im_multicontext_get_preedit_string;
  im_context_class->filter_keypress = sit_im_multicontext_filter_keypress;
  im_context_class->focus_in = sit_im_multicontext_focus_in;
  im_context_class->focus_out = sit_im_multicontext_focus_out;
  im_context_class->reset = sit_im_multicontext_reset;
  im_context_class->set_cursor_location = sit_im_multicontext_set_cursor_location;
  im_context_class->set_use_preedit = sit_im_multicontext_set_use_preedit;
  im_context_class->set_surrounding_with_selection = sit_im_multicontext_set_surrounding_with_selection;
  im_context_class->get_surrounding_with_selection = sit_im_multicontext_get_surrounding_with_selection;
  im_context_class->activate_osk_with_event = sit_im_multicontext_activate_osk_with_event;

  gobject_class->finalize = sit_im_multicontext_finalize;
}

static void
sit_im_multicontext_init (SitIMMulticontext *multicontext)
{
  SitIMMulticontextPrivate *priv;
  
  multicontext->priv = sit_im_multicontext_get_instance_private (multicontext);
  priv = multicontext->priv;

  priv->delegate = NULL;
  priv->use_preedit = TRUE;
  priv->have_cursor_location = FALSE;
  priv->focus_in = FALSE;
}

/**
 * sit_im_multicontext_new:
 *
 * Creates a new `SitIMMulticontext`.
 *
 * Returns: a new `SitIMMulticontext`.
 */
SitIMContext *
sit_im_multicontext_new (void)
{
  return g_object_new (SIT_TYPE_IM_MULTICONTEXT, NULL);
}

static void
sit_im_multicontext_finalize (GObject *object)
{
  SitIMMulticontext *multicontext = SIT_IM_MULTICONTEXT (object);
  SitIMMulticontextPrivate *priv = multicontext->priv;

  sit_im_multicontext_set_delegate (multicontext, NULL, TRUE);
  g_free (priv->context_id);
  g_free (priv->context_id_aux);

  G_OBJECT_CLASS (sit_im_multicontext_parent_class)->finalize (object);
}

static void
sit_im_multicontext_set_delegate (SitIMMulticontext *multicontext,
			          SitIMContext      *delegate,
			          gboolean           finalizing)
{
  SitIMMulticontextPrivate *priv = multicontext->priv;
  gboolean need_preedit_changed = FALSE;
  
  if (priv->delegate)
    {
      if (!finalizing)
	sit_im_context_reset (priv->delegate);
      
      g_signal_handlers_disconnect_by_func (priv->delegate,
					    sit_im_multicontext_preedit_start_cb,
					    multicontext);
      g_signal_handlers_disconnect_by_func (priv->delegate,
					    sit_im_multicontext_preedit_end_cb,
					    multicontext);
      g_signal_handlers_disconnect_by_func (priv->delegate,
					    sit_im_multicontext_preedit_changed_cb,
					    multicontext);
      g_signal_handlers_disconnect_by_func (priv->delegate,
					    sit_im_multicontext_commit_cb,
					    multicontext);
      g_signal_handlers_disconnect_by_func (priv->delegate,
					    sit_im_multicontext_retrieve_surrounding_cb,
					    multicontext);
      g_signal_handlers_disconnect_by_func (priv->delegate,
					    sit_im_multicontext_delete_surrounding_cb,
					    multicontext);

      if (priv->client_widget)
        sit_im_context_set_client_widget (priv->delegate, NULL);

      g_object_unref (priv->delegate);
      priv->delegate = NULL;

      if (!finalizing)
	need_preedit_changed = TRUE;
    }

  priv->delegate = delegate;

  if (priv->delegate)
    {
      g_object_ref (priv->delegate);

      propagate_purpose (multicontext);

      g_signal_connect (priv->delegate, "preedit-start",
			G_CALLBACK (sit_im_multicontext_preedit_start_cb),
			multicontext);
      g_signal_connect (priv->delegate, "preedit-end",
			G_CALLBACK (sit_im_multicontext_preedit_end_cb),
			multicontext);
      g_signal_connect (priv->delegate, "preedit-changed",
			G_CALLBACK (sit_im_multicontext_preedit_changed_cb),
			multicontext);
      g_signal_connect (priv->delegate, "commit",
			G_CALLBACK (sit_im_multicontext_commit_cb),
			multicontext);
      g_signal_connect (priv->delegate, "retrieve-surrounding",
			G_CALLBACK (sit_im_multicontext_retrieve_surrounding_cb),
			multicontext);
      g_signal_connect (priv->delegate, "delete-surrounding",
			G_CALLBACK (sit_im_multicontext_delete_surrounding_cb),
			multicontext);

      if (!priv->use_preedit)	/* Default is TRUE */
	sit_im_context_set_use_preedit (delegate, FALSE);
      if (priv->client_widget)
	sit_im_context_set_client_widget (delegate, priv->client_widget);
      if (priv->have_cursor_location)
	sit_im_context_set_cursor_location (delegate, &priv->cursor_location);
      if (priv->focus_in)
	sit_im_context_focus_in (delegate);
    }

  if (need_preedit_changed)
    g_signal_emit_by_name (multicontext, "preedit-changed");
}

static const char *
get_effective_context_id (SitIMMulticontext *multicontext)
{
  SitIMMulticontextPrivate *priv = multicontext->priv;
  GdkDisplay *display;

  if (priv->context_id_aux)
    return priv->context_id_aux;

  if (priv->client_widget)
    display = sit_widget_get_display (priv->client_widget);
  else
    display = gdk_display_get_default ();

  return _sit_im_module_get_default_context_id (display);
}

static SitIMContext *
sit_im_multicontext_get_delegate (SitIMMulticontext *multicontext)
{
  SitIMMulticontextPrivate *priv = multicontext->priv;

  if (!priv->delegate)
    {
      SitIMContext *delegate;

      g_free (priv->context_id);

      priv->context_id = g_strdup (get_effective_context_id (multicontext));

      delegate = _sit_im_module_create (priv->context_id);
      if (delegate)
        {
          sit_im_multicontext_set_delegate (multicontext, delegate, FALSE);
          g_object_unref (delegate);
        }
    }

  return priv->delegate;
}

static void
im_module_setting_changed (SitSettings       *settings, 
                           GParamSpec        *pspec,
                           SitIMMulticontext *self)
{
  sit_im_multicontext_set_delegate (self, NULL, FALSE);
}

static void
sit_im_multicontext_set_client_widget (SitIMContext *context,
				       SitWidget    *widget)
{
  SitIMMulticontext *self = SIT_IM_MULTICONTEXT (context);
  SitIMMulticontextPrivate *priv = self->priv;
  SitIMContext *delegate;
  SitSettings *settings;

  if (priv->client_widget == widget)
    return;

  sit_im_multicontext_set_delegate (self, NULL, TRUE);

  if (priv->client_widget != NULL)
    {
      settings = sit_widget_get_settings (priv->client_widget);

      g_signal_handlers_disconnect_by_func (settings,
                                            im_module_setting_changed,
                                            self);
    }

  priv->client_widget = widget;

  if (widget)
    {
      settings = sit_widget_get_settings (widget);

      g_signal_connect (settings, "notify::gtk-im-module",
                        G_CALLBACK (im_module_setting_changed),
                        self);

      delegate = sit_im_multicontext_get_delegate (self);
      if (delegate)
        sit_im_context_set_client_widget (delegate, widget);
    }
}

static void
sit_im_multicontext_get_preedit_string (SitIMContext   *context,
					char          **str,
					PangoAttrList **attrs,
					int            *cursor_pos)
{
  SitIMMulticontext *multicontext = SIT_IM_MULTICONTEXT (context);
  SitIMContext *delegate = sit_im_multicontext_get_delegate (multicontext);

  if (delegate)
    sit_im_context_get_preedit_string (delegate, str, attrs, cursor_pos);
  else
    {
      if (str)
	*str = g_strdup ("");
      if (attrs)
	*attrs = pango_attr_list_new ();
    }
}

static gboolean
sit_im_multicontext_filter_keypress (SitIMContext *context,
				     GdkEvent     *event)
{
  SitIMMulticontext *multicontext = SIT_IM_MULTICONTEXT (context);
  SitIMContext *delegate = sit_im_multicontext_get_delegate (multicontext);
  guint keyval, state;

  if (delegate)
    {
      return sit_im_context_filter_keypress (delegate, event);
    }
  else
    {
      GdkModifierType no_text_input_mask;

      keyval = gdk_key_event_get_keyval (event);
      state = gdk_event_get_modifier_state (event);

      no_text_input_mask = GDK_ALT_MASK|GDK_CONTROL_MASK;

      if (gdk_event_get_event_type (event) == GDK_KEY_PRESS &&
          (state & no_text_input_mask) == 0)
        {
          gunichar ch;

          ch = gdk_keyval_to_unicode (keyval);
          if (ch != 0 && !g_unichar_iscntrl (ch))
            {
              int len;
              char buf[10];

              len = g_unichar_to_utf8 (ch, buf);
              buf[len] = '\0';

              g_signal_emit_by_name (multicontext, "commit", buf);

              return TRUE;
            }
        }
    }

  return FALSE;
}

static void
sit_im_multicontext_focus_in (SitIMContext   *context)
{
  SitIMMulticontext *multicontext = SIT_IM_MULTICONTEXT (context);
  SitIMMulticontextPrivate *priv = multicontext->priv;
  SitIMContext *delegate = sit_im_multicontext_get_delegate (multicontext);

  priv->focus_in = TRUE;

  if (delegate)
    sit_im_context_focus_in (delegate);
}

static void
sit_im_multicontext_focus_out (SitIMContext   *context)
{
  SitIMMulticontext *multicontext = SIT_IM_MULTICONTEXT (context);
  SitIMMulticontextPrivate *priv = multicontext->priv;
  SitIMContext *delegate = sit_im_multicontext_get_delegate (multicontext);

  priv->focus_in = FALSE;

  if (delegate)
    sit_im_context_focus_out (delegate);
}

static void
sit_im_multicontext_reset (SitIMContext   *context)
{
  SitIMMulticontext *multicontext = SIT_IM_MULTICONTEXT (context);
  SitIMContext *delegate = sit_im_multicontext_get_delegate (multicontext);

  if (delegate)
    sit_im_context_reset (delegate);
}

static void
sit_im_multicontext_set_cursor_location (SitIMContext   *context,
					 GdkRectangle   *area)
{
  SitIMMulticontext *multicontext = SIT_IM_MULTICONTEXT (context);
  SitIMMulticontextPrivate *priv = multicontext->priv;
  SitIMContext *delegate = sit_im_multicontext_get_delegate (multicontext);

  priv->have_cursor_location = TRUE;
  priv->cursor_location = *area;

  if (delegate)
    sit_im_context_set_cursor_location (delegate, area);
}

static void
sit_im_multicontext_set_use_preedit (SitIMContext   *context,
				     gboolean	    use_preedit)
{
  SitIMMulticontext *multicontext = SIT_IM_MULTICONTEXT (context);
  SitIMMulticontextPrivate *priv = multicontext->priv;
  SitIMContext *delegate = sit_im_multicontext_get_delegate (multicontext);

  use_preedit = use_preedit != FALSE;

  priv->use_preedit = use_preedit;

  if (delegate)
    sit_im_context_set_use_preedit (delegate, use_preedit);
}

static gboolean
sit_im_multicontext_get_surrounding_with_selection (SitIMContext  *context,
                                                    char         **text,
                                                    int           *cursor_index,
                                                    int           *anchor_index)
{
  SitIMMulticontext *multicontext = SIT_IM_MULTICONTEXT (context);
  SitIMContext *delegate = sit_im_multicontext_get_delegate (multicontext);

  if (delegate)
    return sit_im_context_get_surrounding_with_selection (delegate, text, cursor_index, anchor_index);
  else
    {
      if (text)
        *text = NULL;
      if (cursor_index)
        *cursor_index = 0;
      if (anchor_index)
        *anchor_index = 0;

      return FALSE;
    }
}

static void
sit_im_multicontext_set_surrounding_with_selection (SitIMContext *context,
                                                    const char   *text,
                                                    int           len,
                                                    int           cursor_index,
                                                    int           anchor_index)
{
  SitIMMulticontext *multicontext = SIT_IM_MULTICONTEXT (context);
  SitIMContext *delegate = sit_im_multicontext_get_delegate (multicontext);

  if (delegate)
    sit_im_context_set_surrounding_with_selection (delegate, text, len, cursor_index, anchor_index);
}

static gboolean
sit_im_multicontext_activate_osk_with_event (SitIMContext *context,
                                             GdkEvent     *event)
{
  SitIMMulticontext *multicontext = SIT_IM_MULTICONTEXT (context);
  SitIMContext *delegate = sit_im_multicontext_get_delegate (multicontext);

  if (delegate)
    return sit_im_context_activate_osk (delegate, event);
  else
    return FALSE;
}

static void
sit_im_multicontext_preedit_start_cb   (SitIMContext      *delegate,
					SitIMMulticontext *multicontext)
{
  g_signal_emit_by_name (multicontext, "preedit-start");
}

static void
sit_im_multicontext_preedit_end_cb (SitIMContext      *delegate,
				    SitIMMulticontext *multicontext)
{
  g_signal_emit_by_name (multicontext, "preedit-end");
}

static void
sit_im_multicontext_preedit_changed_cb (SitIMContext      *delegate,
					SitIMMulticontext *multicontext)
{
  g_signal_emit_by_name (multicontext, "preedit-changed");
}

static void
sit_im_multicontext_commit_cb (SitIMContext      *delegate,
			       const char        *str,
			       SitIMMulticontext *multicontext)
{
  g_signal_emit_by_name (multicontext, "commit", str);
}

static gboolean
sit_im_multicontext_retrieve_surrounding_cb (SitIMContext      *delegate,
					     SitIMMulticontext *multicontext)
{
  gboolean result;
  
  g_signal_emit_by_name (multicontext, "retrieve-surrounding", &result);

  return result;
}

static gboolean
sit_im_multicontext_delete_surrounding_cb (SitIMContext      *delegate,
					   int                offset,
					   int                n_chars,
					   SitIMMulticontext *multicontext)
{
  gboolean result;
  
  g_signal_emit_by_name (multicontext, "delete-surrounding",
			 offset, n_chars, &result);

  return result;
}

/**
 * sit_im_multicontext_get_context_id:
 * @context: a `SitIMMulticontext`
 *
 * Gets the id of the currently active delegate of the @context.
 *
 * Returns: the id of the currently active delegate
 */
const char *
sit_im_multicontext_get_context_id (SitIMMulticontext *context)
{
  SitIMMulticontextPrivate *priv = context->priv;

  g_return_val_if_fail (SIT_IS_IM_MULTICONTEXT (context), NULL);

  if (priv->context_id == NULL)
    sit_im_multicontext_get_delegate (context);

  return priv->context_id;
}

/**
 * sit_im_multicontext_set_context_id:
 * @context: a `SitIMMulticontext`
 * @context_id: (nullable): the id to use
 *
 * Sets the context id for @context.
 *
 * This causes the currently active delegate of @context to be
 * replaced by the delegate corresponding to the new context id.
 *
 * Setting this to a non-%NULL value overrides the system-wide
 * IM module setting. See the [property@Sit.Settings:gtk-im-module]
 * property.
 */
void
sit_im_multicontext_set_context_id (SitIMMulticontext *context,
                                    const char        *context_id)
{
  SitIMMulticontextPrivate *priv;

  g_return_if_fail (SIT_IS_IM_MULTICONTEXT (context));

  priv = context->priv;

  sit_im_context_reset (SIT_IM_CONTEXT (context));
  g_free (priv->context_id_aux);
  priv->context_id_aux = g_strdup (context_id);
  sit_im_multicontext_set_delegate (context, NULL, FALSE);
}

static void
propagate_purpose (SitIMMulticontext *context)
{
  SitInputPurpose purpose;
  SitInputHints hints;

  if (context->priv->delegate == NULL)
    return;

  g_object_get (context, "input-purpose", &purpose, NULL);
  g_object_set (context->priv->delegate, "input-purpose", purpose, NULL);

  g_object_get (context, "input-hints", &hints, NULL);
  g_object_set (context->priv->delegate, "input-hints", hints, NULL);
}

static void
sit_im_multicontext_notify (GObject      *object,
                            GParamSpec   *pspec)
{
  propagate_purpose (SIT_IM_MULTICONTEXT (object));
}
