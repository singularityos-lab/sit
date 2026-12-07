/* Pango/Font Explorer
 *
 * This example demonstrates support for OpenType font features with
 * Pango attributes. The attributes can be used manually or via Pango
 * markup.
 *
 * It can also be used to explore available features in OpenType fonts
 * and their effect.
 *
 * If the selected font supports OpenType font variations, then the
 * axes are also offered for customization.
 */

#include <sit/sit.h>
#include <hb.h>
#include <hb-ot.h>
#include <glib/gi18n.h>

#include "open-type-layout.h"
#include "fontplane.h"
#include "script-names.h"
#include "language-names.h"

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

/* {{{ ScriptLang object */

G_DECLARE_FINAL_TYPE (ScriptLang, script_lang, SCRIPT, LANG, GObject)

struct _ScriptLang
{
  GObject parent;

  char *langname;
  unsigned int script_index;
  unsigned int lang_index;
  hb_tag_t lang_tag;
};

struct _ScriptLangClass
{
  GObjectClass parent_class;
};

G_DEFINE_TYPE (ScriptLang, script_lang, G_TYPE_OBJECT)

static void
script_lang_init (ScriptLang *self)
{
}

static void
script_lang_finalize (GObject *object)
{
  ScriptLang *self = SCRIPT_LANG (object);

  g_free (self->langname);

  G_OBJECT_CLASS (script_lang_parent_class)->finalize (object);
}

static void
script_lang_class_init (ScriptLangClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);

  object_class->finalize = script_lang_finalize;
}

static ScriptLang *
script_lang_new (const char   *langname,
                 unsigned int  script_index,
                 unsigned int  lang_index,
                 hb_tag_t      lang_tag)
{
  ScriptLang *self;

  self = g_object_new (script_lang_get_type (), NULL);

  self->langname = g_strdup (langname);
  self->script_index = script_index;
  self->lang_index = lang_index;
  self->lang_tag = lang_tag;

  return self;
}

static char *
script_lang_get_langname (ScriptLang *self)
{
  return g_strdup (self->langname);
}

/* }}} */

#define MAKE_TAG(a,b,c,d) (unsigned int)(((a) << 24) | ((b) << 16) | ((c) <<  8) | (d))

typedef struct {
  unsigned int tag;
  const char *name;
  SitWidget *icon;
  SitWidget *dflt;
  SitWidget *feat;
} FeatureItem;

typedef struct {
  unsigned int start;
  unsigned int end;
  PangoFontDescription *desc;
  char *features;
  PangoLanguage *language;
} Range;

typedef struct {
  guint32 tag;
  SitAdjustment *adjustment;
  double default_value;
  guint tick_cb;
  guint64 start_time;
  gboolean increasing;
  SitWidget *button;
} Axis;

typedef struct {
  SitWidget *the_label;
  SitWidget *settings;
  SitWidget *description;
  SitWidget *font;
  SitWidget *script_lang;
  SitWidget *feature_list;
  SitWidget *variations_grid;
  SitWidget *instance_combo;
  SitWidget *stack;
  SitWidget *entry;
  SitWidget *plain_toggle;
  SitWidget *waterfall_toggle;
  SitWidget *edit_toggle;
  SitAdjustment *size_adjustment;
  SitAdjustment *letterspacing_adjustment;
  SitAdjustment *line_height_adjustment;
  SitWidget *foreground;
  SitWidget *background;
  SitWidget *size_scale;
  SitWidget *size_entry;
  SitWidget *letterspacing_entry;
  SitWidget *line_height_entry;
  GList *feature_items;
  GList *ranges;
  GHashTable *instances;
  GHashTable *axes;
  char *text;
  SitWidget *swin;
  SitCssProvider *provider;
  int sample;
} FontFeaturesDemo;

static void
demo_free (gpointer data)
{
  FontFeaturesDemo *demo = data;

  g_list_free_full (demo->feature_items, g_free);
  g_list_free_full (demo->ranges, g_free);
  g_clear_pointer (&demo->instances, g_hash_table_unref);
  g_clear_pointer (&demo->axes, g_hash_table_unref);
  g_clear_pointer (&demo->text, g_free);

  sit_style_context_remove_provider_for_display (gdk_display_get_default (),
                                                 SIT_STYLE_PROVIDER (demo->provider));
  g_object_unref (demo->provider);

  g_free (demo);
}

static FontFeaturesDemo *demo;

static void update_display (void);

static void
font_features_toggle_plain (void)
{
  if (sit_toggle_button_get_active (SIT_TOGGLE_BUTTON (demo->plain_toggle)) ||
      sit_toggle_button_get_active (SIT_TOGGLE_BUTTON (demo->waterfall_toggle)))
    {
      sit_stack_set_visible_child_name (SIT_STACK (demo->stack), "label");
      update_display ();
    }
}

static void
font_features_notify_waterfall (void)
{
  gboolean can_change_size;

  can_change_size = !sit_toggle_button_get_active (SIT_TOGGLE_BUTTON (demo->waterfall_toggle));
  sit_widget_set_sensitive (demo->size_scale, can_change_size);
  sit_widget_set_sensitive (demo->size_entry, can_change_size);
}

typedef struct {
  SitAdjustment *adjustment;
  SitEntry *entry;
} BasicData;

static gboolean
update_in_idle (gpointer data)
{
  BasicData *bd = data;
  char *str;

  str = g_strdup_printf ("%g", sit_adjustment_get_value (bd->adjustment));
  sit_editable_set_text (SIT_EDITABLE (bd->entry), str);
  g_free (str);

  update_display ();

  g_free (bd);

  return G_SOURCE_REMOVE;
}

static void
basic_value_changed (SitAdjustment *adjustment,
                     gpointer       data)
{
  BasicData *bd;

  bd = g_new (BasicData, 1);
  bd->adjustment = adjustment;
  bd->entry = SIT_ENTRY (data);

  g_idle_add (update_in_idle, bd);
}

static void
basic_entry_activated (SitEntry *entry,
                       gpointer  data)
{
  SitAdjustment *adjustment = data;

  double value;
  char *err = NULL;

  value = g_strtod (sit_editable_get_text (SIT_EDITABLE (entry)), &err);
  if (err != NULL)
    sit_adjustment_set_value (adjustment, value);
}

static void
color_set_cb (void)
{
  update_display ();
}

static void
swap_colors (void)
{
  GdkRGBA fg;
  GdkRGBA bg;

  fg = *sit_color_dialog_button_get_rgba (SIT_COLOR_DIALOG_BUTTON (demo->foreground));
  bg = *sit_color_dialog_button_get_rgba (SIT_COLOR_DIALOG_BUTTON (demo->background));
  sit_color_dialog_button_set_rgba (SIT_COLOR_DIALOG_BUTTON (demo->foreground), &bg);
  sit_color_dialog_button_set_rgba (SIT_COLOR_DIALOG_BUTTON (demo->background), &fg);
}

static void
font_features_reset_basic (void)
{
  sit_adjustment_set_value (demo->size_adjustment, 20);
  sit_adjustment_set_value (demo->letterspacing_adjustment, 0);
  sit_adjustment_set_value (demo->line_height_adjustment, 1);
  sit_color_dialog_button_set_rgba (SIT_COLOR_DIALOG_BUTTON (demo->foreground), &(GdkRGBA){0.,0.,0.,1.});
  sit_color_dialog_button_set_rgba (SIT_COLOR_DIALOG_BUTTON (demo->background), &(GdkRGBA){1.,1.,1.,1.});
}

static void
update_basic (void)
{
  PangoFontDescription *desc;

  desc = sit_font_dialog_button_get_font_desc (SIT_FONT_DIALOG_BUTTON (demo->font));

  sit_adjustment_set_value (demo->size_adjustment,
                            pango_font_description_get_size (desc) / (double) PANGO_SCALE);
}

static void add_font_variations (GString *s);

static void
free_range (gpointer data)
{
  Range *range = data;

  if (range->desc)
    pango_font_description_free (range->desc);
  g_free (range->features);
  g_free (range);
}

static int
compare_range (gconstpointer a, gconstpointer b)
{
  const Range *ra = a;
  const Range *rb = b;

  if (ra->start < rb->start)
    return -1;
  else if (ra->start > rb->start)
    return 1;
  else if (ra->end < rb->end)
    return 1;
  else if (ra->end > rb->end)
    return -1;

  return 0;
}

static void
ensure_range (unsigned int          start,
              unsigned int          end,
              PangoFontDescription *desc,
              const char           *features,
              PangoLanguage        *language)
{
  GList *l;
  Range *range;

  for (l = demo->ranges; l; l = l->next)
    {
      Range *r = l->data;

      if (r->start == start && r->end == end)
        {
          range = r;
          goto set;
        }
    }

  range = g_new0 (Range, 1);
  range->start = start;
  range->end = end;

  demo->ranges = g_list_insert_sorted (demo->ranges, range, compare_range);

set:
  if (range->desc)
    pango_font_description_free (range->desc);
  if (desc)
    range->desc = pango_font_description_copy (desc);
  g_free (range->features);
  range->features = g_strdup (features);
  range->language = language;
}

static char *
get_feature_display_name (unsigned int tag)
{
  int i;
  static char buf[5] = { 0, };

  if (tag == MAKE_TAG ('x', 'x', 'x', 'x'))
    return g_strdup (_("Default"));

  hb_tag_to_string (tag, buf);
  if (g_str_has_prefix (buf, "ss") && g_ascii_isdigit (buf[2]) && g_ascii_isdigit (buf[3]))
    {
      int num = (buf[2] - '0') * 10 + (buf[3] - '0');
      return g_strdup_printf (g_dpgettext2 (NULL, "OpenType layout", "Stylistic Set %d"), num);
    }
  else if (g_str_has_prefix (buf, "cv") && g_ascii_isdigit (buf[2]) && g_ascii_isdigit (buf[3]))
    {
      int num = (buf[2] - '0') * 10 + (buf[3] - '0');
      return g_strdup_printf (g_dpgettext2 (NULL, "OpenType layout", "Character Variant %d"), num);
    }

  for (i = 0; i < G_N_ELEMENTS (open_type_layout_features); i++)
    {
      if (tag == open_type_layout_features[i].tag)
        return g_strdup (g_dpgettext2 (NULL, "OpenType layout", open_type_layout_features[i].name));
    }

  g_warning ("unknown OpenType layout feature tag: %s", buf);

  return g_strdup (buf);
}

static void
set_inconsistent (SitCheckButton *button,
                  gboolean        inconsistent)
{
  sit_check_button_set_inconsistent (SIT_CHECK_BUTTON (button), inconsistent);
  sit_widget_set_opacity (sit_widget_get_first_child (SIT_WIDGET (button)), inconsistent ? 0.0 : 1.0);
}

static void
feat_pressed (SitGestureClick *gesture,
              int              n_press,
              double           x,
              double           y,
              SitWidget       *feat)
{
  const guint button = sit_gesture_single_get_current_button (SIT_GESTURE_SINGLE (gesture));

  if (button == GDK_BUTTON_PRIMARY)
    {
      g_signal_handlers_block_by_func (feat, feat_pressed, NULL);

      if (sit_check_button_get_inconsistent (SIT_CHECK_BUTTON (feat)))
        {
          set_inconsistent (SIT_CHECK_BUTTON (feat), FALSE);
          sit_check_button_set_active (SIT_CHECK_BUTTON (feat), TRUE);
        }

      g_signal_handlers_unblock_by_func (feat, feat_pressed, NULL);
    }
  else if (button == GDK_BUTTON_SECONDARY)
    {
      gboolean inconsistent = sit_check_button_get_inconsistent (SIT_CHECK_BUTTON (feat));
      set_inconsistent (SIT_CHECK_BUTTON (feat), !inconsistent);
    }
}

static void
feat_toggled_cb (SitCheckButton *check_button,
                 gpointer        data)
{
  set_inconsistent (check_button, FALSE);
}

static void
add_check_group (SitWidget   *box,
                 const char  *title,
                 const char **tags)
{
  SitWidget *label;
  SitWidget *group;
  int i;

  group = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_widget_set_halign (group, SIT_ALIGN_START);

  label = sit_label_new (title);
  sit_label_set_xalign (SIT_LABEL (label), 0.0);
  sit_widget_set_halign (label, SIT_ALIGN_START);
  g_object_set (label, "margin-top", 10, "margin-bottom", 10, NULL);
  sit_widget_add_css_class (label, "heading");
  sit_box_append (SIT_BOX (group), label);

  for (i = 0; tags[i]; i++)
    {
      unsigned int tag;
      SitWidget *feat;
      FeatureItem *item;
      SitGesture *gesture;
      char *name;

      tag = hb_tag_from_string (tags[i], -1);

      name = get_feature_display_name (tag);
      feat = sit_check_button_new_with_label (name);
      g_free (name);
      set_inconsistent (SIT_CHECK_BUTTON (feat), TRUE);

      g_signal_connect (feat, "notify::active", G_CALLBACK (update_display), NULL);
      g_signal_connect (feat, "notify::inconsistent", G_CALLBACK (update_display), NULL);
      g_signal_connect (feat, "toggled", G_CALLBACK (feat_toggled_cb), NULL);

      gesture = sit_gesture_click_new ();
      sit_gesture_single_set_button (SIT_GESTURE_SINGLE (gesture), GDK_BUTTON_SECONDARY);
      g_signal_connect (gesture, "pressed", G_CALLBACK (feat_pressed), feat);
      sit_widget_add_controller (feat, SIT_EVENT_CONTROLLER (gesture));

      sit_box_append (SIT_BOX (group), feat);

      item = g_new (FeatureItem, 1);
      item->name = tags[i];
      item->tag = tag;
      item->icon = NULL;
      item->dflt = NULL;
      item->feat = feat;

      demo->feature_items = g_list_prepend (demo->feature_items, item);
    }

  sit_box_append (SIT_BOX (box), group);
}

static void
add_radio_group (SitWidget *box,
                 const char  *title,
                 const char **tags)
{
  SitWidget *label;
  SitWidget *group;
  int i;
  SitWidget *group_button = NULL;

  group = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_widget_set_halign (group, SIT_ALIGN_START);

  label = sit_label_new (title);
  sit_label_set_xalign (SIT_LABEL (label), 0.0);
  sit_widget_set_halign (label, SIT_ALIGN_START);
  g_object_set (label, "margin-top", 10, "margin-bottom", 10, NULL);
  sit_widget_add_css_class (label, "heading");
  sit_box_append (SIT_BOX (group), label);

  for (i = 0; tags[i]; i++)
    {
      unsigned int tag;
      SitWidget *feat;
      FeatureItem *item;
      char *name;

      tag = hb_tag_from_string (tags[i], -1);
      name = get_feature_display_name (tag);
      feat = sit_check_button_new_with_label (name ? name : _("Default"));
      g_free (name);
      if (group_button == NULL)
        group_button = feat;
      else
        sit_check_button_set_group (SIT_CHECK_BUTTON (feat), SIT_CHECK_BUTTON (group_button));

      g_signal_connect (feat, "notify::active", G_CALLBACK (update_display), NULL);
      g_object_set_data (G_OBJECT (feat), "default", group_button);

      sit_box_append (SIT_BOX (group), feat);

      item = g_new (FeatureItem, 1);
      item->name = tags[i];
      item->tag = tag;
      item->icon = NULL;
      item->dflt = NULL;
      item->feat = feat;

      demo->feature_items = g_list_prepend (demo->feature_items, item);
    }

  sit_box_append (SIT_BOX (box), group);
}

static void
update_display (void)
{
  GString *s;
  char *text;
  gboolean has_feature;
  PangoFontDescription *desc;
  GList *l;
  PangoAttrList *attrs;
  PangoAttribute *attr;
  int ins, bound;
  guint start, end;
  PangoLanguage *lang;
  char *font_desc;
  char *features;
  double value;
  int text_len;
  gboolean do_waterfall;
  GString *waterfall;

  {
    SitTextBuffer *buffer;
    SitTextIter start_iter, end_iter;

    buffer = sit_text_view_get_buffer (SIT_TEXT_VIEW (demo->entry));
    sit_text_buffer_get_bounds (buffer, &start_iter, &end_iter);
    text = sit_text_buffer_get_text (buffer, &start_iter, &end_iter, FALSE);
    text_len = strlen (text);
  }

  do_waterfall = sit_toggle_button_get_active (SIT_TOGGLE_BUTTON (demo->waterfall_toggle));

  sit_label_set_wrap (SIT_LABEL (demo->the_label), !do_waterfall);

  if (do_waterfall)
    {
      start = PANGO_ATTR_INDEX_FROM_TEXT_BEGINNING;
      end = PANGO_ATTR_INDEX_TO_TEXT_END;
    }
  else if (sit_label_get_selection_bounds (SIT_LABEL (demo->the_label), &ins, &bound))
    {
      start = g_utf8_offset_to_pointer (text, ins) - text;
      end = g_utf8_offset_to_pointer (text, bound) - text;
    }
  else
    {
      start = PANGO_ATTR_INDEX_FROM_TEXT_BEGINNING;
      end = PANGO_ATTR_INDEX_TO_TEXT_END;
    }

  desc = sit_font_dialog_button_get_font_desc (SIT_FONT_DIALOG_BUTTON (demo->font));

  value = sit_adjustment_get_value (demo->size_adjustment);
  pango_font_description_set_size (desc, value * PANGO_SCALE);

  s = g_string_new ("");
  add_font_variations (s);
  if (s->len > 0)
    {
      pango_font_description_set_variations (desc, s->str);
    }
  g_string_free (s, TRUE);

  font_desc = pango_font_description_to_string (desc);

  s = g_string_new ("");

  has_feature = FALSE;
  for (l = demo->feature_items; l; l = l->next)
    {
      FeatureItem *item = l->data;

      if (!sit_widget_is_sensitive (item->feat))
        continue;

      if (SIT_IS_CHECK_BUTTON (item->feat))
        {
          if (g_object_get_data (G_OBJECT (item->feat), "default"))
            {
              if (sit_check_button_get_active (SIT_CHECK_BUTTON (item->feat)) &&
                  strcmp (item->name, "xxxx") != 0)
                {
                  if (has_feature)
                    g_string_append (s, ", ");
                  g_string_append (s, item->name);
                  g_string_append (s, " 1");
                  has_feature = TRUE;
                }
            }
          else
            {
              if (sit_check_button_get_inconsistent (SIT_CHECK_BUTTON (item->feat)))
                continue;

              if (has_feature)
                g_string_append (s, ", ");
              g_string_append (s, item->name);
              if (sit_check_button_get_active (SIT_CHECK_BUTTON (item->feat)))
                g_string_append (s, " 1");
              else
                g_string_append (s, " 0");
              has_feature = TRUE;
            }
        }
    }

  features = g_string_free (s, FALSE);

  if (sit_drop_down_get_selected (SIT_DROP_DOWN (demo->script_lang)) != 0)
    {
      ScriptLang *selected;

      selected = sit_drop_down_get_selected_item (SIT_DROP_DOWN (demo->script_lang));

      lang = pango_language_from_string (hb_language_to_string (hb_ot_tag_to_language (selected->lang_tag)));
    }
  else
    lang = NULL;

  attrs = pango_attr_list_new ();

  if (sit_adjustment_get_value (demo->letterspacing_adjustment) != 0.)
    {
      attr = pango_attr_letter_spacing_new (sit_adjustment_get_value (demo->letterspacing_adjustment));
      attr->start_index = start;
      attr->end_index = end;
      pango_attr_list_insert (attrs, attr);
    }

  if (sit_adjustment_get_value (demo->line_height_adjustment) != 1.)
    {
      attr = pango_attr_line_height_new (sit_adjustment_get_value (demo->line_height_adjustment));
      attr->start_index = start;
      attr->end_index = end;
      pango_attr_list_insert (attrs, attr);
    }

    {
      GdkRGBA rgba;
      char *fg, *bg, *css;

      rgba = *sit_color_dialog_button_get_rgba (SIT_COLOR_DIALOG_BUTTON (demo->foreground));
      attr = pango_attr_foreground_new (65535 * rgba.red,
                                        65535 * rgba.green,
                                        65535 * rgba.blue);
      attr->start_index = start;
      attr->end_index = end;
      pango_attr_list_insert (attrs, attr);
      attr = pango_attr_foreground_alpha_new (65535 * rgba.alpha);
      attr->start_index = start;
      attr->end_index = end;
      pango_attr_list_insert (attrs, attr);

      fg = gdk_rgba_to_string (&rgba);
      rgba = *sit_color_dialog_button_get_rgba (SIT_COLOR_DIALOG_BUTTON (demo->background));
      bg = gdk_rgba_to_string (&rgba);
      css = g_strdup_printf (".font_features_background { caret-color: %s; background-color: %s; }", fg, bg);
      sit_css_provider_load_from_data (demo->provider, css, strlen (css));
      g_free (css);
      g_free (fg);
      g_free (bg);
    }

  if (do_waterfall)
    {
      attr = pango_attr_font_desc_new (desc);
      pango_attr_list_insert (attrs, attr);
      attr = pango_attr_font_features_new (features);
      pango_attr_list_insert (attrs, attr);
      attr = pango_attr_language_new (lang);
      pango_attr_list_insert (attrs, attr);
    }
  else
    {
      ensure_range (start, end, desc, features, lang);

      for (l = demo->ranges; l; l = l->next)
        {
          Range *range = l->data;

          attr = pango_attr_font_desc_new (range->desc);
          attr->start_index = range->start;
          attr->end_index = range->end;
          pango_attr_list_insert (attrs, attr);

          attr = pango_attr_font_features_new (range->features);
          attr->start_index = range->start;
          attr->end_index = range->end;
          pango_attr_list_insert (attrs, attr);

          if (range->language)
            {
              attr = pango_attr_language_new (range->language);
              attr->start_index = range->start;
              attr->end_index = range->end;
              pango_attr_list_insert (attrs, attr);
            }
        }
    }

  sit_label_set_text (SIT_LABEL (demo->description), font_desc);
  sit_label_set_text (SIT_LABEL (demo->settings), features);

  if (do_waterfall)
    {
      waterfall = g_string_new ("");
      int sizes[] = { 7, 8, 9, 10, 12, 14, 16, 20, 24, 30, 40, 50, 60, 70, 90 };
      start = 0;
      for (int i = 0; i < G_N_ELEMENTS (sizes); i++)
        {
          g_string_append (waterfall, text);
          g_string_append_c (waterfall, '\n');

          attr = pango_attr_size_new (sizes[i] * PANGO_SCALE);
          attr->start_index = start;
          attr->end_index = start + text_len;
          pango_attr_list_insert (attrs, attr);

          start += text_len + 1;
        }
      sit_label_set_text (SIT_LABEL (demo->the_label), waterfall->str);
      g_string_free (waterfall, TRUE);
    }
  else
    sit_label_set_text (SIT_LABEL (demo->the_label), text);

  sit_label_set_attributes (SIT_LABEL (demo->the_label), attrs);

  g_free (font_desc);
  g_free (features);
  pango_attr_list_unref (attrs);
  g_free (text);
}

static PangoFont *
get_pango_font (void)
{
  PangoFontDescription *desc;
  PangoContext *context;

  desc = sit_font_dialog_button_get_font_desc (SIT_FONT_DIALOG_BUTTON (demo->font));
  context = sit_widget_get_pango_context (demo->font);

  return pango_context_load_font (context, desc);
}

typedef struct {
  hb_tag_t script_tag;
  hb_tag_t lang_tag;
  unsigned int script_index;
  unsigned int lang_index;
} TagPair;

static guint
tag_pair_hash (gconstpointer data)
{
  const TagPair *pair = data;

  return pair->script_tag + pair->lang_tag;
}

static gboolean
tag_pair_equal (gconstpointer a, gconstpointer b)
{
  const TagPair *pair_a = a;
  const TagPair *pair_b = b;

  return pair_a->script_tag == pair_b->script_tag && pair_a->lang_tag == pair_b->lang_tag;
}


static int
script_sort (const void *item1,
             const void *item2,
             void       *data)
{
  ScriptLang *a = (ScriptLang *)item1;
  ScriptLang *b = (ScriptLang *)item2;

  return strcmp (a->langname, b->langname);
}

static void
update_script_combo (void)
{
  GListStore *store;
  SitSortListModel *sortmodel;
  hb_font_t *hb_font;
  PangoFont *pango_font;
  GHashTable *tags;
  GHashTableIter iter;
  TagPair *pair;
  PangoLanguage *language;
  const char *lang;
  hb_tag_t active;

  language = sit_font_dialog_button_get_language (SIT_FONT_DIALOG_BUTTON (demo->font));
  lang = pango_language_to_string (language);

  G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  active = hb_ot_tag_from_language (hb_language_from_string (lang, -1));
  G_GNUC_END_IGNORE_DEPRECATIONS

  store = g_list_store_new (script_lang_get_type ());

  pango_font = get_pango_font ();
  hb_font = pango_font_get_hb_font (pango_font);

  tags = g_hash_table_new_full (tag_pair_hash, tag_pair_equal, g_free, NULL);

  pair = g_new (TagPair, 1);
  pair->script_tag = 0;
  pair->lang_tag = 0;
  g_hash_table_add (tags, pair);

  if (hb_font)
    {
      hb_tag_t tables[2] = { HB_OT_TAG_GSUB, HB_OT_TAG_GPOS };
      hb_face_t *hb_face;

      hb_face = hb_font_get_face (hb_font);

      for (guint i = 0; i < 2; i++)
        {
          hb_tag_t scripts[80];
          unsigned int script_count = G_N_ELEMENTS (scripts);

          hb_ot_layout_table_get_script_tags (hb_face, tables[i], 0, &script_count, scripts);
          for (guint j = 0; j < script_count; j++)
            {
              hb_tag_t languages[80];
              unsigned int language_count = G_N_ELEMENTS (languages);

              hb_ot_layout_script_get_language_tags (hb_face, tables[i], j, 0, &language_count, languages);
              for (guint k = 0; k < language_count; k++)
                {
                  pair = g_new (TagPair, 1);
                  pair->script_tag = scripts[j];
                  pair->lang_tag = languages[k];
                  pair->script_index = j;
                  pair->lang_index = k;
                  g_hash_table_add (tags, pair);
                }
            }
        }
    }

  g_object_unref (pango_font);

  g_hash_table_iter_init (&iter, tags);
  while (g_hash_table_iter_next (&iter, (gpointer *)&pair, NULL))
    {
      const char *langname;
      char langbuf[5];

      if (pair->lang_tag == 0 && pair->script_tag == 0)
        langname = NC_("Language", "None");
      else if (pair->lang_tag == HB_OT_TAG_DEFAULT_LANGUAGE)
        langname = NC_("Language", "Default");
      else
        {
          langname = get_language_name_for_tag (pair->lang_tag);
          if (!langname)
            {
              hb_tag_to_string (pair->lang_tag, langbuf);
              langbuf[4] = 0;
              langname = langbuf;
            }
        }

      g_list_store_append (store, script_lang_new (langname,
                                                   pair->script_index,
                                                   pair->lang_index,
                                                   pair->lang_tag));
    }

  g_hash_table_destroy (tags);

  sortmodel = sit_sort_list_model_new (G_LIST_MODEL (store),
                                       SIT_SORTER (sit_custom_sorter_new (script_sort, NULL, NULL)));
  sit_drop_down_set_model (SIT_DROP_DOWN (demo->script_lang), G_LIST_MODEL (sortmodel));

  for (guint i = 0; i < g_list_model_get_n_items (G_LIST_MODEL (sortmodel)); i++)
    {
      ScriptLang *item = g_list_model_get_item (G_LIST_MODEL (sortmodel), i);
      g_object_unref (item);

      if (item->lang_tag == active)
        {
          sit_drop_down_set_selected (SIT_DROP_DOWN (demo->script_lang), i);
          break;
        }
    }

  g_object_unref (sortmodel);
}

static char *
get_name (hb_face_t       *hbface,
          hb_ot_name_id_t  id)
{
  unsigned int len;
  char *text;

  if (id == HB_OT_NAME_ID_INVALID)
    return NULL;

  len = hb_ot_name_get_utf8 (hbface, id, HB_LANGUAGE_INVALID, NULL, NULL);
  len++;
  text = g_new (char, len);
  hb_ot_name_get_utf8 (hbface, id, HB_LANGUAGE_INVALID, &len, text);

  return text;
}

static void
update_features (void)
{
  int i, j;
  PangoFont *pango_font;
  hb_font_t *hb_font;
  GList *l;
  ScriptLang *selected;

  /* set feature presence checks from the font features */

  selected = sit_drop_down_get_selected_item (SIT_DROP_DOWN (demo->script_lang));

  if (selected->lang_tag == 0) /* None is selected */
    {
      for (l = demo->feature_items; l; l = l->next)
        {
          FeatureItem *item = l->data;
          sit_widget_set_visible (item->feat, TRUE);
          sit_widget_set_visible (sit_widget_get_parent (item->feat), TRUE);
          if (strcmp (item->name, "xxxx") == 0)
            sit_check_button_set_active (SIT_CHECK_BUTTON (item->feat), TRUE);
        }

      return;
    }

  for (l = demo->feature_items; l; l = l->next)
    {
      FeatureItem *item = l->data;
      sit_widget_set_visible (item->feat, FALSE);
      sit_widget_set_visible (sit_widget_get_parent (item->feat), FALSE);
      if (strcmp (item->name, "xxxx") == 0)
        sit_check_button_set_active (SIT_CHECK_BUTTON (item->feat), TRUE);
    }

  pango_font = get_pango_font ();
  hb_font = pango_font_get_hb_font (pango_font);

  if (hb_font)
    {
      hb_tag_t tables[2] = { HB_OT_TAG_GSUB, HB_OT_TAG_GPOS };
      hb_face_t *hb_face;
      const char *feat;

      hb_face = hb_font_get_face (hb_font);

      for (i = 0; i < 2; i++)
        {
          hb_tag_t features[80];
          unsigned int count = G_N_ELEMENTS(features);

          hb_ot_layout_language_get_feature_tags (hb_face,
                                                  tables[i],
                                                  selected->script_index,
                                                  selected->lang_index,
                                                  0,
                                                  &count,
                                                  features);

          for (j = 0; j < count; j++)
            {
              char buf[5];
              hb_tag_to_string (features[j], buf);
              buf[4] = 0;

              if (g_str_has_prefix (buf, "ss") || g_str_has_prefix (buf, "cv"))
                {
                  unsigned int feature_index;
                  hb_ot_name_id_t label_id, tooltip_id, sample_id, first_param_id;
                  unsigned int num_params;

                  hb_ot_layout_language_find_feature (hb_face,
                                                      tables[i],
                                                      selected->script_index,
                                                      selected->lang_index,
                                                      features[j],
                                                      &feature_index);

                  if (hb_ot_layout_feature_get_name_ids (hb_face,
                                                         tables[i],
                                                         feature_index,
                                                         &label_id,
                                                         &tooltip_id,
                                                         &sample_id,
                                                         &num_params,
                                                         &first_param_id))
                    {
                      char *label = get_name (hb_face, label_id);

                      if (label)
                        {
                          for (l = demo->feature_items; l; l = l->next)
                            {
                              FeatureItem *item = l->data;

                              if (item->tag == features[j])
                                {
                                  sit_check_button_set_label (SIT_CHECK_BUTTON (item->feat), label);
                                  break;
                                }
                            }
                        }

                      g_free (label);
                    }
                }

              for (l = demo->feature_items; l; l = l->next)
                {
                  FeatureItem *item = l->data;

                  if (item->tag == features[j])
                    {
                      sit_widget_set_visible (item->feat, TRUE);
                      sit_widget_set_visible (sit_widget_get_parent (item->feat), TRUE);
                      if (SIT_IS_CHECK_BUTTON (item->feat))
                        {
                          SitWidget *def = SIT_WIDGET (g_object_get_data (G_OBJECT (item->feat), "default"));
                          if (def)
                            {
                              sit_widget_set_visible (def, TRUE);
                              sit_widget_set_visible (sit_widget_get_parent (def), TRUE);
                              sit_check_button_set_active (SIT_CHECK_BUTTON (def), TRUE);
                            }
                          else
                            set_inconsistent (SIT_CHECK_BUTTON (item->feat), TRUE);
                        }
                    }
                }
            }
        }

      feat = sit_font_dialog_button_get_font_features (SIT_FONT_DIALOG_BUTTON (demo->font));
      if (feat)
        {
          for (l = demo->feature_items; l; l = l->next)
            {
              FeatureItem *item = l->data;
              char buf[5];
              const char *p;

              hb_tag_to_string (item->tag, buf);
              buf[4] = 0;

              p = strstr (feat, buf);
              if (p)
                {
                  if (SIT_IS_CHECK_BUTTON (item->feat) && g_object_get_data (G_OBJECT (item->feat), "default"))
                    {
                      sit_check_button_set_active (SIT_CHECK_BUTTON (item->feat), p[6] == '1');
                    }
                  else if (SIT_IS_CHECK_BUTTON (item->feat))
                    {
                      set_inconsistent (SIT_CHECK_BUTTON (item->feat), FALSE);
                      sit_check_button_set_active (SIT_CHECK_BUTTON (item->feat), p[6] == '1');
                    }
                }
            }
        }
    }

  g_object_unref (pango_font);
}

#define FixedToFloat(f) (((float)(f))/65536.0)

static void
adjustment_changed (SitAdjustment *adjustment,
                    SitEntry      *entry)
{
  char *str;

  str = g_strdup_printf ("%g", sit_adjustment_get_value (adjustment));
  sit_editable_set_text (SIT_EDITABLE (entry), str);
  g_free (str);

  update_display ();
}

static void
entry_activated (SitEntry *entry,
                 SitAdjustment *adjustment)
{
  double value;
  char *err = NULL;

  value = g_strtod (sit_editable_get_text (SIT_EDITABLE (entry)), &err);
  if (err != NULL)
    sit_adjustment_set_value (adjustment, value);
}

static void unset_instance (SitAdjustment *adjustment);

static void start_or_stop_axis_animation (SitButton *button,
                                          gpointer   data);

static void
font_features_reset_variations (void)
{
  GHashTableIter iter;
  Axis *axis;

  g_hash_table_iter_init (&iter, demo->axes);
  while (g_hash_table_iter_next (&iter, (gpointer *)NULL, (gpointer *)&axis))
    {
      if (axis->tick_cb)
        start_or_stop_axis_animation (SIT_BUTTON (axis->button), axis);
      sit_adjustment_set_value (axis->adjustment, axis->default_value);
    }
}

static void
add_font_variations (GString *s)
{
  GHashTableIter iter;
  Axis *axis;
  char buf[G_ASCII_DTOSTR_BUF_SIZE];
  const char *sep = "";

  g_hash_table_iter_init (&iter, demo->axes);
  while (g_hash_table_iter_next (&iter, (gpointer *)NULL, (gpointer *)&axis))
    {
      char tag[5];
      double value;

      hb_tag_to_string (axis->tag, tag);
      tag[4] = '\0';
      value = sit_adjustment_get_value (axis->adjustment);

      g_string_append_printf (s, "%s%s=%s", sep, tag, g_ascii_dtostr (buf, sizeof (buf), value));
      sep = ",";
    }
}

static guint
axes_hash (gconstpointer v)
{
  const Axis *p = v;

  return p->tag;
}

static gboolean
axes_equal (gconstpointer v1, gconstpointer v2)
{
  const Axis *p1 = v1;
  const Axis *p2 = v2;

  return p1->tag == p2->tag;
}

static double
ease_out_cubic (double t)
{
  double p = t - 1;

  return p * p * p + 1;
}

static gboolean
animate_axis (SitWidget     *widget,
              GdkFrameClock *frame_clock,
              gpointer       data)
{
  Axis *axis = data;
  guint64 now;
  double upper, lower, value;

  now = g_get_monotonic_time ();

  if (now >= axis->start_time + G_TIME_SPAN_SECOND)
    {
      axis->start_time += G_TIME_SPAN_SECOND;
      axis->increasing = !axis->increasing;
    }

  value = (now - axis->start_time) / (double) G_TIME_SPAN_SECOND;

  value = ease_out_cubic (value);

  lower = sit_adjustment_get_lower (axis->adjustment);
  upper = sit_adjustment_get_upper (axis->adjustment);

  if (axis->increasing)
    sit_adjustment_set_value (axis->adjustment, lower + (upper - lower) * value);
  else
    sit_adjustment_set_value (axis->adjustment, upper - (upper - lower) * value);

  return G_SOURCE_CONTINUE;
}

static void
start_or_stop_axis_animation (SitButton *button,
                              gpointer   data)
{
  Axis *axis = data;

  if (axis->tick_cb)
    {
      sit_widget_remove_tick_callback (SIT_WIDGET (button), axis->tick_cb);
      axis->tick_cb = 0;
      sit_button_set_icon_name (button, "media-playback-start");
    }
  else
    {
      double value, upper, lower;

      sit_button_set_icon_name (button, "media-playback-stop");
      axis->tick_cb = sit_widget_add_tick_callback (SIT_WIDGET (button), animate_axis, axis, NULL);
      value = sit_adjustment_get_value (axis->adjustment);
      lower = sit_adjustment_get_lower (axis->adjustment);
      upper = sit_adjustment_get_upper (axis->adjustment);
      value = value / (upper - lower);
      axis->start_time = g_get_monotonic_time () - value * G_TIME_SPAN_SECOND;
      axis->increasing = TRUE;
    }
}

static void
add_axis (hb_face_t             *hb_face,
          hb_ot_var_axis_info_t *ax,
          float                  value,
          int                    i)
{
  SitWidget *axis_label;
  SitWidget *axis_entry;
  SitWidget *axis_scale;
  SitAdjustment *adjustment;
  Axis *axis;
  char name[20];
  unsigned int name_len = 20;

  hb_ot_name_get_utf8 (hb_face, ax->name_id, HB_LANGUAGE_INVALID, &name_len, name);

  axis_label = sit_label_new (name);
  sit_widget_set_halign (axis_label, SIT_ALIGN_START);
  sit_widget_set_valign (axis_label, SIT_ALIGN_BASELINE_FILL);
  sit_grid_attach (SIT_GRID (demo->variations_grid), axis_label, 0, i, 1, 1);
  adjustment = sit_adjustment_new (value, ax->min_value, ax->max_value,
                                   1.0, 10.0, 0.0);
  axis_scale = sit_scale_new (SIT_ORIENTATION_HORIZONTAL, adjustment);
  sit_scale_add_mark (SIT_SCALE (axis_scale), ax->default_value, SIT_POS_TOP, NULL);
  sit_widget_set_valign (axis_scale, SIT_ALIGN_BASELINE_FILL);
  sit_widget_set_hexpand (axis_scale, TRUE);
  sit_widget_set_size_request (axis_scale, 100, -1);
  sit_grid_attach (SIT_GRID (demo->variations_grid), axis_scale, 1, i, 1, 1);
  axis_entry = sit_entry_new ();
  sit_widget_set_valign (axis_entry, SIT_ALIGN_BASELINE_FILL);
  sit_editable_set_width_chars (SIT_EDITABLE (axis_entry), 4);
  sit_editable_set_max_width_chars (SIT_EDITABLE (axis_entry), 4);
  sit_widget_set_hexpand (axis_entry, FALSE);
  sit_grid_attach (SIT_GRID (demo->variations_grid), axis_entry, 2, i, 1, 1);

  axis = g_new0 (Axis, 1);
  axis->tag = ax->tag;
  axis->adjustment = adjustment;
  axis->default_value = ax->default_value;
  g_hash_table_add (demo->axes, axis);

  axis->button = sit_button_new_from_icon_name ("media-playback-start");
  sit_widget_add_css_class (SIT_WIDGET (axis->button), "circular");
  sit_widget_set_valign (SIT_WIDGET (axis->button), SIT_ALIGN_CENTER);
  g_signal_connect (axis->button, "clicked", G_CALLBACK (start_or_stop_axis_animation), axis);
  sit_grid_attach (SIT_GRID (demo->variations_grid), axis->button, 3, i, 1, 1);

  adjustment_changed (adjustment, SIT_ENTRY (axis_entry));

  g_signal_connect (adjustment, "value-changed", G_CALLBACK (adjustment_changed), axis_entry);
  g_signal_connect (adjustment, "value-changed", G_CALLBACK (unset_instance), NULL);
  g_signal_connect (axis_entry, "activate", G_CALLBACK (entry_activated), adjustment);
}

typedef struct {
  char *name;
  unsigned int index;
} Instance;

static guint
instance_hash (gconstpointer v)
{
  const Instance *p = v;

  return g_str_hash (p->name);
}

static gboolean
instance_equal (gconstpointer v1, gconstpointer v2)
{
  const Instance *p1 = v1;
  const Instance *p2 = v2;

  return g_str_equal (p1->name, p2->name);
}

static void
free_instance (gpointer data)
{
  Instance *instance = data;

  g_free (instance->name);
  g_free (instance);
}

static void
add_instance (hb_face_t     *face,
              unsigned int   index,
              SitStringList *strings)
{
  Instance *instance;
  hb_ot_name_id_t name_id;
  char name[20];
  unsigned int name_len = 20;

  instance = g_new0 (Instance, 1);

  name_id = hb_ot_var_named_instance_get_subfamily_name_id (face, index);
  hb_ot_name_get_utf8 (face, name_id, HB_LANGUAGE_INVALID, &name_len, name);

  instance->name = g_strdup (name);
  instance->index = index;

  g_hash_table_add (demo->instances, instance);
  sit_string_list_append (SIT_STRING_LIST (strings), instance->name);
}

static void
unset_instance (SitAdjustment *adjustment)
{
  if (demo->instance_combo)
    sit_drop_down_set_selected (SIT_DROP_DOWN (demo->instance_combo), 0);
}

static void
instance_changed (SitDropDown *combo)
{
  const char *text;
  Instance *instance;
  Instance ikey;
  int i;
  unsigned int coords_length;
  float *coords = NULL;
  hb_ot_var_axis_info_t *ai = NULL;
  unsigned int n_axes;
  PangoFont *pango_font = NULL;
  hb_font_t *hb_font;
  hb_face_t *hb_face;

  text = sit_string_list_get_string (SIT_STRING_LIST (sit_drop_down_get_model (combo)),
                                     sit_drop_down_get_selected (combo));
  if (text[0] == '\0')
    goto out;

  ikey.name = (char *) text;
  instance = g_hash_table_lookup (demo->instances, &ikey);
  if (!instance)
    goto out;

  pango_font = get_pango_font ();
  hb_font = pango_font_get_hb_font (pango_font);
  hb_face = hb_font_get_face (hb_font);

  n_axes = hb_ot_var_get_axis_infos (hb_face, 0, NULL, NULL);
  ai = g_new (hb_ot_var_axis_info_t, n_axes);
  hb_ot_var_get_axis_infos (hb_face, 0, &n_axes, ai);

  coords = g_new (float, n_axes);
  hb_ot_var_named_instance_get_design_coords (hb_face,
                                              instance->index,
                                              &coords_length,
                                              coords);

  for (i = 0; i < n_axes; i++)
    {
      Axis *axis;
      Axis akey;
      double value;

      value = coords[ai[i].axis_index];

      akey.tag = ai[i].tag;
      axis = g_hash_table_lookup (demo->axes, &akey);
      if (axis)
        {
          g_signal_handlers_block_by_func (axis->adjustment, unset_instance, NULL);
          sit_adjustment_set_value (axis->adjustment, value);
          g_signal_handlers_unblock_by_func (axis->adjustment, unset_instance, NULL);
        }
    }

out:
  g_clear_object (&pango_font);
  g_free (ai);
  g_free (coords);
}

static gboolean
matches_instance (hb_face_t             *hb_face,
                  unsigned int           index,
                  unsigned int           n_axes,
                  float                 *coords)
{
  float *instance_coords;
  unsigned int coords_length;
  int i;

  instance_coords = g_new (float, n_axes);
  coords_length = n_axes;

  hb_ot_var_named_instance_get_design_coords (hb_face,
                                              index,
                                              &coords_length,
                                              instance_coords);

  for (i = 0; i < n_axes; i++)
    if (instance_coords[i] != coords[i])
      return FALSE;

  return TRUE;
}

static void
add_font_plane (int i)
{
  SitWidget *plane;
  Axis *weight_axis;
  Axis *width_axis;

  Axis key;

  key.tag = MAKE_TAG('w','g','h','t');
  weight_axis = g_hash_table_lookup (demo->axes, &key);
  key.tag = MAKE_TAG('w','d','t','h');
  width_axis = g_hash_table_lookup (demo->axes, &key);

  if (weight_axis && width_axis)
    {
      plane = sit_font_plane_new (weight_axis->adjustment,
                                  width_axis->adjustment);

      sit_widget_set_size_request (plane, 300, 300);
      sit_widget_set_halign (plane, SIT_ALIGN_CENTER);
      sit_grid_attach (SIT_GRID (demo->variations_grid), plane, 0, i, 3, 1);
    }
}

/* FIXME: This doesn't work if the font has an avar table */
static float
denorm_coord (hb_ot_var_axis_info_t *axis, int coord)
{
  float r = coord / 16384.0;

  if (coord < 0)
    return axis->default_value + r * (axis->default_value - axis->min_value);
  else
    return axis->default_value + r * (axis->max_value - axis->default_value);
}

static void
update_font_variations (void)
{
  SitWidget *child;
  PangoFont *pango_font = NULL;
  hb_font_t *hb_font;
  hb_face_t *hb_face;
  unsigned int n_axes;
  hb_ot_var_axis_info_t *ai = NULL;
  float *design_coords = NULL;
  const int *coords;
  unsigned int length;
  int i;

  while ((child = sit_widget_get_first_child (demo->variations_grid)))
    sit_grid_remove (SIT_GRID (demo->variations_grid), child);

  demo->instance_combo = NULL;

  g_hash_table_remove_all (demo->axes);
  g_hash_table_remove_all (demo->instances);

  pango_font = get_pango_font ();
  hb_font = pango_font_get_hb_font (pango_font);
  hb_face = hb_font_get_face (hb_font);

  n_axes = hb_ot_var_get_axis_infos (hb_face, 0, NULL, NULL);
  if (n_axes == 0)
    goto done;

  ai = g_new0 (hb_ot_var_axis_info_t, n_axes);
  design_coords = g_new (float, n_axes);

  hb_ot_var_get_axis_infos (hb_face, 0, &n_axes, ai);
  coords = hb_font_get_var_coords_normalized (hb_font, &length);
  for (i = 0; i < length; i++)
    design_coords[i] = denorm_coord (&ai[i], coords[i]);

  if (hb_ot_var_get_named_instance_count (hb_face) > 0)
    {
      SitWidget *label;
      SitWidget *combo;
      SitStringList *strings;

      label = sit_label_new ("Instance");
      sit_label_set_xalign (SIT_LABEL (label), 0);
      sit_widget_set_halign (label, SIT_ALIGN_START);
      sit_widget_set_valign (label, SIT_ALIGN_BASELINE_FILL);
      sit_grid_attach (SIT_GRID (demo->variations_grid), label, 0, -1, 1, 1);

      strings = sit_string_list_new (NULL);
      combo = sit_drop_down_new (G_LIST_MODEL (strings), NULL);

      sit_widget_set_halign (combo, SIT_ALIGN_START);
      sit_widget_set_valign (combo, SIT_ALIGN_BASELINE_FILL);

      sit_string_list_append (strings, "");

      for (i = 0; i < hb_ot_var_get_named_instance_count (hb_face); i++)
        add_instance (hb_face, i, strings);

      for (i = 0; i < hb_ot_var_get_named_instance_count (hb_face); i++)
        {
          if (matches_instance (hb_face, i, n_axes, design_coords))
            {
              sit_drop_down_set_selected (SIT_DROP_DOWN (combo), i + 1);
              break;
            }
        }

      sit_grid_attach (SIT_GRID (demo->variations_grid), combo, 1, -1, 3, 1);
      g_signal_connect (combo, "notify::selected", G_CALLBACK (instance_changed), NULL);
      demo->instance_combo = combo;
   }

  for (i = 0; i < n_axes; i++)
    add_axis (hb_face, &ai[i], design_coords[i], i);

  add_font_plane (n_axes);

done:
  g_clear_object (&pango_font);
  g_free (ai);
  g_free (design_coords);
}

static void
font_features_font_changed (void)
{
  update_basic ();
  update_script_combo ();
  update_features ();
  update_font_variations ();
}

static void
font_features_script_changed (void)
{
  update_features ();
  update_display ();
}

static void
font_features_reset_features (void)
{
  GList *l;

  sit_label_select_region (SIT_LABEL (demo->the_label), 0, 0);

  g_list_free_full (demo->ranges, free_range);
  demo->ranges = NULL;

  for (l = demo->feature_items; l; l = l->next)
    {
      FeatureItem *item = l->data;

      if (SIT_IS_CHECK_BUTTON (item->feat))
        {
          if (strcmp (item->name, "xxxx") == 0)
            sit_check_button_set_active (SIT_CHECK_BUTTON (item->feat), TRUE);
          else
            {
              sit_check_button_set_active (SIT_CHECK_BUTTON (item->feat), FALSE);
              set_inconsistent (SIT_CHECK_BUTTON (item->feat), TRUE);
            }
        }
    }
}

static void
font_features_toggle_edit (void)
{
  if (strcmp (sit_stack_get_visible_child_name (SIT_STACK (demo->stack)), "entry") != 0)
    {
      SitTextBuffer *buffer;
      SitTextIter start, end;

      buffer = sit_text_view_get_buffer (SIT_TEXT_VIEW (demo->entry));
      sit_text_buffer_get_bounds (buffer, &start, &end);
      g_free (demo->text);
      demo->text = sit_text_buffer_get_text (buffer, &start, &end, FALSE);
      sit_stack_set_visible_child_name (SIT_STACK (demo->stack), "entry");
      sit_widget_grab_focus (demo->entry);
      sit_adjustment_set_value (sit_scrolled_window_get_vadjustment (SIT_SCROLLED_WINDOW (demo->swin)), 0);
    }
  else
    {
      g_clear_pointer (&demo->text, g_free);
      sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (demo->plain_toggle), TRUE);
      update_display ();
    }
}

static void
font_features_stop_edit (void)
{
  g_signal_emit_by_name (demo->edit_toggle, "clicked");
}

static gboolean
entry_key_press (SitEventController *controller,
                 guint               keyval,
                 guint               keycode,
                 GdkModifierType     modifiers,
                 SitTextView        *entry)
{
  if (keyval == GDK_KEY_Escape)
    {
      sit_text_buffer_set_text (sit_text_view_get_buffer (entry), demo->text, -1);
      return GDK_EVENT_STOP;
    }

  return GDK_EVENT_PROPAGATE;
}

static const char *paragraphs[] = {
  "Grumpy wizards make toxic brew for the evil Queen and Jack. A quick movement of the enemy will jeopardize six gunboats. The job of waxing linoleum frequently peeves chintzy kids. My girl wove six dozen plaid jackets before she quit. Twelve ziggurats quickly jumped a finch box.",
  "Разъяренный чтец эгоистично бьёт пятью жердями шустрого фехтовальщика. Наш банк вчера же выплатил Ф.Я. Эйхгольду комиссию за ценные вещи. Эх, чужак, общий съём цен шляп (юфть) – вдрызг! В чащах юга жил бы цитрус? Да, но фальшивый экземпляр!",
  "Τάχιστη αλώπηξ βαφής ψημένη γη, δρασκελίζει υπέρ νωθρού κυνός",
};

static const char *alphabets[] = {
  "abcdefghijklmnopqrstuvwxzy",
  "ABCDEFGHIJKLMNOPQRSTUVWXYZ",
  "0123456789",
  "!@#$%^&*/?;",
};

static void
set_text_alphabet (void)
{
  demo->sample++;
  sit_text_buffer_set_text (sit_text_view_get_buffer (SIT_TEXT_VIEW (demo->entry)),
                            alphabets[demo->sample % G_N_ELEMENTS (alphabets)],
                            -1);
  update_display ();
}

static void
set_text_paragraph (void)
{
  demo->sample++;
  sit_text_buffer_set_text (sit_text_view_get_buffer (SIT_TEXT_VIEW (demo->entry)),
                            paragraphs[demo->sample % G_N_ELEMENTS (paragraphs)],
                            -1);
  update_display ();
}

SitWidget *
do_font_features (SitWidget *do_widget)
{
  static SitWidget *window = NULL;

  if (!window)
    {
      SitBuilder *builder;
      SitBuilderScope *scope;
      SitEventController *controller;
      SitExpression *expression;

      builder = sit_builder_new ();

      scope = sit_builder_cscope_new ();
      sit_builder_cscope_add_callback (scope, basic_value_changed);
      sit_builder_cscope_add_callback (scope, basic_entry_activated);
      sit_builder_cscope_add_callback (scope, color_set_cb);
      sit_builder_cscope_add_callback (scope, swap_colors);
      sit_builder_cscope_add_callback (scope, font_features_reset_basic);
      sit_builder_cscope_add_callback (scope, font_features_reset_features);
      sit_builder_cscope_add_callback (scope, font_features_reset_variations);
      sit_builder_cscope_add_callback (scope, font_features_toggle_plain);
      sit_builder_cscope_add_callback (scope, font_features_toggle_edit);
      sit_builder_cscope_add_callback (scope, font_features_stop_edit);
      sit_builder_cscope_add_callback (scope, font_features_font_changed);
      sit_builder_cscope_add_callback (scope, font_features_script_changed);
      sit_builder_cscope_add_callback (scope, font_features_notify_waterfall);
      sit_builder_cscope_add_callback (scope, set_text_alphabet);
      sit_builder_cscope_add_callback (scope, set_text_paragraph);
      sit_builder_set_scope (builder, scope);

      demo = g_new0 (FontFeaturesDemo, 1);

      sit_builder_add_from_resource (builder, "/font_features/font_features.ui", NULL);

      window = SIT_WIDGET (sit_builder_get_object (builder, "window"));
      g_object_set_data_full  (G_OBJECT (window), "demo", demo, demo_free);

      demo->the_label = SIT_WIDGET (sit_builder_get_object (builder, "label"));
      demo->settings = SIT_WIDGET (sit_builder_get_object (builder, "settings"));
      demo->description = SIT_WIDGET (sit_builder_get_object (builder, "description"));
      demo->font = SIT_WIDGET (sit_builder_get_object (builder, "font"));
      demo->script_lang = SIT_WIDGET (sit_builder_get_object (builder, "script_lang"));
      g_assert (SIT_IS_DROP_DOWN (demo->script_lang));
      expression = sit_cclosure_expression_new (G_TYPE_STRING, NULL, 0, NULL, G_CALLBACK (script_lang_get_langname), NULL, NULL);
      sit_drop_down_set_expression (SIT_DROP_DOWN (demo->script_lang), expression);
      sit_expression_unref (expression);
      demo->feature_list = SIT_WIDGET (sit_builder_get_object (builder, "feature_list"));
      demo->stack = SIT_WIDGET (sit_builder_get_object (builder, "stack"));
      demo->entry = SIT_WIDGET (sit_builder_get_object (builder, "entry"));
      demo->plain_toggle = SIT_WIDGET (sit_builder_get_object (builder, "plain_toggle"));
      demo->waterfall_toggle = SIT_WIDGET (sit_builder_get_object (builder, "waterfall_toggle"));
      demo->edit_toggle = SIT_WIDGET (sit_builder_get_object (builder, "edit_toggle"));
      demo->size_scale = SIT_WIDGET (sit_builder_get_object (builder, "size_scale"));
      demo->size_entry = SIT_WIDGET (sit_builder_get_object (builder, "size_entry"));
      demo->size_adjustment = SIT_ADJUSTMENT (sit_builder_get_object (builder, "size_adjustment"));
      demo->letterspacing_entry = SIT_WIDGET (sit_builder_get_object (builder, "letterspacing_entry"));
      demo->letterspacing_adjustment = SIT_ADJUSTMENT (sit_builder_get_object (builder, "letterspacing_adjustment"));
      demo->line_height_entry = SIT_WIDGET (sit_builder_get_object (builder, "line_height_entry"));
      demo->line_height_adjustment = SIT_ADJUSTMENT (sit_builder_get_object (builder, "line_height_adjustment"));
      demo->foreground = SIT_WIDGET (sit_builder_get_object (builder, "foreground"));
      demo->background = SIT_WIDGET (sit_builder_get_object (builder, "background"));
      demo->swin = SIT_WIDGET (sit_builder_get_object (builder, "swin"));

      demo->provider = sit_css_provider_new ();
      sit_style_context_add_provider_for_display (gdk_display_get_default (),
                                                  SIT_STYLE_PROVIDER (demo->provider), 800);

      basic_value_changed (demo->size_adjustment, demo->size_entry);
      basic_value_changed (demo->letterspacing_adjustment, demo->letterspacing_entry);
      basic_value_changed (demo->line_height_adjustment, demo->line_height_entry);

      controller = sit_event_controller_key_new ();
      g_signal_connect (controller, "key-pressed", G_CALLBACK (entry_key_press), demo->entry);
      sit_widget_add_controller (demo->entry, controller);

      add_check_group (demo->feature_list, _("Kerning"),
                       (const char *[]){ "kern", NULL });
      add_check_group (demo->feature_list, _("Ligatures"),
                       (const char *[]){ "liga", "dlig", "hlig", "clig", "rlig", NULL });
      add_check_group (demo->feature_list, _("Letter Case"),
                       (const char *[]){ "smcp", "c2sc", "pcap", "c2pc", "unic", "cpsp",
                                         "case",NULL });
      add_radio_group (demo->feature_list, _("Number Case"),
                       (const char *[]){ "xxxx", "lnum", "onum", NULL });
      add_radio_group (demo->feature_list, _("Number Spacing"),
                       (const char *[]){ "xxxx", "pnum", "tnum", NULL });
      add_radio_group (demo->feature_list, _("Fractions"),
                       (const char *[]){ "xxxx", "frac", "afrc", NULL });
      add_check_group (demo->feature_list, _("Numeric Extras"),
                       (const char *[]){ "zero", "nalt", "sinf", NULL });
      add_check_group (demo->feature_list, _("Character Alternatives"),
                       (const char *[]){ "swsh", "cswh", "locl", "calt", "falt", "hist",
                                         "salt", "jalt", "titl", "rand", "subs", "sups",
                                         "ordn", "ltra", "ltrm", "rtla", "rtlm", "rclt", NULL });
      add_check_group (demo->feature_list, _("Positional Alternatives"),
                       (const char *[]){ "init", "medi", "med2", "fina", "fin2", "fin3",
                                         "isol", NULL });
      add_check_group (demo->feature_list, _("Width Variants"),
                       (const char *[]){ "fwid", "hwid", "halt", "pwid", "palt", "twid",
                                         "qwid", NULL });
      add_check_group (demo->feature_list, _("Alternative Stylistic Sets"),
                       (const char *[]){ "ss01", "ss02", "ss03", "ss04", "ss05", "ss06",
                                         "ss07", "ss08", "ss09", "ss10", "ss11", "ss12",
                                         "ss13", "ss14", "ss15", "ss16", "ss17", "ss18",
                                         "ss19", "ss20", NULL });
      add_check_group (demo->feature_list, _("Character Variants"),
                       (const char *[]){ "cv01", "cv02", "cv03", "cv04", "cv05", "cv06",
                                         "cv07", "cv08", "cv09", "cv10", "cv11", "cv12",
                                         "cv13", "cv14", "cv15", "cv16", "cv17", "cv18",
                                         "cv19", "cv20", NULL });
      add_check_group (demo->feature_list, _("Mathematical"),
                       (const char *[]){ "dtls", "flac", "mgrk", "ssty", NULL });
      add_check_group (demo->feature_list, _("Optical Bounds"),
                       (const char *[]){ "opbd", "lfbd", "rtbd", NULL });
      demo->feature_items = g_list_reverse (demo->feature_items);

      demo->variations_grid = SIT_WIDGET (sit_builder_get_object (builder, "variations_grid"));
      if (demo->instances == NULL)
        demo->instances = g_hash_table_new_full (instance_hash, instance_equal, NULL, free_instance);
      else
        g_hash_table_remove_all (demo->instances);

      if (demo->axes == NULL)
        demo->axes = g_hash_table_new_full (axes_hash, axes_equal, NULL, g_free);
      else
        g_hash_table_remove_all (demo->axes);

      font_features_font_changed ();

      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      g_object_unref (builder);

      update_display ();
    }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}

/* vim:set foldmethod=marker: */
