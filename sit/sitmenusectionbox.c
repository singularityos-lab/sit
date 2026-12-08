/*
 * Copyright © 2014 Canonical Limited
 * Copyright © 2013 Carlos Garnacho
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the licence, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Author: Ryan Lortie <desrt@desrt.ca>
 */

#include "config.h"

#include "sitmenusectionboxprivate.h"

#include "sitwidgetprivate.h"
#include "sitlabel.h"
#include "sitmenutrackerprivate.h"
#include "sitmodelbuttonprivate.h"
#include "sitseparator.h"
#include "sitsizegroup.h"
#include "sitstack.h"
#include "sitpopovermenuprivate.h"
#include "sitorientable.h"
#include "sitbuiltiniconprivate.h"
#include "sitgizmoprivate.h"
#include "sitbinlayout.h"
#include "sitprivate.h"

typedef SitBoxClass SitMenuSectionBoxClass;

struct _SitMenuSectionBox
{
  SitBox               parent_instance;

  SitMenuSectionBox   *toplevel;
  SitMenuTracker      *tracker;
  SitBox              *item_box;
  SitWidget           *separator;
  guint                separator_sync_idle;
  gboolean             iconic;
  gboolean             inline_buttons;
  gboolean             circular;
  int                  depth;
  SitPopoverMenuFlags  flags;
  SitSizeGroup        *indicators;
  GHashTable          *custom_slots;
};

typedef struct
{
  int      n_items;
  gboolean previous_is_iconic;
} MenuData;

G_DEFINE_TYPE (SitMenuSectionBox, sit_menu_section_box, SIT_TYPE_BOX)

static void        sit_menu_section_box_sync_separators (SitMenuSectionBox  *box,
                                                         MenuData           *data);
static void        sit_menu_section_box_new_submenu     (SitMenuTrackerItem *item,
                                                         SitMenuSectionBox  *toplevel,
                                                         SitWidget          *focus,
                                                         const char         *name);
static SitWidget * sit_menu_section_box_new_section     (SitMenuTrackerItem *item,
                                                         SitMenuSectionBox  *parent);

/* We are trying to implement the following rules here:
 *
 * rule 1: never ever show separators for empty sections
 * rule 2: always show a separator if there is a label
 * rule 3: don't show a separator for the first section
 * rule 4: don't show a separator for the following sections if there are
 *         no items before it
 * rule 5: never show separators directly above or below an iconic box
 * (rule 6: these rules don't apply exactly the same way for subsections)
 */
static void
sit_menu_section_box_sync_separators (SitMenuSectionBox *box,
                                      MenuData          *data)
{
  gboolean previous_section_is_iconic;
  gboolean should_have_separator;
  gboolean should_have_top_margin = FALSE;
  gboolean is_not_empty_item;
  gboolean has_separator;
  gboolean has_label;
  gboolean separator_condition;
  int n_items_before;
  SitWidget *child;

  n_items_before =  data->n_items;
  previous_section_is_iconic = data->previous_is_iconic;

  for (child = sit_widget_get_first_child (SIT_WIDGET (box->item_box));
       child != NULL;
       child = sit_widget_get_next_sibling (child))
    {
      if (SIT_IS_MENU_SECTION_BOX (child))
        sit_menu_section_box_sync_separators (SIT_MENU_SECTION_BOX (child), data);
      else
        data->n_items++;
    }

  is_not_empty_item = (data->n_items > n_items_before);

  if (is_not_empty_item)
    data->previous_is_iconic = box->iconic;

  if (box->separator == NULL)
    return;

  has_separator = sit_widget_get_parent (box->separator) != NULL;
  has_label = !SIT_IS_SEPARATOR (box->separator);

  separator_condition = has_label ? TRUE : n_items_before > 0 &&
                                           box->depth <= 1 &&
                                           !previous_section_is_iconic &&
                                           !box->iconic;

  should_have_separator = separator_condition && is_not_empty_item;

  should_have_top_margin = !should_have_separator &&
                           (box->depth <= 1 || box->iconic || box->circular) &&
                           n_items_before > 0 &&
                           is_not_empty_item;

  sit_widget_set_margin_top (SIT_WIDGET (box->item_box), should_have_top_margin ? 10 : 0);

  if (has_label)
    {
      SitWidget *separator = sit_widget_get_first_child (box->separator);

      sit_widget_set_visible (separator, n_items_before > 0);
    }

  if (should_have_separator == has_separator)
    return;

  if (should_have_separator)
    sit_box_insert_child_after (SIT_BOX (box), box->separator, NULL);
  else
    sit_box_remove (SIT_BOX (box), box->separator);
}

static gboolean
sit_menu_section_box_handle_sync_separators (gpointer user_data)
{
  SitMenuSectionBox *box = user_data;
  MenuData data;

  data.n_items = 0;
  data.previous_is_iconic = FALSE;
  sit_menu_section_box_sync_separators (box, &data);

  box->separator_sync_idle = 0;

  return G_SOURCE_REMOVE;
}

static void
sit_menu_section_box_schedule_separator_sync (SitMenuSectionBox *box)
{
  box = box->toplevel;

  if (!box->separator_sync_idle)
    {
      box->separator_sync_idle = g_idle_add_full (G_PRIORITY_DEFAULT, /* before menu is drawn... */
                                                  sit_menu_section_box_handle_sync_separators,
                                                  box, NULL);
      gdk_source_set_static_name_by_id (box->separator_sync_idle, "[gtk] menu section box handle sync separators");
    }
}

static void
sit_popover_item_activate (SitWidget *button,
                           gpointer   user_data)
{
  SitMenuTrackerItem *item = user_data;
  SitWidget *popover = NULL;

  if (sit_menu_tracker_item_get_role (item) == SIT_MENU_TRACKER_ITEM_ROLE_NORMAL)
    {
      /* Activating the item could cause the popover
       * to be free'd, for example if it is a Quit item
       */
      popover = sit_widget_get_ancestor (button, SIT_TYPE_POPOVER);
      if (popover)
        g_object_ref (popover);
    }

  sit_menu_tracker_item_activated (item);

  if (popover != NULL)
    {
      sit_widget_set_visible (popover, FALSE);
      g_object_unref (popover);
    }
}

static void
sit_menu_section_box_remove_func (int      position,
                                  gpointer user_data)
{
  SitMenuSectionBox *box = user_data;
  SitMenuTrackerItem *item;
  SitWidget *widget;
  int pos;

  for (widget = sit_widget_get_first_child (SIT_WIDGET (box->item_box)), pos = 0;
       widget != NULL;
       widget = sit_widget_get_next_sibling (widget), pos++)
    {
      if (pos == position)
        break;
    }

  item = g_object_get_data (G_OBJECT (widget), "SitMenuTrackerItem");
  if (sit_menu_tracker_item_get_has_link (item, G_MENU_LINK_SUBMENU))
    {
      SitWidget *stack, *subbox;

      stack = sit_widget_get_ancestor (SIT_WIDGET (box->toplevel), SIT_TYPE_STACK);
      subbox = sit_stack_get_child_by_name (SIT_STACK (stack), sit_menu_tracker_item_get_label (item));
      if (subbox != NULL)
        sit_stack_remove (SIT_STACK (stack), subbox);
    }

  sit_box_remove (SIT_BOX (box->item_box), widget);

  sit_menu_section_box_schedule_separator_sync (box);
}

static gboolean
get_ancestors (SitWidget  *widget,
               GType       widget_type,
               SitWidget **ancestor,
               SitWidget **below)
{
  SitWidget *a, *b;

  a = NULL;
  b = widget;
  while (b != NULL)
    {
      a = sit_widget_get_parent (b);
      if (!a)
        return FALSE;
      if (g_type_is_a (G_OBJECT_TYPE (a), widget_type))
        break;
      b = a;
    }

  *below = b;
  *ancestor = a;

  return TRUE;
}

static void
close_submenu (SitWidget *button,
               gpointer   data)
{
  SitMenuTrackerItem *item = data;
  SitWidget *focus;

  if (sit_menu_tracker_item_get_should_request_show (item))
    sit_menu_tracker_item_request_submenu_shown (item, FALSE);

  focus = SIT_WIDGET (g_object_get_data (G_OBJECT (button), "focus"));
  sit_widget_grab_focus (focus);
}

static void
open_submenu (SitWidget *button,
              gpointer   data)
{
  SitMenuTrackerItem *item = data;
  SitWidget *focus;

  if (sit_menu_tracker_item_get_should_request_show (item))
    sit_menu_tracker_item_request_submenu_shown (item, TRUE);

  focus = SIT_WIDGET (g_object_get_data (G_OBJECT (button), "focus"));
  sit_widget_grab_focus (focus);
}

static void
submenu_shown (SitPopoverMenu     *popover,
               SitMenuTrackerItem *item)
{
  if (sit_menu_tracker_item_get_should_request_show (item))
    sit_menu_tracker_item_request_submenu_shown (item, TRUE);
}

static void
submenu_hidden (SitPopoverMenu     *popover,
                SitMenuTrackerItem *item)
{
  if (sit_menu_tracker_item_get_should_request_show (item))
    sit_menu_tracker_item_request_submenu_shown (item, FALSE);
}

/* We're using the gizmo as an easy single child container, not as
 * a custom widget to draw some visual indicators (like markers).
 * As such its default focus functions blocks focus through the children,
 * so we need to handle it correctly here so that custom widgets inside
 * menus can be focused.
 */
static gboolean
custom_widget_focus (SitGizmo        *gizmo,
                     SitDirectionType direction)
{
  return sit_widget_focus_child (SIT_WIDGET (gizmo), direction);
}

static gboolean
custom_widget_grab_focus (SitGizmo *gizmo)
{
  return sit_widget_grab_focus_child (SIT_WIDGET (gizmo));
}

static void
sit_menu_section_box_insert_func (SitMenuTrackerItem *item,
                                  int                 position,
                                  gpointer            user_data)
{
  SitMenuSectionBox *box = user_data;
  SitWidget *widget;

  if (sit_menu_tracker_item_get_is_separator (item))
    {
      widget = sit_menu_section_box_new_section (item, box);
    }
  else if (sit_menu_tracker_item_get_has_link (item, G_MENU_LINK_SUBMENU))
    {
      if (box->flags & SIT_POPOVER_MENU_NESTED)
        {
          GMenuModel *model;
          SitWidget *submenu;

          model = _sit_menu_tracker_item_get_link (item, G_MENU_LINK_SUBMENU);

          submenu = sit_popover_menu_new_from_model_full (model, box->flags);
          sit_popover_set_has_arrow (SIT_POPOVER (submenu), FALSE);
          sit_widget_set_valign (submenu, SIT_ALIGN_START);

          widget = g_object_new (SIT_TYPE_MODEL_BUTTON,
                                 "popover", submenu,
                                 "indicator-size-group", box->indicators,
                                 NULL);
          g_object_bind_property (item, "label", widget, "text", G_BINDING_SYNC_CREATE);
          g_object_bind_property (item, "icon", widget, "icon", G_BINDING_SYNC_CREATE);
          g_object_bind_property (item, "use-markup", widget, "use-markup", G_BINDING_SYNC_CREATE);
          g_object_bind_property (item, "sensitive", widget, "sensitive", G_BINDING_SYNC_CREATE);

          g_signal_connect (submenu, "show", G_CALLBACK (submenu_shown), item);
          g_signal_connect (submenu, "hide", G_CALLBACK (submenu_hidden), item);
        }
      else
        {
          SitWidget *stack = NULL;
          SitWidget *parent = NULL;
          char *name;

          widget = g_object_new (SIT_TYPE_MODEL_BUTTON,
                                 "menu-name", sit_menu_tracker_item_get_label (item),
                                 "indicator-size-group", box->indicators,
                                 NULL);
          g_object_bind_property (item, "label", widget, "text", G_BINDING_SYNC_CREATE);
          g_object_bind_property (item, "icon", widget, "icon", G_BINDING_SYNC_CREATE);
          g_object_bind_property (item, "use-markup", widget, "use-markup", G_BINDING_SYNC_CREATE);
          g_object_bind_property (item, "sensitive", widget, "sensitive", G_BINDING_SYNC_CREATE);

          get_ancestors (SIT_WIDGET (box->toplevel), SIT_TYPE_STACK, &stack, &parent);
          g_object_get (sit_stack_get_page (SIT_STACK (stack), parent), "name", &name, NULL);
          sit_menu_section_box_new_submenu (item, box->toplevel, widget, name);
          g_free (name);
        }
    }
  else if (sit_menu_tracker_item_get_custom (item))
    {
      const char *id = sit_menu_tracker_item_get_custom (item);

      widget = sit_gizmo_new ("widget", NULL, NULL, NULL, NULL, custom_widget_focus, custom_widget_grab_focus);
      sit_widget_set_layout_manager (widget, sit_bin_layout_new ());

      if (g_hash_table_lookup (box->custom_slots, id))
        g_warning ("Duplicate custom ID: %s", id);
      else
        {
          char *slot_id = g_strdup (id);
          g_object_set_data_full (G_OBJECT (widget), "slot-id", slot_id, g_free);
          g_hash_table_insert (box->custom_slots, slot_id, widget);
        }
    }
  else
    {
      widget = g_object_new (SIT_TYPE_MODEL_BUTTON,
                             "indicator-size-group", box->indicators,
                             NULL);
      g_object_bind_property (item, "label", widget, "text", G_BINDING_SYNC_CREATE);

      if (box->iconic)
        {
          g_object_bind_property (item, "verb-icon", widget, "icon", G_BINDING_SYNC_CREATE);
          g_object_set (widget, "iconic", TRUE, NULL);
        }
      else if (box->inline_buttons)
        {
          g_object_bind_property (item, "verb-icon", widget, "icon", G_BINDING_SYNC_CREATE);
          g_object_set (widget, "iconic", TRUE, NULL);
          sit_widget_add_css_class (widget, "flat");
        }
      else if (box->circular)
        {
          g_object_bind_property (item, "verb-icon", widget, "icon", G_BINDING_SYNC_CREATE);
          g_object_set (widget, "iconic", TRUE, NULL);
          sit_widget_add_css_class (widget, "circular");
        }
      else
        g_object_bind_property (item, "icon", widget, "icon", G_BINDING_SYNC_CREATE);

      g_object_bind_property (item, "use-markup", widget, "use-markup", G_BINDING_SYNC_CREATE);
      g_object_bind_property (item, "sensitive", widget, "sensitive", G_BINDING_SYNC_CREATE);
      g_object_bind_property (item, "role", widget, "role", G_BINDING_SYNC_CREATE);
      g_object_bind_property (item, "toggled", widget, "active", G_BINDING_SYNC_CREATE);
      g_object_bind_property (item, "accel", widget, "accel", G_BINDING_SYNC_CREATE);
      g_signal_connect (widget, "clicked", G_CALLBACK (sit_popover_item_activate), item);
    }

  g_object_set_data_full (G_OBJECT (widget), "SitMenuTrackerItem", g_object_ref (item), g_object_unref);

  if (box->circular)
    {
      sit_widget_set_hexpand (widget, TRUE);
      sit_widget_set_halign (widget, SIT_ALIGN_CENTER);
    }
  else
    {
      sit_widget_set_halign (widget, SIT_ALIGN_FILL);
    }
  sit_box_append (SIT_BOX (box->item_box), widget);

  if (position == 0)
    sit_box_reorder_child_after (SIT_BOX (box->item_box), widget, NULL);
  else
    {
      SitWidget *sibling = sit_widget_get_first_child (SIT_WIDGET (box->item_box));
      int i;
      for (i = 1; i < position; i++)
        sibling = sit_widget_get_next_sibling (sibling);
      sit_box_reorder_child_after (SIT_BOX (box->item_box), widget, sibling);
    }

  if (box->circular)
    {
      SitWidget *c1, *c2, *c3;

      /* special-case the n > 2 case */
      c1 = sit_widget_get_first_child (SIT_WIDGET (box->item_box));
      if ((c2 = sit_widget_get_next_sibling (c1)) != NULL &&
          (c3 = sit_widget_get_next_sibling (c2)) != NULL)
        {
          sit_widget_set_halign (c1, SIT_ALIGN_START);
          while (c3 != NULL)
            {
              sit_widget_set_halign (c2, SIT_ALIGN_CENTER);
              c2 = c3;
              c3 = sit_widget_get_next_sibling (c3);
            }
          sit_widget_set_halign (c2, SIT_ALIGN_END);
        }
    }

  sit_menu_section_box_schedule_separator_sync (box);
}

static void
sit_menu_section_box_init (SitMenuSectionBox *box)
{
  SitWidget *item_box;

  sit_orientable_set_orientation (SIT_ORIENTABLE (box), SIT_ORIENTATION_VERTICAL);

  box->toplevel = box;

  item_box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  box->item_box = SIT_BOX (item_box);
  sit_box_append (SIT_BOX (box), item_box);
  sit_widget_set_halign (SIT_WIDGET (item_box), SIT_ALIGN_FILL);
  sit_widget_set_halign (SIT_WIDGET (box), SIT_ALIGN_FILL);
}

static void
sit_menu_section_box_dispose (GObject *object)
{
  SitMenuSectionBox *box = SIT_MENU_SECTION_BOX (object);

  if (box->separator_sync_idle)
    {
      g_source_remove (box->separator_sync_idle);
      box->separator_sync_idle = 0;
    }

  g_clear_object (&box->separator);

  if (box->tracker)
    {
      sit_menu_tracker_free (box->tracker);
      box->tracker = NULL;
    }

  g_clear_object (&box->indicators);
  g_clear_pointer (&box->custom_slots, g_hash_table_unref);

  G_OBJECT_CLASS (sit_menu_section_box_parent_class)->dispose (object);
}

static void
sit_menu_section_box_class_init (SitMenuSectionBoxClass *class)
{
  G_OBJECT_CLASS (class)->dispose = sit_menu_section_box_dispose;
}

static void
update_popover_position_cb (GObject    *source,
                            GParamSpec *spec,
                            gpointer   *user_data)
{
  SitPopover *popover = SIT_POPOVER (source);
  SitMenuSectionBox *box = SIT_MENU_SECTION_BOX (user_data);
  SitWidget *w;

  SitPositionType new_pos = sit_popover_get_position (popover);

  for (w = sit_widget_get_first_child (sit_widget_get_parent (SIT_WIDGET (box)));
       w != NULL;
       w = sit_widget_get_next_sibling (w))
    {
      if (new_pos == SIT_POS_BOTTOM)
        sit_widget_set_valign (w, SIT_ALIGN_START);
      else if (new_pos == SIT_POS_TOP)
        sit_widget_set_valign (w, SIT_ALIGN_END);
      else
        sit_widget_set_valign (w, SIT_ALIGN_CENTER);
    }
}

void
sit_menu_section_box_new_toplevel (SitPopoverMenu      *popover,
                                   GMenuModel          *model,
                                   SitPopoverMenuFlags  flags)
{
  SitMenuSectionBox *box;

  box = g_object_new (SIT_TYPE_MENU_SECTION_BOX, NULL);
  box->indicators = sit_size_group_new (SIT_SIZE_GROUP_HORIZONTAL);
  box->custom_slots = g_hash_table_new (g_str_hash, g_str_equal);
  box->flags = flags;

  sit_popover_menu_add_submenu (popover, SIT_WIDGET (box), "main");

  box->tracker = sit_menu_tracker_new (SIT_ACTION_OBSERVABLE (_sit_widget_get_action_muxer (SIT_WIDGET (box), TRUE)),
                                       model, TRUE, FALSE, FALSE, NULL,
                                       sit_menu_section_box_insert_func,
                                       sit_menu_section_box_remove_func, box);

  g_signal_connect_object (G_OBJECT (popover), "notify::position", G_CALLBACK (update_popover_position_cb), box, G_CONNECT_DEFAULT);
}

static void
sit_menu_section_box_new_submenu (SitMenuTrackerItem *item,
                                  SitMenuSectionBox  *toplevel,
                                  SitWidget          *focus,
                                  const char         *name)
{
  SitMenuSectionBox *box;
  SitWidget *button;

  box = g_object_new (SIT_TYPE_MENU_SECTION_BOX, NULL);
  box->indicators = sit_size_group_new (SIT_SIZE_GROUP_HORIZONTAL);
  box->custom_slots = g_hash_table_ref (toplevel->custom_slots);
  box->flags = toplevel->flags;

  button = g_object_new (SIT_TYPE_MODEL_BUTTON,
                         "menu-name", name,
                         "role", SIT_BUTTON_ROLE_TITLE,
                         NULL);

  g_object_bind_property (item, "label", button, "text", G_BINDING_SYNC_CREATE);
  g_object_bind_property (item, "icon", button, "icon", G_BINDING_SYNC_CREATE);

  g_object_set_data (G_OBJECT (button), "focus", focus);
  g_object_set_data (G_OBJECT (focus), "focus", button);

  sit_box_insert_child_after (SIT_BOX (box), button, NULL);

  g_signal_connect (focus, "clicked", G_CALLBACK (open_submenu), item);
  g_signal_connect (button, "clicked", G_CALLBACK (close_submenu), item);

  sit_stack_add_named (SIT_STACK (sit_widget_get_ancestor (SIT_WIDGET (toplevel), SIT_TYPE_STACK)),
                       SIT_WIDGET (box), sit_menu_tracker_item_get_label (item));

  box->tracker = sit_menu_tracker_new_for_item_link (item, G_MENU_LINK_SUBMENU, FALSE, FALSE,
                                                     sit_menu_section_box_insert_func,
                                                     sit_menu_section_box_remove_func,
                                                     box);
}

static SitWidget *
sit_menu_section_box_new_section (SitMenuTrackerItem *item,
                                  SitMenuSectionBox  *parent)
{
  SitMenuSectionBox *box;
  const char *label;
  const char *hint;
  const char *text_direction;

  box = g_object_new (SIT_TYPE_MENU_SECTION_BOX, NULL);
  box->indicators = g_object_ref (parent->indicators);
  box->custom_slots = g_hash_table_ref (parent->toplevel->custom_slots);
  box->toplevel = parent->toplevel;
  box->depth = parent->depth + 1;
  box->flags = parent->flags;

  label = sit_menu_tracker_item_get_label (item);
  hint = sit_menu_tracker_item_get_display_hint (item);
  text_direction = sit_menu_tracker_item_get_text_direction (item);

  if (hint && g_str_equal (hint, "horizontal-buttons"))
    {
      sit_box_set_homogeneous (box->item_box, TRUE);
      sit_orientable_set_orientation (SIT_ORIENTABLE (box->item_box), SIT_ORIENTATION_HORIZONTAL);
      sit_widget_add_css_class (SIT_WIDGET (box->item_box), "linked");
      sit_widget_add_css_class (SIT_WIDGET (box->item_box), "horizontal-buttons");
      box->iconic = TRUE;

      if (text_direction)
        {
          SitTextDirection dir = SIT_TEXT_DIR_NONE;

          if (g_str_equal (text_direction, "rtl"))
            dir = SIT_TEXT_DIR_RTL;
          else if (g_str_equal (text_direction, "ltr"))
            dir = SIT_TEXT_DIR_LTR;

          sit_widget_set_direction (SIT_WIDGET (box->item_box), dir);
        }
    }
  else if (hint && g_str_equal (hint, "inline-buttons"))
    {
      SitWidget *item_box;
      SitWidget *spacer;

      box->inline_buttons = TRUE;

      sit_orientable_set_orientation (SIT_ORIENTABLE (box->item_box), SIT_ORIENTATION_HORIZONTAL);
      sit_widget_add_css_class (SIT_WIDGET (box->item_box), "inline-buttons");

      spacer = sit_gizmo_new ("none", NULL, NULL, NULL,NULL, NULL, NULL);
      sit_box_append (SIT_BOX (box->item_box), spacer);
      sit_size_group_add_widget (box->indicators, spacer);

      if (label != NULL)
        {
          SitWidget *title;

          title = sit_label_new (label);
          sit_widget_set_hexpand (title, TRUE);
          sit_widget_set_halign (title, SIT_ALIGN_START);
          g_object_bind_property (item, "label", title, "label", G_BINDING_SYNC_CREATE);
          sit_box_append (SIT_BOX (box->item_box), title);
          sit_accessible_update_relation (SIT_ACCESSIBLE (box),
                                          SIT_ACCESSIBLE_RELATION_LABELLED_BY,
                                          title,
                                          NULL, -1);
        }

      item_box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
      sit_box_append (SIT_BOX (box->item_box), item_box);
      box->item_box = SIT_BOX (item_box);
    }
  else if (hint && g_str_equal (hint, "circular-buttons"))
    {
      sit_box_set_homogeneous (box->item_box, TRUE);
      sit_orientable_set_orientation (SIT_ORIENTABLE (box->item_box), SIT_ORIENTATION_HORIZONTAL);
      sit_widget_add_css_class (SIT_WIDGET (box->item_box), "circular-buttons");
      box->circular = TRUE;
    }

  if (label != NULL && !box->inline_buttons)
    {
      SitWidget *separator;
      SitWidget *title;

      box->separator = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      g_object_ref_sink (box->separator);

      separator = sit_separator_new (SIT_ORIENTATION_HORIZONTAL);
      sit_widget_set_valign (separator, SIT_ALIGN_CENTER);
      sit_widget_set_hexpand (separator, TRUE);
      sit_box_append (SIT_BOX (box->separator), separator);

      title = sit_label_new (label);
      g_object_bind_property (item, "label", title, "label", G_BINDING_SYNC_CREATE);
      sit_widget_add_css_class (title, "separator");
      sit_widget_set_halign (title, SIT_ALIGN_START);
      sit_label_set_xalign (SIT_LABEL (title), 0.0);
      sit_widget_add_css_class (title, "title");
      sit_box_append (SIT_BOX (box->separator), title);
      sit_accessible_update_relation (SIT_ACCESSIBLE (box),
                                      SIT_ACCESSIBLE_RELATION_LABELLED_BY,
                                      title,
                                      NULL, -1);
    }
  else
    {
      box->separator = sit_separator_new (SIT_ORIENTATION_HORIZONTAL);
      g_object_ref_sink (box->separator);
    }

  box->tracker = sit_menu_tracker_new_for_item_link (item, G_MENU_LINK_SECTION, FALSE, FALSE,
                                                     sit_menu_section_box_insert_func,
                                                     sit_menu_section_box_remove_func,
                                                     box);

  return SIT_WIDGET (box);
}

gboolean
sit_menu_section_box_add_custom (SitPopoverMenu *popover,
                                 SitWidget      *child,
                                 const char     *id)
{
  SitWidget *stack;
  SitMenuSectionBox *box;
  SitWidget *slot;

  stack = sit_popover_menu_get_stack (popover);
  box = SIT_MENU_SECTION_BOX (sit_stack_get_child_by_name (SIT_STACK (stack), "main"));
  if (box == NULL)
    return FALSE;

  slot = (SitWidget *)g_hash_table_lookup (box->custom_slots, id);

  if (slot == NULL)
    return FALSE;

  if (sit_widget_get_first_child (slot))
    return FALSE;

  sit_widget_insert_before (child, slot, NULL);
  return TRUE;
}

gboolean
sit_menu_section_box_remove_custom (SitPopoverMenu *popover,
                                    SitWidget      *child)
{
  SitWidget *stack;
  SitMenuSectionBox *box;
  SitWidget *parent;
  const char *id;
  SitWidget *slot;

  stack = sit_popover_menu_get_stack (popover);
  box = SIT_MENU_SECTION_BOX (sit_stack_get_child_by_name (SIT_STACK (stack), "main"));
  if (box == NULL)
    return FALSE;

  parent = sit_widget_get_parent (child);

  id = (const char *) g_object_get_data (G_OBJECT (parent), "slot-id");
  g_return_val_if_fail (id != NULL, FALSE);

  slot = (SitWidget *)g_hash_table_lookup (box->custom_slots, id);

  if (slot != parent)
    return FALSE;

  sit_widget_unparent (child);

  return TRUE;
}
