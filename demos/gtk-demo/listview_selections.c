/* Lists/Selections
 * #Keywords: suggestion, completion
 *
 * The SitDropDown widget is a modern alternative to SitComboBox.
 * It uses list models instead of tree models, and the content is
 * displayed using widgets instead of cell renderers.
 *
 * This example also shows a custom widget that can replace
 * SitEntryCompletion or SitComboBoxText. It is not currently
 * part of GTK.
 */

#include <sit/sit.h>
#include "suggestionentry.h"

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
  SitWidget *checkmark;

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);

  image = sit_image_new ();
  title = sit_label_new ("");
  sit_label_set_xalign (SIT_LABEL (title), 0.0);
  checkmark = sit_image_new_from_icon_name ("object-select-symbolic");

  sit_box_append (SIT_BOX (box), image);
  sit_box_append (SIT_BOX (box), title);
  sit_box_append (SIT_BOX (box), checkmark);

  g_object_set_data (G_OBJECT (item), "title", title);
  g_object_set_data (G_OBJECT (item), "image", image);
  g_object_set_data (G_OBJECT (item), "checkmark", checkmark);

  sit_list_item_set_child (item, box);
}

static void
strings_setup_item_full (SitSignalListItemFactory *factory,
                         SitListItem              *item)
{
  SitWidget *box, *box2, *image, *title, *description;
  SitWidget *checkmark;

  image = sit_image_new ();
  title = sit_label_new ("");
  sit_label_set_xalign (SIT_LABEL (title), 0.0);
  description = sit_label_new ("");
  sit_label_set_xalign (SIT_LABEL (description), 0.0);
  sit_widget_add_css_class (description, "dim-label");
  checkmark = sit_image_new_from_icon_name ("object-select-symbolic");

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);
  box2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 2);

  sit_box_append (SIT_BOX (box), image);
  sit_box_append (SIT_BOX (box), box2);
  sit_box_append (SIT_BOX (box2), title);
  sit_box_append (SIT_BOX (box2), description);
  sit_box_append (SIT_BOX (box), checkmark);

  g_object_set_data (G_OBJECT (item), "title", title);
  g_object_set_data (G_OBJECT (item), "image", image);
  g_object_set_data (G_OBJECT (item), "description", description);
  g_object_set_data (G_OBJECT (item), "checkmark", checkmark);

  sit_list_item_set_child (item, box);
}

static void
selected_item_changed (SitDropDown *dropdown,
                       GParamSpec  *pspec,
                       SitListItem *item)
{
  SitWidget *checkmark;

  checkmark = g_object_get_data (G_OBJECT (item), "checkmark");

  if (sit_drop_down_get_selected_item (dropdown) == sit_list_item_get_item (item))
    sit_widget_set_opacity (checkmark, 1.0);
  else
    sit_widget_set_opacity (checkmark, 0.0);
}

static void
strings_bind_item (SitSignalListItemFactory *factory,
                   SitListItem              *item,
                   gpointer                  data)
{
  SitDropDown *dropdown = data;
  SitWidget *image, *title, *description;
  SitWidget *checkmark;
  StringHolder *holder;
  SitWidget *popup;

  holder = sit_list_item_get_item (item);

  title = g_object_get_data (G_OBJECT (item), "title");
  image = g_object_get_data (G_OBJECT (item), "image");
  description = g_object_get_data (G_OBJECT (item), "description");
  checkmark = g_object_get_data (G_OBJECT (item), "checkmark");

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

  popup = sit_widget_get_ancestor (title, SIT_TYPE_POPOVER);
  if (popup && sit_widget_is_ancestor (popup, SIT_WIDGET (dropdown)))
    {
      sit_widget_set_visible (checkmark, TRUE);
      g_signal_connect (dropdown, "notify::selected-item",
                        G_CALLBACK (selected_item_changed), item);
      selected_item_changed (dropdown, NULL, item);
    }
  else
    {
      sit_widget_set_visible (checkmark, FALSE);
    }
}

static void
strings_unbind_item (SitSignalListItemFactory *factory,
                     SitListItem              *list_item,
                     gpointer                  data)
{
  SitDropDown *dropdown = data;

  g_signal_handlers_disconnect_by_func (dropdown, selected_item_changed, list_item);
}

static SitListItemFactory *
strings_factory_new (gpointer data, gboolean full)
{
  SitListItemFactory *factory;

  factory = sit_signal_list_item_factory_new ();
  if (full)
    g_signal_connect (factory, "setup", G_CALLBACK (strings_setup_item_full), data);
  else
    g_signal_connect (factory, "setup", G_CALLBACK (strings_setup_item_single_line), data);
  g_signal_connect (factory, "bind", G_CALLBACK (strings_bind_item), data);
  g_signal_connect (factory, "unbind", G_CALLBACK (strings_unbind_item), data);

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
  widget = g_object_new (SIT_TYPE_DROP_DOWN,
                         "model", model,
                         NULL);
  g_object_unref (model);

  factory = strings_factory_new (widget, FALSE);
  if (icons != NULL || descriptions != NULL)
    list_factory = strings_factory_new (widget, TRUE);
  else
    list_factory = NULL;

  g_object_set (widget,
                "factory", factory,
                "list-factory", list_factory,
                NULL);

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
get_file_name (gpointer item)
{
  return g_strdup (g_file_info_get_display_name (G_FILE_INFO (item)));
}

static void
setup_item (SitSignalListItemFactory *factory,
            SitListItem              *item)
{
  SitWidget *box;
  SitWidget *icon;
  SitWidget *label;

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);
  icon = sit_image_new ();
  label = sit_label_new ("");
  sit_label_set_xalign (SIT_LABEL (label), 0);
  sit_box_append (SIT_BOX (box), icon);
  sit_box_append (SIT_BOX (box), label);
  sit_list_item_set_child (item, box);
}

static void
bind_item (SitSignalListItemFactory *factory,
           SitListItem              *item)
{
  MatchObject *match = MATCH_OBJECT (sit_list_item_get_item (item));
  GFileInfo *info = G_FILE_INFO (match_object_get_item (match));
  SitWidget *box = sit_list_item_get_child (item);
  SitWidget *icon = sit_widget_get_first_child (box);
  SitWidget *label = sit_widget_get_last_child (box);

  sit_image_set_from_gicon (SIT_IMAGE (icon), g_file_info_get_icon (info));
  sit_label_set_label (SIT_LABEL (label), g_file_info_get_display_name (info));
}

static void
setup_highlight_item (SitSignalListItemFactory *factory,
                      SitListItem              *item)
{
  SitWidget *label;

  label = sit_label_new ("");
  sit_label_set_xalign (SIT_LABEL (label), 0);
  sit_list_item_set_child (item, label);
}

static void
bind_highlight_item (SitSignalListItemFactory *factory,
                     SitListItem              *item)
{
  MatchObject *obj;
  SitWidget *label;
  PangoAttrList *attrs;
  PangoAttribute *attr;
  const char *str;

  obj = MATCH_OBJECT (sit_list_item_get_item (item));
  label = sit_list_item_get_child (item);

  str = match_object_get_string (obj);

  sit_label_set_label (SIT_LABEL (label), str);
  attrs = pango_attr_list_new ();
  attr = pango_attr_weight_new (PANGO_WEIGHT_BOLD);
  attr->start_index = match_object_get_match_start (obj);
  attr->end_index = match_object_get_match_end (obj);
  pango_attr_list_insert (attrs, attr);
  sit_label_set_attributes (SIT_LABEL (label), attrs);
  pango_attr_list_unref (attrs);
}

static void
match_func (MatchObject *obj,
            const char  *search,
            gpointer     user_data)
{
  char *tmp1, *tmp2;
  char *p;

  tmp1 = g_utf8_normalize (match_object_get_string (obj), -1, G_NORMALIZE_ALL);
  tmp2 = g_utf8_normalize (search, -1, G_NORMALIZE_ALL);

  if ((p = strstr (tmp1, tmp2)) != NULL)
    match_object_set_match (obj,
                            p - tmp1,
                            (p - tmp1) + g_utf8_strlen (search, -1),
                            1);
  else
    match_object_set_match (obj, 0, 0, 0);

  g_free (tmp1);
  g_free (tmp2);
}

static void
setup_header (SitSignalListItemFactory *factory,
              GObject                  *list_item,
              gpointer                  data)
{
  SitListHeader *self = SIT_LIST_HEADER (list_item);
  SitWidget *child;

  child = sit_label_new ("");
  sit_label_set_xalign (SIT_LABEL (child), 0);
  sit_label_set_use_markup (SIT_LABEL (child), TRUE);
  sit_widget_set_margin_top (child, 10);
  sit_widget_set_margin_bottom (child, 10);

  sit_list_header_set_child (self, child);
}

static void
bind_header (SitSignalListItemFactory *factory,
             GObject                  *list_item,
             gpointer                  data)
{
  SitListHeader *self = SIT_LIST_HEADER (list_item);
  SitWidget *child = sit_list_header_get_child (self);
  GObject *item = sit_list_header_get_item (self);

  if (strstr (sit_string_object_get_string (SIT_STRING_OBJECT (item)), "hour"))
    sit_label_set_label (SIT_LABEL (child), "<big><b>Hours</b></big>");
  else
    sit_label_set_label (SIT_LABEL (child), "<big><b>Minutes</b></big>");
}

SitWidget *
do_listview_selections (SitWidget *do_widget)
{
  static SitWidget *window = NULL;
  SitWidget *button, *box, *spin, *check, *hbox, *label, *entry;
  GListModel *model;
  SitExpression *expression;
  SitListItemFactory *factory;
  const char * const times[] = { "1 minute", "2 minutes", "5 minutes", "20 minutes", NULL };
  const char * const minutes[] = {
    "1 minute", "2 minutes", "5 minutes", "10 minutes", "15 minutes", "20 minutes",
    "25 minutes", "30 minutes", "35 minutes", "40 minutes", "45 minutes", "50 minutes",
    "55 minutes", NULL
  };
  const char * const hours[] = { "1 hour", "2 hours", "3 hours", "5 hours", "6 hours", "7 hours",
    "8 hours", "9 hours", "10 hours", "11 hours", "12 hours", NULL
  };
  const char * const device_titles[] = { "Digital Output", "Headphones", "Digital Output", "Analog Output", NULL };
  const char * const device_icons[] = {  "audio-card-symbolic", "audio-headphones-symbolic", "audio-card-symbolic", "audio-card-symbolic", NULL };
  const char * const device_descriptions[] = {
    "Built-in Audio", "Built-in audio", "Thinkpad Tunderbolt 3 Dock USB Audio", "Thinkpad Tunderbolt 3 Dock USB Audio", NULL
  };
  char *cwd;
  GFile *file;
  GListModel *dir;
  SitStringList *strings;

  if (!window)
    {
      SitStringList *minutes_model, *hours_model;
      GListStore *store;
      SitFlattenListModel *flat;

      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      sit_window_set_title (SIT_WINDOW (window), "Selections");
      sit_window_set_resizable (SIT_WINDOW (window), FALSE);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 20);

      sit_widget_set_margin_start (hbox, 20);
      sit_widget_set_margin_end (hbox, 20);
      sit_widget_set_margin_top (hbox, 20);
      sit_widget_set_margin_bottom (hbox, 20);
      sit_window_set_child (SIT_WINDOW (window), hbox);

      box = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);
      sit_box_append (SIT_BOX (hbox), box);

      label = sit_label_new ("Dropdowns");
      sit_widget_add_css_class (label, "title-4");
      sit_box_append (SIT_BOX (box), label);

      /* A basic dropdown */
      button = drop_down_new_from_strings (times, NULL, NULL);
      sit_box_append (SIT_BOX (box), button);

      /* A dropdown using an expression to obtain strings */
      minutes_model = sit_string_list_new (minutes);
      hours_model = sit_string_list_new (hours);
      store = g_list_store_new (G_TYPE_LIST_MODEL);
      g_list_store_append (store, minutes_model);
      g_list_store_append (store, hours_model);
      g_object_unref (minutes_model);
      g_object_unref (hours_model);
      flat = sit_flatten_list_model_new (G_LIST_MODEL (store));
      expression = sit_property_expression_new (SIT_TYPE_STRING_OBJECT,
                                                NULL,
                                                "string");
      button = sit_drop_down_new (G_LIST_MODEL (flat), expression);
      sit_drop_down_set_enable_search (SIT_DROP_DOWN (button), TRUE);
      factory = sit_signal_list_item_factory_new ();
      g_signal_connect (factory, "setup", G_CALLBACK (setup_header), NULL);
      g_signal_connect (factory, "bind", G_CALLBACK (bind_header), NULL);
      sit_drop_down_set_header_factory (SIT_DROP_DOWN (button), factory);
      g_object_unref (factory);
      sit_box_append (SIT_BOX (box), button);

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
      sit_widget_set_margin_start (spin, 20);
      g_object_bind_property  (button, "selected", spin, "value", G_BINDING_SYNC_CREATE | G_BINDING_BIDIRECTIONAL);
      sit_box_append (SIT_BOX (box), spin);

      check = sit_check_button_new_with_label ("Enable search");
      sit_widget_set_margin_start (check, 20);
      g_object_bind_property  (button, "enable-search", check, "active", G_BINDING_SYNC_CREATE | G_BINDING_BIDIRECTIONAL);
      sit_box_append (SIT_BOX (box), check);

      g_object_unref (model);

      /* A dropdown with a separate list factory */
      button = drop_down_new_from_strings (device_titles, device_icons, device_descriptions);
      sit_box_append (SIT_BOX (box), button);

      sit_box_append (SIT_BOX (hbox), sit_separator_new (SIT_ORIENTATION_VERTICAL));

      box = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);
      sit_box_append (SIT_BOX (hbox), box);

      label = sit_label_new ("Suggestions");
      sit_widget_add_css_class (label, "title-4");
      sit_box_append (SIT_BOX (box), label);

      /* A basic suggestion entry */
      entry = suggestion_entry_new ();
      g_object_set (entry, "placeholder-text", "Words with T or G…", NULL);
      strings = sit_string_list_new ((const char *[]){
                                     "GNOME",
                                     "gnominious",
                                     "Gnomonic projection",
                                     "total",
                                     "totally",
                                     "toto",
                                     "tottery",
                                     "totterer",
                                     "Totten trust",
                                     "totipotent",
                                     "totipotency",
                                     "totemism",
                                     "totem pole",
                                     "Totara",
                                     "totalizer",
                                     "totalizator",
                                     "totalitarianism",
                                     "total parenteral nutrition",
                                     "total hysterectomy",
                                     "total eclipse",
                                     "Totipresence",
                                     "Totipalmi",
                                     "Tomboy",
                                     "zombie",
                                     NULL});
      suggestion_entry_set_model (SUGGESTION_ENTRY (entry), G_LIST_MODEL (strings));
      g_object_unref (strings);

      sit_box_append (SIT_BOX (box), entry);

      /* A suggestion entry using a custom model, and no filtering */
      entry = suggestion_entry_new ();

      cwd = g_get_current_dir ();
      file = g_file_new_for_path (cwd);
      dir = G_LIST_MODEL (sit_directory_list_new ("standard::display-name,standard::content-type,standard::icon,standard::size", file));
      suggestion_entry_set_model (SUGGESTION_ENTRY (entry), dir);
      g_object_unref (dir);
      g_object_unref (file);
      g_free (cwd);

      expression = sit_cclosure_expression_new (G_TYPE_STRING, NULL,
                                                0, NULL,
                                                (GCallback)get_file_name,
                                                NULL, NULL);
      suggestion_entry_set_expression (SUGGESTION_ENTRY (entry), expression);
      sit_expression_unref (expression);

      factory = sit_signal_list_item_factory_new ();
      g_signal_connect (factory, "setup", G_CALLBACK (setup_item), NULL);
      g_signal_connect (factory, "bind", G_CALLBACK (bind_item), NULL);

      suggestion_entry_set_factory (SUGGESTION_ENTRY (entry), factory);
      g_object_unref (factory);

      suggestion_entry_set_use_filter (SUGGESTION_ENTRY (entry), FALSE);
      suggestion_entry_set_show_arrow (SUGGESTION_ENTRY (entry), TRUE);

      sit_box_append (SIT_BOX (box), entry);

      /* A suggestion entry with match highlighting */
      entry = suggestion_entry_new ();
      g_object_set (entry, "placeholder-text", "Destination", NULL);

      strings = sit_string_list_new ((const char *[]){
                                     "app-mockups",
                                     "settings-mockups",
                                     "os-mockups",
                                     "software-mockups",
                                     "mocktails",
                                     NULL});
      suggestion_entry_set_model (SUGGESTION_ENTRY (entry), G_LIST_MODEL (strings));
      g_object_unref (strings);

      sit_box_append (SIT_BOX (box), entry);

      suggestion_entry_set_match_func (SUGGESTION_ENTRY (entry), match_func, NULL, NULL);

      factory = sit_signal_list_item_factory_new ();
      g_signal_connect (factory, "setup", G_CALLBACK (setup_highlight_item), NULL);
      g_signal_connect (factory, "bind", G_CALLBACK (bind_highlight_item), NULL);
      suggestion_entry_set_factory (SUGGESTION_ENTRY (entry), factory);
      g_object_unref (factory);

    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
