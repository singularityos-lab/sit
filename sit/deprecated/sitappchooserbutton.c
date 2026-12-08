/* sitappchooserbutton.c: an app-chooser button
 *
 * Copyright (C) 2010 Red Hat, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public License as
 * published by the Free Software Foundation; either version 2 of the
 * License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Cosimo Cecchi <ccecchi@redhat.com>
 */

/**
 * SitAppChooserButton:
 *
 * The `SitAppChooserButton` lets the user select an application.
 *
 * <picture>
 *   <source srcset="appchooserbutton-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitAppChooserButton" src="appchooserbutton.png">
 * </picture>
 *
 * Initially, a `SitAppChooserButton` selects the first application
 * in its list, which will either be the most-recently used application
 * or, if [property@Sit.AppChooserButton:show-default-item] is %TRUE, the
 * default application.
 *
 * The list of applications shown in a `SitAppChooserButton` includes
 * the recommended applications for the given content type. When
 * [property@Sit.AppChooserButton:show-default-item] is set, the default
 * application is also included. To let the user chooser other applications,
 * you can set the [property@Sit.AppChooserButton:show-dialog-item] property,
 * which allows to open a full [class@Sit.AppChooserDialog].
 *
 * It is possible to add custom items to the list, using
 * [method@Sit.AppChooserButton.append_custom_item]. These items cause
 * the [signal@Sit.AppChooserButton::custom-item-activated] signal to be
 * emitted when they are selected.
 *
 * To track changes in the selected application, use the
 * [signal@Sit.AppChooserButton::changed] signal.
 *
 * ## CSS nodes
 *
 * `SitAppChooserButton` has a single CSS node with the name “appchooserbutton”.
 *
 * Deprecated: 4.10: The application selection widgets should be
 *   implemented according to the design of each platform and/or
 *   application requiring them.
 */
#include "config.h"

#include "sitappchooserbutton.h"

#include "sitappchooser.h"
#include "sitappchooserdialog.h"
#include "sitappchooserprivate.h"
#include "sitcelllayout.h"
#include "sitcellrendererpixbuf.h"
#include "sitcellrenderertext.h"
#include "sitcombobox.h"
#include "sitwidgetprivate.h"
#include "sitdialog.h"
#include <glib/gi18n-lib.h>
#include "sitmarshalers.h"
#include "sitliststore.h"
#include "sitprivate.h"

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

enum {
  PROP_SHOW_DIALOG_ITEM = 1,
  PROP_SHOW_DEFAULT_ITEM,
  PROP_HEADING,
  PROP_MODAL,
  NUM_PROPERTIES,

  PROP_CONTENT_TYPE = NUM_PROPERTIES
};

enum {
  SIGNAL_CHANGED,
  SIGNAL_CUSTOM_ITEM_ACTIVATED,
  ACTIVATE,
  NUM_SIGNALS
};

enum {
  COLUMN_APP_INFO,
  COLUMN_NAME,
  COLUMN_LABEL,
  COLUMN_ICON,
  COLUMN_CUSTOM,
  COLUMN_SEPARATOR,
  NUM_COLUMNS,
};

#define CUSTOM_ITEM_OTHER_APP "gtk-internal-item-other-app"

static void app_chooser_iface_init  (SitAppChooserIface *iface);

static void real_insert_custom_item (SitAppChooserButton *self,
                                     const char          *name,
                                     const char          *label,
                                     GIcon               *icon,
                                     gboolean             custom,
                                     SitTreeIter         *iter);

static void real_insert_separator   (SitAppChooserButton *self,
                                     gboolean             custom,
                                     SitTreeIter         *iter);

static guint signals[NUM_SIGNALS] = { 0, };
static GParamSpec *properties[NUM_PROPERTIES];

typedef struct _SitAppChooserButtonClass   SitAppChooserButtonClass;

struct _SitAppChooserButton {
  SitWidget parent_instance;

  SitWidget *combobox;
  SitListStore *store;

  char *content_type;
  char *heading;
  int last_active;
  gboolean show_dialog_item;
  gboolean show_default_item;
  gboolean modal;

  GHashTable *custom_item_names;
};

struct _SitAppChooserButtonClass {
  SitWidgetClass parent_class;

  void (* changed)               (SitAppChooserButton *self);
  void (* custom_item_activated) (SitAppChooserButton *self,
                                  const char *item_name);
  void (* activate)              (SitAppChooserButton *self);
};

G_DEFINE_TYPE_WITH_CODE (SitAppChooserButton, sit_app_chooser_button, SIT_TYPE_WIDGET,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_APP_CHOOSER,
                                                app_chooser_iface_init));

static gboolean
row_separator_func (SitTreeModel *model,
                    SitTreeIter  *iter,
                    gpointer      user_data)
{
  gboolean separator;

  sit_tree_model_get (model, iter,
                      COLUMN_SEPARATOR, &separator,
                      -1);

  return separator;
}

static void
get_first_iter (SitListStore *store,
                SitTreeIter  *iter)
{
  SitTreeIter iter2;

  if (!sit_tree_model_get_iter_first (SIT_TREE_MODEL (store), iter))
    {
      /* the model is empty, append */
      sit_list_store_append (store, iter);
    }
  else
    {
      sit_list_store_insert_before (store, &iter2, iter);
      *iter = iter2;
    }
}

typedef struct {
  SitAppChooserButton *self;
  GAppInfo *info;
  int active_index;
} SelectAppData;

static void
select_app_data_free (SelectAppData *data)
{
  g_clear_object (&data->self);
  g_clear_object (&data->info);

  g_slice_free (SelectAppData, data);
}

static gboolean
select_application_func_cb (SitTreeModel *model,
                            SitTreePath  *path,
                            SitTreeIter  *iter,
                            gpointer      user_data)
{
  SelectAppData *data = user_data;
  SitAppChooserButton *self = data->self;
  GAppInfo *app_to_match = data->info;
  GAppInfo *app = NULL;
  gboolean custom;
  gboolean result;

  sit_tree_model_get (model, iter,
                      COLUMN_APP_INFO, &app,
                      COLUMN_CUSTOM, &custom,
                      -1);

  /* custom items are always after GAppInfos, so iterating further here
   * is just useless.
   */
  if (custom)
    result = TRUE;
  else if (g_app_info_equal (app, app_to_match))
    {
      sit_combo_box_set_active_iter (SIT_COMBO_BOX (self->combobox), iter);
      result = TRUE;
    }
  else
    result = FALSE;

  g_object_unref (app);

  return result;
}

static void
sit_app_chooser_button_select_application (SitAppChooserButton *self,
                                           GAppInfo            *info)
{
  SelectAppData *data;

  data = g_slice_new0 (SelectAppData);
  data->self = g_object_ref (self);
  data->info = g_object_ref (info);

  sit_tree_model_foreach (SIT_TREE_MODEL (self->store),
                          select_application_func_cb, data);

  select_app_data_free (data);
}

static void
other_application_dialog_response_cb (SitDialog *dialog,
                                      int        response_id,
                                      gpointer   user_data)
{
  SitAppChooserButton *self = user_data;
  GAppInfo *info;

  if (response_id != SIT_RESPONSE_OK)
    {
      /* reset the active item, otherwise we are stuck on
       * 'Other application…'
       */
      sit_combo_box_set_active (SIT_COMBO_BOX (self->combobox), self->last_active);
      sit_window_destroy (SIT_WINDOW (dialog));
      return;
    }

  info = sit_app_chooser_get_app_info (SIT_APP_CHOOSER (dialog));

  sit_window_destroy (SIT_WINDOW (dialog));

  /* refresh the combobox to get the new application */
  sit_app_chooser_refresh (SIT_APP_CHOOSER (self));
  sit_app_chooser_button_select_application (self, info);

  g_object_unref (info);
}

static void
other_application_item_activated_cb (SitAppChooserButton *self)
{
  SitWidget *dialog, *widget;
  SitRoot *root;

  root = sit_widget_get_root (SIT_WIDGET (self));
  dialog = sit_app_chooser_dialog_new_for_content_type (SIT_WINDOW (root),
                                                        SIT_DIALOG_DESTROY_WITH_PARENT,
                                                        self->content_type);
  sit_window_set_modal (SIT_WINDOW (dialog), self->modal | sit_window_get_modal (SIT_WINDOW (root)));
  sit_app_chooser_dialog_set_heading (SIT_APP_CHOOSER_DIALOG (dialog), self->heading);

  widget = sit_app_chooser_dialog_get_widget (SIT_APP_CHOOSER_DIALOG (dialog));
  g_object_set (widget,
                "show-fallback", TRUE,
                "show-other", TRUE,
                NULL);
  sit_widget_show (dialog);

  g_signal_connect (dialog, "response",
                    G_CALLBACK (other_application_dialog_response_cb), self);
}

static void
sit_app_chooser_button_ensure_dialog_item (SitAppChooserButton *self,
                                           SitTreeIter         *prev_iter)
{
  SitTreeIter iter, iter2;

  if (!self->show_dialog_item || !self->content_type)
    return;

  if (prev_iter == NULL)
    sit_list_store_append (self->store, &iter);
  else
    sit_list_store_insert_after (self->store, &iter, prev_iter);

  real_insert_separator (self, FALSE, &iter);
  iter2 = iter;

  sit_list_store_insert_after (self->store, &iter, &iter2);
  real_insert_custom_item (self, CUSTOM_ITEM_OTHER_APP,
                           _("Other app…"), NULL,
                           FALSE, &iter);
}

static void
insert_one_application (SitAppChooserButton *self,
                        GAppInfo            *app,
                        SitTreeIter         *iter)
{
  GIcon *icon;

  icon = g_app_info_get_icon (app);

  if (icon == NULL)
    icon = g_themed_icon_new ("application-x-executable");
  else
    g_object_ref (icon);

  sit_list_store_set (self->store, iter,
                      COLUMN_APP_INFO, app,
                      COLUMN_LABEL, g_app_info_get_name (app),
                      COLUMN_ICON, icon,
                      COLUMN_CUSTOM, FALSE,
                      -1);

  g_object_unref (icon);
}

static void
sit_app_chooser_button_populate (SitAppChooserButton *self)
{
  GList *recommended_apps = NULL, *l;
  GAppInfo *app, *default_app = NULL;
  SitTreeIter iter, iter2;
  gboolean cycled_recommended;

#ifndef G_OS_WIN32
  if (self->content_type)
    recommended_apps = g_app_info_get_recommended_for_type (self->content_type);
#endif
  cycled_recommended = FALSE;

  if (self->show_default_item)
    {
      if (self->content_type)
        default_app = g_app_info_get_default_for_type (self->content_type, FALSE);

      if (default_app != NULL)
        {
          get_first_iter (self->store, &iter);
          cycled_recommended = TRUE;

          insert_one_application (self, default_app, &iter);

          g_object_unref (default_app);
        }
    }

  for (l = recommended_apps; l != NULL; l = l->next)
    {
      app = l->data;

      if (default_app != NULL && g_app_info_equal (app, default_app))
        continue;

      if (cycled_recommended)
        {
          sit_list_store_insert_after (self->store, &iter2, &iter);
          iter = iter2;
        }
      else
        {
          get_first_iter (self->store, &iter);
          cycled_recommended = TRUE;
        }

      insert_one_application (self, app, &iter);
    }

  if (recommended_apps != NULL)
    g_list_free_full (recommended_apps, g_object_unref);

  if (!cycled_recommended)
    sit_app_chooser_button_ensure_dialog_item (self, NULL);
  else
    sit_app_chooser_button_ensure_dialog_item (self, &iter);

  sit_combo_box_set_active (SIT_COMBO_BOX (self->combobox), 0);
}

static void
sit_app_chooser_button_build_ui (SitAppChooserButton *self)
{
  SitCellRenderer *cell;
  SitCellArea *area;

  sit_combo_box_set_model (SIT_COMBO_BOX (self->combobox),
                           SIT_TREE_MODEL (self->store));

  area = sit_cell_layout_get_area (SIT_CELL_LAYOUT (self->combobox));

  sit_combo_box_set_row_separator_func (SIT_COMBO_BOX (self->combobox),
                                        row_separator_func, NULL, NULL);

  cell = sit_cell_renderer_pixbuf_new ();
  sit_cell_area_add_with_properties (area, cell,
                                     "align", FALSE,
                                     "expand", FALSE,
                                     "fixed-size", FALSE,
                                     NULL);
  sit_cell_layout_set_attributes (SIT_CELL_LAYOUT (self->combobox), cell,
                                  "gicon", COLUMN_ICON,
                                  NULL);

  cell = sit_cell_renderer_text_new ();
  sit_cell_area_add_with_properties (area, cell,
                                     "align", FALSE,
                                     "expand", TRUE,
                                     NULL);
  sit_cell_layout_set_attributes (SIT_CELL_LAYOUT (self->combobox), cell,
                                  "text", COLUMN_LABEL,
                                  NULL);

  sit_app_chooser_button_populate (self);
}

static void
sit_app_chooser_button_remove_non_custom (SitAppChooserButton *self)
{
  SitTreeModel *model;
  SitTreeIter iter;
  gboolean custom, res;

  model = SIT_TREE_MODEL (self->store);

  if (!sit_tree_model_get_iter_first (model, &iter))
    return;

  do {
    sit_tree_model_get (model, &iter,
                        COLUMN_CUSTOM, &custom,
                        -1);
    if (custom)
      res = sit_tree_model_iter_next (model, &iter);
    else
      res = sit_list_store_remove (SIT_LIST_STORE (model), &iter);
  } while (res);
}

static void
sit_app_chooser_button_changed (SitComboBox *object,
                                gpointer     user_data)
{
  SitAppChooserButton *self = user_data;
  SitTreeIter iter;
  char *name = NULL;
  gboolean custom;
  GQuark name_quark;

  if (!sit_combo_box_get_active_iter (object, &iter))
    return;

  sit_tree_model_get (SIT_TREE_MODEL (self->store), &iter,
                      COLUMN_NAME, &name,
                      COLUMN_CUSTOM, &custom,
                      -1);

  if (name != NULL)
    {
      if (custom)
        {
          name_quark = g_quark_from_string (name);
          g_signal_emit (self, signals[SIGNAL_CUSTOM_ITEM_ACTIVATED], name_quark, name);
          self->last_active = sit_combo_box_get_active (object);
        }
      else
        {
          /* trigger the dialog internally */
          other_application_item_activated_cb (self);
        }

      g_free (name);
    }
  else
    self->last_active = sit_combo_box_get_active (object);

  g_signal_emit (self, signals[SIGNAL_CHANGED], 0);
}

static void
sit_app_chooser_button_refresh (SitAppChooser *object)
{
  SitAppChooserButton *self = SIT_APP_CHOOSER_BUTTON (object);

  sit_app_chooser_button_remove_non_custom (self);
  sit_app_chooser_button_populate (self);
}

static GAppInfo *
sit_app_chooser_button_get_app_info (SitAppChooser *object)
{
  SitAppChooserButton *self = SIT_APP_CHOOSER_BUTTON (object);
  SitTreeIter iter;
  GAppInfo *info;

  if (!sit_combo_box_get_active_iter (SIT_COMBO_BOX (self->combobox), &iter))
    return NULL;

  sit_tree_model_get (SIT_TREE_MODEL (self->store), &iter,
                      COLUMN_APP_INFO, &info,
                      -1);

  return info;
}

static void
sit_app_chooser_button_constructed (GObject *obj)
{
  SitAppChooserButton *self = SIT_APP_CHOOSER_BUTTON (obj);

  if (G_OBJECT_CLASS (sit_app_chooser_button_parent_class)->constructed != NULL)
    G_OBJECT_CLASS (sit_app_chooser_button_parent_class)->constructed (obj);

  sit_app_chooser_button_build_ui (self);
}

static void
sit_app_chooser_button_set_property (GObject      *obj,
                                     guint         property_id,
                                     const GValue *value,
                                     GParamSpec   *pspec)
{
  SitAppChooserButton *self = SIT_APP_CHOOSER_BUTTON (obj);

  switch (property_id)
    {
    case PROP_CONTENT_TYPE:
      self->content_type = g_value_dup_string (value);
      break;
    case PROP_SHOW_DIALOG_ITEM:
      sit_app_chooser_button_set_show_dialog_item (self, g_value_get_boolean (value));
      break;
    case PROP_SHOW_DEFAULT_ITEM:
      sit_app_chooser_button_set_show_default_item (self, g_value_get_boolean (value));
      break;
    case PROP_HEADING:
      sit_app_chooser_button_set_heading (self, g_value_get_string (value));
      break;
    case PROP_MODAL:
      sit_app_chooser_button_set_modal (self, g_value_get_boolean (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (obj, property_id, pspec);
      break;
    }
}

static void
sit_app_chooser_button_get_property (GObject    *obj,
                                     guint       property_id,
                                     GValue     *value,
                                     GParamSpec *pspec)
{
  SitAppChooserButton *self = SIT_APP_CHOOSER_BUTTON (obj);

  switch (property_id)
    {
    case PROP_CONTENT_TYPE:
      g_value_set_string (value, self->content_type);
      break;
    case PROP_SHOW_DIALOG_ITEM:
      g_value_set_boolean (value, self->show_dialog_item);
      break;
    case PROP_SHOW_DEFAULT_ITEM:
      g_value_set_boolean (value, self->show_default_item);
      break;
    case PROP_HEADING:
      g_value_set_string (value, self->heading);
      break;
    case PROP_MODAL:
      g_value_set_boolean (value, self->modal);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (obj, property_id, pspec);
      break;
    }
}

static void
sit_app_chooser_button_finalize (GObject *obj)
{
  SitAppChooserButton *self = SIT_APP_CHOOSER_BUTTON (obj);

  g_hash_table_destroy (self->custom_item_names);
  g_free (self->content_type);
  g_free (self->heading);
  g_object_unref (self->store);
  sit_widget_unparent (self->combobox);

  G_OBJECT_CLASS (sit_app_chooser_button_parent_class)->finalize (obj);
}

static void
sit_app_chooser_button_measure (SitWidget       *widget,
                                SitOrientation  orientation,
                                int             for_size,
                                int            *minimum,
                                int            *natural,
                                int            *minimum_baseline,
                                int            *natural_baseline)
{
  SitAppChooserButton *self = SIT_APP_CHOOSER_BUTTON (widget);

  sit_widget_measure (self->combobox, orientation, for_size,
                      minimum, natural,
                      minimum_baseline, natural_baseline);
}

static void
sit_app_chooser_button_size_allocate (SitWidget *widget,
                                      int        width,
                                      int        height,
                                      int        baseline)
{
  SitAppChooserButton *self = SIT_APP_CHOOSER_BUTTON (widget);

  sit_widget_size_allocate (self->combobox, &(SitAllocation){0, 0, width, height}, baseline);
}

static void
app_chooser_iface_init (SitAppChooserIface *iface)
{
  iface->get_app_info = sit_app_chooser_button_get_app_info;
  iface->refresh = sit_app_chooser_button_refresh;
}

static void
sit_app_chooser_button_activate (SitAppChooserButton *self)
{
  sit_widget_activate (self->combobox);
}

static void
sit_app_chooser_button_class_init (SitAppChooserButtonClass *klass)
{
  GObjectClass *oclass = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  oclass->set_property = sit_app_chooser_button_set_property;
  oclass->get_property = sit_app_chooser_button_get_property;
  oclass->finalize = sit_app_chooser_button_finalize;
  oclass->constructed = sit_app_chooser_button_constructed;

  widget_class->measure = sit_app_chooser_button_measure;
  widget_class->size_allocate = sit_app_chooser_button_size_allocate;
  widget_class->grab_focus = sit_widget_grab_focus_child;
  widget_class->focus = sit_widget_focus_child;

  klass->activate = sit_app_chooser_button_activate;

  g_object_class_override_property (oclass, PROP_CONTENT_TYPE, "content-type");

  /**
   * SitAppChooserButton:show-dialog-item:
   *
   * Determines whether the dropdown menu shows an item to open
   * a `SitAppChooserDialog`.
   */
  properties[PROP_SHOW_DIALOG_ITEM] =
    g_param_spec_boolean ("show-dialog-item", NULL, NULL,
                          FALSE,
                          G_PARAM_READWRITE|G_PARAM_CONSTRUCT|G_PARAM_STATIC_STRINGS|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitAppChooserButton:show-default-item:
   *
   * Determines whether the dropdown menu shows the default application
   * on top for the provided content type.
   */
  properties[PROP_SHOW_DEFAULT_ITEM] =
    g_param_spec_boolean ("show-default-item", NULL, NULL,
                          FALSE,
                          G_PARAM_READWRITE|G_PARAM_CONSTRUCT|G_PARAM_STATIC_STRINGS|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitAppChooserButton:heading:
   *
   * The text to show at the top of the dialog that can be
   * opened from the button.
   *
   * The string may contain Pango markup.
   */
  properties[PROP_HEADING] =
    g_param_spec_string ("heading", NULL, NULL,
                         NULL,
                         G_PARAM_READWRITE|G_PARAM_STATIC_STRINGS|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitAppChooserButton:modal:
   *
   * Whether the app chooser dialog should be modal.
   */
  properties[PROP_MODAL] =
    g_param_spec_boolean ("modal", NULL, NULL,
                          TRUE,
                          G_PARAM_READWRITE|G_PARAM_CONSTRUCT|G_PARAM_STATIC_STRINGS|G_PARAM_EXPLICIT_NOTIFY);
  g_object_class_install_properties (oclass, NUM_PROPERTIES, properties);

  /**
   * SitAppChooserButton::changed:
   * @self: the object which received the signal
   *
   * Emitted when the active application changes.
   */
  signals[SIGNAL_CHANGED] =
    g_signal_new (I_("changed"),
                  G_OBJECT_CLASS_TYPE (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitAppChooserButtonClass, changed),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);


  /**
   * SitAppChooserButton::custom-item-activated:
   * @self: the object which received the signal
   * @item_name: the name of the activated item
   *
   * Emitted when a custom item is activated.
   *
   * Use [method@Sit.AppChooserButton.append_custom_item],
   * to add custom items.
   */
  signals[SIGNAL_CUSTOM_ITEM_ACTIVATED] =
    g_signal_new (I_("custom-item-activated"),
                  SIT_TYPE_APP_CHOOSER_BUTTON,
                  G_SIGNAL_RUN_FIRST | G_SIGNAL_DETAILED,
                  G_STRUCT_OFFSET (SitAppChooserButtonClass, custom_item_activated),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE,
                  1, G_TYPE_STRING);

  /**
   * SitAppChooserButton::activate:
   * @widget: the object which received the signal.
   *
   * Emitted to when the button is activated.
   *
   * The `::activate` signal on `SitAppChooserButton` is an action signal and
   * emitting it causes the button to pop up its dialog.
   *
   * Since: 4.4
   */
  signals[ACTIVATE] =
      g_signal_new (I_ ("activate"),
                    G_OBJECT_CLASS_TYPE (oclass),
                    G_SIGNAL_RUN_FIRST | G_SIGNAL_ACTION,
                    G_STRUCT_OFFSET (SitAppChooserButtonClass, activate),
                    NULL, NULL,
                    NULL,
                    G_TYPE_NONE, 0);

  sit_widget_class_set_activate_signal (widget_class, signals[ACTIVATE]);


  sit_widget_class_set_css_name (widget_class, I_("appchooserbutton"));
}

static void
sit_app_chooser_button_init (SitAppChooserButton *self)
{
  self->modal = TRUE;

  self->custom_item_names = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, NULL);
  self->store = sit_list_store_new (NUM_COLUMNS,
                                    G_TYPE_APP_INFO,
                                    G_TYPE_STRING, /* name */
                                    G_TYPE_STRING, /* label */
                                    G_TYPE_ICON,
                                    G_TYPE_BOOLEAN, /* separator */
                                    G_TYPE_BOOLEAN); /* custom */
  self->combobox = sit_combo_box_new_with_model (SIT_TREE_MODEL (self->store));
  sit_widget_set_parent (self->combobox, SIT_WIDGET (self));

  g_signal_connect (self->combobox, "changed",
                    G_CALLBACK (sit_app_chooser_button_changed), self);
}

static gboolean
app_chooser_button_iter_from_custom_name (SitAppChooserButton *self,
                                          const char          *name,
                                          SitTreeIter         *set_me)
{
  SitTreeIter iter;
  char *custom_name = NULL;

  if (!sit_tree_model_get_iter_first (SIT_TREE_MODEL (self->store), &iter))
    return FALSE;

  do {
    sit_tree_model_get (SIT_TREE_MODEL (self->store), &iter,
                        COLUMN_NAME, &custom_name,
                        -1);

    if (g_strcmp0 (custom_name, name) == 0)
      {
        g_free (custom_name);
        *set_me = iter;

        return TRUE;
      }

    g_free (custom_name);
  } while (sit_tree_model_iter_next (SIT_TREE_MODEL (self->store), &iter));

  return FALSE;
}

static void
real_insert_custom_item (SitAppChooserButton *self,
                         const char          *name,
                         const char          *label,
                         GIcon               *icon,
                         gboolean             custom,
                         SitTreeIter         *iter)
{
  if (custom)
    {
      if (g_hash_table_lookup (self->custom_item_names, name) != NULL)
        {
          g_warning ("Attempting to add custom item %s to SitAppChooserButton, "
                     "when there's already an item with the same name", name);
          return;
        }

      g_hash_table_insert (self->custom_item_names,
                           g_strdup (name), GINT_TO_POINTER (1));
    }

  sit_list_store_set (self->store, iter,
                      COLUMN_NAME, name,
                      COLUMN_LABEL, label,
                      COLUMN_ICON, icon,
                      COLUMN_CUSTOM, custom,
                      COLUMN_SEPARATOR, FALSE,
                      -1);
}

static void
real_insert_separator (SitAppChooserButton *self,
                       gboolean             custom,
                       SitTreeIter         *iter)
{
  sit_list_store_set (self->store, iter,
                      COLUMN_CUSTOM, custom,
                      COLUMN_SEPARATOR, TRUE,
                      -1);
}

/**
 * sit_app_chooser_button_new:
 * @content_type: the content type to show applications for
 *
 * Creates a new `SitAppChooserButton` for applications
 * that can handle content of the given type.
 *
 * Returns: a newly created `SitAppChooserButton`
 *
 * Deprecated: 4.10: This widget will be removed in GTK 5
 */
SitWidget *
sit_app_chooser_button_new (const char *content_type)
{
  g_return_val_if_fail (content_type != NULL, NULL);

  return g_object_new (SIT_TYPE_APP_CHOOSER_BUTTON,
                       "content-type", content_type,
                       NULL);
}

/**
 * sit_app_chooser_button_append_separator:
 * @self: a `SitAppChooserButton`
 *
 * Appends a separator to the list of applications that is shown
 * in the popup.
 *
 * Deprecated: 4.10: This widget will be removed in GTK 5
 */
void
sit_app_chooser_button_append_separator (SitAppChooserButton *self)
{
  SitTreeIter iter;

  g_return_if_fail (SIT_IS_APP_CHOOSER_BUTTON (self));

  sit_list_store_append (self->store, &iter);
  real_insert_separator (self, TRUE, &iter);
}

/**
 * sit_app_chooser_button_append_custom_item:
 * @self: a `SitAppChooserButton`
 * @name: the name of the custom item
 * @label: the label for the custom item
 * @icon: the icon for the custom item
 *
 * Appends a custom item to the list of applications that is shown
 * in the popup.
 *
 * The item name must be unique per-widget. Clients can use the
 * provided name as a detail for the
 * [signal@Sit.AppChooserButton::custom-item-activated] signal, to add a
 * callback for the activation of a particular custom item in the list.
 *
 * See also [method@Sit.AppChooserButton.append_separator].
 *
 * Deprecated: 4.10: This widget will be removed in GTK 5
 */
void
sit_app_chooser_button_append_custom_item (SitAppChooserButton *self,
                                           const char          *name,
                                           const char          *label,
                                           GIcon               *icon)
{
  SitTreeIter iter;

  g_return_if_fail (SIT_IS_APP_CHOOSER_BUTTON (self));
  g_return_if_fail (name != NULL);

  sit_list_store_append (self->store, &iter);
  real_insert_custom_item (self, name, label, icon, TRUE, &iter);
}

/**
 * sit_app_chooser_button_set_active_custom_item:
 * @self: a `SitAppChooserButton`
 * @name: the name of the custom item
 *
 * Selects a custom item.
 *
 * See [method@Sit.AppChooserButton.append_custom_item].
 *
 * Use [method@Sit.AppChooser.refresh] to bring the selection
 * to its initial state.
 *
 * Deprecated: 4.10: This widget will be removed in GTK 5
 */
void
sit_app_chooser_button_set_active_custom_item (SitAppChooserButton *self,
                                               const char          *name)
{
  SitTreeIter iter;

  g_return_if_fail (SIT_IS_APP_CHOOSER_BUTTON (self));
  g_return_if_fail (name != NULL);

  if (!g_hash_table_contains (self->custom_item_names, name) ||
      !app_chooser_button_iter_from_custom_name (self, name, &iter))
    {
      g_warning ("Can't find the item named %s in the app chooser.", name);
      return;
    }

  sit_combo_box_set_active_iter (SIT_COMBO_BOX (self->combobox), &iter);
}

/**
 * sit_app_chooser_button_get_show_dialog_item:
 * @self: a `SitAppChooserButton`
 *
 * Returns whether the dropdown menu shows an item
 * for a `SitAppChooserDialog`.
 *
 * Returns: the value of [property@Sit.AppChooserButton:show-dialog-item]
 *
 * Deprecated: 4.10: This widget will be removed in GTK 5
 */
gboolean
sit_app_chooser_button_get_show_dialog_item (SitAppChooserButton *self)
{
  g_return_val_if_fail (SIT_IS_APP_CHOOSER_BUTTON (self), FALSE);

  return self->show_dialog_item;
}

/**
 * sit_app_chooser_button_set_show_dialog_item:
 * @self: a `SitAppChooserButton`
 * @setting: the new value for [property@Sit.AppChooserButton:show-dialog-item]
 *
 * Sets whether the dropdown menu of this button should show an
 * entry to trigger a `SitAppChooserDialog`.
 *
 * Deprecated: 4.10: This widget will be removed in GTK 5
 */
void
sit_app_chooser_button_set_show_dialog_item (SitAppChooserButton *self,
                                             gboolean             setting)
{
  if (self->show_dialog_item != setting)
    {
      self->show_dialog_item = setting;

      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_SHOW_DIALOG_ITEM]);

      sit_app_chooser_refresh (SIT_APP_CHOOSER (self));
    }
}

/**
 * sit_app_chooser_button_get_show_default_item:
 * @self: a `SitAppChooserButton`
 *
 * Returns whether the dropdown menu should show the default
 * application at the top.
 *
 * Returns: the value of [property@Sit.AppChooserButton:show-default-item]
 *
 * Deprecated: 4.10: This widget will be removed in GTK 5
 */
gboolean
sit_app_chooser_button_get_show_default_item (SitAppChooserButton *self)
{
  g_return_val_if_fail (SIT_IS_APP_CHOOSER_BUTTON (self), FALSE);

  return self->show_default_item;
}

/**
 * sit_app_chooser_button_set_show_default_item:
 * @self: a `SitAppChooserButton`
 * @setting: the new value for [property@Sit.AppChooserButton:show-default-item]
 *
 * Sets whether the dropdown menu of this button should show the
 * default application for the given content type at top.
 *
 * Deprecated: 4.10: This widget will be removed in GTK 5
 */
void
sit_app_chooser_button_set_show_default_item (SitAppChooserButton *self,
                                              gboolean             setting)
{
  g_return_if_fail (SIT_IS_APP_CHOOSER_BUTTON (self));

  if (self->show_default_item != setting)
    {
      self->show_default_item = setting;

      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_SHOW_DEFAULT_ITEM]);

      sit_app_chooser_refresh (SIT_APP_CHOOSER (self));
    }
}

/**
 * sit_app_chooser_button_set_heading:
 * @self: a `SitAppChooserButton`
 * @heading: a string containing Pango markup
 *
 * Sets the text to display at the top of the dialog.
 *
 * If the heading is not set, the dialog displays a default text.
 *
 * Deprecated: 4.10: This widget will be removed in GTK 5
 */
void
sit_app_chooser_button_set_heading (SitAppChooserButton *self,
                                    const char          *heading)
{
  g_return_if_fail (SIT_IS_APP_CHOOSER_BUTTON (self));

  g_free (self->heading);
  self->heading = g_strdup (heading);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_HEADING]);
}

/**
 * sit_app_chooser_button_get_heading:
 * @self: a `SitAppChooserButton`
 *
 * Returns the text to display at the top of the dialog.
 *
 * Returns: (nullable): the text to display at the top of the dialog,
 *   or %NULL, in which case a default text is displayed
 *
 * Deprecated: 4.10: This widget will be removed in GTK 5
 */
const char *
sit_app_chooser_button_get_heading (SitAppChooserButton *self)
{
  g_return_val_if_fail (SIT_IS_APP_CHOOSER_BUTTON (self), NULL);

  return self->heading;
}

/**
 * sit_app_chooser_button_set_modal:
 * @self: a `SitAppChooserButton`
 * @modal: %TRUE to make the dialog modal
 *
 * Sets whether the dialog should be modal.
 *
 * Deprecated: 4.10: This widget will be removed in GTK 5
 */
void
sit_app_chooser_button_set_modal (SitAppChooserButton *self,
                                  gboolean             modal)
{
  g_return_if_fail (SIT_IS_APP_CHOOSER_BUTTON (self));

  if (self->modal == modal)
    return;

  self->modal = modal;

  g_object_notify (G_OBJECT (self), "modal");
}

/**
 * sit_app_chooser_button_get_modal:
 * @self: a `SitAppChooserButton`
 *
 * Gets whether the dialog is modal.
 *
 * Returns: %TRUE if the dialog is modal
 *
 * Deprecated: 4.10: This widget will be removed in GTK 5
 */
gboolean
sit_app_chooser_button_get_modal (SitAppChooserButton *self)
{
  g_return_val_if_fail (SIT_IS_APP_CHOOSER_BUTTON (self), FALSE);

  return self->modal;
}

