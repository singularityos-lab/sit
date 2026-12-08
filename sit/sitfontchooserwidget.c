/* GTK - The GIMP Toolkit
 * Copyright (C) 2011 Alberto Ruiz <aruiz@gnome.org>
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

#include <stdlib.h>
#include <glib/gprintf.h>
#include <string.h>

#include "deprecated/sitfontchooserwidget.h"
#include "sitfontchooserwidgetprivate.h"
#include "sitfontfilterprivate.h"

#include "sitadjustment.h"
#include "sitbuildable.h"
#include "sitbox.h"
#include "sitbinlayout.h"
#include "sitcheckbutton.h"
#include "sitcustomfilter.h"
#include "sitentry.h"
#include "sitfilter.h"
#include "sitframe.h"
#include "sitgrid.h"
#include "deprecated/sitfontchooser.h"
#include "sitfontchooserutils.h"
#include <glib/gi18n-lib.h>
#include "sitlabel.h"
#include "sitsingleselection.h"
#include "sitstack.h"
#include "sitprivate.h"
#include "sitscale.h"
#include "sitscrolledwindow.h"
#include "sitsearchentry.h"
#include "sitspinbutton.h"
#include "sittextview.h"
#include "sitwidgetprivate.h"
#include "sitsettings.h"
#include "deprecated/sitdialog.h"
#include "sitgestureclick.h"
#include "siteventcontrollerscroll.h"
#include "sitroot.h"
#include "sitfilterlistmodel.h"
#include "sitflattenlistmodel.h"
#include "sitslicelistmodel.h"
#include "sitmaplistmodel.h"
#include "sitlistitem.h"
#include "sitsignallistitemfactory.h"
#include "sitstringlist.h"
#include "sitlistview.h"
#include "sitsortlistmodel.h"
#include "sitstringsorter.h"
#include "sitdropdown.h"
#include "sitmultifilter.h"

#include <hb-ot.h>

#include "language-names.h"
#include "open-type-layout.h"

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

/**
 * SitFontChooserWidget:
 *
 * The `SitFontChooserWidget` widget lets the user select a font.
 *
 * It is used in the `SitFontChooserDialog` widget to provide a
 * dialog for selecting fonts.
 *
 * To set the font which is initially selected, use
 * [method@Sit.FontChooser.set_font] or [method@Sit.FontChooser.set_font_desc].
 *
 * To get the selected font use [method@Sit.FontChooser.get_font] or
 * [method@Sit.FontChooser.get_font_desc].
 *
 * To change the text which is shown in the preview area, use
 * [method@Sit.FontChooser.set_preview_text].
 *
 * # CSS nodes
 *
 * `SitFontChooserWidget` has a single CSS node with name fontchooser.
 *
 * Deprecated: 4.10: Direct use of `SitFontChooserWidget` is deprecated.
 */

typedef struct _SitFontChooserWidgetClass         SitFontChooserWidgetClass;

struct _SitFontChooserWidget
{
  SitWidget parent_instance;

  SitWidget    *stack;
  SitWidget    *grid;
  SitWidget    *search_entry;
  SitWidget    *family_face_list;
  SitWidget    *list_stack;
  SitSingleSelection *selection;
  SitCustomFilter    *custom_filter;
  SitFontFilter      *user_filter;
  SitCustomFilter    *multi_filter;
  SitFilterListModel *filter_model;

  SitWidget       *preview;
  SitWidget       *preview2;
  SitWidget       *font_name_label;
  char            *preview_text;
  gboolean         show_preview_entry;
  gboolean         preview_text_set;

  SitWidget *size_label;
  SitWidget *size_spin;
  SitWidget *size_slider;
  SitWidget *size_label2;
  SitWidget *size_spin2;
  SitWidget *size_slider2;

  SitWidget       *axis_grid;
  SitWidget       *feature_box;
  
  SitCheckButton    *language_button;
  SitSearchEntry   *language_search_entry;
  SitStringFilter *language_code_filter;
  SitStringFilter *language_name_filter;
  SitFilterListModel *language_filtered_model;
  SitSingleSelection *language_selection;
  SitFilter        *language_filter;
  SitFrame          *language_frame;
  SitWidget         *language_list;
  SitStringList     *languages;
  GHashTable        *language_table;

  PangoFontMap         *font_map;

  PangoFontDescription *font_desc;
  char                 *font_features;
  PangoLanguage        *language;

  SitFontFilterFunc filter_func;
  gpointer          filter_data;
  GDestroyNotify    filter_data_destroy;

  SitFilter *filter;

  guint last_fontconfig_timestamp;

  SitFontChooserLevel level;

  GHashTable *axes;
  gboolean updating_variations;

  GList *feature_items;

  GAction *tweak_action;

  hb_map_t *glyphmap;
};

struct _SitFontChooserWidgetClass
{
  SitWidgetClass parent_class;
};

enum {
  PROP_ZERO,
  PROP_TWEAK_ACTION
};

static void sit_font_chooser_widget_set_property         (GObject         *object,
                                                          guint            prop_id,
                                                          const GValue    *value,
                                                          GParamSpec      *pspec);
static void sit_font_chooser_widget_get_property         (GObject         *object,
                                                          guint            prop_id,
                                                          GValue          *value,
                                                          GParamSpec      *pspec);
static void sit_font_chooser_widget_finalize             (GObject         *object);

static char    *sit_font_chooser_widget_get_font         (SitFontChooserWidget *fontchooser);
static void     sit_font_chooser_widget_set_font         (SitFontChooserWidget *fontchooser,
                                                          const char           *fontname);

static PangoFontDescription *sit_font_chooser_widget_get_font_desc  (SitFontChooserWidget *fontchooser);
static void                  sit_font_chooser_widget_merge_font_desc(SitFontChooserWidget       *fontchooser,
                                                                     const PangoFontDescription *font_desc);
static void                  sit_font_chooser_widget_take_font_desc (SitFontChooserWidget *fontchooser,
                                                                     PangoFontDescription *font_desc);


static const char *sit_font_chooser_widget_get_preview_text (SitFontChooserWidget *fontchooser);
static void         sit_font_chooser_widget_set_preview_text (SitFontChooserWidget *fontchooser,
                                                              const char           *text);

static gboolean sit_font_chooser_widget_get_show_preview_entry (SitFontChooserWidget *fontchooser);
static void     sit_font_chooser_widget_set_show_preview_entry (SitFontChooserWidget *fontchooser,
                                                                gboolean              show_preview_entry);

static void     sit_font_chooser_widget_populate_features      (SitFontChooserWidget *fontchooser);
static void                sit_font_chooser_widget_set_level (SitFontChooserWidget *fontchooser,
                                                              SitFontChooserLevel   level);
static SitFontChooserLevel sit_font_chooser_widget_get_level (SitFontChooserWidget *fontchooser);
static void                sit_font_chooser_widget_set_language (SitFontChooserWidget *fontchooser,
                                                                 const char           *language);
static void update_font_features (SitFontChooserWidget *fontchooser);

static void sit_font_chooser_widget_ensure_matching_selection (SitFontChooserWidget *self);

static void sit_font_chooser_widget_iface_init (SitFontChooserIface *iface);

G_DEFINE_TYPE_WITH_CODE (SitFontChooserWidget, sit_font_chooser_widget, SIT_TYPE_WIDGET,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_FONT_CHOOSER,
                                                sit_font_chooser_widget_iface_init))

static void
sit_font_chooser_widget_set_property (GObject         *object,
                                      guint            prop_id,
                                      const GValue    *value,
                                      GParamSpec      *pspec)
{
  SitFontChooserWidget *fontchooser = SIT_FONT_CHOOSER_WIDGET (object);

  switch (prop_id)
    {
    case SIT_FONT_CHOOSER_PROP_FONT:
      sit_font_chooser_widget_set_font (fontchooser, g_value_get_string (value));
      break;
    case SIT_FONT_CHOOSER_PROP_FONT_DESC:
      sit_font_chooser_widget_take_font_desc (fontchooser, g_value_dup_boxed (value));
      break;
    case SIT_FONT_CHOOSER_PROP_PREVIEW_TEXT:
      sit_font_chooser_widget_set_preview_text (fontchooser, g_value_get_string (value));
      fontchooser->preview_text_set = TRUE;
      break;
    case SIT_FONT_CHOOSER_PROP_SHOW_PREVIEW_ENTRY:
      sit_font_chooser_widget_set_show_preview_entry (fontchooser, g_value_get_boolean (value));
      break;
    case SIT_FONT_CHOOSER_PROP_LEVEL:
      sit_font_chooser_widget_set_level (fontchooser, g_value_get_flags (value));
      break;
    case SIT_FONT_CHOOSER_PROP_LANGUAGE:
      sit_font_chooser_widget_set_language (fontchooser, g_value_get_string (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_font_chooser_widget_get_property (GObject         *object,
                                      guint            prop_id,
                                      GValue          *value,
                                      GParamSpec      *pspec)
{
  SitFontChooserWidget *fontchooser = SIT_FONT_CHOOSER_WIDGET (object);

  switch (prop_id)
    {
    case PROP_TWEAK_ACTION:
      g_value_set_object (value, G_OBJECT (fontchooser->tweak_action));
      break;
    case SIT_FONT_CHOOSER_PROP_FONT:
      g_value_take_string (value, sit_font_chooser_widget_get_font (fontchooser));
      break;
    case SIT_FONT_CHOOSER_PROP_FONT_DESC:
      g_value_set_boxed (value, sit_font_chooser_widget_get_font_desc (fontchooser));
      break;
    case SIT_FONT_CHOOSER_PROP_PREVIEW_TEXT:
      g_value_set_string (value, sit_font_chooser_widget_get_preview_text (fontchooser));
      break;
    case SIT_FONT_CHOOSER_PROP_SHOW_PREVIEW_ENTRY:
      g_value_set_boolean (value, sit_font_chooser_widget_get_show_preview_entry (fontchooser));
      break;
    case SIT_FONT_CHOOSER_PROP_LEVEL:
      g_value_set_flags (value, sit_font_chooser_widget_get_level (fontchooser));
      break;
    case SIT_FONT_CHOOSER_PROP_FONT_FEATURES:
      g_value_set_string (value, fontchooser->font_features);
      break;
    case SIT_FONT_CHOOSER_PROP_LANGUAGE:
      g_value_set_string (value, pango_language_to_string (fontchooser->language));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
stop_search_cb (SitSearchEntry       *entry,
                SitFontChooserWidget *fc)
{
  if (sit_editable_get_text (SIT_EDITABLE (entry))[0] != 0)
    sit_editable_set_text (SIT_EDITABLE (entry), "");
  else
    {
      SitWidget *dialog;
      SitWidget *button = NULL;

      dialog = sit_widget_get_ancestor (SIT_WIDGET (fc), SIT_TYPE_DIALOG);
      if (dialog)
        button = sit_dialog_get_widget_for_response (SIT_DIALOG (dialog), SIT_RESPONSE_CANCEL);

      if (button)
        sit_widget_activate (button);
    }
}

static void
size_change_cb (SitAdjustment *adjustment,
                gpointer       user_data)
{
  SitFontChooserWidget *fontchooser = user_data;
  PangoFontDescription *font_desc;
  double size = sit_adjustment_get_value (adjustment);

  font_desc = pango_font_description_new ();
  if (pango_font_description_get_size_is_absolute (fontchooser->font_desc))
    pango_font_description_set_absolute_size (font_desc, size * PANGO_SCALE);
  else
    pango_font_description_set_size (font_desc, size * PANGO_SCALE);

  sit_font_chooser_widget_take_font_desc (fontchooser, font_desc);
}

static gboolean
output_cb (SitSpinButton *spin,
           gpointer       data)
{
  SitAdjustment *adjustment;
  char *text;
  double value;

  adjustment = sit_spin_button_get_adjustment (spin);
  value = sit_adjustment_get_value (adjustment);
  text = g_strdup_printf ("%2.4g", value);
  sit_editable_set_text (SIT_EDITABLE (spin), text);
  g_free (text);

  return TRUE;
}

static gboolean
update_filter_language_idle (gpointer user_data)
{
  SitFontChooserWidget *self = user_data;
  gboolean should_filter_language;
   
  should_filter_language = sit_check_button_get_active (self->language_button);
  if (!should_filter_language)
    {
      _sit_font_filter_set_language (self->user_filter, NULL);
    }
  else
    {
      gpointer item = sit_single_selection_get_selected_item (self->language_selection);
      if (item)
        {
          const char *lang_str = sit_string_object_get_string (SIT_STRING_OBJECT (item));
          sit_font_chooser_widget_set_language (self, lang_str);
        }
      else
        {
          _sit_font_filter_set_language (self->user_filter, NULL);
        }
    }

  g_object_unref (self);

  return G_SOURCE_REMOVE;
}

static void
update_filter_language (SitFontChooserWidget *self)
{
  g_idle_add (update_filter_language_idle, g_object_ref (self));
}

static void
language_check_changed (SitCheckButton       *check,
                        GParamSpec           *pspec,
                        SitFontChooserWidget *self)
{
  update_filter_language (self);
}


static void
sit_font_chooser_widget_update_marks (SitFontChooserWidget *self)
{
  SitAdjustment *adj, *spin_adj;
  const int *sizes;
  int *font_sizes;
  int i, n_sizes;
  double value, spin_value;
  gpointer item;

  item = sit_single_selection_get_selected_item (self->selection);

  if (item)
    {
      PangoFontFace *face;

      if (PANGO_IS_FONT_FAMILY (item))
        face = pango_font_family_get_face (item, NULL);
      else
        face = item;

      pango_font_face_list_sizes (face, &font_sizes, &n_sizes);

      /* It seems not many fonts actually have a sane set of sizes */
      for (i = 0; i < n_sizes; i++)
        font_sizes[i] = font_sizes[i] / PANGO_SCALE;
    }
  else
    {
      font_sizes = NULL;
      n_sizes = 0;
    }

  if (n_sizes < 2)
    {
      static const int fallback_sizes[] = {
        6, 8, 9, 10, 11, 12, 13, 14, 16, 20, 24, 36, 48, 72
      };

      sizes = fallback_sizes;
      n_sizes = G_N_ELEMENTS (fallback_sizes);
    }
  else
    {
      sizes = font_sizes;
    }

  sit_scale_clear_marks (SIT_SCALE (self->size_slider));
  sit_scale_clear_marks (SIT_SCALE (self->size_slider2));

  adj        = sit_range_get_adjustment (SIT_RANGE (self->size_slider));
  spin_adj   = sit_spin_button_get_adjustment (SIT_SPIN_BUTTON (self->size_spin));
  spin_value = sit_adjustment_get_value (spin_adj);

  if (spin_value < sizes[0])
    value = (double) sizes[0];
  else if (spin_value > sizes[n_sizes - 1])
    value = (double)sizes[n_sizes - 1];
  else
    value = (double)spin_value;

  /* ensure clamping doesn't callback into font resizing code */
  g_signal_handlers_block_by_func (adj, size_change_cb, self);
  sit_adjustment_configure (adj,
                            value,
                            sizes[0],
                            sizes[n_sizes - 1],
                            sit_adjustment_get_step_increment (adj),
                            sit_adjustment_get_page_increment (adj),
                            sit_adjustment_get_page_size (adj));
  g_signal_handlers_unblock_by_func (adj, size_change_cb, self);

  for (i = 0; i < n_sizes; i++)
    {
      sit_scale_add_mark (SIT_SCALE (self->size_slider),
                          sizes[i],
                          SIT_POS_BOTTOM, NULL);
      sit_scale_add_mark (SIT_SCALE (self->size_slider2),
                          sizes[i],
                          SIT_POS_BOTTOM, NULL);
    }

  g_free (font_sizes);
}

static void
row_activated_cb (SitWidget *view,
                  guint      pos,
                  gpointer   user_data)
{
  SitFontChooserWidget *fontchooser = user_data;
  char *fontname;

  fontname = sit_font_chooser_widget_get_font (fontchooser);
  _sit_font_chooser_font_activated (SIT_FONT_CHOOSER (fontchooser), fontname);
  g_free (fontname);
}

static void
resize_by_scroll_cb (SitEventControllerScroll *controller,
                     double                    dx,
                     double                    dy,
                     gpointer                  user_data)
{
  SitFontChooserWidget *self = user_data;
  SitAdjustment *adj = sit_spin_button_get_adjustment (SIT_SPIN_BUTTON (self->size_spin));

  sit_adjustment_set_value (adj,
                            sit_adjustment_get_value (adj) +
                            sit_adjustment_get_step_increment (adj) * dx);
}

static void
maybe_update_preview_text (SitFontChooserWidget *self,
                           PangoFontFace        *face,
                           PangoFontDescription *desc)
{
  PangoContext *context;
  PangoFont *font;
  PangoLanguage *filter_lang;
  const char *sample;
  PangoLanguage **languages;
  GHashTable *langs = NULL;
  PangoLanguage *default_lang;
  PangoLanguage *alt_default = NULL;
  PangoLanguage *lang = NULL;
  int i;
  const char *p;

  /* If the user has typed text into the entry, we don't touch it */
  if (self->preview_text_set)
    return;

  filter_lang = _sit_font_filter_get_language (self->user_filter);
  if (filter_lang != NULL)
    {
      sample = pango_language_get_sample_string (filter_lang);
      sit_font_chooser_widget_set_preview_text (self, sample);
      return;
    }

  /* We do the work only once, and cache the result on the PangoFontFace */
  sample = (const char *)g_object_get_data (G_OBJECT (face), "gtk-sample-text");
  if (sample)
    {
      sit_font_chooser_widget_set_preview_text (self, sample);
      return;
    }

  context = sit_widget_get_pango_context (SIT_WIDGET (self));
  font = pango_context_load_font (context, desc);

  default_lang = pango_language_get_default ();
  p = pango_language_to_string (default_lang);

  /* The default language tends to be of the form en-us.
   * Since fontconfig languages just have the language part,
   * and we want to use direct pointer comparisons, we need
   * an PangoLanguage for the shortened default language.
   */
  if (strchr (p, '-'))
    {
      char q[10];
      for (i = 0; p[i] != '-' && i < 9; i++)
        q[i] = p[i];
      q[i] = '\0';
      alt_default = pango_language_from_string (q);
    }

  languages = pango_font_get_languages (font);

  /* If the font supports the default language, just use it. */
  if (languages)
    for (i = 0; languages[i]; i++)
      {
        if (languages[i] == default_lang || languages[i] == alt_default)
          {
            lang = default_lang;
            goto found;
          }
      }

  /* Otherwise, we make a list of representative languages */
  langs = g_hash_table_new (NULL, NULL);

  if (languages)
    for (i = 0; languages[i]; i++)
      {
        const PangoScript *scripts;
        int num, j;

        scripts = pango_language_get_scripts (languages[i], &num);
        for (j = 0; j < num; j++)
          {
            lang = pango_script_get_sample_language (scripts[j]);
            if (lang)
              g_hash_table_add (langs, lang);
          }
      }

  /* ... and compare it to the users default and preferred languages */
  if (g_hash_table_contains (langs, default_lang) ||
      g_hash_table_contains (langs, alt_default))
    {
      lang = default_lang;
    }
  else
    {
      PangoLanguage **preferred;

      preferred = pango_language_get_preferred ();
      if (preferred)
        {
          for (i = 0; preferred[i]; i++)
            {
              if (g_hash_table_contains (langs, preferred[i]))
                {
                  lang = preferred[i];
                  break;
                }
            }
        }

      g_hash_table_unref (langs);

found:
      sample = pango_language_get_sample_string (lang);
      sit_font_chooser_widget_set_preview_text (self, sample);
      g_object_set_data (G_OBJECT (face), "gtk-sample-text", (gpointer)sample);
    }

  g_object_unref (font);
}


static void
selection_changed_cb (SitSingleSelection   *selection,
                      GParamSpec           *pspec,
                      SitFontChooserWidget *self)
{
  gpointer item;

  item = sit_single_selection_get_selected_item (selection);
  if (item)
    {
      PangoFontFace *face;
      PangoFontDescription *desc;

      if (PANGO_IS_FONT_FAMILY (item))
        face = pango_font_family_get_face (item, NULL);
      else
        face = item;
      desc = pango_font_face_describe (face);
      pango_font_description_set_variations (self->font_desc, NULL);
      sit_font_chooser_widget_merge_font_desc (self, desc);
      g_simple_action_set_enabled (G_SIMPLE_ACTION (self->tweak_action), TRUE);

      maybe_update_preview_text (self, face, desc);

      pango_font_description_free (desc);
    }
  else
    {
      g_simple_action_set_state (G_SIMPLE_ACTION (self->tweak_action), g_variant_new_boolean (FALSE));
      g_simple_action_set_enabled (G_SIMPLE_ACTION (self->tweak_action), FALSE);
    }

  g_object_notify (G_OBJECT (self), "font");
  g_object_notify (G_OBJECT (self), "font-desc");
}

static char *
get_font_name (GObject  *ignore,
               gpointer  item)
{
  if (item == NULL)
    return NULL;

  if (PANGO_IS_FONT_FACE (item))
    {
      return g_strconcat (pango_font_family_get_name (pango_font_face_get_family (item)),
                          " ",
                          pango_font_face_get_face_name (item),
                          NULL);
    }
  else
    {
      return g_strdup (pango_font_family_get_name (item));
    }
}

static PangoAttrList *
get_font_attributes (GObject  *ignore,
                     gpointer  item)
{
  PangoAttribute *attribute;
  PangoAttrList *attrs;

  attrs = pango_attr_list_new ();

  if (item)
    {
      PangoFontFace *face;
      PangoFontDescription *font_desc;

      if (PANGO_IS_FONT_FAMILY (item))
        face = pango_font_family_get_face (item, NULL);
      else
        face = item;
      if (face)
        {
          font_desc = pango_font_face_describe (face);
          attribute = pango_attr_font_desc_new (font_desc);
          pango_attr_list_insert (attrs, attribute);
          pango_font_description_free (font_desc);
        }
    }

  return attrs;
}

static void
sit_font_chooser_widget_update_preview_attributes (SitFontChooserWidget *fontchooser)
{
  PangoAttrList *attrs;

  attrs = pango_attr_list_new ();

  /* Prevent font fallback */
  pango_attr_list_insert (attrs, pango_attr_fallback_new (FALSE));

  /* Force current font and features */
  pango_attr_list_insert (attrs, pango_attr_font_desc_new (fontchooser->font_desc));
  if (fontchooser->font_features)
    pango_attr_list_insert (attrs, pango_attr_font_features_new (fontchooser->font_features));
  if (fontchooser->language)
    pango_attr_list_insert (attrs, pango_attr_language_new (fontchooser->language));

  sit_entry_set_attributes (SIT_ENTRY (fontchooser->preview), attrs);

  pango_attr_list_unref (attrs);
}

static void
rows_changed_cb (SitFontChooserWidget *self)
{
  const char *page;
  if (sit_single_selection_get_selected (self->selection) == SIT_INVALID_LIST_POSITION)
      sit_font_chooser_widget_ensure_matching_selection (self);
  if (g_list_model_get_n_items (G_LIST_MODEL (self->selection)) == 0 &&
      sit_filter_list_model_get_pending (SIT_FILTER_LIST_MODEL (self->filter_model)) == 0)
    page = "empty";
  else
    page = "list";

  if (strcmp (sit_stack_get_visible_child_name (SIT_STACK (self->list_stack)), page) != 0)
    sit_stack_set_visible_child_name (SIT_STACK (self->list_stack), page);
}

static void
update_key_capture (SitWidget *chooser)
{
  SitFontChooserWidget *fontchooser = SIT_FONT_CHOOSER_WIDGET (chooser);
  SitWidget *capture_widget;

  if (sit_widget_get_mapped (chooser) &&
      g_str_equal (sit_stack_get_visible_child_name (SIT_STACK (fontchooser->stack)), "list"))
    {
      SitWidget *toplevel;
      SitWidget *focus;

      toplevel = SIT_WIDGET (sit_widget_get_root (chooser));
      focus = sit_root_get_focus (SIT_ROOT (toplevel));

      if (SIT_IS_EDITABLE (focus) && focus != fontchooser->search_entry)
        capture_widget = NULL;
      else
        capture_widget = chooser;
    }
  else
    capture_widget = NULL;

  sit_search_entry_set_key_capture_widget (SIT_SEARCH_ENTRY (fontchooser->search_entry),
                                           capture_widget);
}

static void
sit_font_chooser_widget_map (SitWidget *widget)
{
  SitFontChooserWidget *fontchooser = SIT_FONT_CHOOSER_WIDGET (widget);   
  sit_widget_set_sensitive (SIT_WIDGET (fontchooser->language_frame), FALSE);
  sit_check_button_set_active (fontchooser->language_button, FALSE);
  sit_single_selection_set_selected (fontchooser->language_selection, SIT_INVALID_LIST_POSITION);
  sit_editable_set_text (SIT_EDITABLE (fontchooser->search_entry), "");
  sit_stack_set_visible_child_name (SIT_STACK (fontchooser->stack), "list");
  g_simple_action_set_state (G_SIMPLE_ACTION (fontchooser->tweak_action), g_variant_new_boolean (FALSE));
  SIT_WIDGET_CLASS (sit_font_chooser_widget_parent_class)->map (widget);
  update_key_capture (widget);
}

static void
sit_font_chooser_widget_unmap (SitWidget *widget)
{
  update_key_capture (widget);

  SIT_WIDGET_CLASS (sit_font_chooser_widget_parent_class)->unmap (widget);
}

static void
sit_font_chooser_widget_root (SitWidget *widget)
{
  SitFontChooserWidget *self = SIT_FONT_CHOOSER_WIDGET (widget);

  SIT_WIDGET_CLASS (sit_font_chooser_widget_parent_class)->root (widget);

  g_signal_connect_swapped (sit_widget_get_root (widget), "notify::focus-widget",
                            G_CALLBACK (update_key_capture), widget);
  _sit_font_filter_set_pango_context (self->user_filter,
                                      sit_widget_get_pango_context (widget));
}

static void
sit_font_chooser_widget_unroot (SitWidget *widget)
{
  SitFontChooserWidget *self = SIT_FONT_CHOOSER_WIDGET (widget);

  _sit_font_filter_set_pango_context (self->user_filter,
                                      sit_widget_get_pango_context (widget));
  g_signal_handlers_disconnect_by_func (sit_widget_get_root (widget),
                                        update_key_capture, widget);

  SIT_WIDGET_CLASS (sit_font_chooser_widget_parent_class)->unroot (widget);
}

static void
sit_font_chooser_widget_dispose (GObject *object)
{
  SitFontChooserWidget *self = SIT_FONT_CHOOSER_WIDGET (object);

  g_signal_handlers_disconnect_by_func (self->selection, rows_changed_cb, self);
  g_signal_handlers_disconnect_by_func (self->filter_model, rows_changed_cb, self);

  self->filter_func = NULL;
  g_clear_pointer (&self->filter_data, self->filter_data_destroy);

  g_clear_pointer (&self->stack, sit_widget_unparent);
  g_clear_object (&self->language_selection); 
  g_clear_pointer (&self->language_table, g_hash_table_unref);

  G_OBJECT_CLASS (sit_font_chooser_widget_parent_class)->dispose (object);
}

static void
sit_font_chooser_widget_class_init (SitFontChooserWidgetClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);
  GParamSpec *pspec;

  g_type_ensure (G_TYPE_THEMED_ICON);
  g_type_ensure (SIT_TYPE_FONT_FILTER);

  widget_class->root = sit_font_chooser_widget_root;
  widget_class->unroot = sit_font_chooser_widget_unroot;
  widget_class->map = sit_font_chooser_widget_map;
  widget_class->unmap = sit_font_chooser_widget_unmap;

  gobject_class->finalize = sit_font_chooser_widget_finalize;
  gobject_class->dispose = sit_font_chooser_widget_dispose;
  gobject_class->set_property = sit_font_chooser_widget_set_property;
  gobject_class->get_property = sit_font_chooser_widget_get_property;

  /**
   * SitFontChooserWidget:tweak-action:
   *
   * A toggle action that can be used to switch to the tweak page
   * of the font chooser widget, which lets the user tweak the
   * OpenType features and variation axes of the selected font.
   *
   * The action will be enabled or disabled depending on whether
   * the selected font has any features or axes.
   */
  pspec = g_param_spec_object ("tweak-action", NULL, NULL,
                               G_TYPE_ACTION,
                               G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);
  g_object_class_install_property (gobject_class, PROP_TWEAK_ACTION, pspec);

  _sit_font_chooser_install_properties (gobject_class);

  /* Bind class to template */
  sit_widget_class_set_template_from_resource (widget_class,
					       "/org/gtk/libgtk/ui/sitfontchooserwidget.ui");

  sit_widget_class_bind_template_child (widget_class, SitFontChooserWidget, search_entry);
  sit_widget_class_bind_template_child (widget_class, SitFontChooserWidget, family_face_list);
  sit_widget_class_bind_template_child (widget_class, SitFontChooserWidget, list_stack);
  sit_widget_class_bind_template_child (widget_class, SitFontChooserWidget, filter_model);
  sit_widget_class_bind_template_child (widget_class, SitFontChooserWidget, selection);
  sit_widget_class_bind_template_child (widget_class, SitFontChooserWidget, custom_filter);
  sit_widget_class_bind_template_child (widget_class, SitFontChooserWidget, user_filter);
  sit_widget_class_bind_template_child (widget_class, SitFontChooserWidget, multi_filter);
  sit_widget_class_bind_template_child (widget_class, SitFontChooserWidget, preview);
  sit_widget_class_bind_template_child (widget_class, SitFontChooserWidget, preview2);
  sit_widget_class_bind_template_child (widget_class, SitFontChooserWidget, size_label);
  sit_widget_class_bind_template_child (widget_class, SitFontChooserWidget, size_spin);
  sit_widget_class_bind_template_child (widget_class, SitFontChooserWidget, size_slider);
  sit_widget_class_bind_template_child (widget_class, SitFontChooserWidget, size_label2);
  sit_widget_class_bind_template_child (widget_class, SitFontChooserWidget, size_spin2);
  sit_widget_class_bind_template_child (widget_class, SitFontChooserWidget, size_slider2);
  sit_widget_class_bind_template_child (widget_class, SitFontChooserWidget, stack);
  sit_widget_class_bind_template_child (widget_class, SitFontChooserWidget, grid);
  sit_widget_class_bind_template_child (widget_class, SitFontChooserWidget, font_name_label);
  sit_widget_class_bind_template_child (widget_class, SitFontChooserWidget, feature_box);
  sit_widget_class_bind_template_child (widget_class, SitFontChooserWidget, axis_grid);
  sit_widget_class_bind_template_child (widget_class, SitFontChooserWidget, language_button);
  sit_widget_class_bind_template_child (widget_class, SitFontChooserWidget, language_frame);
  sit_widget_class_bind_template_child (widget_class, SitFontChooserWidget, language_list);
  sit_widget_class_bind_template_callback (widget_class, get_font_name);
  sit_widget_class_bind_template_callback (widget_class, get_font_attributes);
  sit_widget_class_bind_template_callback (widget_class, stop_search_cb);
  sit_widget_class_bind_template_callback (widget_class, row_activated_cb);
  sit_widget_class_bind_template_callback (widget_class, rows_changed_cb);
  sit_widget_class_bind_template_callback (widget_class, size_change_cb);
  sit_widget_class_bind_template_callback (widget_class, output_cb);
  sit_widget_class_bind_template_callback (widget_class, selection_changed_cb);
  sit_widget_class_bind_template_callback (widget_class, resize_by_scroll_cb);
  sit_widget_class_bind_template_callback (widget_class, language_check_changed);
  sit_widget_class_bind_template_child (widget_class, SitFontChooserWidget, language_search_entry);

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BIN_LAYOUT);
  sit_widget_class_set_css_name (widget_class, I_("fontchooser"));
}

static void
change_tweak (GSimpleAction *action,
              GVariant      *state,
              gpointer       data)
{
  SitFontChooserWidget *fontchooser = data;
  gboolean tweak = g_variant_get_boolean (state);

  if (tweak)
    {
      sit_entry_grab_focus_without_selecting (SIT_ENTRY (fontchooser->preview2));
      sit_stack_set_visible_child_name (SIT_STACK (fontchooser->stack), "tweaks");
    }
  else
    {
      sit_widget_grab_focus (fontchooser->search_entry);
      sit_stack_set_visible_child_name (SIT_STACK (fontchooser->stack), "list");
    }

  g_simple_action_set_state (action, state);
}

typedef struct {
  guint32 tag;
  float default_value;
  SitAdjustment *adjustment;
  SitWidget *label;
  SitWidget *scale;
  SitWidget *spin;
  SitWidget *fontchooser;
} Axis;

static guint
axis_hash (gconstpointer v)
{
  const Axis *a = v;

  return a->tag;
}

static gboolean
axis_equal (gconstpointer v1, gconstpointer v2)
{
  const Axis *a1 = v1;
  const Axis *a2 = v2;

  return a1->tag == a2->tag;
}

static void
axis_remove (gpointer key,
             gpointer value,
             gpointer data)
{
  SitFontChooserWidget *fontchooser = data;
  Axis *a = value;

  sit_grid_remove (SIT_GRID (fontchooser->axis_grid), a->label);
  sit_grid_remove (SIT_GRID (fontchooser->axis_grid), a->scale);
  sit_grid_remove (SIT_GRID (fontchooser->axis_grid), a->spin);
}

static void
axis_free (gpointer v)
{
  Axis *a = v;

  g_free (a);
}

static void
select_added (GListModel *model,
              guint       position,
              guint       removed,
              guint       added,
              gpointer    data)
{
  SitSingleSelection *selection = SIT_SINGLE_SELECTION (model);

  g_assert (removed == 0);
  g_assert (added == 1);

  sit_single_selection_set_selected (selection, position);
}

static void
add_languages_from_font (SitFontChooserWidget *self,
                         gpointer              item)
{
  PangoFontFace *face;
  PangoFontDescription *desc;
  PangoFont *font;
  PangoContext *context;
  SitSelectionModel *model = sit_list_view_get_model (SIT_LIST_VIEW (self->language_list));
  PangoLanguage *default_lang = pango_language_get_default ();
  PangoLanguage **langs;
  int i;

  if (PANGO_IS_FONT_FAMILY (item))
    face = pango_font_family_get_face (PANGO_FONT_FAMILY (item), NULL);
  else
    face = PANGO_FONT_FACE (item);

  if (!face)
    return;

  desc = pango_font_face_describe (face);
  pango_font_description_set_size (desc, 20);

  context = sit_widget_get_pango_context (SIT_WIDGET (self));
  font = pango_context_load_font (context, desc);

  langs = pango_font_get_languages (font);
  if (langs)
    {
      for (i = 0; langs[i]; i++)
        {
          if (!g_hash_table_contains (self->language_table, langs[i]))
            {
              g_hash_table_add (self->language_table, langs[i]);
              if (get_language_name (langs[i]))
                {
                  const char *l = pango_language_to_string (langs[i]);
                  gulong id = 0;

                  /* Pre-select the default language */
                  if (pango_language_matches (default_lang, l))
                    id = g_signal_connect (model, "items-changed", G_CALLBACK (select_added), NULL);

                  sit_string_list_append (self->languages, l);

                  if (id)
                    g_signal_handler_disconnect (model, id);
                }
            }
        }
    }

  g_object_unref (font);
  pango_font_description_free (desc);
}

/* We incrementally populate our fontlist to prevent blocking
 * the font chooser for a long time with expensive FcFontSort
 * calls in pango for every row in the list).
 */
static gboolean
add_to_fontlist (SitWidget     *widget,
                 GdkFrameClock *clock,
                 gpointer       user_data)
{
  SitFontChooserWidget *self = SIT_FONT_CHOOSER_WIDGET (widget);
  SitSliceListModel *model = user_data;
  GListModel *child_model;
  guint i G_GNUC_UNUSED;
  guint n G_GNUC_UNUSED;

  if (sit_filter_list_model_get_model (self->filter_model) != G_LIST_MODEL (model))
    return G_SOURCE_REMOVE;

  child_model = sit_slice_list_model_get_model (model);

  n = sit_slice_list_model_get_size (model);

  for (i = n; i < n + 10; i++)
    {
      if (sit_filter_list_model_get_pending (SIT_FILTER_LIST_MODEL (self->filter_model)) != 0)
        {
          break;
        }
      gpointer item = g_list_model_get_item (child_model, i);
      if (!item)
        break;
      add_languages_from_font (self, item);
      g_object_unref (item);
    }

  n += 10;

  if (n >= g_list_model_get_n_items (child_model))
    n = G_MAXUINT;

  sit_slice_list_model_set_size (model, n);

  if (n == G_MAXUINT)
    {
      if (sit_single_selection_get_selected (SIT_SINGLE_SELECTION (self->selection)) == SIT_INVALID_LIST_POSITION)
        sit_font_chooser_widget_ensure_matching_selection (self);

      return G_SOURCE_REMOVE;
    }

  return G_SOURCE_CONTINUE;
}


static void
update_fontlist (SitFontChooserWidget *self)
{
  PangoFontMap *fontmap;
  GListModel *model;
  guint i, n_items;

  fontmap = self->font_map;
  if (!fontmap)
    fontmap = pango_cairo_font_map_get_default ();

  if ((self->level & SIT_FONT_CHOOSER_LEVEL_STYLE) == 0)
    model = g_object_ref (G_LIST_MODEL (fontmap));
  else
    model = G_LIST_MODEL (sit_flatten_list_model_new (G_LIST_MODEL (g_object_ref (fontmap))));

  model = G_LIST_MODEL (sit_slice_list_model_new (model, 0, 20));
  n_items = g_list_model_get_n_items (model);
  for (i = 0; i < n_items; i++)
    {
      gpointer item = g_list_model_get_item (model, i);
      if (item)
        {
          add_languages_from_font (self, item);
          g_object_unref (item);
        }
    }

  sit_widget_add_tick_callback (SIT_WIDGET (self), add_to_fontlist, g_object_ref (model), g_object_unref);

  sit_filter_list_model_set_model (self->filter_model, model);
  g_object_unref (model);
}

static void
setup_lang_item (SitSignalListItemFactory *factory,
                 gpointer                  item,
                 gpointer                  data)
{
  SitWidget *label;

  label = sit_label_new (NULL);
  sit_label_set_xalign (SIT_LABEL (label), 0);
  sit_list_item_set_child (SIT_LIST_ITEM (item), label);
}

static void
bind_lang_item (SitSignalListItemFactory *factory,
                gpointer                  item,
                gpointer                  data)
{
  SitWidget *label;
  gpointer obj;
  const char *str;
  PangoLanguage *language;
  const char *name;

  obj = sit_list_item_get_item (SIT_LIST_ITEM (item));
  if (!obj)
    return;
  str = sit_string_object_get_string (SIT_STRING_OBJECT (obj));

  language = pango_language_from_string (str);
  name = get_language_name (language);

  label = sit_list_item_get_child (SIT_LIST_ITEM (item));
  sit_label_set_label (SIT_LABEL (label), name);
}

static char *
lang_code_to_name (SitStringObject *obj)
{
  if (!obj)
    return g_strdup ("");
  const char *code = sit_string_object_get_string (obj);
  PangoLanguage *lang = pango_language_from_string (code);
  const char *name = get_language_name (lang);

  if (name)
    return g_strdup (name);

  return g_strdup ("");
}

static gboolean
update_language_filters_idle (gpointer user_data)
{
  SitFontChooserWidget *self = user_data;
  const char *text;

  text = sit_editable_get_text (SIT_EDITABLE (self->language_search_entry));
  sit_string_filter_set_search (self->language_name_filter, text);
  sit_string_filter_set_search (self->language_code_filter, text);

  g_object_unref (self);

  return G_SOURCE_REMOVE;
}

static void
on_language_search_changed (SitSearchEntry *entry, gpointer user_data)
{
  SitFontChooserWidget *self = user_data;
  g_idle_add (update_language_filters_idle, g_object_ref (self));
}

static void
on_language_selection_changed (SitSingleSelection *selection,
                               GParamSpec         *pspec,
                               gpointer            user_data)
{
  SitFontChooserWidget *self = user_data;
  update_filter_language (self);
}


static void
setup_language_list (SitFontChooserWidget *self)
{
  SitListItemFactory *factory;
  SitExpression *name_expression;
  SitExpression *code_expression;
  SitSingleSelection *selection;
  SitSortListModel *sorter;
  SitStringSorter *string_sorter;
  SitAnyFilter *any_filter;
  GListModel *model;

  self->languages = sit_string_list_new (NULL);
  self->language_table = g_hash_table_new (NULL, NULL);

  name_expression = sit_cclosure_expression_new (G_TYPE_STRING, NULL, 0, NULL,
                                                 (GCallback) lang_code_to_name,
                                                 NULL, NULL);

  code_expression = sit_property_expression_new (SIT_TYPE_STRING_OBJECT, NULL, "string");

  string_sorter = sit_string_sorter_new (sit_expression_ref (name_expression));
  sorter = sit_sort_list_model_new (G_LIST_MODEL (g_object_ref (self->languages)), SIT_SORTER (string_sorter));
  model = G_LIST_MODEL (sorter);

  self->language_name_filter = sit_string_filter_new (name_expression);
  sit_string_filter_set_ignore_case (self->language_name_filter, TRUE);
  sit_string_filter_set_match_mode (self->language_name_filter, SIT_STRING_FILTER_MATCH_MODE_SUBSTRING);

  self->language_code_filter = sit_string_filter_new (code_expression);
  sit_string_filter_set_ignore_case (self->language_code_filter, TRUE);
  sit_string_filter_set_match_mode (self->language_code_filter, SIT_STRING_FILTER_MATCH_MODE_SUBSTRING);

  any_filter = sit_any_filter_new ();
  sit_multi_filter_append (SIT_MULTI_FILTER (any_filter), g_object_ref (SIT_FILTER (self->language_name_filter)));
  sit_multi_filter_append (SIT_MULTI_FILTER (any_filter), g_object_ref (SIT_FILTER (self->language_code_filter)));

  self->language_filtered_model = sit_filter_list_model_new (model, SIT_FILTER (any_filter));
  model = G_LIST_MODEL (self->language_filtered_model);

  selection = sit_single_selection_new (model);
  sit_single_selection_set_autoselect (selection, FALSE);
  self->language_selection = g_object_ref (selection);
  sit_list_view_set_model (SIT_LIST_VIEW (self->language_list), SIT_SELECTION_MODEL (selection));
  g_object_unref (selection);

  g_signal_connect (self->language_selection, "notify::selected-item",
                    G_CALLBACK (on_language_selection_changed), self);

  g_signal_connect (self->language_search_entry, "search-changed",
                    G_CALLBACK (on_language_search_changed), self);

  factory = sit_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_lang_item), self);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_lang_item), self);
  sit_list_view_set_factory (SIT_LIST_VIEW (self->language_list), factory);
  g_object_unref (factory);
}

static void
sit_font_chooser_widget_init (SitFontChooserWidget *self)
{
  sit_widget_init_template (SIT_WIDGET (self));

  self->axes = g_hash_table_new_full (axis_hash, axis_equal, NULL, axis_free);

  /* Default preview string  */
  self->preview_text = g_strdup (pango_language_get_sample_string (NULL));
  self->show_preview_entry = TRUE;
  self->font_desc = pango_font_description_new ();
  self->level = SIT_FONT_CHOOSER_LEVEL_FAMILY |
                SIT_FONT_CHOOSER_LEVEL_STYLE |
                SIT_FONT_CHOOSER_LEVEL_SIZE;
  self->language = pango_language_get_default ();

  /* Set default preview text */
  sit_editable_set_text (SIT_EDITABLE (self->preview), self->preview_text);

  sit_font_chooser_widget_update_preview_attributes (self);

  /* Set the upper values of the spin/scale with G_MAXINT / PANGO_SCALE */
  sit_spin_button_set_range (SIT_SPIN_BUTTON (self->size_spin),
			     1.0, (double)(G_MAXINT / PANGO_SCALE));
  sit_adjustment_set_upper (sit_range_get_adjustment (SIT_RANGE (self->size_slider)),
			    (double)(G_MAXINT / PANGO_SCALE));

  self->tweak_action = G_ACTION (g_simple_action_new_stateful ("tweak", NULL, g_variant_new_boolean (FALSE)));
  g_signal_connect (self->tweak_action, "change-state", G_CALLBACK (change_tweak), self);

  g_object_set (self->language_search_entry, "placeholder-text", C_("Search placeholder for font language", "Language…"), NULL);
  
  setup_language_list (self);
  update_fontlist (self);

  /* Load data and set initial style-dependent parameters */
  sit_font_chooser_widget_populate_features (self);

  sit_font_chooser_widget_take_font_desc (self, NULL);
}

/**
 * sit_font_chooser_widget_new:
 *
 * Creates a new `SitFontChooserWidget`.
 *
 * Returns: a new `SitFontChooserWidget`
 *
 * Deprecated: 4.10: Direct use of `SitFontChooserWidget` is deprecated.
 */
SitWidget *
sit_font_chooser_widget_new (void)
{
  return g_object_new (SIT_TYPE_FONT_CHOOSER_WIDGET, NULL);
}

static void
sit_font_chooser_widget_finalize (GObject *object)
{
  SitFontChooserWidget *fontchooser = SIT_FONT_CHOOSER_WIDGET (object);

  if (fontchooser->font_desc)
    pango_font_description_free (fontchooser->font_desc);

  if (fontchooser->filter_data_destroy)
    fontchooser->filter_data_destroy (fontchooser->filter_data);

  g_free (fontchooser->preview_text);

  g_clear_object (&fontchooser->font_map);

  g_object_unref (fontchooser->tweak_action);

  g_list_free_full (fontchooser->feature_items, g_free);

  g_hash_table_unref (fontchooser->axes);

  g_free (fontchooser->font_features);

  g_clear_object (&fontchooser->filter);

  G_OBJECT_CLASS (sit_font_chooser_widget_parent_class)->finalize (object);
}

static gboolean
my_pango_font_family_equal (const char *familya,
                            const char *familyb)
{
  return g_ascii_strcasecmp (familya, familyb) == 0;
}

static void
sit_font_chooser_widget_ensure_matching_selection (SitFontChooserWidget *self)
{
  const char *desc_family;
  guint i, n;
  gpointer matched_item = NULL;
  
  desc_family = pango_font_description_get_family (self->font_desc);
  if (desc_family == NULL)
    {
      sit_single_selection_set_selected (self->selection, SIT_INVALID_LIST_POSITION);
      return;
    }
  
  n = g_list_model_get_n_items (G_LIST_MODEL (self->selection));
  for (i = 0; i < n; i++)
    {
      gpointer item;
      PangoFontFace *face;
      PangoFontFamily *family;
      PangoFontDescription *merged;

      item = g_list_model_get_item (G_LIST_MODEL (self->selection), i);
      if (!item)
        continue;
      
      if (PANGO_IS_FONT_FAMILY (item))
        {
          family = item;
          face = pango_font_family_get_face (family, NULL);
        }
      else
        {
          face = item;
          family = pango_font_face_get_family (face);
        }
      
      if (!face || !my_pango_font_family_equal (desc_family, pango_font_family_get_name (family)))
        {
          g_object_unref (item);
          continue;
        }
      
      merged = pango_font_face_describe (face);
      pango_font_description_merge_static (merged, self->font_desc, FALSE);
      
      if (pango_font_description_equal (merged, self->font_desc))
        {
          pango_font_description_free (merged);
          matched_item = item;
          break;
        }
      
      pango_font_description_free (merged);
      g_object_unref (item);
    }
  
  if (matched_item)
    {
      sit_list_view_scroll_to (SIT_LIST_VIEW (self->family_face_list), i,
                               SIT_LIST_SCROLL_SELECT | SIT_LIST_SCROLL_FOCUS, NULL);
      g_object_unref (matched_item);
    }
}


static PangoFontFace *
sit_font_chooser_widget_get_face (SitFontChooser *chooser)
{
  SitFontChooserWidget *self = SIT_FONT_CHOOSER_WIDGET (chooser);
  gpointer item;

  item = sit_single_selection_get_selected_item (self->selection);
  if (PANGO_IS_FONT_FAMILY (item))
    return pango_font_family_get_face (item, NULL);
  else
    return item;
}

static PangoFontFamily *
sit_font_chooser_widget_get_family (SitFontChooser *chooser)
{
  SitFontChooserWidget *self = SIT_FONT_CHOOSER_WIDGET (chooser);
  gpointer item;

  item = sit_single_selection_get_selected_item (self->selection);
  if (item == NULL)
    return NULL;

  if (PANGO_IS_FONT_FAMILY (item))
    return item;
  else
    return pango_font_face_get_family (item);
}

static int
sit_font_chooser_widget_get_size (SitFontChooser *chooser)
{
  SitFontChooserWidget *fontchooser = SIT_FONT_CHOOSER_WIDGET (chooser);
  PangoFontDescription *desc = sit_font_chooser_widget_get_font_desc (fontchooser);

  if (desc)
    return pango_font_description_get_size (desc);

  return -1;
}

static char *
sit_font_chooser_widget_get_font (SitFontChooserWidget *fontchooser)
{
  PangoFontDescription *desc = sit_font_chooser_widget_get_font_desc (fontchooser);

  if (desc)
    return pango_font_description_to_string (desc);

  return NULL;
}

static PangoFontDescription *
sit_font_chooser_widget_get_font_desc (SitFontChooserWidget *self)
{
  if (sit_single_selection_get_selected_item (self->selection))
    return self->font_desc;

  return NULL;
}

static void
sit_font_chooser_widget_set_font (SitFontChooserWidget *fontchooser,
                                  const char           *fontname)
{
  PangoFontDescription *font_desc;

  font_desc = pango_font_description_from_string (fontname);
  sit_font_chooser_widget_take_font_desc (fontchooser, font_desc);
}

/* OpenType variations */

static void
add_font_variations (SitFontChooserWidget *fontchooser,
                     GString              *s)
{
  GHashTableIter iter;
  Axis *axis;

  g_hash_table_iter_init (&iter, fontchooser->axes);
  while (g_hash_table_iter_next (&iter, (gpointer *)NULL, (gpointer *)&axis))
    {
      double value;
      char buf[128];

      value = sit_adjustment_get_value (axis->adjustment);

      if (value == axis->default_value)
        continue;

      hb_variation_to_string (&(hb_variation_t) { axis->tag, value }, buf, sizeof (buf));

      if (s->len > 0)
        g_string_append_c (s, ',');
      g_string_append (s, buf);
    }
}

static void
adjustment_changed (SitAdjustment *adjustment,
                    Axis          *axis)
{
  SitFontChooserWidget *fontchooser = SIT_FONT_CHOOSER_WIDGET (axis->fontchooser);
  PangoFontDescription *font_desc;
  GString *s;

  fontchooser->updating_variations = TRUE;

  s = g_string_new ("");
  add_font_variations (fontchooser, s);

  font_desc = pango_font_description_new ();
  pango_font_description_set_variations (font_desc, s->str);
  sit_font_chooser_widget_take_font_desc (fontchooser, font_desc);

  g_string_free (s, TRUE);

  fontchooser->updating_variations = FALSE;
}

static gboolean
should_show_axis (hb_ot_var_axis_info_t *ax)
{
  return (ax->flags & HB_OT_VAR_AXIS_FLAG_HIDDEN) == 0;
}

static gboolean
is_named_instance (hb_font_t *font)
{
  /* FIXME */
  return FALSE;
}

static struct {
  guint32 tag;
  const char *name;
} axis_names[] = {
  { HB_OT_TAG_VAR_AXIS_WIDTH,        NC_("Font variation axis", "Width") },
  { HB_OT_TAG_VAR_AXIS_WEIGHT,       NC_("Font variation axis", "Weight") },
  { HB_OT_TAG_VAR_AXIS_ITALIC,       NC_("Font variation axis", "Italic") },
  { HB_OT_TAG_VAR_AXIS_SLANT,        NC_("Font variation axis", "Slant") },
  { HB_OT_TAG_VAR_AXIS_OPTICAL_SIZE, NC_("Font variation axis", "Optical Size") },
};

static gboolean
add_axis (SitFontChooserWidget  *fontchooser,
          hb_font_t             *hb_font,
          hb_ot_var_axis_info_t *ax,
          int                    value,
          int                    row)
{
  hb_face_t *hb_face;
  Axis *axis;
  const char *name;
  char buffer[20];
  unsigned int buffer_len = 20;
  int i;

  hb_face = hb_font_get_face (hb_font);

  axis = g_new (Axis, 1);
  axis->tag = ax->tag;
  axis->default_value = ax->default_value;
  axis->fontchooser = SIT_WIDGET (fontchooser);

  hb_ot_name_get_utf8 (hb_face, ax->name_id, HB_LANGUAGE_INVALID, &buffer_len, buffer);
  name = buffer;

  for (i = 0; i < G_N_ELEMENTS (axis_names); i++)
    {
      if (axis_names[i].tag == ax->tag)
        {
          name = g_dpgettext2 (NULL, "Font variation axis", axis_names[i].name);
          break;
        }
    }

  axis->label = sit_label_new (name);

  sit_widget_set_halign (axis->label, SIT_ALIGN_START);
  sit_widget_set_valign (axis->label, SIT_ALIGN_BASELINE_FILL);
  sit_grid_attach (SIT_GRID (fontchooser->axis_grid), axis->label, 0, row, 1, 1);
  axis->adjustment = sit_adjustment_new ((double)value,
                                         (double)ax->min_value,
                                         (double)ax->max_value,
                                         1.0, 10.0, 0.0);
  axis->scale = sit_scale_new (SIT_ORIENTATION_HORIZONTAL, axis->adjustment);
  sit_accessible_update_relation (SIT_ACCESSIBLE (axis->scale),
                                  SIT_ACCESSIBLE_RELATION_LABELLED_BY, axis->label, NULL,
                                  -1);
  sit_scale_add_mark (SIT_SCALE (axis->scale), (double)ax->default_value, SIT_POS_TOP, NULL);
  sit_widget_set_valign (axis->scale, SIT_ALIGN_BASELINE_FILL);
  sit_widget_set_hexpand (axis->scale, TRUE);
  sit_widget_set_size_request (axis->scale, 100, -1);
  sit_scale_set_draw_value (SIT_SCALE (axis->scale), FALSE);
  sit_grid_attach (SIT_GRID (fontchooser->axis_grid), axis->scale, 1, row, 1, 1);
  axis->spin = sit_spin_button_new (axis->adjustment, 0, 0);
  sit_accessible_update_relation (SIT_ACCESSIBLE (axis->spin),
                                  SIT_ACCESSIBLE_RELATION_LABELLED_BY, axis->label, NULL,
                                  -1);
  g_signal_connect (axis->spin, "output", G_CALLBACK (output_cb), fontchooser);
  sit_widget_set_valign (axis->spin, SIT_ALIGN_BASELINE_FILL);
  sit_grid_attach (SIT_GRID (fontchooser->axis_grid), axis->spin, 2, row, 1, 1);

  g_hash_table_add (fontchooser->axes, axis);

  adjustment_changed (axis->adjustment, axis);
  g_signal_connect (axis->adjustment, "value-changed", G_CALLBACK (adjustment_changed), axis);
  if (is_named_instance (hb_font) || !should_show_axis (ax))
    {
      sit_widget_set_visible (axis->label, FALSE);
      sit_widget_set_visible (axis->scale, FALSE);
      sit_widget_set_visible (axis->spin, FALSE);

      return FALSE;
    }

  return TRUE;
}

#if HB_VERSION_ATLEAST (3, 3, 0)
static void
get_axes_and_values (hb_font_t             *font,
                     unsigned int           n_axes,
                     hb_ot_var_axis_info_t *axes,
                     float                 *coords)
{
  const float *dcoords;
  unsigned int length = n_axes;

  hb_ot_var_get_axis_infos (hb_font_get_face (font), 0, &length, axes);

  dcoords = hb_font_get_var_coords_design (font, &length);
  if (dcoords)
    memcpy (coords, dcoords, sizeof (float) * length);
  else
    {
      for (int i = 0; i < n_axes; i++)
        {
          hb_ot_var_axis_info_t *axis = &axes[i];
          coords[axis->axis_index] = axis->default_value;
        }
    }
}

#else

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
get_axes_and_values (hb_font_t             *font,
                     unsigned int           n_axes,
                     hb_ot_var_axis_info_t *axes,
                     float                 *coords)
{
  const int *ncoords;
  unsigned int length = n_axes;

  hb_ot_var_get_axis_infos (hb_font_get_face (font), 0, &length, axes);

  ncoords = hb_font_get_var_coords_normalized (font, &length);

  for (int i = 0; i < n_axes; i++)
    {
      hb_ot_var_axis_info_t *axis = &axes[i];
      int idx = axis->axis_index;
      if (ncoords)
        coords[idx] = denorm_coord (axis, ncoords[idx]);
      else
        coords[idx] = axis->default_value;
    }
}
#endif

static gboolean
sit_font_chooser_widget_update_font_variations (SitFontChooserWidget *fontchooser)
{
  PangoFont *pango_font;
  hb_font_t *hb_font;
  hb_face_t *hb_face;
  unsigned int n_axes;
  hb_ot_var_axis_info_t *axes;
  float *coords;
  gboolean has_axis = FALSE;
  int i;

  if (fontchooser->updating_variations)
    return FALSE;

  g_hash_table_foreach (fontchooser->axes, axis_remove, fontchooser);
  g_hash_table_remove_all (fontchooser->axes);

  if ((fontchooser->level & SIT_FONT_CHOOSER_LEVEL_VARIATIONS) == 0)
    return FALSE;

  pango_font = pango_context_load_font (sit_widget_get_pango_context (SIT_WIDGET (fontchooser)),
                                        fontchooser->font_desc);
  hb_font = pango_font_get_hb_font (pango_font);
  hb_face = hb_font_get_face (hb_font);

  if (!hb_ot_var_has_data (hb_face))
    return FALSE;

  n_axes = hb_ot_var_get_axis_count (hb_face);
  axes = g_alloca (sizeof (hb_ot_var_axis_info_t) * n_axes);
  coords = g_alloca (sizeof (float) * n_axes);
  get_axes_and_values (hb_font, n_axes, axes, coords);

  for (i = 0; i < n_axes; i++)
    {
      if (add_axis (fontchooser, hb_font, &axes[i], coords[axes[i].axis_index], i + 4))
        has_axis = TRUE;
    }

  g_object_unref (pango_font);

  return has_axis;
}

/* OpenType features */

/* look for a lang / script combination that matches the
 * language property and is supported by the hb_face. If
 * none is found, return the default lang / script tags.
 */
static void
find_language_and_script (SitFontChooserWidget *fontchooser,
                          hb_face_t            *hb_face,
                          hb_tag_t             *lang_tag,
                          hb_tag_t             *script_tag)
{
  int i, j, k;
  hb_tag_t scripts[80];
  unsigned int n_scripts;
  unsigned int count;
  hb_tag_t table[2] = { HB_OT_TAG_GSUB, HB_OT_TAG_GPOS };
  hb_language_t lang;
  const char *langname, *p;

  langname = pango_language_to_string (fontchooser->language);
  p = strchr (langname, '-');
  lang = hb_language_from_string (langname, p ? p - langname : -1);

  n_scripts = 0;
  for (i = 0; i < 2; i++)
    {
      count = G_N_ELEMENTS (scripts);
      hb_ot_layout_table_get_script_tags (hb_face, table[i], n_scripts, &count, scripts);
      n_scripts += count;
    }

  for (j = 0; j < n_scripts; j++)
    {
      hb_tag_t languages[80];
      unsigned int n_languages;

      n_languages = 0;
      for (i = 0; i < 2; i++)
        {
          count = G_N_ELEMENTS (languages);
          hb_ot_layout_script_get_language_tags (hb_face, table[i], j, n_languages, &count, languages);
          n_languages += count;
        }

      for (k = 0; k < n_languages; k++)
        {
          if (lang == hb_ot_tag_to_language (languages[k]))
            {
              *script_tag = scripts[j];
              *lang_tag = languages[k];
              return;
            }
        }
    }

  *lang_tag = HB_OT_TAG_DEFAULT_LANGUAGE;
  *script_tag = HB_OT_TAG_DEFAULT_SCRIPT;
}

typedef struct {
  hb_tag_t tag;
  const char *name;
  SitWidget *top;
  SitWidget *feat;
  SitWidget *example;
} FeatureItem;

static char *
get_feature_display_name (hb_tag_t tag)
{
  int i;
  char buf[5] = { 0, };

  hb_tag_to_string (tag, buf);

  if (buf[0] == 's' && buf[1] == 's' && g_ascii_isdigit (buf[2]) && g_ascii_isdigit (buf[3]))
    {
      int num = (buf[2] - '0') * 10 + (buf[3] - '0');
      return g_strdup_printf (g_dpgettext2 (NULL, "OpenType layout", "Stylistic Set %d"), num);
    }

  if (buf[0] == 'c' && buf[1] == 'v' && g_ascii_isdigit (buf[2]) && g_ascii_isdigit (buf[3]))
    {
      int num = (buf[2] - '0') * 10 + (buf[3] - '0');
      return g_strdup_printf (g_dpgettext2 (NULL, "OpenType layout", "Character Variant %d"), num);
    }

  for (i = 0; i < G_N_ELEMENTS (open_type_layout_features); i++)
    {
      if (tag == open_type_layout_features[i].tag)
        return g_strdup (g_dpgettext2 (NULL, "OpenType layout", open_type_layout_features[i].name));
    }

  return NULL;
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

static char *
find_affected_text (SitFontChooserWidget *fontchooser,
                    hb_tag_t    feature_tag,
                    hb_font_t  *hb_font,
                    hb_tag_t    script_tag,
                    hb_tag_t    lang_tag,
                    int         max_chars)
{
  hb_face_t *hb_face;
  unsigned int script_index = 0;
  unsigned int lang_index = 0;
  unsigned int feature_index = 0;
  GString *chars;

  hb_face = hb_font_get_face (hb_font);

  chars = g_string_new ("");

  hb_ot_layout_table_find_script (hb_face, HB_OT_TAG_GSUB, script_tag, &script_index);

  hb_ot_layout_script_select_language (hb_face, HB_OT_TAG_GSUB, script_index, 1, &lang_tag, &lang_index);

  if (hb_ot_layout_language_find_feature (hb_face,
                                          HB_OT_TAG_GSUB,
                                          script_index,
                                          lang_index,
                                          feature_tag,
                                          &feature_index))
    {
      unsigned int lookup_indexes[32];
      unsigned int lookup_count = 32;
      unsigned int count;
      int n_chars = 0;

      count = hb_ot_layout_feature_get_characters (hb_face,
                                                   HB_OT_TAG_GSUB,
                                                   feature_index,
                                                   0,
                                                   NULL, NULL);
      if (count > 0)
        {
          hb_codepoint_t *ch;

          ch = g_alloca (sizeof (hb_codepoint_t) * count);
          hb_ot_layout_feature_get_characters (hb_face,
                                               HB_OT_TAG_GSUB,
                                               feature_index,
                                               0,
                                               &count,
                                               ch);

          for (unsigned int i = 0; i < MIN (count, max_chars); i++)
            g_string_append_unichar (chars, ch[i]);
        }
      else
        {
          count  = hb_ot_layout_feature_get_lookups (hb_face,
                                                     HB_OT_TAG_GSUB,
                                                     feature_index,
                                                     0,
                                                     &lookup_count,
                                                     lookup_indexes);
          if (count > 0)
            {
              hb_set_t *glyphs_before = NULL;
              hb_set_t *glyphs_after = NULL;
              hb_set_t *glyphs_output = NULL;
              hb_set_t *glyphs_input;
              hb_codepoint_t gid;
              char buf[5] = { 0, };

              hb_tag_to_string (feature_tag, buf);

              glyphs_input = hb_set_create ();

              for (int i = 0; i < count; i++)
                {
                  hb_ot_layout_lookup_collect_glyphs (hb_face,
                                                      HB_OT_TAG_GSUB,
                                                      lookup_indexes[i],
                                                      glyphs_before,
                                                      glyphs_input,
                                                      glyphs_after,
                                                      glyphs_output);
                }

              if (!fontchooser->glyphmap)
                {
                  fontchooser->glyphmap = hb_map_create ();
                  for (hb_codepoint_t ch = 0; ch < 0xffff; ch++)
                    {
                      hb_codepoint_t glyph = 0;
                      if (hb_font_get_nominal_glyph (hb_font, ch, &glyph) &&
                         !hb_map_has (fontchooser->glyphmap, glyph))
                        hb_map_set (fontchooser->glyphmap, glyph, ch);
                    }
                }

              gid = HB_SET_VALUE_INVALID;
              while (hb_set_next (glyphs_input, &gid))
                {
                  hb_codepoint_t ch;

                  if (n_chars == max_chars)
                    {
                      g_string_append (chars, "…");
                      break;
                    }
                  ch = hb_map_get (fontchooser->glyphmap, gid);
                  if (ch != HB_MAP_VALUE_INVALID)
                    {
                      g_string_append_unichar (chars, (gunichar)ch);
                      n_chars++;
                    }
                }

              hb_set_destroy (glyphs_input);
            }
        }
    }

  return g_string_free (chars, FALSE);
}

static char *
get_name (hb_face_t       *hb_face,
          hb_ot_name_id_t  id)
{
  unsigned int len;
  char *name;

  len = hb_ot_name_get_utf8 (hb_face, id, HB_LANGUAGE_INVALID, NULL, NULL);
  len++;
  name = g_new (char, len);
  hb_ot_name_get_utf8 (hb_face, id, HB_LANGUAGE_INVALID, &len, name);

  return name;
}

static void
update_feature_label (SitFontChooserWidget *fontchooser,
                      FeatureItem          *item,
                      hb_font_t            *hb_font,
                      hb_tag_t              script_tag,
                      hb_tag_t              lang_tag)
{
  hb_face_t *hb_face;
  unsigned int script_index, lang_index, feature_index;
  hb_ot_name_id_t label_id, first_param_id;
  unsigned int num_params;
  const char *feat[] = { "salt", "swsh", "nalt", NULL };

  hb_face = hb_font_get_face (hb_font);

  if (!g_strv_contains (feat, item->name) &&
      (!(g_str_has_prefix (item->name, "ss") || g_str_has_prefix (item->name, "cv")) ||
       !g_ascii_isdigit (item->name[2]) || !g_ascii_isdigit (item->name[3])))
    return;

  hb_ot_layout_table_find_script (hb_face, HB_OT_TAG_GSUB, script_tag, &script_index);

  hb_ot_layout_script_select_language (hb_face, HB_OT_TAG_GSUB, script_index, 1, &lang_tag, &lang_index);

  if (hb_ot_layout_language_find_feature (hb_face, HB_OT_TAG_GSUB, script_index, lang_index, item->tag, &feature_index))
    {
      char *label;

      if (!hb_ot_layout_feature_get_name_ids (hb_face, HB_OT_TAG_GSUB, feature_index, &label_id, NULL, NULL, &num_params, &first_param_id))
        {
          label_id = HB_OT_NAME_ID_INVALID;
          num_params = 0;
        }

      if (label_id != HB_OT_NAME_ID_INVALID)
        label = get_name (hb_face, label_id);
      else
        label = get_feature_display_name (item->tag);

      if (SIT_IS_CHECK_BUTTON (item->feat))
        sit_check_button_set_label (SIT_CHECK_BUTTON (item->feat), label);
      else
        {
          SitWidget *l = sit_widget_get_prev_sibling (item->feat);
          sit_label_set_label (SIT_LABEL (l), label);
        }

      g_free (label);

      if (SIT_IS_DROP_DOWN (item->feat))
        {
          unsigned int n_lookups;
          SitStringList *strings;
          unsigned int *lookups;
          unsigned int n_alternates;

          n_lookups = hb_ot_layout_feature_get_lookups (hb_face,
                                                        HB_OT_TAG_GSUB,
                                                        feature_index,
                                                        0,
                                                        NULL, NULL);

          lookups = g_alloca (sizeof (unsigned int) * n_lookups);
          hb_ot_layout_feature_get_lookups (hb_face,
                                            HB_OT_TAG_GSUB,
                                            feature_index,
                                            0,
                                            &n_lookups,
                                            lookups);

          n_alternates = 0;
          for (unsigned int l = 0; l < n_lookups; l++)
            {
              hb_set_t *glyphs;
              hb_codepoint_t glyph_index;
              unsigned int lookup = lookups[l];

              glyphs = hb_set_create ();

              hb_ot_layout_lookup_collect_glyphs (hb_face,
                                                  HB_OT_TAG_GSUB,
                                                  lookup,
                                                  NULL,
                                                  glyphs,
                                                  NULL, NULL);

              glyph_index = HB_SET_VALUE_INVALID;
              while (hb_set_next (glyphs, &glyph_index))
                n_alternates = MAX (n_alternates,
                                    hb_ot_layout_lookup_get_glyph_alternates (hb_face,
                                                                              lookup,
                                                                              glyph_index,
                                                                              0, NULL, NULL));

              hb_set_destroy (glyphs);
            }

          strings = sit_string_list_new (NULL);
          sit_string_list_append (strings, C_("Font feature value", "Default"));
          for (unsigned int i = 0; i < num_params; i++)
            {
              char *name;
              name = get_name (hb_face, first_param_id + i);
              sit_string_list_append (strings, name);
              g_free (name);
            }

          for (int i = num_params; i < n_alternates; i++)
            {
              char buf[64];
              g_snprintf (buf, sizeof (buf), "%d", i + 1);
              sit_string_list_append (strings, buf);
            }

          if (g_list_model_get_n_items (G_LIST_MODEL (strings)) == 1)
            sit_string_list_append (strings, C_("Font feature value", "Enable"));

          sit_drop_down_set_model (SIT_DROP_DOWN (item->feat), G_LIST_MODEL (strings));
          g_object_unref (strings);
        }
    }
  else
    {
      char *label = get_feature_display_name (item->tag);
      sit_check_button_set_label (SIT_CHECK_BUTTON (item->feat), label);
      g_free (label);
    }
}

static void
update_feature_example (SitFontChooserWidget *fontchooser,
                        FeatureItem          *item,
                        hb_font_t            *hb_font,
                        hb_tag_t              script_tag,
                        hb_tag_t              lang_tag,
                        PangoFontDescription *font_desc)
{
  const char *letter_case[] = { "smcp", "c2sc", "pcap", "c2pc", "unic", "cpsp", "case", NULL };
  const char *number_case[] = { "xxnc", "lnum", "onum", NULL };
  const char *number_spacing[] = { "xxns", "pnum", "tnum", NULL };
  const char *fraction[] = { "xxnf", "frac", "afrc", NULL };
  const char *char_variants[] = {
    "zero", "sinf", "nalt",
    "swsh", "cswh", "calt", "falt", "hist", "salt", "jalt", "titl", "rand",
    "ss01", "ss02", "ss03", "ss04", "ss05", "ss06", "ss07", "ss08", "ss09", "ss10",
    "ss11", "ss12", "ss13", "ss14", "ss15", "ss16", "ss17", "ss18", "ss19", "ss20",
    "cv01", "cv02", "cv03", "cv04", "cv05", "cv06", "cv07", "cv08", "cv09", "cv10",
    "cv11", "cv12", "cv13", "cv14", "cv15", "cv16", "cv17", "cv18", "cv19", "cv20",
    "cv21", "cv22", "cv23", "cv24", "cv25", "cv26", "cv27", "cv28", "cv29", "cv30",
    "cv31", "cv32", "cv33", "cv34", "cv35", "cv36", "cv37", "cv38", "cv39", "cv40",
    "cv41", "cv42", "cv43", "cv44", "cv45", "cv46", "cv47", "cv48", "cv49", "cv50",
    "cv51", "cv52", "cv53", "cv54", "cv55", "cv56", "cv57", "cv58", "cv59", "cv60",
    "cv61", "cv62", "cv63", "cv64", "cv65", "cv66", "cv67", "cv68", "cv69", "cv70",
    "cv71", "cv72", "cv73", "cv74", "cv75", "cv76", "cv77", "cv78", "cv79", "cv80",
    "cv81", "cv82", "cv83", "cv84", "cv85", "cv86", "cv87", "cv88", "cv89", "cv90",
    "cv91", "cv92", "cv93", "cv94", "cv95", "cv96", "cv97", "cv98", "cv99",
    NULL };

  if (g_strv_contains (number_case, item->name) ||
      g_strv_contains (number_spacing, item->name) ||
      g_strv_contains (fraction, item->name))
    {
      PangoAttrList *attrs;
      PangoAttribute *attr;
      PangoFontDescription *desc;
      char *str;

      attrs = pango_attr_list_new ();

      desc = pango_font_description_copy (font_desc);
      pango_font_description_unset_fields (desc, PANGO_FONT_MASK_SIZE);
      pango_attr_list_insert (attrs, pango_attr_font_desc_new (desc));
      pango_font_description_free (desc);
      str = g_strconcat (item->name, " 1", NULL);
      attr = pango_attr_font_features_new (str);
      pango_attr_list_insert (attrs, attr);

      if (g_strv_contains (fraction, item->name))
        sit_label_set_text (SIT_LABEL (item->example), "1/2 2/3 7/8");
      else
        sit_label_set_text (SIT_LABEL (item->example), "0123456789");
      sit_label_set_attributes (SIT_LABEL (item->example), attrs);

      pango_attr_list_unref (attrs);
    }
  else if (g_strv_contains (letter_case, item->name) ||
           g_strv_contains (char_variants, item->name))
    {
      char *input = NULL;
      char *text;

      if (strcmp (item->name, "case") == 0)
        input = g_strdup ("A-B[Cq]");
      else if (g_strv_contains (letter_case, item->name))
        input = g_strdup ("AaBbCc…");
      else if (strcmp (item->name, "zero") == 0)
        input = g_strdup ("0");
      else if (strcmp (item->name, "sinf") == 0)
        input = g_strdup ("H2O");
      else
        input = find_affected_text (fontchooser, item->tag, hb_font, script_tag, lang_tag, 10);

      if (input[0] != '\0')
        {
          PangoAttrList *attrs;
          PangoAttribute *attr;
          PangoFontDescription *desc;
          char *str;

          text = g_strconcat (input, " → ", input, NULL);

          attrs = pango_attr_list_new ();

          desc = pango_font_description_copy (font_desc);
          pango_font_description_unset_fields (desc, PANGO_FONT_MASK_SIZE);
          pango_attr_list_insert (attrs, pango_attr_font_desc_new (desc));
          pango_font_description_free (desc);
          str = g_strconcat (item->name, " 0", NULL);
          attr = pango_attr_font_features_new (str);
          attr->start_index = 0;
          attr->end_index = strlen (input);
          pango_attr_list_insert (attrs, attr);
          attr = pango_attr_fallback_new (FALSE);
          attr->start_index = 0;
          attr->end_index = strlen (input);
          pango_attr_list_insert (attrs, attr);
          g_free (str);
          str = g_strconcat (item->name, " 1", NULL);
          attr = pango_attr_font_features_new (str);
          attr->start_index = strlen (input) + strlen (" → ");
          attr->end_index = attr->start_index + strlen (input);
          pango_attr_list_insert (attrs, attr);
          attr = pango_attr_fallback_new (FALSE);
          attr->start_index = strlen (input) + strlen (" → ");
          attr->end_index = attr->start_index + strlen (input);
          pango_attr_list_insert (attrs, attr);
          g_free (str);

          sit_label_set_text (SIT_LABEL (item->example), text);
          sit_label_set_attributes (SIT_LABEL (item->example), attrs);
          sit_label_set_ellipsize (SIT_LABEL (item->example), PANGO_ELLIPSIZE_END);

          g_free (text);
          pango_attr_list_unref (attrs);
        }
      else
        sit_label_set_markup (SIT_LABEL (item->example), "");
      g_free (input);
    }
}

static void
font_feature_toggled_cb (SitCheckButton *check_button,
                         gpointer        user_data)
{
  SitFontChooserWidget *fontchooser = user_data;

  set_inconsistent (check_button, FALSE);
  update_font_features (fontchooser);
}

static void
add_check_group (SitFontChooserWidget  *fontchooser,
                 const char            *title,
                 const char           **tags,
                 unsigned int           n_tags)
{
  SitWidget *label;
  SitWidget *group;
  PangoAttrList *attrs;
  int i;

  group = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_widget_set_halign (group, SIT_ALIGN_FILL);

  label = sit_label_new (title);
  sit_label_set_xalign (SIT_LABEL (label), 0.0);
  sit_widget_set_halign (label, SIT_ALIGN_START);
  g_object_set (label, "margin-top", 10, "margin-bottom", 10, NULL);
  attrs = pango_attr_list_new ();
  pango_attr_list_insert (attrs, pango_attr_weight_new (PANGO_WEIGHT_BOLD));
  sit_label_set_attributes (SIT_LABEL (label), attrs);
  pango_attr_list_unref (attrs);
  sit_box_append (SIT_BOX (group), label);

  for (i = 0; i < n_tags; i++)
    {
      hb_tag_t tag;
      SitWidget *feat;
      FeatureItem *item;
      SitGesture *gesture;
      SitWidget *box;
      SitWidget *example;
      char *name;

      tag = hb_tag_from_string (tags[i], -1);

      name = get_feature_display_name (tag);
      feat = sit_check_button_new_with_label (name);
      g_free (name);
      set_inconsistent (SIT_CHECK_BUTTON (feat), TRUE);
      g_signal_connect (feat, "toggled", G_CALLBACK (font_feature_toggled_cb), fontchooser);
      g_signal_connect_swapped (feat, "notify::inconsistent", G_CALLBACK (update_font_features), fontchooser);

      gesture = sit_gesture_click_new ();
      sit_gesture_single_set_button (SIT_GESTURE_SINGLE (gesture), GDK_BUTTON_SECONDARY);
      g_signal_connect (gesture, "pressed", G_CALLBACK (feat_pressed), feat);
      sit_widget_add_controller (feat, SIT_EVENT_CONTROLLER (gesture));

      example = sit_label_new ("");
      sit_label_set_selectable (SIT_LABEL (example), TRUE);
      sit_widget_set_halign (example, SIT_ALIGN_START);

      box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);
      sit_box_set_homogeneous (SIT_BOX (box), TRUE);
      sit_box_append (SIT_BOX (box), feat);
      sit_box_append (SIT_BOX (box), example);
      sit_box_append (SIT_BOX (group), box);

      item = g_new (FeatureItem, 1);
      item->name = tags[i];
      item->tag = tag;
      item->top = box;
      item->feat = feat;
      item->example = example;

      fontchooser->feature_items = g_list_prepend (fontchooser->feature_items, item);
    }

  sit_box_append (SIT_BOX (fontchooser->feature_box), group);
}

static void
font_enum_feature_changed_cb (GObject    *object,
                              GParamSpec *pspec,
                              gpointer    data)
{
  SitFontChooserWidget *fontchooser = data;

  update_font_features (fontchooser);
}

static void
add_enum_group (SitFontChooserWidget  *fontchooser,
                const char            *title,
                const char           **tags,
                unsigned int           n_tags)
{
  SitWidget *label = NULL;
  SitWidget *group;
  PangoAttrList *attrs;
  int i;

  group = sit_grid_new ();
  sit_grid_set_row_spacing (SIT_GRID (group), 6);
  sit_grid_set_column_spacing (SIT_GRID (group), 12);

  if (title)
    {
      label = sit_label_new (title);
      sit_label_set_xalign (SIT_LABEL (label), 0.0);
      sit_widget_set_halign (label, SIT_ALIGN_START);
      g_object_set (label, "margin-top", 10, "margin-bottom", 10, NULL);
      attrs = pango_attr_list_new ();
      pango_attr_list_insert (attrs, pango_attr_weight_new (PANGO_WEIGHT_BOLD));
      sit_label_set_attributes (SIT_LABEL (label), attrs);
      pango_attr_list_unref (attrs);
      sit_grid_attach (SIT_GRID (group), label, 0, -1, 3, 1);
    }

  for (i = 0; i < n_tags; i++)
    {
      hb_tag_t tag;
      SitWidget *feat;
      FeatureItem *item;
      SitWidget *example;
      char *name;

      tag = hb_tag_from_string (tags[i], -1);

      name = get_feature_display_name (tag);
      label = sit_label_new (name);
      sit_label_set_xalign (SIT_LABEL (label), 0);
      sit_grid_attach (SIT_GRID (group), label, 0, i, 1, 1);
      g_free (name);

      feat = sit_drop_down_new (NULL, NULL);
      sit_grid_attach (SIT_GRID (group), feat, 1, i, 1, 1);

      sit_label_set_mnemonic_widget (SIT_LABEL (label), feat);

      g_signal_connect (feat, "notify::selected", G_CALLBACK (font_enum_feature_changed_cb), fontchooser);

      example = sit_label_new ("");
      sit_label_set_selectable (SIT_LABEL (example), TRUE);
      sit_widget_set_halign (example, SIT_ALIGN_START);

      sit_grid_attach (SIT_GRID (group), example, 2, i, 1, 1);

      item = g_new (FeatureItem, 1);
      item->name = tags[i];
      item->tag = tag;
      item->top = NULL;
      item->feat = feat;
      item->example = example;

      fontchooser->feature_items = g_list_prepend (fontchooser->feature_items, item);
    }

  sit_box_append (SIT_BOX (fontchooser->feature_box), group);
}

static void
add_radio_group (SitFontChooserWidget  *fontchooser,
                 const char            *title,
                 const char           **tags,
                 unsigned int           n_tags)
{
  SitWidget *label;
  SitWidget *group;
  int i;
  SitWidget *group_button = NULL;
  PangoAttrList *attrs;

  group = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_widget_set_halign (group, SIT_ALIGN_FILL);

  label = sit_label_new (title);
  sit_label_set_xalign (SIT_LABEL (label), 0.0);
  sit_widget_set_halign (label, SIT_ALIGN_START);
  g_object_set (label, "margin-top", 10, "margin-bottom", 10, NULL);
  attrs = pango_attr_list_new ();
  pango_attr_list_insert (attrs, pango_attr_weight_new (PANGO_WEIGHT_BOLD));
  sit_label_set_attributes (SIT_LABEL (label), attrs);
  pango_attr_list_unref (attrs);
  sit_box_append (SIT_BOX (group), label);
  sit_accessible_update_relation (SIT_ACCESSIBLE (group),
                                  SIT_ACCESSIBLE_RELATION_LABELLED_BY, label, NULL,
                                  -1);

  for (i = 0; i < n_tags; i++)
    {
      hb_tag_t tag;
      SitWidget *feat;
      FeatureItem *item;
      char *name;
      SitWidget *box;
      SitWidget *example;

      tag = hb_tag_from_string (tags[i], -1);
      name = get_feature_display_name (tag);
      feat = sit_check_button_new_with_label (name ? name : _("Default"));
      g_free (name);
      if (group_button == NULL)
        group_button = feat;
      else
        sit_check_button_set_group (SIT_CHECK_BUTTON (feat), SIT_CHECK_BUTTON (group_button));

      g_signal_connect_swapped (feat, "notify::active", G_CALLBACK (update_font_features), fontchooser);
      g_object_set_data (G_OBJECT (feat), "default", group_button);

      example = sit_label_new ("");
      sit_label_set_selectable (SIT_LABEL (example), TRUE);
      sit_widget_set_halign (example, SIT_ALIGN_START);

      box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);
      sit_box_set_homogeneous (SIT_BOX (box), TRUE);
      sit_box_append (SIT_BOX (box), feat);
      sit_box_append (SIT_BOX (box), example);
      sit_box_append (SIT_BOX (group), box);

      item = g_new (FeatureItem, 1);
      item->name = tags[i];
      item->tag = tag;
      item->top = box;
      item->feat = feat;
      item->example = example;

      fontchooser->feature_items = g_list_prepend (fontchooser->feature_items, item);
    }

  sit_box_append (SIT_BOX (fontchooser->feature_box), group);
}

static void
sit_font_chooser_widget_populate_features (SitFontChooserWidget *fontchooser)
{
  const char *ligatures[] = { "liga", "dlig", "hlig", "clig" };
  const char *letter_case[] = { "smcp", "c2sc", "pcap", "c2pc", "unic", "cpsp", "case" };
  const char *number_case[] = { "xxnc", "lnum", "onum" };
  const char *number_spacing[] = { "xxns", "pnum", "tnum" };
  const char *fractions[] = { "xxnf", "frac", "afrc" };
  const char *numeric_extras[] = { "zero", "sinf" };
  const char *style_variants[] = {
    "cswh", "calt", "falt", "hist", "jalt", "titl", "rand",
    "ss01", "ss02", "ss03", "ss04", "ss05", "ss06", "ss07", "ss08", "ss09", "ss10",
    "ss11", "ss12", "ss13", "ss14", "ss15", "ss16", "ss17", "ss18", "ss19", "ss20",
  };
  const char *style_variants2[] = {
    "swsh", "salt", "nalt"
  };
  const char *char_variants[] = {
    "cv01", "cv02", "cv03", "cv04", "cv05", "cv06", "cv07", "cv08", "cv09", "cv10",
    "cv11", "cv12", "cv13", "cv14", "cv15", "cv16", "cv17", "cv18", "cv19", "cv20",
    "cv21", "cv22", "cv23", "cv24", "cv25", "cv26", "cv27", "cv28", "cv29", "cv30",
    "cv31", "cv32", "cv33", "cv34", "cv35", "cv36", "cv37", "cv38", "cv39", "cv40",
    "cv41", "cv42", "cv43", "cv44", "cv45", "cv46", "cv47", "cv48", "cv49", "cv50",
    "cv51", "cv52", "cv53", "cv54", "cv55", "cv56", "cv57", "cv58", "cv59", "cv60",
    "cv61", "cv62", "cv63", "cv64", "cv65", "cv66", "cv67", "cv68", "cv69", "cv70",
    "cv71", "cv72", "cv73", "cv74", "cv75", "cv76", "cv77", "cv78", "cv79", "cv80",
    "cv81", "cv82", "cv83", "cv84", "cv85", "cv86", "cv87", "cv88", "cv89", "cv90",
    "cv91", "cv92", "cv93", "cv94", "cv95", "cv96", "cv97", "cv98", "cv99",
  };

  add_check_group (fontchooser, _("Ligatures"), ligatures, G_N_ELEMENTS (ligatures));
  add_check_group (fontchooser, _("Letter Case"), letter_case, G_N_ELEMENTS (letter_case));
  add_radio_group (fontchooser, _("Number Case"), number_case, G_N_ELEMENTS (number_case));
  add_radio_group (fontchooser, _("Number Spacing"), number_spacing, G_N_ELEMENTS (number_spacing));
  add_check_group (fontchooser, _("Numeric Extras"), numeric_extras, G_N_ELEMENTS (numeric_extras));
  add_radio_group (fontchooser, _("Fractions"), fractions, G_N_ELEMENTS (fractions));
  add_check_group (fontchooser, _("Style Variations"), style_variants, G_N_ELEMENTS (style_variants));
  add_enum_group (fontchooser, NULL, style_variants2, G_N_ELEMENTS (style_variants2));
  add_enum_group (fontchooser, _("Character Variations"), char_variants, G_N_ELEMENTS (char_variants));

  update_font_features (fontchooser);
}

static gboolean
sit_font_chooser_widget_update_font_features (SitFontChooserWidget *fontchooser)
{
  PangoFont *pango_font;
  hb_font_t *hb_font;
  hb_tag_t script_tag;
  hb_tag_t lang_tag;
  guint script_index = 0;
  guint lang_index = 0;
  int i, j;
  GList *l;
  gboolean has_feature = FALSE;

  for (l = fontchooser->feature_items; l; l = l->next)
    {
      FeatureItem *item = l->data;
      if (item->top)
        {
          sit_widget_set_visible (item->top, FALSE);
          sit_widget_set_visible (sit_widget_get_parent (item->top), FALSE);
        }
      else
        {
          sit_widget_set_visible (sit_widget_get_parent (item->feat), FALSE);
          sit_widget_set_visible (item->feat, FALSE);
          sit_widget_set_visible (sit_widget_get_prev_sibling (item->feat), FALSE);
          sit_widget_set_visible (item->example, FALSE);
        }
    }

  if ((fontchooser->level & SIT_FONT_CHOOSER_LEVEL_FEATURES) == 0)
    return FALSE;

  pango_font = pango_context_load_font (sit_widget_get_pango_context (SIT_WIDGET (fontchooser)),
                                        fontchooser->font_desc);
  hb_font = pango_font_get_hb_font (pango_font);

  if (hb_font)
    {
      hb_tag_t table[2] = { HB_OT_TAG_GSUB, HB_OT_TAG_GPOS };
      hb_face_t *hb_face;
      hb_tag_t features[80];
      unsigned int count;
      unsigned int n_features;
      hb_tag_t *feat;

      hb_face = hb_font_get_face (hb_font);

      find_language_and_script (fontchooser, hb_face, &lang_tag, &script_tag);

      n_features = 0;
      for (i = 0; i < G_N_ELEMENTS (table); i++)
        {
          hb_ot_layout_table_find_script (hb_face, table[i], script_tag, &script_index);

          hb_ot_layout_script_select_language (hb_face, table[i], script_index, 1, &lang_tag, &lang_index);

          feat = features + n_features;
          count = G_N_ELEMENTS (features) - n_features;
          hb_ot_layout_language_get_feature_tags (hb_face,
                                                  table[i],
                                                  script_index,
                                                  lang_index,
                                                  n_features,
                                                  &count,
                                                  feat);
          n_features += count;
        }

      for (j = 0; j < n_features; j++)
        {
          for (l = fontchooser->feature_items; l; l = l->next)
            {
              FeatureItem *item = l->data;

              if (strncmp (item->name, "xx", 2) == 0)
                {
                  update_feature_example (fontchooser, item, hb_font, script_tag, lang_tag, fontchooser->font_desc);
                  continue;
                }

              if (item->tag != features[j])
                continue;

              has_feature = TRUE;
              if (item->top)
                {
                  sit_widget_set_visible (item->top, TRUE);
                  sit_widget_set_visible (sit_widget_get_parent (item->top), TRUE);
                }
              else
                {
                  sit_widget_set_visible (sit_widget_get_parent (item->feat), TRUE);
                  sit_widget_set_visible (item->feat, TRUE);
                  sit_widget_set_visible (sit_widget_get_prev_sibling (item->feat), TRUE);
                  sit_widget_set_visible (item->example, TRUE);
                }

              update_feature_label (fontchooser, item, hb_font, script_tag, lang_tag);
              update_feature_example (fontchooser, item, hb_font, script_tag, lang_tag, fontchooser->font_desc);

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

      if (fontchooser->glyphmap)
        {
          hb_map_destroy (fontchooser->glyphmap);
          fontchooser->glyphmap = NULL;
        }
    }

  g_object_unref (pango_font);

  return has_feature;
}

static void
update_font_features (SitFontChooserWidget *fontchooser)
{
  GString *s;
  GList *l;
  char buf[128];

  s = g_string_new ("");

  for (l = fontchooser->feature_items; l; l = l->next)
    {
      FeatureItem *item = l->data;

      if (!sit_widget_is_sensitive (item->feat))
        continue;

      if (SIT_IS_CHECK_BUTTON (item->feat) && g_object_get_data (G_OBJECT (item->feat), "default"))
        {
          if (sit_check_button_get_active (SIT_CHECK_BUTTON (item->feat)) &&
              strncmp (item->name, "xx", 2) != 0)
            {
              hb_feature_to_string (&(hb_feature_t) { item->tag, 1, 0, -1 }, buf, sizeof (buf));
              if (s->len > 0)
                g_string_append_c (s, ',');
              g_string_append (s, buf);
            }
        }
      else if (SIT_IS_CHECK_BUTTON (item->feat))
        {
          guint32 value;

          if (sit_check_button_get_inconsistent (SIT_CHECK_BUTTON (item->feat)))
            continue;

          value = sit_check_button_get_active (SIT_CHECK_BUTTON (item->feat));
          hb_feature_to_string (&(hb_feature_t) { item->tag, value, 0, -1 }, buf, sizeof (buf));
          if (s->len > 0)
            g_string_append_c (s, ',');
          g_string_append (s, buf);
        }
      else if (SIT_IS_DROP_DOWN (item->feat))
        {
          guint value;

          value = sit_drop_down_get_selected (SIT_DROP_DOWN (item->feat));
          if (value == 0 || value == SIT_INVALID_LIST_POSITION)
            continue;

          hb_feature_to_string (&(hb_feature_t) { item->tag, value, 0, -1 }, buf, sizeof (buf));
          if (s->len > 0)
            g_string_append_c (s, ',');
          g_string_append (s, buf);
        }
    }

  if (g_strcmp0 (fontchooser->font_features, s->str) != 0)
    {
      g_free (fontchooser->font_features);
      fontchooser->font_features = g_string_free (s, FALSE);
      g_object_notify (G_OBJECT (fontchooser), "font-features");
    }
  else
    g_string_free (s, TRUE);

  sit_font_chooser_widget_update_preview_attributes (fontchooser);
}

static void
sit_font_chooser_widget_merge_font_desc (SitFontChooserWidget       *fontchooser,
                                         const PangoFontDescription *font_desc)
{
  PangoFontMask mask;

  g_assert (font_desc != NULL);
  /* iter may be NULL if the font doesn't exist on the list */

  mask = pango_font_description_get_set_fields (font_desc);

  /* sucky test, because we can't restrict the comparison to
   * only the parts that actually do get merged */
  if (pango_font_description_equal (font_desc, fontchooser->font_desc))
    return;

  pango_font_description_merge (fontchooser->font_desc, font_desc, TRUE);

  if (mask & PANGO_FONT_MASK_SIZE)
    {
      double font_size = (double) pango_font_description_get_size (fontchooser->font_desc) / PANGO_SCALE;
      /* XXX: This clamps, which can cause it to reloop into here, do we need
       * to block its signal handler?
       */
      sit_range_set_value (SIT_RANGE (fontchooser->size_slider), font_size);
      sit_spin_button_set_value (SIT_SPIN_BUTTON (fontchooser->size_spin), font_size);
    }
  if (mask & (PANGO_FONT_MASK_FAMILY | PANGO_FONT_MASK_STYLE | PANGO_FONT_MASK_VARIANT |
              PANGO_FONT_MASK_WEIGHT | PANGO_FONT_MASK_STRETCH))
    {
      gboolean has_tweak = FALSE;

      sit_font_chooser_widget_update_marks (fontchooser);

      if (sit_font_chooser_widget_update_font_features (fontchooser))
        has_tweak = TRUE;
      if (sit_font_chooser_widget_update_font_variations (fontchooser))
        has_tweak = TRUE;

      g_simple_action_set_enabled (G_SIMPLE_ACTION (fontchooser->tweak_action), has_tweak);
    }

  if (mask & PANGO_FONT_MASK_VARIATIONS)
    {
      if (pango_font_description_get_variations (fontchooser->font_desc)[0] == '\0')
        pango_font_description_unset_fields (fontchooser->font_desc, PANGO_FONT_MASK_VARIANT);
    }

  sit_font_chooser_widget_update_preview_attributes (fontchooser);

  g_object_notify (G_OBJECT (fontchooser), "font");
  g_object_notify (G_OBJECT (fontchooser), "font-desc");
}

static void
sit_font_chooser_widget_take_font_desc (SitFontChooserWidget *fontchooser,
                                        PangoFontDescription *font_desc)
{
  PangoFontMask mask;

  if (font_desc == NULL)
    font_desc = pango_font_description_from_string (SIT_FONT_CHOOSER_DEFAULT_FONT_NAME);

  mask = pango_font_description_get_set_fields (font_desc);
  sit_font_chooser_widget_merge_font_desc (fontchooser, font_desc);

  if (mask & (PANGO_FONT_MASK_FAMILY | PANGO_FONT_MASK_STYLE | PANGO_FONT_MASK_VARIANT |
              PANGO_FONT_MASK_WEIGHT | PANGO_FONT_MASK_STRETCH))
    {
      sit_single_selection_set_selected (fontchooser->selection, SIT_INVALID_LIST_POSITION);
      sit_font_chooser_widget_ensure_matching_selection (fontchooser);
    }

  pango_font_description_free (font_desc);
}

static const char *
sit_font_chooser_widget_get_preview_text (SitFontChooserWidget *fontchooser)
{

  return fontchooser->preview_text;
}

static void
sit_font_chooser_widget_set_preview_text (SitFontChooserWidget *fontchooser,
                                          const char           *text)
{
  if (fontchooser->preview_text == text)
    return;

  g_free (fontchooser->preview_text);
  fontchooser->preview_text = g_strdup (text);

  sit_editable_set_text (SIT_EDITABLE (fontchooser->preview), text);

  g_object_notify (G_OBJECT (fontchooser), "preview-text");
}

static gboolean
sit_font_chooser_widget_get_show_preview_entry (SitFontChooserWidget *fontchooser)
{
  return fontchooser->show_preview_entry;
}

static void
sit_font_chooser_widget_set_show_preview_entry (SitFontChooserWidget *fontchooser,
                                                gboolean              show_preview_entry)
{
  if (fontchooser->show_preview_entry != show_preview_entry)
    {
      fontchooser->show_preview_entry = show_preview_entry;

      sit_widget_set_visible (fontchooser->preview, show_preview_entry);

      g_object_notify (G_OBJECT (fontchooser), "show-preview-entry");
    }
}

static void
sit_font_chooser_widget_set_font_map (SitFontChooser *chooser,
                                      PangoFontMap   *fontmap)
{
  SitFontChooserWidget *fontchooser = SIT_FONT_CHOOSER_WIDGET (chooser);

  if (g_set_object (&fontchooser->font_map, fontmap))
    {
      PangoContext *context;

      if (!fontmap)
        fontmap = pango_cairo_font_map_get_default ();

      context = sit_widget_get_pango_context (fontchooser->family_face_list);
      pango_context_set_font_map (context, fontmap);

      context = sit_widget_get_pango_context (fontchooser->preview);
      pango_context_set_font_map (context, fontmap);

      update_fontlist (fontchooser);
    }
}

static PangoFontMap *
sit_font_chooser_widget_get_font_map (SitFontChooser *chooser)
{
  SitFontChooserWidget *fontchooser = SIT_FONT_CHOOSER_WIDGET (chooser);

  return fontchooser->font_map;
}

static gboolean
sit_font_chooser_widget_filter_cb (gpointer item,
                                   gpointer data)
{
  SitFontChooserWidget *self = SIT_FONT_CHOOSER_WIDGET (data);
  PangoFontFamily *family;
  PangoFontFace *face;

  if (PANGO_IS_FONT_FAMILY (item))
    {
      family = item;
      face = pango_font_family_get_face (family, NULL);
    }
  else
    {
      face = item;
      family = pango_font_face_get_family (face);
    }

  return self->filter_func (family, face, self->filter_data);
}

static void
sit_font_chooser_widget_set_filter_func (SitFontChooser   *chooser,
                                         SitFontFilterFunc filter,
                                         gpointer          data,
                                         GDestroyNotify    destroy)
{
  SitFontChooserWidget *self = SIT_FONT_CHOOSER_WIDGET (chooser);

  if (self->filter_data_destroy)
    self->filter_data_destroy (self->filter_data);

  self->filter_func = filter;
  self->filter_data = data;
  self->filter_data_destroy = destroy;

  if (filter)
    {
      sit_custom_filter_set_filter_func (self->custom_filter,
                                         sit_font_chooser_widget_filter_cb,
                                         self,
                                         NULL);
    }
  else
    {
      sit_custom_filter_set_filter_func (self->custom_filter, NULL, NULL, NULL);
    }
}

static void
sit_font_chooser_widget_set_level (SitFontChooserWidget *fontchooser,
                                   SitFontChooserLevel   level)
{
  gboolean show_size;

  if (fontchooser->level == level)
    return;

  fontchooser->level = level;

  show_size = (level & SIT_FONT_CHOOSER_LEVEL_SIZE) != 0;

  sit_widget_set_visible (fontchooser->size_label, show_size);
  sit_widget_set_visible (fontchooser->size_slider, show_size);
  sit_widget_set_visible (fontchooser->size_spin, show_size);
  sit_widget_set_visible (fontchooser->size_label2, show_size);
  sit_widget_set_visible (fontchooser->size_slider2, show_size);
  sit_widget_set_visible (fontchooser->size_spin2, show_size);

  update_fontlist (fontchooser);

  g_object_notify (G_OBJECT (fontchooser), "level");
}

static SitFontChooserLevel
sit_font_chooser_widget_get_level (SitFontChooserWidget *fontchooser)
{
  return fontchooser->level;
}

static void
sit_font_chooser_widget_set_language (SitFontChooserWidget *fontchooser,
                                      const char           *language)
{
  PangoLanguage *lang;

  lang = pango_language_from_string (language);
  if (fontchooser->language == lang)
    return;

  fontchooser->language = lang;

  _sit_font_filter_set_language (fontchooser->user_filter, lang);

  g_object_notify (G_OBJECT (fontchooser), "language");

  sit_font_chooser_widget_update_preview_attributes (fontchooser);
}

static void
sit_font_chooser_widget_iface_init (SitFontChooserIface *iface)
{
  iface->get_font_family = sit_font_chooser_widget_get_family;
  iface->get_font_face = sit_font_chooser_widget_get_face;
  iface->get_font_size = sit_font_chooser_widget_get_size;
  iface->set_filter_func = sit_font_chooser_widget_set_filter_func;
  iface->set_font_map = sit_font_chooser_widget_set_font_map;
  iface->get_font_map = sit_font_chooser_widget_get_font_map;
}

GAction *
sit_font_chooser_widget_get_tweak_action (SitWidget *widget)
{
  SitFontChooserWidget *fontchooser = SIT_FONT_CHOOSER_WIDGET (widget);

  return fontchooser->tweak_action;
}

void
sit_font_chooser_widget_set_filter (SitFontChooserWidget *widget,
                                    SitFilter            *filter)
{
  if (widget->filter)
    sit_multi_filter_remove (SIT_MULTI_FILTER (widget->multi_filter), 3);
  g_set_object (&widget->filter, filter);
  if (widget->filter)
    sit_multi_filter_append (SIT_MULTI_FILTER (widget->multi_filter), g_object_ref (filter));
}
