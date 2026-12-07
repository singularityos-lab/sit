/* simple.c
 * Copyright (C) 2017  Red Hat, Inc
 * Author: Benjamin Otte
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
#include <sit/sit.h>


#define STRING_TYPE_HOLDER (string_holder_get_type ())
G_DECLARE_FINAL_TYPE (StringHolder, string_holder, STRING, HOLDER, GObject)

struct _StringHolder {
  GObject parent_instance;
  char *title;
  char *icon;
  char *description;
};

G_DEFINE_TYPE (StringHolder, string_holder, G_TYPE_OBJECT);

static void
string_holder_init (StringHolder *holder)
{
}

static void
string_holder_finalize (GObject *object)
{
  StringHolder *holder = STRING_HOLDER (object);

  g_free (holder->title);
  g_free (holder->icon);
  g_free (holder->description);

  G_OBJECT_CLASS (string_holder_parent_class)->finalize (object);
}

static void
string_holder_class_init (StringHolderClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);

  object_class->finalize = string_holder_finalize;
}

static StringHolder *
string_holder_new (const char *title, const char *icon, const char *description)
{
  StringHolder *holder = g_object_new (STRING_TYPE_HOLDER, NULL);
  holder->title = g_strdup (title);
  holder->icon = g_strdup (icon);
  holder->description = g_strdup (description);
  return holder;
}

static void
strings_setup_item_single_line (SitSignalListItemFactory *factory,
                                SitListItem              *item)
{
  SitWidget *box, *image, *title;

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);

  image = sit_image_new ();
  title = sit_label_new ("");
  sit_label_set_xalign (SIT_LABEL (title), 0.0);

  sit_box_append (SIT_BOX (box), image);
  sit_box_append (SIT_BOX (box), title);

  g_object_set_data (G_OBJECT (item), "title", title);
  g_object_set_data (G_OBJECT (item), "image", image);

  sit_list_item_set_child (item, box);
}

static void
strings_setup_item_full (SitSignalListItemFactory *factory,
                         SitListItem              *item)
{
  SitWidget *box, *box2, *image, *title, *description;

  image = sit_image_new ();
  title = sit_label_new ("");
  sit_label_set_xalign (SIT_LABEL (title), 0.0);
  description = sit_label_new ("");
  sit_label_set_xalign (SIT_LABEL (description), 0.0);
  sit_widget_add_css_class (description, "dim-label");

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);
  box2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 2);

  sit_box_append (SIT_BOX (box), image);
  sit_box_append (SIT_BOX (box), box2);
  sit_box_append (SIT_BOX (box2), title);
  sit_box_append (SIT_BOX (box2), description);

  g_object_set_data (G_OBJECT (item), "title", title);
  g_object_set_data (G_OBJECT (item), "image", image);
  g_object_set_data (G_OBJECT (item), "description", description);

  sit_list_item_set_child (item, box);
}

static void
strings_bind_item (SitSignalListItemFactory *factory,
                    SitListItem              *item)
{
  SitWidget *image, *title, *description;
  StringHolder *holder;

  holder = sit_list_item_get_item (item);

  title = g_object_get_data (G_OBJECT (item), "title");
  image = g_object_get_data (G_OBJECT (item), "image");
  description = g_object_get_data (G_OBJECT (item), "description");

  sit_label_set_label (SIT_LABEL (title), holder->title);
  if (image)
    {
      sit_image_set_from_icon_name (SIT_IMAGE (image), holder->icon);
      sit_widget_set_visible (image, holder->icon != NULL);
    }
  if (description)
    {
      sit_label_set_label (SIT_LABEL (description), holder->description);
      sit_widget_set_visible (description , holder->description != NULL);        
    }
}

static SitListItemFactory *
strings_factory_new (gboolean full)
{
  SitListItemFactory *factory;

  factory = sit_signal_list_item_factory_new ();
  if (full)
    g_signal_connect (factory, "setup", G_CALLBACK (strings_setup_item_full), NULL);
  else
    g_signal_connect (factory, "setup", G_CALLBACK (strings_setup_item_single_line), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (strings_bind_item), NULL);

  return factory;
}

static GListModel *
strings_model_new (const char *const *titles,
                   const char *const *icons,
                   const char *const *descriptions)
{
  GListStore *store;
  int i;

  store = g_list_store_new (STRING_TYPE_HOLDER);
  for (i = 0; titles[i]; i++)
    {
      StringHolder *holder = string_holder_new (titles[i],
                                                icons ? icons[i] : NULL,
                                                descriptions ? descriptions[i] : NULL);
      g_list_store_append (store, holder);
      g_object_unref (holder);
    }

  return G_LIST_MODEL (store);
}

static SitWidget *
drop_down_new_from_strings (const char *const *titles,
                            const char *const *icons,
                            const char *const *descriptions)
{
  SitWidget *widget;
  GListModel *model;
  SitListItemFactory *factory;
  SitListItemFactory *list_factory;

  g_return_val_if_fail (titles != NULL, NULL);
  g_return_val_if_fail (icons == NULL || g_strv_length ((char **)icons) == g_strv_length ((char **)titles), NULL);
  g_return_val_if_fail (descriptions == NULL || g_strv_length ((char **)icons) == g_strv_length ((char **)descriptions), NULL);

  model = strings_model_new (titles, icons, descriptions);
  factory = strings_factory_new (FALSE);
  if (icons != NULL || descriptions != NULL)
    list_factory = strings_factory_new (TRUE);
  else
    list_factory = NULL;

  widget = g_object_new (SIT_TYPE_DROP_DOWN,
                         "model", model,
                         "factory", factory,
                         "list-factory", list_factory,
                         NULL);

  g_object_unref (model);
  g_object_unref (factory);
  if (list_factory)
    g_object_unref (list_factory);

  return widget;
}

static char *
get_family_name (gpointer item)
{
  return g_strdup (pango_font_family_get_name (PANGO_FONT_FAMILY (item)));
}

static char *
get_title (gpointer item)
{
  return g_strdup (STRING_HOLDER (item)->title);
}

static gboolean
quit_cb (SitWindow *window,
         gpointer   data)
{
  *((gboolean*)data) = TRUE;

  g_main_context_wakeup (NULL);

  return TRUE;
}

#define SIT_TYPE_STRING_PAIR (sit_string_pair_get_type ())
G_DECLARE_FINAL_TYPE (SitStringPair, sit_string_pair, SIT, STRING_PAIR, GObject)

struct _SitStringPair {
  GObject parent_instance;
  char *id;
  char *string;
};

enum {
  PROP_ID = 1,
  PROP_STRING,
  PROP_NUM_PROPERTIES
};

G_DEFINE_TYPE (SitStringPair, sit_string_pair, G_TYPE_OBJECT);

static void
sit_string_pair_init (SitStringPair *pair)
{
}

static void
sit_string_pair_finalize (GObject *object)
{
  SitStringPair *pair = SIT_STRING_PAIR (object);

  g_free (pair->id);
  g_free (pair->string);

  G_OBJECT_CLASS (sit_string_pair_parent_class)->finalize (object);
}

static void
sit_string_pair_set_property (GObject      *object,
                              guint         property_id,
                              const GValue *value,
                              GParamSpec   *pspec)
{
  SitStringPair *pair = SIT_STRING_PAIR (object);

  switch (property_id)
    {
    case PROP_STRING:
      g_free (pair->string);
      pair->string = g_value_dup_string (value);
      break;

    case PROP_ID:
      g_free (pair->id);
      pair->id = g_value_dup_string (value);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_string_pair_get_property (GObject      *object,
                              guint         property_id,
                              GValue       *value,
                              GParamSpec   *pspec)
{
  SitStringPair *pair = SIT_STRING_PAIR (object);

  switch (property_id)
    {
    case PROP_STRING:
      g_value_set_string (value, pair->string);
      break;

    case PROP_ID:
      g_value_set_string (value, pair->id);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_string_pair_class_init (SitStringPairClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  GParamSpec *pspec;

  object_class->finalize = sit_string_pair_finalize;
  object_class->set_property = sit_string_pair_set_property;
  object_class->get_property = sit_string_pair_get_property;

  pspec = g_param_spec_string ("string", "String", "String",
                               NULL,
                               G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  g_object_class_install_property (object_class, PROP_STRING, pspec);

  pspec = g_param_spec_string ("id", "ID", "ID",
                               NULL,
                               G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  g_object_class_install_property (object_class, PROP_ID, pspec);
}

static SitStringPair *
sit_string_pair_new (const char *id,
                     const char *string)
{
  return g_object_new (SIT_TYPE_STRING_PAIR,
                       "id", id,
                       "string", string,
                       NULL);
}

static const char *
sit_string_pair_get_string (SitStringPair *pair)
{
  return pair->string;
}

static const char *
sit_string_pair_get_id (SitStringPair *pair)
{
  return pair->id;
}

static void
setup_no_item (SitSignalListItemFactory *factory,
               SitListItem              *item)
{
}

static void
setup_list_item (SitSignalListItemFactory *factory,
                 SitListItem              *item)
{
  SitWidget *label;

  label = sit_label_new ("");
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_list_item_set_child (item, label);
}

static void
bind_list_item (SitSignalListItemFactory *factory,
                SitListItem              *item)
{
  SitStringPair *pair;
  SitWidget *label;

  pair = sit_list_item_get_item (item);
  label = sit_list_item_get_child (item);

  sit_label_set_text (SIT_LABEL (label), sit_string_pair_get_string (pair));
}

static void
selected_changed (SitDropDown *dropdown,
                  GParamSpec *pspec,
                  gpointer data)
{
  GListModel *model;
  guint selected;
  SitStringPair *pair;

  model = sit_drop_down_get_model (dropdown);
  selected = sit_drop_down_get_selected (dropdown);

  pair = g_list_model_get_item (model, selected);

  g_print ("selected %s\n", sit_string_pair_get_id (pair));

  g_object_unref (pair);
}

static void
selected_changed2 (SitDropDown *dropdown,
                   GParamSpec *pspec,
                   gpointer data)
{
  GListModel *model;
  guint selected;
  SitStringPair *pair;
  SitWidget *entry = data;

  model = sit_drop_down_get_model (dropdown);
  selected = sit_drop_down_get_selected (dropdown);

  pair = g_list_model_get_item (model, selected);

  sit_editable_set_text (SIT_EDITABLE (entry), sit_string_pair_get_string (pair));

  g_object_unref (pair);
}

int
main (int argc, char *argv[])
{
  SitWidget *window, *button, *box, *spin, *check;
  GListModel *model;
  SitExpression *expression;
  const char * const times[] = { "1 minute", "2 minutes", "5 minutes", "20 minutes", NULL };
  const char * const many_times[] = {
    "1 minute", "2 minutes", "5 minutes", "10 minutes", "15 minutes", "20 minutes",
    "25 minutes", "30 minutes", "35 minutes", "40 minutes", "45 minutes", "50 minutes",
    "55 minutes", "1 hour", "2 hours", "3 hours", "5 hours", "6 hours", "7 hours",
    "8 hours", "9 hours", "10 hours", "11 hours", "12 hours", NULL
  };
  const char * const device_titles[] = { "Digital Output", "Headphones", "Digital Output", "Analog Output", NULL };
  const char * const device_icons[] = {  "audio-card-symbolic", "audio-headphones-symbolic", "audio-card-symbolic", "audio-card-symbolic", NULL };
  const char * const device_descriptions[] = {
    "Built-in Audio", "Built-in audio", "Thinkpad Tunderbolt 3 Dock USB Audio", "Thinkpad Tunderbolt 3 Dock USB Audio", NULL
  };
  gboolean quit = FALSE;
  GListStore *store;
  SitListItemFactory *factory;
  SitWidget *entry;
  SitWidget *hbox;

  sit_init ();

  window = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (window), "hello world");
  sit_window_set_resizable (SIT_WINDOW (window), TRUE);
  g_signal_connect (window, "close-request", G_CALLBACK (quit_cb), &quit);

  box = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);
  sit_widget_set_margin_start (box, 10);
  sit_widget_set_margin_end (box, 10);
  sit_widget_set_margin_top (box, 10);
  sit_widget_set_margin_bottom (box, 10);
  sit_window_set_child (SIT_WINDOW (window), box);

  button = sit_drop_down_new (NULL, NULL);

  model = G_LIST_MODEL (pango_cairo_font_map_get_default ());
  sit_drop_down_set_model (SIT_DROP_DOWN (button), model);
  sit_drop_down_set_selected (SIT_DROP_DOWN (button), 0);

  expression = sit_cclosure_expression_new (G_TYPE_STRING, NULL,
                                            0, NULL,
                                            (GCallback)get_family_name,
                                            NULL, NULL);
  sit_drop_down_set_expression (SIT_DROP_DOWN (button), expression);
  sit_expression_unref (expression);
  sit_box_append (SIT_BOX (box), button);

  spin = sit_spin_button_new_with_range (-1, g_list_model_get_n_items (G_LIST_MODEL (model)), 1);
  sit_widget_set_halign (spin, SIT_ALIGN_START);
  g_object_bind_property  (button, "selected", spin, "value", G_BINDING_SYNC_CREATE | G_BINDING_BIDIRECTIONAL);
  sit_box_append (SIT_BOX (box), spin);

  check = sit_check_button_new_with_label ("Enable search");
  g_object_bind_property  (button, "enable-search", check, "active", G_BINDING_SYNC_CREATE | G_BINDING_BIDIRECTIONAL);
  sit_box_append (SIT_BOX (box), check);

  g_object_unref (model);

  button = drop_down_new_from_strings (times, NULL, NULL);
  sit_box_append (SIT_BOX (box), button);

  button = drop_down_new_from_strings (many_times, NULL, NULL);
  sit_box_append (SIT_BOX (box), button);

  button = drop_down_new_from_strings (many_times, NULL, NULL);
  sit_drop_down_set_enable_search (SIT_DROP_DOWN (button), TRUE);
  expression = sit_cclosure_expression_new (G_TYPE_STRING, NULL,
                                            0, NULL,
                                            (GCallback)get_title,
                                            NULL, NULL);
  sit_drop_down_set_expression (SIT_DROP_DOWN (button), expression);
  sit_expression_unref (expression);
  sit_box_append (SIT_BOX (box), button);

  button = drop_down_new_from_strings (device_titles, device_icons, device_descriptions);
  sit_box_append (SIT_BOX (box), button);

  button = sit_drop_down_new (NULL, NULL);

  store = g_list_store_new (SIT_TYPE_STRING_PAIR);
  g_list_store_append (store, sit_string_pair_new ("1", "One"));
  g_list_store_append (store, sit_string_pair_new ("2", "Two"));
  g_list_store_append (store, sit_string_pair_new ("2.5", "Two ½"));
  g_list_store_append (store, sit_string_pair_new ("3", "Three"));
  sit_drop_down_set_model (SIT_DROP_DOWN (button), G_LIST_MODEL (store));

  factory = sit_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_list_item), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_list_item), NULL);
  sit_drop_down_set_factory (SIT_DROP_DOWN (button), factory);
  g_object_unref (factory);

  g_signal_connect (button, "notify::selected", G_CALLBACK (selected_changed), NULL);

  sit_box_append (SIT_BOX (box), button);

  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_widget_add_css_class (hbox, "linked");

  entry = sit_entry_new ();
  button = sit_drop_down_new (NULL, NULL);

  sit_drop_down_set_model (SIT_DROP_DOWN (button), G_LIST_MODEL (store));

  factory = sit_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_no_item), NULL);
  sit_drop_down_set_factory (SIT_DROP_DOWN (button), factory);
  g_object_unref (factory);

  factory = sit_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_list_item), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_list_item), NULL);
  sit_drop_down_set_list_factory (SIT_DROP_DOWN (button), factory);
  g_object_unref (factory);

  g_signal_connect (button, "notify::selected", G_CALLBACK (selected_changed2), entry);

  sit_box_append (SIT_BOX (hbox), entry);
  sit_box_append (SIT_BOX (hbox), button);

  sit_box_append (SIT_BOX (box), hbox);

  g_object_unref (store);

  sit_window_present (SIT_WINDOW (window));

  while (!quit)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
