/* sitemojicompletion.c: An Emoji picker widget
 * Copyright 2017, Red Hat, Inc.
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

#include "sitemojicompletion.h"

#include "sittextprivate.h"
#include "siteditable.h"
#include "sitbox.h"
#include "sitcssprovider.h"
#include "sitlistbox.h"
#include "sitlabel.h"
#include "sitpopover.h"
#include "sitprivate.h"
#include "sitgesturelongpress.h"
#include "siteventcontrollerkey.h"
#include "sitflowbox.h"
#include "sitstack.h"

struct _SitEmojiCompletion
{
  SitPopover parent_instance;

  SitText *entry;
  char *text;
  guint length;
  guint offset;
  gulong changed_id;
  guint n_matches;

  SitWidget *list;
  SitWidget *active;
  SitWidget *active_variation;

  GVariant *data;
};

struct _SitEmojiCompletionClass {
  SitPopoverClass parent_class;
};

static void connect_signals    (SitEmojiCompletion *completion,
                                SitText            *text);
static void disconnect_signals (SitEmojiCompletion *completion);
static int populate_completion (SitEmojiCompletion *completion,
                                const char          *text,
                                guint                offset);

#define MAX_ROWS 5

G_DEFINE_TYPE (SitEmojiCompletion, sit_emoji_completion, SIT_TYPE_POPOVER)

static void
sit_emoji_completion_dispose (GObject *object)
{
  disconnect_signals (SIT_EMOJI_COMPLETION (object));

  G_OBJECT_CLASS (sit_emoji_completion_parent_class)->dispose (object);
}

static void
sit_emoji_completion_finalize (GObject *object)
{
  SitEmojiCompletion *completion = SIT_EMOJI_COMPLETION (object);

  g_free (completion->text);
  g_variant_unref (completion->data);

  G_OBJECT_CLASS (sit_emoji_completion_parent_class)->finalize (object);
}

static void
update_completion (SitEmojiCompletion *completion)
{
  const char *text;
  guint length;
  guint n_matches;

  if (completion->entry == NULL ||
      sit_widget_get_parent (SIT_WIDGET (completion)) != SIT_WIDGET (completion->entry))
    return;

  n_matches = 0;

  text = sit_editable_get_text (SIT_EDITABLE (completion->entry));
  length = strlen (text);

  if (length > 0)
    {
      gboolean found_candidate = FALSE;
      const char *p;

      p = text + length;
      do
        {
next:
          p = g_utf8_prev_char (p);
          if (*p == ':')
            {
              if (p + 1 == text + length)
                goto next;

              if (p == text || !g_unichar_isalnum (g_utf8_get_char (p - 1)))
                {
                  found_candidate = TRUE;
                }

              break;
            }
        }
      while (p > text &&
             (g_unichar_isalnum (g_utf8_get_char (p)) || *p == '_' || *p == ' '));

      if (found_candidate)
        n_matches = populate_completion (completion, p, 0);
    }

  if (n_matches > 0)
    sit_popover_popup (SIT_POPOVER (completion));
  else
    sit_popover_popdown (SIT_POPOVER (completion));
}

static void
changed_cb (SitText            *text,
            SitEmojiCompletion *completion)
{
  update_completion (completion);
}

static void
emoji_activated (SitWidget          *row,
                 SitEmojiCompletion *completion)
{
  SitText *entry;
  const char *emoji;
  guint length;
  gulong changed_id;

  if (completion->entry == NULL ||
      sit_widget_get_parent (SIT_WIDGET (completion)) != SIT_WIDGET (completion->entry))
    return;

  entry = g_object_ref (completion->entry);
  g_object_ref (completion);
  changed_id = completion->changed_id;

  sit_popover_popdown (SIT_POPOVER (completion));

  emoji = (const char *)g_object_get_data (G_OBJECT (row), "text");

  if (g_signal_handler_is_connected (entry, changed_id))
    g_signal_handler_block (entry, changed_id);

  length = g_utf8_strlen (sit_editable_get_text (SIT_EDITABLE (entry)), -1);
  sit_editable_select_region (SIT_EDITABLE (entry), length - completion->length, length);
  sit_text_enter_text (entry, emoji);

  if (g_signal_handler_is_connected (entry, changed_id))
    g_signal_handler_unblock (entry, changed_id);

  g_object_unref (entry);
  g_object_unref (completion);
}

static void
row_activated (SitListBox    *list,
               SitListBoxRow *row,
               gpointer       data)
{
  SitEmojiCompletion *completion = data;

  emoji_activated (SIT_WIDGET (row), completion);
}

static void
child_activated (SitFlowBox      *box,
                 SitFlowBoxChild *child,
                 gpointer         data)
{
  SitEmojiCompletion *completion = data;

  emoji_activated (SIT_WIDGET (child), completion);
}

static void
move_active_row (SitEmojiCompletion *completion,
                 int                 direction)
{
  SitWidget *child;

  for (child = sit_widget_get_first_child (completion->list);
       child != NULL;
       child = sit_widget_get_next_sibling (child))
    sit_widget_unset_state_flags (child, SIT_STATE_FLAG_FOCUSED);

  if (completion->active != NULL)
    {
      if (direction == 1)
        completion->active = sit_widget_get_next_sibling (completion->active);
      else
        completion->active = sit_widget_get_prev_sibling (completion->active);
    }

  if (completion->active == NULL)
    {
      if (direction == 1)
        completion->active = sit_widget_get_first_child (completion->list);
      else
        completion->active = sit_widget_get_last_child (completion->list);
    }

  if (completion->active != NULL)
    sit_widget_set_state_flags (completion->active, SIT_STATE_FLAG_FOCUSED, FALSE);

  if (completion->active_variation)
    {
      sit_widget_unset_state_flags (completion->active_variation, SIT_STATE_FLAG_FOCUSED);
      completion->active_variation = NULL;
    }
}

static void
activate_active_row (SitEmojiCompletion *completion)
{
  if (SIT_IS_FLOW_BOX_CHILD (completion->active_variation))
    emoji_activated (completion->active_variation, completion);
  else if (completion->active != NULL)
    emoji_activated (completion->active, completion);
}

static void
show_variations (SitEmojiCompletion *completion,
                 SitWidget          *row,
                 gboolean            visible)
{
  SitWidget *stack;
  SitWidget *box;
  SitWidget *child;
  gboolean is_visible;

  if (!row)
    return;

  stack = SIT_WIDGET (g_object_get_data (G_OBJECT (row), "stack"));
  box = sit_stack_get_child_by_name (SIT_STACK (stack), "variations");
  if (!box)
    return;

  is_visible = sit_stack_get_visible_child (SIT_STACK (stack)) == box;
  if (is_visible == visible)
    return;

  sit_stack_set_visible_child_name (SIT_STACK (stack), visible ? "variations" : "text");
  for (child = sit_widget_get_first_child (box); child; child = sit_widget_get_next_sibling (child))
    sit_widget_unset_state_flags (child, SIT_STATE_FLAG_FOCUSED);
  completion->active_variation = NULL;
}

static gboolean
move_active_variation (SitEmojiCompletion *completion,
                       int                 direction)
{
  SitWidget *base;
  SitWidget *stack;
  SitWidget *box;
  SitWidget *next;

  if (!completion->active)
    return FALSE;

  base = SIT_WIDGET (g_object_get_data (G_OBJECT (completion->active), "base"));
  stack = SIT_WIDGET (g_object_get_data (G_OBJECT (completion->active), "stack"));
  box = sit_stack_get_child_by_name (SIT_STACK (stack), "variations");

  if (sit_stack_get_visible_child (SIT_STACK (stack)) != box)
    return FALSE;

  next = NULL;

  if (!completion->active_variation)
    next = base;
  else if (completion->active_variation == base && direction == 1)
    next = sit_widget_get_first_child (box);
  else if (completion->active_variation == sit_widget_get_first_child (box) && direction == -1)
    next = base;
  else if (direction == 1)
    next = sit_widget_get_next_sibling (completion->active_variation);
  else if (direction == -1)
    next = sit_widget_get_prev_sibling (completion->active_variation);

  if (next)
    {
      if (completion->active_variation)
        sit_widget_unset_state_flags (completion->active_variation, SIT_STATE_FLAG_FOCUSED);
      completion->active_variation = next;
      sit_widget_set_state_flags (completion->active_variation, SIT_STATE_FLAG_FOCUSED, FALSE);
    }

  return next != NULL;
}

static gboolean
key_press_cb (SitEventControllerKey *key,
              guint                  keyval,
              guint                  keycode,
              GdkModifierType        modifiers,
              SitEmojiCompletion    *completion)
{
  if (completion->entry == NULL ||
      sit_widget_get_parent (SIT_WIDGET (completion)) != SIT_WIDGET (completion->entry) ||
      !sit_widget_get_visible (SIT_WIDGET (completion)))
    return FALSE;

  if (keyval == GDK_KEY_Escape)
    {
      sit_popover_popdown (SIT_POPOVER (completion));
      return TRUE;
    }

  if (keyval == GDK_KEY_Tab)
    {
      show_variations (completion, completion->active, FALSE);

      guint offset = completion->offset + MAX_ROWS;
      if (offset >= completion->n_matches)
        offset = 0;
      populate_completion (completion, completion->text, offset);
      return TRUE;
    }

  if (keyval == GDK_KEY_Up)
    {
      show_variations (completion, completion->active, FALSE);

      move_active_row (completion, -1);
      return TRUE;
    }

  if (keyval == GDK_KEY_Down)
    {
      show_variations (completion, completion->active, FALSE);

      move_active_row (completion, 1);
      return TRUE;
    }

  if (keyval == GDK_KEY_Return ||
      keyval == GDK_KEY_KP_Enter ||
      keyval == GDK_KEY_ISO_Enter)
    {
      activate_active_row (completion);
      return TRUE;
    }

  if (keyval == GDK_KEY_Right)
    {
      show_variations (completion, completion->active, TRUE);
      move_active_variation (completion, 1);
      return TRUE;
    }

  if (keyval == GDK_KEY_Left)
    {
      if (!move_active_variation (completion, -1))
        show_variations (completion, completion->active, FALSE);
      return TRUE;
    }

  return FALSE;
}

static gboolean
focus_out_cb (SitWidget          *text,
              GParamSpec         *pspec,
              SitEmojiCompletion *completion)
{
  if (!sit_widget_has_focus (text))
    sit_popover_popdown (SIT_POPOVER (completion));
  return FALSE;
}

static void
connect_signals (SitEmojiCompletion *completion,
                 SitText            *entry)
{
  SitEventController *key_controller;

  completion->entry = entry;
  g_object_add_weak_pointer (G_OBJECT (entry), (gpointer *) &completion->entry);
  key_controller = sit_text_get_key_controller (entry);

  g_signal_connect_object (key_controller, "key-pressed", G_CALLBACK (key_press_cb), completion, 0);
  completion->changed_id = g_signal_connect_object (entry, "changed", G_CALLBACK (changed_cb), completion, 0);
  g_signal_connect_object (entry, "notify::has-focus", G_CALLBACK (focus_out_cb), completion, 0);
}

static void
disconnect_signals (SitEmojiCompletion *completion)
{
  SitEventController *key_controller;

  if (completion->entry == NULL)
    return;

  key_controller = sit_text_get_key_controller (completion->entry);

  g_signal_handlers_disconnect_by_func (completion->entry, changed_cb, completion);
  g_signal_handlers_disconnect_by_func (key_controller, key_press_cb, completion);
  g_signal_handlers_disconnect_by_func (completion->entry, focus_out_cb, completion);

  g_object_remove_weak_pointer (G_OBJECT (completion->entry), (gpointer *) &completion->entry);
  completion->entry = NULL;
  completion->changed_id = 0;
}

static void
parent_notify_cb (SitEmojiCompletion *completion,
                  GParamSpec         *pspec,
                  gpointer            data)
{
  if (sit_widget_get_parent (SIT_WIDGET (completion)) != SIT_WIDGET (completion->entry))
    disconnect_signals (completion);
}

static gboolean
has_variations (GVariant *emoji_data)
{
  GVariant *codes;
  gsize i;
  gboolean has_variations;

  has_variations = FALSE;
  codes = g_variant_get_child_value (emoji_data, 0);
  for (i = 0; i < g_variant_n_children (codes); i++)
    {
      gunichar code;
      g_variant_get_child (codes, i, "u", &code);
      if (code == 0 || code == 0x1f3fb)
        {
          has_variations = TRUE;
          break;
        }
    }
  g_variant_unref (codes);

  return has_variations;
}

static void
get_text (GVariant *emoji_data,
          gunichar  modifier,
          char     *text,
          gsize     length)
{
  GVariant *codes;
  gsize i;
  char *p;

  p = text;
  codes = g_variant_get_child_value (emoji_data, 0);
  for (i = 0; i < g_variant_n_children (codes); i++)
    {
      gunichar code;

      g_variant_get_child (codes, i, "u", &code);
      if (code == 0)
        code = modifier != 0 ? modifier : 0xfe0f;
      if (code == 0x1f3fb)
        code = modifier;
      if (code != 0)
        p += g_unichar_to_utf8 (code, p);
    }
  g_variant_unref (codes);
  p[0] = 0;
}

static void
add_emoji_variation (SitWidget *box,
                     GVariant  *emoji_data,
                     gunichar   modifier)
{
  SitWidget *child;
  SitWidget *label;
  PangoAttrList *attrs;
  char text[64];

  get_text (emoji_data, modifier, text, 64);

  label = sit_label_new (text);
  attrs = pango_attr_list_new ();
  pango_attr_list_insert (attrs, pango_attr_scale_new (PANGO_SCALE_X_LARGE));
  sit_label_set_attributes (SIT_LABEL (label), attrs);
  pango_attr_list_unref (attrs);

  child = g_object_new (SIT_TYPE_FLOW_BOX_CHILD, "css-name", "emoji", NULL);
  g_object_set_data_full (G_OBJECT (child), "text", g_strdup (text), g_free);
  g_object_set_data_full (G_OBJECT (child), "emoji-data",
                          g_variant_ref (emoji_data),
                          (GDestroyNotify)g_variant_unref);
  if (modifier != 0)
    g_object_set_data (G_OBJECT (child), "modifier", GUINT_TO_POINTER (modifier));

  sit_flow_box_child_set_child (SIT_FLOW_BOX_CHILD (child), label);
  sit_flow_box_insert (SIT_FLOW_BOX (box), child, -1);
}

static void
add_emoji (SitWidget          *list,
           GVariant           *emoji_data,
           SitEmojiCompletion *completion)
{
  SitWidget *child;
  SitWidget *label;
  SitWidget *box;
  PangoAttrList *attrs;
  char text[64];
  const char *name;
  SitWidget *stack;
  gunichar modifier;

  get_text (emoji_data, 0, text, 64);

  label = sit_label_new (text);
  attrs = pango_attr_list_new ();
  pango_attr_list_insert (attrs, pango_attr_scale_new (PANGO_SCALE_X_LARGE));
  sit_label_set_attributes (SIT_LABEL (label), attrs);
  pango_attr_list_unref (attrs);
  sit_widget_add_css_class (label, "emoji");

  child = g_object_new (SIT_TYPE_LIST_BOX_ROW, "css-name", "emoji-completion-row", NULL);
  sit_widget_set_focus_on_click (child, FALSE);
  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_list_box_row_set_child (SIT_LIST_BOX_ROW (child), box);
  sit_box_append (SIT_BOX (box), label);
  g_object_set_data (G_OBJECT (child), "base", label);

  stack = sit_stack_new ();
  sit_stack_set_hhomogeneous (SIT_STACK (stack), TRUE);
  sit_stack_set_vhomogeneous (SIT_STACK (stack), TRUE);
  sit_stack_set_transition_type (SIT_STACK (stack), SIT_STACK_TRANSITION_TYPE_OVER_RIGHT_LEFT);
  sit_box_append (SIT_BOX (box), stack);
  g_object_set_data (G_OBJECT (child), "stack", stack);

  g_variant_get_child (emoji_data, 1, "&s", &name);
  label = sit_label_new (name);
  sit_label_set_xalign (SIT_LABEL (label), 0);

  sit_stack_add_named (SIT_STACK (stack), label, "text");

  if (has_variations (emoji_data))
    {
      box = sit_flow_box_new ();
      sit_flow_box_set_homogeneous (SIT_FLOW_BOX (box), TRUE);
      sit_flow_box_set_min_children_per_line (SIT_FLOW_BOX (box), 5);
      sit_flow_box_set_max_children_per_line (SIT_FLOW_BOX (box), 5);
      sit_flow_box_set_activate_on_single_click (SIT_FLOW_BOX (box), TRUE);
      sit_flow_box_set_selection_mode (SIT_FLOW_BOX (box), SIT_SELECTION_NONE);
      g_signal_connect (box, "child-activated", G_CALLBACK (child_activated), completion);
      for (modifier = 0x1f3fb; modifier <= 0x1f3ff; modifier++)
        add_emoji_variation (box, emoji_data, modifier);

      sit_stack_add_named (SIT_STACK (stack), box, "variations");
    }

  g_object_set_data_full (G_OBJECT (child), "text", g_strdup (text), g_free);
  g_object_set_data_full (G_OBJECT (child), "emoji-data",
                          g_variant_ref (emoji_data), (GDestroyNotify)g_variant_unref);

  sit_list_box_insert (SIT_LIST_BOX (list), child, -1);
}

static int
populate_completion (SitEmojiCompletion *completion,
                     const char         *text,
                     guint               offset)
{
  guint n_matches;
  guint n_added;
  GVariantIter iter;
  GVariant *item;
  SitWidget *child;

  if (completion->text != text)
    {
      g_free (completion->text);
      completion->text = g_strdup (text);
      completion->length = g_utf8_strlen (text, -1);
    }
  completion->offset = offset;

  while ((child = sit_widget_get_first_child (completion->list)))
    sit_list_box_remove (SIT_LIST_BOX (completion->list), child);

  completion->active = NULL;

  n_matches = 0;
  n_added = 0;
  g_variant_iter_init (&iter, completion->data);
  while ((item = g_variant_iter_next_value (&iter)))
    {
      const char *name;

      g_variant_get_child (item, 1, "&s", &name);

      if (g_str_has_prefix (name, text + 1))
        {
          n_matches++;

          if (n_matches > offset && n_added < MAX_ROWS)
            {
              add_emoji (completion->list, item, completion);
              n_added++;
            }
        }

      g_variant_unref (item);
    }

  completion->n_matches = n_matches;

  if (n_added > 0)
    {
      completion->active = sit_widget_get_first_child (completion->list);
      sit_widget_set_state_flags (completion->active, SIT_STATE_FLAG_FOCUSED, FALSE);
    }

  return n_added;
}

static void
long_pressed_cb (SitGesture *gesture,
                 double      x,
                 double      y,
                 gpointer    data)
{
  SitEmojiCompletion *completion = data;
  SitWidget *row;

  row = SIT_WIDGET (sit_list_box_get_row_at_y (SIT_LIST_BOX (completion->list), y));
  if (!row)
    return;

  show_variations (completion, row, TRUE);
}

static void
sit_emoji_completion_init (SitEmojiCompletion *completion)
{
  GBytes *bytes = NULL;
  SitGesture *long_press;

  sit_widget_init_template (SIT_WIDGET (completion));

  bytes = get_emoji_data ();
  completion->data = g_variant_ref_sink (g_variant_new_from_bytes (G_VARIANT_TYPE ("a(ausasu)"), bytes, TRUE));

  g_bytes_unref (bytes);

  long_press = sit_gesture_long_press_new ();
  g_signal_connect (long_press, "pressed", G_CALLBACK (long_pressed_cb), completion);
  sit_widget_add_controller (completion->list, SIT_EVENT_CONTROLLER (long_press));
}

static void
sit_emoji_completion_class_init (SitEmojiCompletionClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->dispose = sit_emoji_completion_dispose;
  object_class->finalize = sit_emoji_completion_finalize;

  sit_widget_class_set_template_from_resource (widget_class, "/org/gtk/libgtk/ui/sitemojicompletion.ui");

  sit_widget_class_bind_template_child (widget_class, SitEmojiCompletion, list);

  sit_widget_class_bind_template_callback (widget_class, row_activated);
}

SitWidget *
sit_emoji_completion_new (SitText *text)
{
  SitEmojiCompletion *completion;

  completion = SIT_EMOJI_COMPLETION (g_object_new (SIT_TYPE_EMOJI_COMPLETION, NULL));
  sit_widget_set_parent (SIT_WIDGET (completion), SIT_WIDGET (text));

  connect_signals (completion, text);
  g_signal_connect (completion, "notify::parent", G_CALLBACK (parent_notify_cb), NULL);

  return SIT_WIDGET (completion);
}
