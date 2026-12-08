/*
 * Copyright © 2019 Red Hat, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Matthias Clasen <mclasen@redhat.com>
 */

#include "config.h"

#include "sitdropdown.h"

#include "sitbuiltiniconprivate.h"
#include "sitlistview.h"
#include "sitlistitemfactory.h"
#include "sitsignallistitemfactory.h"
#include "sitlistitemwidgetprivate.h"
#include "sitpopover.h"
#include "sitprivate.h"
#include "sitsingleselection.h"
#include "sitfilterlistmodel.h"
#include "sitstringfilter.h"
#include "sitmultifilter.h"
#include "sitwidgetprivate.h"
#include "sitnative.h"
#include "sittogglebutton.h"
#include "sitexpression.h"
#include "sitstack.h"
#include "sitsearchentry.h"
#include "sitlabel.h"
#include "sitlistitem.h"
#include "sitbuildable.h"
#include "sitbuilderprivate.h"
#include "sitstringlist.h"
#include "sitbox.h"
#include "sittypebuiltins.h"

/**
 * SitDropDown:
 *
 * Allows the user to choose an item from a list of options.
 *
 * <picture>
 *   <source srcset="drop-down-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitDropDown" src="drop-down.png">
 * </picture>
 *
 * The `SitDropDown` displays the [selected][property@Sit.DropDown:selected]
 * choice.
 *
 * The options are given to `SitDropDown` in the form of `GListModel`
 * and how the individual options are represented is determined by
 * a [class@Sit.ListItemFactory]. The default factory displays simple strings,
 * and adds a checkmark to the selected item in the popup.
 *
 * To set your own factory, use [method@Sit.DropDown.set_factory]. It is
 * possible to use a separate factory for the items in the popup, with
 * [method@Sit.DropDown.set_list_factory].
 *
 * `SitDropDown` knows how to obtain strings from the items in a
 * [class@Sit.StringList]; for other models, you have to provide an expression
 * to find the strings via [method@Sit.DropDown.set_expression].
 *
 * `SitDropDown` can optionally allow search in the popup, which is
 * useful if the list of options is long. To enable the search entry,
 * use [method@Sit.DropDown.set_enable_search].
 *
 * Here is a UI definition example for `SitDropDown` with a simple model:
 *
 * ```xml
 * <object class="SitDropDown">
 *   <property name="model">
 *     <object class="SitStringList">
 *       <items>
 *         <item translatable="yes">Factory</item>
 *         <item translatable="yes">Home</item>
 *         <item translatable="yes">Subway</item>
 *       </items>
 *     </object>
 *   </property>
 * </object>
 * ```
 *
 * If a `SitDropDown` is created in this manner, or with
 * [ctor@Sit.DropDown.new_from_strings], for instance, the object returned from
 * [method@Sit.DropDown.get_selected_item] will be a [class@Sit.StringObject].
 *
 * To learn more about the list widget framework, see the
 * [overview](section-list-widget.html).
 *
 * ## CSS nodes
 *
 * `SitDropDown` has a single CSS node with name dropdown,
 * with the button and popover nodes as children.
 *
 * ## Accessibility
 *
 * `SitDropDown` uses the [enum@Sit.AccessibleRole.combo_box] role.
 */

struct _SitDropDown
{
  SitWidget parent_instance;

  gboolean uses_default_factory;
  gboolean uses_default_list_factory;
  SitListItemFactory *factory;
  SitListItemFactory *list_factory;
  SitListItemFactory *header_factory;
  GListModel *model;
  SitSelectionModel *selection;
  GListModel *filter_model;
  SitSelectionModel *popup_selection;

  SitWidget *popup;
  SitWidget *button;
  SitWidget *arrow;

  SitWidget *popup_list;
  SitWidget *button_stack;
  SitWidget *button_item;
  SitWidget *button_placeholder;
  SitWidget *search_box;
  SitWidget *search_entry;

  SitExpression *expression;

  SitStringFilterMatchMode search_match_mode;

  guint enable_search : 1;
  guint show_arrow : 1;
};

struct _SitDropDownClass
{
  SitWidgetClass parent_class;
};

enum
{
  PROP_0,
  PROP_FACTORY,
  PROP_HEADER_FACTORY,
  PROP_LIST_FACTORY,
  PROP_MODEL,
  PROP_SELECTED,
  PROP_SELECTED_ITEM,
  PROP_ENABLE_SEARCH,
  PROP_EXPRESSION,
  PROP_SHOW_ARROW,
  PROP_SEARCH_MATCH_MODE,

  N_PROPS
};

enum
{
  ACTIVATE,
  LAST_SIGNAL
};

G_DEFINE_TYPE (SitDropDown, sit_drop_down, SIT_TYPE_WIDGET)

static GParamSpec *properties[N_PROPS] = { NULL, };
static guint signals[LAST_SIGNAL] = { 0 };

static void
button_toggled (SitWidget *widget,
                gpointer   data)
{
  SitDropDown *self = data;

  if (sit_toggle_button_get_active (SIT_TOGGLE_BUTTON (widget)))
    sit_popover_popup (SIT_POPOVER (self->popup));
  else
    sit_popover_popdown (SIT_POPOVER (self->popup));

  sit_accessible_update_state (SIT_ACCESSIBLE (self),
                               SIT_ACCESSIBLE_STATE_EXPANDED, sit_toggle_button_get_active (SIT_TOGGLE_BUTTON (widget)),
                               -1);
}

static void
popover_closed (SitPopover *popover,
                gpointer    data)
{
  SitDropDown *self = data;

  sit_editable_set_text (SIT_EDITABLE (self->search_entry), "");
  sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (self->button), FALSE);
}

static void
row_activated (SitListView *listview,
               guint        position,
               gpointer     data)
{
  SitDropDown *self = data;
  SitFilter *filter;

  sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (self->button), FALSE);
  sit_popover_popdown (SIT_POPOVER (self->popup));

  /* reset the filter so positions are 1-1 */
  filter = sit_filter_list_model_get_filter (SIT_FILTER_LIST_MODEL (self->filter_model));
  if (SIT_IS_STRING_FILTER (filter))
    sit_string_filter_set_search (SIT_STRING_FILTER (filter), "");
  sit_drop_down_set_selected (self, sit_single_selection_get_selected (SIT_SINGLE_SELECTION (self->popup_selection)));
}

static void
selection_changed (SitSingleSelection *selection,
                   GParamSpec         *pspec,
                   gpointer            data)
{
  SitDropDown *self = data;
  guint selected;
  SitFilter *filter;

  selected = sit_single_selection_get_selected (SIT_SINGLE_SELECTION (self->selection));

  sit_accessible_reset_property (SIT_ACCESSIBLE (self), SIT_ACCESSIBLE_PROPERTY_VALUE_TEXT);

  if (selected == SIT_INVALID_LIST_POSITION)
    {
      sit_stack_set_visible_child_name (SIT_STACK (self->button_stack), "empty");
    }
  else
    {
      GObject *item;

      item = sit_single_selection_get_selected_item (SIT_SINGLE_SELECTION (self->selection));

      if (self->expression)
        {
          GValue value = G_VALUE_INIT;

          if (sit_expression_evaluate (self->expression, item, &value))
            sit_accessible_update_property (SIT_ACCESSIBLE (self),
                                            SIT_ACCESSIBLE_PROPERTY_VALUE_TEXT, g_value_get_string (&value),
                                            -1);

          g_value_unset (&value);
        }
      else if (SIT_IS_STRING_OBJECT (item))
        {
          const char *string;

          string = sit_string_object_get_string (SIT_STRING_OBJECT (item));

          sit_accessible_update_property (SIT_ACCESSIBLE (self),
                                          SIT_ACCESSIBLE_PROPERTY_VALUE_TEXT, string,
                                            -1);
        }

      sit_stack_set_visible_child_name (SIT_STACK (self->button_stack), "item");
    }

  if (selected != sit_list_item_base_get_position (SIT_LIST_ITEM_BASE (self->button_item)))
    {
      sit_list_item_base_update (SIT_LIST_ITEM_BASE (self->button_item),
                                 selected,
                                 sit_single_selection_get_selected_item (SIT_SINGLE_SELECTION (self->selection)),
                                 FALSE);
    }

  /* reset the filter so positions are 1-1 */
  filter = sit_filter_list_model_get_filter (SIT_FILTER_LIST_MODEL (self->filter_model));
  if (SIT_IS_STRING_FILTER (filter))
    sit_string_filter_set_search (SIT_STRING_FILTER (filter), "");
  sit_single_selection_set_selected (SIT_SINGLE_SELECTION (self->popup_selection), selected);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_SELECTED]);
}

static void
selection_item_changed (SitSingleSelection *selection,
                        GParamSpec         *pspec,
                        gpointer            data)
{
  SitDropDown *self = data;
  gpointer item;

  item = sit_single_selection_get_selected_item (SIT_SINGLE_SELECTION (self->selection));

  if (item != sit_list_item_base_get_item (SIT_LIST_ITEM_BASE (self->button_item)))
    {
      sit_list_item_base_update (SIT_LIST_ITEM_BASE (self->button_item),
                                 sit_single_selection_get_selected (SIT_SINGLE_SELECTION (self->selection)),
                                 item,
                                 FALSE);
    }

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_SELECTED_ITEM]);
}

static void
sit_drop_down_activate (SitDropDown *self)
{
  sit_widget_activate (self->button);
}

static void
update_filter (SitDropDown *self)
{
  if (self->filter_model)
    {
      SitFilter *filter;

      if (self->expression)
        {
          filter = SIT_FILTER (sit_string_filter_new (sit_expression_ref (self->expression)));
          sit_string_filter_set_match_mode (SIT_STRING_FILTER (filter), self->search_match_mode);
        }
      else
        filter = SIT_FILTER (sit_every_filter_new ());
      sit_filter_list_model_set_filter (SIT_FILTER_LIST_MODEL (self->filter_model), filter);
      g_object_unref (filter);
    }
}

static void
search_changed (SitSearchEntry *entry, gpointer data)
{
  SitDropDown *self = data;
  const char *text;
  SitFilter *filter;

  text  = sit_editable_get_text (SIT_EDITABLE (entry));

  filter = sit_filter_list_model_get_filter (SIT_FILTER_LIST_MODEL (self->filter_model));
  if (SIT_IS_STRING_FILTER (filter))
    sit_string_filter_set_search (SIT_STRING_FILTER (filter), text);
}

static void
search_stop (SitSearchEntry *entry, gpointer data)
{
  SitDropDown *self = data;
  SitFilter *filter;

  filter = sit_filter_list_model_get_filter (SIT_FILTER_LIST_MODEL (self->filter_model));
  if (SIT_IS_STRING_FILTER (filter))
    {
      if (sit_string_filter_get_search (SIT_STRING_FILTER (filter)))
        sit_string_filter_set_search (SIT_STRING_FILTER (filter), NULL);
      else
        sit_popover_popdown (SIT_POPOVER (self->popup));
    }
}

static void
sit_drop_down_dispose (GObject *object)
{
  SitDropDown *self = SIT_DROP_DOWN (object);

  g_clear_pointer (&self->popup, sit_widget_unparent);
  g_clear_pointer (&self->button, sit_widget_unparent);

  g_clear_object (&self->model);
  if (self->selection)
    {
      g_signal_handlers_disconnect_by_func (self->selection, selection_changed, self);
      g_signal_handlers_disconnect_by_func (self->selection, selection_item_changed, self);
    }
  g_clear_object (&self->filter_model);
  g_clear_pointer (&self->expression, sit_expression_unref);
  g_clear_object (&self->selection);
  g_clear_object (&self->popup_selection);
  g_clear_object (&self->factory);
  g_clear_object (&self->list_factory);
  g_clear_object (&self->header_factory);

  G_OBJECT_CLASS (sit_drop_down_parent_class)->dispose (object);
}

static void
sit_drop_down_get_property (GObject    *object,
                            guint       property_id,
                            GValue     *value,
                            GParamSpec *pspec)
{
  SitDropDown *self = SIT_DROP_DOWN (object);

  switch (property_id)
    {
    case PROP_FACTORY:
      g_value_set_object (value, self->factory);
      break;

    case PROP_HEADER_FACTORY:
      g_value_set_object (value, self->header_factory);
      break;

    case PROP_LIST_FACTORY:
      g_value_set_object (value, self->list_factory);
      break;

    case PROP_MODEL:
      g_value_set_object (value, self->model);
      break;

    case PROP_SELECTED:
      g_value_set_uint (value, sit_drop_down_get_selected (self));
      break;

    case PROP_SELECTED_ITEM:
      g_value_set_object (value, sit_drop_down_get_selected_item (self));
      break;

    case PROP_ENABLE_SEARCH:
      g_value_set_boolean (value, self->enable_search);
      break;

    case PROP_EXPRESSION:
      sit_value_set_expression (value, self->expression);
      break;

    case PROP_SHOW_ARROW:
      g_value_set_boolean (value, sit_drop_down_get_show_arrow (self));
      break;

    case PROP_SEARCH_MATCH_MODE:
      g_value_set_enum (value, sit_drop_down_get_search_match_mode (self));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_drop_down_set_property (GObject      *object,
                            guint         property_id,
                            const GValue *value,
                            GParamSpec   *pspec)
{
  SitDropDown *self = SIT_DROP_DOWN (object);

  switch (property_id)
    {
    case PROP_FACTORY:
      sit_drop_down_set_factory (self, g_value_get_object (value));
      break;

    case PROP_HEADER_FACTORY:
      sit_drop_down_set_header_factory (self, g_value_get_object (value));
      break;

    case PROP_LIST_FACTORY:
      sit_drop_down_set_list_factory (self, g_value_get_object (value));
      break;

    case PROP_MODEL:
      sit_drop_down_set_model (self, g_value_get_object (value));
      break;

    case PROP_SELECTED:
      sit_drop_down_set_selected (self, g_value_get_uint (value));
      break;

    case PROP_ENABLE_SEARCH:
      sit_drop_down_set_enable_search (self, g_value_get_boolean (value));
      break;

    case PROP_EXPRESSION:
      sit_drop_down_set_expression (self, sit_value_get_expression (value));
      break;

    case PROP_SHOW_ARROW:
      sit_drop_down_set_show_arrow (self, g_value_get_boolean (value));
      break;

    case PROP_SEARCH_MATCH_MODE:
      sit_drop_down_set_search_match_mode (self, g_value_get_enum (value));
      break;


    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_drop_down_measure (SitWidget      *widget,
                       SitOrientation  orientation,
                       int             size,
                       int            *minimum,
                       int            *natural,
                       int            *minimum_baseline,
                       int            *natural_baseline)
{
  SitDropDown *self = SIT_DROP_DOWN (widget);

  sit_widget_measure (self->button,
                      orientation,
                      size,
                      minimum, natural,
                      minimum_baseline, natural_baseline);
}

static void
sit_drop_down_size_allocate (SitWidget *widget,
                             int        width,
                             int        height,
                             int        baseline)
{
  SitDropDown *self = SIT_DROP_DOWN (widget);

  sit_widget_size_allocate (self->button, &(SitAllocation) { 0, 0, width, height }, baseline);

  sit_widget_set_size_request (self->popup, width, -1);
  sit_widget_queue_resize (self->popup);

  sit_popover_present (SIT_POPOVER (self->popup));
}

static gboolean
sit_drop_down_focus (SitWidget        *widget,
                     SitDirectionType  direction)
{
  SitDropDown *self = SIT_DROP_DOWN (widget);

  if (self->popup && sit_widget_get_visible (self->popup))
    return sit_widget_child_focus (self->popup, direction);
  else
    return sit_widget_child_focus (self->button, direction);
}

static gboolean
sit_drop_down_grab_focus (SitWidget *widget)
{
  SitDropDown *self = SIT_DROP_DOWN (widget);

  return sit_widget_grab_focus (self->button);
}

static void
sit_drop_down_root (SitWidget *widget)
{
  SitDropDown *self = SIT_DROP_DOWN (widget);

  SIT_WIDGET_CLASS (sit_drop_down_parent_class)->root (widget);

  if (self->factory)
    sit_list_factory_widget_set_factory (SIT_LIST_FACTORY_WIDGET (self->button_item), self->factory);
}

static void
sit_drop_down_unroot (SitWidget *widget)
{
  SitDropDown *self = SIT_DROP_DOWN (widget);

  if (self->factory)
    sit_list_factory_widget_set_factory (SIT_LIST_FACTORY_WIDGET (self->button_item), NULL);

  SIT_WIDGET_CLASS (sit_drop_down_parent_class)->unroot (widget);
}

static void
sit_drop_down_class_init (SitDropDownClass *klass)
{
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  gobject_class->dispose = sit_drop_down_dispose;
  gobject_class->get_property = sit_drop_down_get_property;
  gobject_class->set_property = sit_drop_down_set_property;

  widget_class->measure = sit_drop_down_measure;
  widget_class->size_allocate = sit_drop_down_size_allocate;
  widget_class->focus = sit_drop_down_focus;
  widget_class->grab_focus = sit_drop_down_grab_focus;
  widget_class->root = sit_drop_down_root;
  widget_class->unroot = sit_drop_down_unroot;

  /**
   * SitDropDown:factory:
   *
   * Factory for populating list items.
   */
  properties[PROP_FACTORY] =
    g_param_spec_object ("factory", NULL, NULL,
                         SIT_TYPE_LIST_ITEM_FACTORY,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitDropDown:header-factory:
   *
   * The factory for creating header widgets for the popup.
   *
   * Since: 4.12
   */
  properties[PROP_HEADER_FACTORY] =
    g_param_spec_object ("header-factory", NULL, NULL,
                         SIT_TYPE_LIST_ITEM_FACTORY,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitDropDown:list-factory:
   *
   * The factory for populating list items in the popup.
   *
   * If this is not set, [property@Sit.DropDown:factory] is used.
   */
  properties[PROP_LIST_FACTORY] =
    g_param_spec_object ("list-factory", NULL, NULL,
                         SIT_TYPE_LIST_ITEM_FACTORY,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitDropDown:model:
   *
   * Model for the displayed items.
   */
  properties[PROP_MODEL] =
    g_param_spec_object ("model", NULL, NULL,
                         G_TYPE_LIST_MODEL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitDropDown:selected:
   *
   * The position of the selected item.
   *
   * If no item is selected, the property has the value
   * %SIT_INVALID_LIST_POSITION.
   */
  properties[PROP_SELECTED] =
    g_param_spec_uint ("selected", NULL, NULL,
                       0, G_MAXUINT, SIT_INVALID_LIST_POSITION,
                       G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitDropDown:selected-item:
   *
   * The selected item.
   */
  properties[PROP_SELECTED_ITEM] =
    g_param_spec_object ("selected-item", NULL, NULL,
                         G_TYPE_OBJECT,
                         G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  /**
   * SitDropDown:enable-search:
   *
   * Whether to show a search entry in the popup.
   *
   * Note that search requires [property@Sit.DropDown:expression]
   * to be set.
   */
  properties[PROP_ENABLE_SEARCH] =
    g_param_spec_boolean  ("enable-search", NULL, NULL,
                         FALSE,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitDropDown:expression: (type SitExpression)
   *
   * An expression to evaluate to obtain strings to match against the search
   * term.
   *
   * See [property@Sit.DropDown:enable-search] for how to enable search.
   * If [property@Sit.DropDown:factory] is not set, the expression is also
   * used to bind strings to labels produced by a default factory.
   */
  properties[PROP_EXPRESSION] =
    sit_param_spec_expression ("expression", NULL, NULL,
                               G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitDropDown:show-arrow:
   *
   * Whether to show an arrow within the SitDropDown widget.
   *
   * Since: 4.6
   */
  properties[PROP_SHOW_ARROW] =
    g_param_spec_boolean  ("show-arrow", NULL, NULL,
                           TRUE,
                           G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitDropDown:search-match-mode:
   *
   * The match mode for the search filter.
   *
   * Since: 4.12
   */
  properties[PROP_SEARCH_MATCH_MODE] =
    g_param_spec_enum  ("search-match-mode", NULL, NULL,
                           SIT_TYPE_STRING_FILTER_MATCH_MODE,
                           SIT_STRING_FILTER_MATCH_MODE_PREFIX,
                           G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (gobject_class, N_PROPS, properties);

  /**
   * SitDropDown::activate:
   * @widget: the object which received the signal.
   *
   * Emitted to when the drop down is activated.
   *
   * The `::activate` signal on `SitDropDown` is an action signal and
   * emitting it causes the drop down to pop up its dropdown.
   *
   * Since: 4.6
   */
  signals[ACTIVATE] =
      g_signal_new_class_handler (I_ ("activate"),
                                  G_OBJECT_CLASS_TYPE (gobject_class),
                                  G_SIGNAL_RUN_FIRST | G_SIGNAL_ACTION,
                                  G_CALLBACK (sit_drop_down_activate),
                                  NULL, NULL,
                                  NULL,
                                  G_TYPE_NONE, 0);

  sit_widget_class_set_activate_signal (widget_class, signals[ACTIVATE]);

  sit_widget_class_set_template_from_resource (widget_class, "/org/gtk/libgtk/ui/sitdropdown.ui");
  sit_widget_class_bind_template_child (widget_class, SitDropDown, arrow);
  sit_widget_class_bind_template_child (widget_class, SitDropDown, button);
  sit_widget_class_bind_template_child (widget_class, SitDropDown, button_stack);
  sit_widget_class_bind_template_child (widget_class, SitDropDown, button_item);
  sit_widget_class_bind_template_child (widget_class, SitDropDown, popup);
  sit_widget_class_bind_template_child (widget_class, SitDropDown, popup_list);
  sit_widget_class_bind_template_child (widget_class, SitDropDown, search_box);
  sit_widget_class_bind_template_child (widget_class, SitDropDown, search_entry);

  sit_widget_class_bind_template_callback (widget_class, row_activated);
  sit_widget_class_bind_template_callback (widget_class, button_toggled);
  sit_widget_class_bind_template_callback (widget_class, popover_closed);
  sit_widget_class_bind_template_callback (widget_class, search_changed);
  sit_widget_class_bind_template_callback (widget_class, search_stop);

  sit_widget_class_set_css_name (widget_class, I_("dropdown"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_COMBO_BOX);
}

static void
setup_item (SitSignalListItemFactory *factory,
            SitListItem              *list_item,
            gpointer                  data)
{
  SitWidget *box;
  SitWidget *label;
  SitWidget *icon;

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  label = sit_label_new (NULL);
  sit_label_set_xalign (SIT_LABEL (label), 0.0);
  sit_box_append (SIT_BOX (box), label);
  icon = g_object_new (SIT_TYPE_IMAGE,
                       "icon-name", "object-select-symbolic",
                       "accessible-role", SIT_ACCESSIBLE_ROLE_PRESENTATION,
                       NULL);
  sit_box_append (SIT_BOX (box), icon);
  sit_list_item_set_child (list_item, box);
}

static void
selected_item_changed (SitDropDown *self,
                       GParamSpec  *pspec,
                       SitListItem *list_item)
{
  SitWidget *box;
  SitWidget *icon;

  box = sit_list_item_get_child (list_item);
  icon = sit_widget_get_last_child (box);

  if (sit_drop_down_get_selected_item (self) == sit_list_item_get_item (list_item))
    sit_widget_set_opacity (icon, 1.0);
  else
    sit_widget_set_opacity (icon, 0.0);
}

static void
root_changed (SitWidget   *box,
              GParamSpec  *pspec,
              SitDropDown *self)
{
  SitWidget *icon;

  icon = sit_widget_get_last_child (box);

  if (sit_widget_get_ancestor (box, SIT_TYPE_POPOVER) == self->popup)
    sit_widget_set_visible (icon, TRUE);
  else
    sit_widget_set_visible (icon, FALSE);
}

static void
bind_item (SitSignalListItemFactory *factory,
           SitListItem              *list_item,
           gpointer                  data)
{
  SitDropDown *self = data;
  gpointer item;
  SitWidget *box;
  SitWidget *label;
  GValue value = G_VALUE_INIT;

  item = sit_list_item_get_item (list_item);
  box = sit_list_item_get_child (list_item);
  label = sit_widget_get_first_child (box);

  if (self->expression &&
      sit_expression_evaluate (self->expression, item, &value))
    {
      sit_label_set_label (SIT_LABEL (label), g_value_get_string (&value));
      g_value_unset (&value);
    }
  else if (SIT_IS_STRING_OBJECT (item))
    {
      const char *string;

      string = sit_string_object_get_string (SIT_STRING_OBJECT (item));
      sit_label_set_label (SIT_LABEL (label), string);
    }
  else
    {
      g_critical ("Either SitDropDown:factory or SitDropDown:expression must be set");
    }

  g_signal_connect (self, "notify::selected-item",
                    G_CALLBACK (selected_item_changed), list_item);
  selected_item_changed (self, NULL, list_item);

  g_signal_connect (box, "notify::root",
                    G_CALLBACK (root_changed), self);
  root_changed (box, NULL, self);
}

static void
unbind_item (SitSignalListItemFactory *factory,
             SitListItem              *list_item,
             gpointer                  data)
{
  SitDropDown *self = data;
  SitWidget *box;

  box = sit_list_item_get_child (list_item);

  g_signal_handlers_disconnect_by_func (self, selected_item_changed, list_item);
  g_signal_handlers_disconnect_by_func (box, root_changed, self);
}

static void
set_default_factory (SitDropDown *self)
{
  SitListItemFactory *factory;

  factory = sit_signal_list_item_factory_new ();

  g_signal_connect (factory, "setup", G_CALLBACK (setup_item), self);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_item), self);
  g_signal_connect (factory, "unbind", G_CALLBACK (unbind_item), self);

  sit_drop_down_set_factory (self, factory);
  self->uses_default_factory = TRUE;

  if (self->uses_default_list_factory)
    sit_drop_down_set_list_factory (self, NULL);

  g_object_unref (factory);
}

static void
sit_drop_down_init (SitDropDown *self)
{
  g_type_ensure (SIT_TYPE_BUILTIN_ICON);
  g_type_ensure (SIT_TYPE_LIST_ITEM_WIDGET);

  sit_widget_init_template (SIT_WIDGET (self));

  self->show_arrow = sit_widget_get_visible (self->arrow);

  set_default_factory (self);

  self->search_match_mode = SIT_STRING_FILTER_MATCH_MODE_PREFIX;
}

/**
 * sit_drop_down_new:
 * @model: (transfer full) (nullable): the model to use
 * @expression: (transfer full) (nullable): the expression to use
 *
 * Creates a new `SitDropDown`.
 *
 * You may want to call [method@Sit.DropDown.set_factory]
 * to set up a way to map its items to widgets.
 *
 * Returns: a new `SitDropDown`
 */
SitWidget *
sit_drop_down_new (GListModel    *model,
                   SitExpression *expression)
{
  SitWidget *self;

  self = g_object_new (SIT_TYPE_DROP_DOWN,
                       "model", model,
                       "expression", expression,
                       NULL);

  /* we're consuming the references */
  g_clear_object (&model);
  g_clear_pointer (&expression, sit_expression_unref);

  return self;
}

/**
 * sit_drop_down_new_from_strings:
 * @strings: (array zero-terminated=1): The strings to put in the dropdown
 *
 * Creates a new `SitDropDown` that is populated with
 * the strings.
 *
 * Returns: a new `SitDropDown`
 */
SitWidget *
sit_drop_down_new_from_strings (const char * const *strings)
{
  return sit_drop_down_new (G_LIST_MODEL (sit_string_list_new (strings)), NULL);
}

/**
 * sit_drop_down_get_model:
 * @self: a `SitDropDown`
 *
 * Gets the model that provides the displayed items.
 *
 * Returns: (nullable) (transfer none): The model in use
 */
GListModel *
sit_drop_down_get_model (SitDropDown *self)
{
  g_return_val_if_fail (SIT_IS_DROP_DOWN (self), NULL);

  return self->model;
}

/**
 * sit_drop_down_set_model:
 * @self: a `SitDropDown`
 * @model: (nullable) (transfer none): the model to use
 *
 * Sets the `GListModel` to use.
 */
void
sit_drop_down_set_model (SitDropDown *self,
                         GListModel  *model)
{
  g_return_if_fail (SIT_IS_DROP_DOWN (self));
  g_return_if_fail (model == NULL || G_IS_LIST_MODEL (model));

  if (!g_set_object (&self->model, model))
    return;

  if (model == NULL)
    {
      sit_list_view_set_model (SIT_LIST_VIEW (self->popup_list), NULL);

      if (self->selection)
        {
          g_signal_handlers_disconnect_by_func (self->selection, selection_changed, self);
          g_signal_handlers_disconnect_by_func (self->selection, selection_item_changed, self);
        }

      g_clear_object (&self->selection);
      g_clear_object (&self->filter_model);
      g_clear_object (&self->popup_selection);
    }
  else
    {
      GListModel *filter_model;
      SitSelectionModel *selection;

      filter_model = G_LIST_MODEL (sit_filter_list_model_new (g_object_ref (model), NULL));
      g_set_object (&self->filter_model, filter_model);

      update_filter (self);

      selection = SIT_SELECTION_MODEL (sit_single_selection_new (filter_model));
      g_set_object (&self->popup_selection, selection);
      sit_list_view_set_model (SIT_LIST_VIEW (self->popup_list), selection);
      g_object_unref (selection);

      selection = SIT_SELECTION_MODEL (sit_single_selection_new (g_object_ref (model)));
      g_set_object (&self->selection, selection);
      g_object_unref (selection);

      g_signal_connect (self->selection, "notify::selected", G_CALLBACK (selection_changed), self);
      g_signal_connect (self->selection, "notify::selected-item", G_CALLBACK (selection_item_changed), self);
      selection_changed (SIT_SINGLE_SELECTION (self->selection), NULL, self);
      selection_item_changed (SIT_SINGLE_SELECTION (self->selection), NULL, self);
    }

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_MODEL]);
}

/**
 * sit_drop_down_get_factory:
 * @self: a `SitDropDown`
 *
 * Gets the factory that's currently used to populate list items.
 *
 * The factory returned by this function is always used for the
 * item in the button. It is also used for items in the popup
 * if [property@Sit.DropDown:list-factory] is not set.
 *
 * Returns: (nullable) (transfer none): The factory in use
 */
SitListItemFactory *
sit_drop_down_get_factory (SitDropDown *self)
{
  g_return_val_if_fail (SIT_IS_DROP_DOWN (self), NULL);

  return self->factory;
}

/**
 * sit_drop_down_set_factory:
 * @self: a `SitDropDown`
 * @factory: (nullable) (transfer none): the factory to use
 *
 * Sets the `SitListItemFactory` to use for populating list items.
 */
void
sit_drop_down_set_factory (SitDropDown        *self,
                           SitListItemFactory *factory)
{
  g_return_if_fail (SIT_IS_DROP_DOWN (self));
  g_return_if_fail (factory == NULL || SIT_LIST_ITEM_FACTORY (factory));

  if (!g_set_object (&self->factory, factory))
    return;

  if (sit_widget_get_root (SIT_WIDGET (self)))
    sit_list_factory_widget_set_factory (SIT_LIST_FACTORY_WIDGET (self->button_item), factory);

  if (self->list_factory == NULL)
    {
      sit_list_view_set_factory (SIT_LIST_VIEW (self->popup_list), factory);
      self->uses_default_list_factory = TRUE;
    }

  self->uses_default_factory = factory != NULL;

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_FACTORY]);
}

/**
 * sit_drop_down_get_header_factory:
 * @self: a `SitDropDown`
 *
 * Gets the factory that's currently used to create header widgets for the popup.
 *
 * Returns: (nullable) (transfer none): The factory in use
 *
 * Since: 4.12
 */
SitListItemFactory *
sit_drop_down_get_header_factory (SitDropDown *self)
{
  g_return_val_if_fail (SIT_IS_DROP_DOWN (self), NULL);

  return self->header_factory;
}

/**
 * sit_drop_down_set_header_factory:
 * @self: a `SitDropDown`
 * @factory: (nullable) (transfer none): the factory to use
 *
 * Sets the `SitListItemFactory` to use for creating header widgets for the popup.
 *
 * Since: 4.12
 */
void
sit_drop_down_set_header_factory (SitDropDown        *self,
                                  SitListItemFactory *factory)
{
  g_return_if_fail (SIT_IS_DROP_DOWN (self));
  g_return_if_fail (factory == NULL || SIT_LIST_ITEM_FACTORY (factory));

  if (!g_set_object (&self->header_factory, factory))
    return;

  sit_list_view_set_header_factory (SIT_LIST_VIEW (self->popup_list), self->header_factory);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_HEADER_FACTORY]);
}

/**
 * sit_drop_down_get_list_factory:
 * @self: a `SitDropDown`
 *
 * Gets the factory that's currently used to populate list items in the popup.
 *
 * Returns: (nullable) (transfer none): The factory in use
 */
SitListItemFactory *
sit_drop_down_get_list_factory (SitDropDown *self)
{
  g_return_val_if_fail (SIT_IS_DROP_DOWN (self), NULL);

  return self->list_factory;
}

/**
 * sit_drop_down_set_list_factory:
 * @self: a `SitDropDown`
 * @factory: (nullable) (transfer none): the factory to use
 *
 * Sets the `SitListItemFactory` to use for populating list items in the popup.
 */
void
sit_drop_down_set_list_factory (SitDropDown        *self,
                                SitListItemFactory *factory)
{
  g_return_if_fail (SIT_IS_DROP_DOWN (self));
  g_return_if_fail (factory == NULL || SIT_LIST_ITEM_FACTORY (factory));

  if (!g_set_object (&self->list_factory, factory))
    return;

  if (self->list_factory != NULL)
    sit_list_view_set_factory (SIT_LIST_VIEW (self->popup_list), self->list_factory);
  else
    sit_list_view_set_factory (SIT_LIST_VIEW (self->popup_list), self->factory);

  self->uses_default_list_factory = factory != NULL;

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_LIST_FACTORY]);
}

/**
 * sit_drop_down_set_selected:
 * @self: a `SitDropDown`
 * @position: the position of the item to select, or %SIT_INVALID_LIST_POSITION
 *
 * Selects the item at the given position.
 */
void
sit_drop_down_set_selected (SitDropDown *self,
                            guint        position)
{
  g_return_if_fail (SIT_IS_DROP_DOWN (self));

  if (self->selection == NULL)
    return;

  if (sit_single_selection_get_selected (SIT_SINGLE_SELECTION (self->selection)) == position)
    return;

  sit_single_selection_set_selected (SIT_SINGLE_SELECTION (self->selection), position);
}

/**
 * sit_drop_down_get_selected:
 * @self: a `SitDropDown`
 *
 * Gets the position of the selected item.
 *
 * Returns: the position of the selected item, or %SIT_INVALID_LIST_POSITION
 *   if no item is selected
 */
guint
sit_drop_down_get_selected (SitDropDown *self)
{
  g_return_val_if_fail (SIT_IS_DROP_DOWN (self), SIT_INVALID_LIST_POSITION);

  if (self->selection == NULL)
    return SIT_INVALID_LIST_POSITION;

  return sit_single_selection_get_selected (SIT_SINGLE_SELECTION (self->selection));
}

/**
 * sit_drop_down_get_selected_item:
 * @self: a `SitDropDown`
 *
 * Gets the selected item. If no item is selected, %NULL is returned.
 *
 * Returns: (transfer none) (type GObject) (nullable): The selected item
 */
gpointer
sit_drop_down_get_selected_item (SitDropDown *self)
{
  g_return_val_if_fail (SIT_IS_DROP_DOWN (self), NULL);

  if (self->selection == NULL)
    return NULL;

  return sit_single_selection_get_selected_item (SIT_SINGLE_SELECTION (self->selection));
}

/**
 * sit_drop_down_set_enable_search:
 * @self: a `SitDropDown`
 * @enable_search: whether to enable search
 *
 * Sets whether a search entry will be shown in the popup that
 * allows to search for items in the list.
 *
 * Note that [property@Sit.DropDown:expression] must be set for
 * search to work.
 */
void
sit_drop_down_set_enable_search (SitDropDown *self,
                                 gboolean     enable_search)
{
  g_return_if_fail (SIT_IS_DROP_DOWN (self));

  enable_search = !!enable_search;

  if (self->enable_search == enable_search)
    return;

  self->enable_search = enable_search;

  sit_editable_set_text (SIT_EDITABLE (self->search_entry), "");
  sit_widget_set_visible (self->search_box, enable_search);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_ENABLE_SEARCH]);
}

/**
 * sit_drop_down_get_enable_search:
 * @self: a `SitDropDown`
 *
 * Returns whether search is enabled.
 *
 * Returns: %TRUE if the popup includes a search entry
 */
gboolean
sit_drop_down_get_enable_search (SitDropDown *self)
{
  g_return_val_if_fail (SIT_IS_DROP_DOWN (self), FALSE);

  return self->enable_search;
}

/**
 * sit_drop_down_set_expression:
 * @self: a `SitDropDown`
 * @expression: (nullable): a `SitExpression`
 *
 * Sets the expression that gets evaluated to obtain strings from items.
 *
 * This is used for search in the popup. The expression must have
 * a value type of %G_TYPE_STRING.
 */
void
sit_drop_down_set_expression (SitDropDown   *self,
                              SitExpression *expression)
{
  g_return_if_fail (SIT_IS_DROP_DOWN (self));
  g_return_if_fail (expression == NULL ||
                    sit_expression_get_value_type (expression) == G_TYPE_STRING);

  if (self->expression == expression)
    return;

  if (self->expression)
    sit_expression_unref (self->expression);
  self->expression = expression;
  if (self->expression)
    sit_expression_ref (self->expression);

  if (self->uses_default_factory)
    set_default_factory (self);

  update_filter (self);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_EXPRESSION]);
}

/**
 * sit_drop_down_get_expression:
 * @self: a `SitDropDown`
 *
 * Gets the expression set that is used to obtain strings from items.
 *
 * See [method@Sit.DropDown.set_expression].
 *
 * Returns: (nullable) (transfer none): a `SitExpression`
 */
SitExpression *
sit_drop_down_get_expression (SitDropDown *self)
{
  g_return_val_if_fail (SIT_IS_DROP_DOWN (self), NULL);

  return self->expression;
}

/**
 * sit_drop_down_set_show_arrow:
 * @self: a `SitDropDown`
 * @show_arrow: whether to show an arrow within the widget
 *
 * Sets whether an arrow will be displayed within the widget.
 *
 * Since: 4.6
 */
void
sit_drop_down_set_show_arrow (SitDropDown *self,
                              gboolean     show_arrow)
{
  g_return_if_fail (SIT_IS_DROP_DOWN (self));

  show_arrow = !!show_arrow;

  if (self->show_arrow == show_arrow)
    return;

  self->show_arrow = show_arrow;

  sit_widget_set_visible (self->arrow, show_arrow);
  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_SHOW_ARROW]);
}

/**
 * sit_drop_down_get_show_arrow:
 * @self: a `SitDropDown`
 *
 * Returns whether to show an arrow within the widget.
 *
 * Returns: %TRUE if an arrow will be shown.
 *
 * Since: 4.6
 */
gboolean
sit_drop_down_get_show_arrow (SitDropDown *self)
{
  g_return_val_if_fail (SIT_IS_DROP_DOWN (self), FALSE);

  return self->show_arrow;
}

/**
 * sit_drop_down_set_search_match_mode:
 * @self: a `SitDropDown`
 * @search_match_mode: the new match mode
 *
 * Sets the match mode for the search filter.
 *
 * Since: 4.12
 */
void
sit_drop_down_set_search_match_mode (SitDropDown *self,
                                     SitStringFilterMatchMode search_match_mode)
{
  g_return_if_fail (SIT_IS_DROP_DOWN (self));

  if (self->search_match_mode == search_match_mode)
    return;

  self->search_match_mode = search_match_mode;

  update_filter (self);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_SEARCH_MATCH_MODE]);
}

/**
 * sit_drop_down_get_search_match_mode:
 * @self: a `SitDropDown`
 *
 * Returns the match mode that the search filter is using.
 *
 * Returns: the match mode of the search filter
 *
 * Since: 4.12
 */
SitStringFilterMatchMode
sit_drop_down_get_search_match_mode (SitDropDown *self)
{
  g_return_val_if_fail (SIT_IS_DROP_DOWN (self), SIT_STRING_FILTER_MATCH_MODE_PREFIX);

  return self->search_match_mode;
}
