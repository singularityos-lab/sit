/* SitPrinterOptionWidget
 * Copyright (C) 2006 Alexander Larsson  <alexl@redhat.com>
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
#include <string.h>
#include <stdio.h>
#include <ctype.h>

#include <glib/gi18n-lib.h>

#include "sitprinteroptionwidgetprivate.h"
#include "sitstringpairprivate.h"

/* This defines the max file length that the file chooser
 * button should display. The total length will be
 * FILENAME_LENGTH_MAX+3 because the truncated name is prefixed
 * with “...”.
 */
#define FILENAME_LENGTH_MAX 27

static void sit_printer_option_widget_finalize (GObject *object);

static void deconstruct_widgets (SitPrinterOptionWidget *widget);
static void construct_widgets   (SitPrinterOptionWidget *widget);
static void update_widgets      (SitPrinterOptionWidget *widget);

static char *trim_long_filename (const char *filename);

struct SitPrinterOptionWidgetPrivate
{
  SitPrinterOption *source;
  gulong source_changed_handler;
  gulong comboentry_changed_handler_id;

  SitWidget *check;
  SitWidget *combo;
  SitWidget *entry;
  SitWidget *image;
  SitWidget *label;
  SitWidget *info_label;
  SitWidget *box;
  SitWidget *button;

  /* the last location for save to file, that the user selected */
  GFile *last_location;
};

enum {
  CHANGED,
  LAST_SIGNAL
};

enum {
  PROP_0,
  PROP_SOURCE
};

static guint signals[LAST_SIGNAL] = { 0 };

G_DEFINE_TYPE_WITH_PRIVATE (SitPrinterOptionWidget, sit_printer_option_widget, SIT_TYPE_BOX)

static void sit_printer_option_widget_set_property (GObject      *object,
						    guint         prop_id,
						    const GValue *value,
						    GParamSpec   *pspec);
static void sit_printer_option_widget_get_property (GObject      *object,
						    guint         prop_id,
						    GValue       *value,
						    GParamSpec   *pspec);
static gboolean sit_printer_option_widget_mnemonic_activate (SitWidget *widget,
							     gboolean   group_cycling);

static void
sit_printer_option_widget_class_init (SitPrinterOptionWidgetClass *class)
{
  GObjectClass *object_class;
  SitWidgetClass *widget_class;

  object_class = (GObjectClass *) class;
  widget_class = (SitWidgetClass *) class;

  object_class->finalize = sit_printer_option_widget_finalize;
  object_class->set_property = sit_printer_option_widget_set_property;
  object_class->get_property = sit_printer_option_widget_get_property;

  widget_class->mnemonic_activate = sit_printer_option_widget_mnemonic_activate;

  signals[CHANGED] =
    g_signal_new ("changed",
		  G_TYPE_FROM_CLASS (class),
		  G_SIGNAL_RUN_LAST,
		  G_STRUCT_OFFSET (SitPrinterOptionWidgetClass, changed),
		  NULL, NULL,
		  NULL,
		  G_TYPE_NONE, 0);

  g_object_class_install_property (object_class,
                                   PROP_SOURCE,
                                   g_param_spec_object ("source", NULL, NULL,
							SIT_TYPE_PRINTER_OPTION,
							G_PARAM_READWRITE | G_PARAM_CONSTRUCT));

}

static void
sit_printer_option_widget_init (SitPrinterOptionWidget *widget)
{
  widget->priv = sit_printer_option_widget_get_instance_private (widget);

  sit_box_set_spacing (SIT_BOX (widget), 12);
}

static void
sit_printer_option_widget_finalize (GObject *object)
{
  SitPrinterOptionWidget *widget = SIT_PRINTER_OPTION_WIDGET (object);
  SitPrinterOptionWidgetPrivate *priv = widget->priv;

  if (priv->source)
    {
      g_signal_handler_disconnect (priv->source,
				   priv->source_changed_handler);
      g_object_unref (priv->source);
      priv->source = NULL;
    }

  G_OBJECT_CLASS (sit_printer_option_widget_parent_class)->finalize (object);
}

static void
sit_printer_option_widget_set_property (GObject         *object,
					guint            prop_id,
					const GValue    *value,
					GParamSpec      *pspec)
{
  SitPrinterOptionWidget *widget;

  widget = SIT_PRINTER_OPTION_WIDGET (object);

  switch (prop_id)
    {
    case PROP_SOURCE:
      sit_printer_option_widget_set_source (widget, g_value_get_object (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_printer_option_widget_get_property (GObject    *object,
					guint       prop_id,
					GValue     *value,
					GParamSpec *pspec)
{
  SitPrinterOptionWidget *widget = SIT_PRINTER_OPTION_WIDGET (object);
  SitPrinterOptionWidgetPrivate *priv = widget->priv;

  switch (prop_id)
    {
    case PROP_SOURCE:
      g_value_set_object (value, priv->source);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static gboolean
sit_printer_option_widget_mnemonic_activate (SitWidget *widget,
					     gboolean   group_cycling)
{
  SitPrinterOptionWidget *powidget = SIT_PRINTER_OPTION_WIDGET (widget);
  SitPrinterOptionWidgetPrivate *priv = powidget->priv;

  if (priv->check)
    return sit_widget_mnemonic_activate (priv->check, group_cycling);
  if (priv->combo)
    return sit_widget_mnemonic_activate (priv->combo, group_cycling);
  if (priv->entry)
    return sit_widget_mnemonic_activate (priv->entry, group_cycling);
  if (priv->button)
    return sit_widget_mnemonic_activate (priv->button, group_cycling);

  return FALSE;
}

static void
emit_changed (SitPrinterOptionWidget *widget)
{
  g_signal_emit (widget, signals[CHANGED], 0);
}

SitWidget *
sit_printer_option_widget_new (SitPrinterOption *source)
{
  return g_object_new (SIT_TYPE_PRINTER_OPTION_WIDGET, "source", source, NULL);
}

static void
source_changed_cb (SitPrinterOption *source,
		   SitPrinterOptionWidget  *widget)
{
  update_widgets (widget);
  emit_changed (widget);
}

void
sit_printer_option_widget_set_source (SitPrinterOptionWidget *widget,
				      SitPrinterOption       *source)
{
  SitPrinterOptionWidgetPrivate *priv = widget->priv;

  if (source)
    g_object_ref (source);

  if (priv->source)
    {
      g_signal_handler_disconnect (priv->source,
				   priv->source_changed_handler);
      g_object_unref (priv->source);
    }

  priv->source = source;

  if (source)
    priv->source_changed_handler =
      g_signal_connect (source, "changed", G_CALLBACK (source_changed_cb), widget);

  construct_widgets (widget);
  update_widgets (widget);

  g_object_notify (G_OBJECT (widget), "source");
}

static void
combo_box_set_model (SitWidget *combo_box)
{
  GListStore *store;

  store = g_list_store_new (SIT_TYPE_STRING_PAIR);
  sit_drop_down_set_model (SIT_DROP_DOWN (combo_box), G_LIST_MODEL (store));
  g_object_unref (store);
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
combo_box_set_view (SitWidget *combo_box)
{
  SitListItemFactory *factory;

  factory = sit_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_list_item), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_list_item), NULL);
  sit_drop_down_set_factory (SIT_DROP_DOWN (combo_box), factory);
  g_object_unref (factory);
}

static void
selected_changed (SitDropDown *dropdown,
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
  if (pair)
    {
      sit_editable_set_text (SIT_EDITABLE (entry), sit_string_pair_get_string (pair));
      g_object_unref (pair);
    }
  else
    sit_editable_set_text (SIT_EDITABLE (entry), "");

}

static SitWidget *
combo_box_entry_new (void)
{
  SitWidget *hbox, *entry, *button;
  SitListItemFactory *factory;

  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_widget_add_css_class (hbox, "linked");

  entry = sit_entry_new ();
  button = sit_drop_down_new (NULL, NULL);
  combo_box_set_model (button);

  factory = sit_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_no_item), NULL);
  sit_drop_down_set_factory (SIT_DROP_DOWN (button), factory);
  g_object_unref (factory);

  factory = sit_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_list_item), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_list_item), NULL);
  sit_drop_down_set_list_factory (SIT_DROP_DOWN (button), factory);
  g_object_unref (factory);

  g_signal_connect (button, "notify::selected", G_CALLBACK (selected_changed), entry);

  sit_box_append (SIT_BOX (hbox), entry);
  sit_box_append (SIT_BOX (hbox), button);

  return hbox;
}

static SitWidget *
combo_box_new (void)
{
  SitWidget *combo_box;

  combo_box = sit_drop_down_new (NULL, NULL);

  combo_box_set_model (combo_box);
  combo_box_set_view (combo_box);

  return combo_box;
}

static void
combo_box_append (SitWidget   *combo,
                  const char *display_text,
                  const char *value)
{
  SitWidget *dropdown;
  GListModel *model;
  SitStringPair *object;

  if (SIT_IS_DROP_DOWN (combo))
    dropdown = combo;
  else
    dropdown = sit_widget_get_last_child (combo);

  model = sit_drop_down_get_model (SIT_DROP_DOWN (dropdown));

  object = sit_string_pair_new (value, display_text);
  g_list_store_append (G_LIST_STORE (model), object);
  g_object_unref (object);
}

static void
combo_box_set (SitWidget   *combo,
               const char *value)
{
  SitWidget *dropdown;
  GListModel *model;
  guint i;

  if (SIT_IS_DROP_DOWN (combo))
    dropdown = combo;
  else
    dropdown = sit_widget_get_last_child (combo);

  model = sit_drop_down_get_model (SIT_DROP_DOWN (dropdown));

  for (i = 0; i < g_list_model_get_n_items (model); i++)
    {
      SitStringPair *item = g_list_model_get_item (model, i);
      if (strcmp (value, sit_string_pair_get_id (item)) == 0)
        {
          sit_drop_down_set_selected (SIT_DROP_DOWN (dropdown), i);
          g_object_unref (item);
          break;
        }
      g_object_unref (item);
    }
}

static char *
combo_box_get (SitWidget *combo, gboolean *custom)
{
  SitWidget *dropdown;
  GListModel *model;
  guint selected;
  gpointer item;
  const char *id;
  const char *string;

  if (SIT_IS_DROP_DOWN (combo))
    dropdown = combo;
  else
    dropdown = sit_widget_get_last_child (combo);

  model = sit_drop_down_get_model (SIT_DROP_DOWN (dropdown));
  selected = sit_drop_down_get_selected (SIT_DROP_DOWN (dropdown));
  item = g_list_model_get_item (model, selected);
  if (item)
    {
      id = sit_string_pair_get_id (item);
      string = sit_string_pair_get_string (item);
      g_object_unref (item);
    }
  else
    {
      id = "";
      string = NULL;
    }

  if (dropdown == combo) // no entry
    {
      *custom = FALSE;
      return g_strdup (id);
    }
  else
    {
      const char *text;

      text = sit_editable_get_text (SIT_EDITABLE (sit_widget_get_first_child (combo)));
      if (g_strcmp0 (text, string) == 0)
        {
          *custom = FALSE;
          return g_strdup (id);
        }
      else
        {
          *custom = TRUE;
          return g_strdup (text);
        }
    }
}

static void
deconstruct_widgets (SitPrinterOptionWidget *widget)
{
  SitPrinterOptionWidgetPrivate *priv = widget->priv;

  g_clear_pointer (&priv->check, sit_widget_unparent);
  g_clear_pointer (&priv->combo, sit_widget_unparent);
  g_clear_pointer (&priv->entry, sit_widget_unparent);
  g_clear_pointer (&priv->image, sit_widget_unparent);
  g_clear_pointer (&priv->label, sit_widget_unparent);
  g_clear_pointer (&priv->info_label, sit_widget_unparent);
}

static void
check_toggled_cb (SitCheckButton         *check_button,
		  SitPrinterOptionWidget *widget)
{
  SitPrinterOptionWidgetPrivate *priv = widget->priv;

  g_signal_handler_block (priv->source, priv->source_changed_handler);
  sit_printer_option_set_boolean (priv->source,
                                  sit_check_button_get_active (check_button));
  g_signal_handler_unblock (priv->source, priv->source_changed_handler);
  emit_changed (widget);
}

static void
dialog_response_callback (GObject *source,
                          GAsyncResult *result,
                          gpointer data)
{
  SitFileDialog *dialog = SIT_FILE_DIALOG (source);
  SitPrinterOptionWidget *widget = data;
  SitPrinterOptionWidgetPrivate *priv = widget->priv;
  GFile *new_location = NULL;
  char *uri = NULL;

  new_location = sit_file_dialog_save_finish (dialog, result, NULL);
  if (new_location)
    {
      GFileInfo *info;

      info = g_file_query_info (new_location,
                                "standard::display-name",
                                0,
                                NULL,
                                NULL);
      if (info != NULL)
        {
          const char *filename_utf8 = g_file_info_get_display_name (info);

          char *filename_short = trim_long_filename (filename_utf8);
          sit_button_set_label (SIT_BUTTON (priv->button), filename_short);

          g_free (filename_short);
          g_object_unref (info);
        }
      else
        {
          const char *path = g_file_peek_path (new_location);
          char *filename_utf8 = g_utf8_make_valid (path, -1);

          char *filename_short = trim_long_filename (filename_utf8);
          sit_button_set_label (SIT_BUTTON (priv->button), filename_short);

          g_free (filename_short);
          g_free (filename_utf8);
        }
    }

  if (new_location)
    uri = g_file_get_uri (new_location);
  else
    uri = g_file_get_uri (priv->last_location);

  if (uri != NULL)
    {
      sit_printer_option_set (priv->source, uri);
      emit_changed (widget);
      g_free (uri);
    }

  g_clear_object (&new_location);
  g_clear_object (&priv->last_location);

  /* unblock the handler which was blocked in the filesave_choose_cb function */
  g_signal_handler_unblock (priv->source, priv->source_changed_handler);
}

static void
filesave_choose_cb (SitWidget              *button,
                    SitPrinterOptionWidget *widget)
{
  SitPrinterOptionWidgetPrivate *priv = widget->priv;
  SitFileDialog *dialog;

  /* this will be unblocked in the dialog_response_callback function */
  g_signal_handler_block (priv->source, priv->source_changed_handler);

  dialog = sit_file_dialog_new ();
  sit_file_dialog_set_title (dialog, _("Select a filename"));

  /* select the current filename in the dialog */
  if (priv->source != NULL && priv->source->value != NULL)
    {
      priv->last_location = g_file_new_for_uri (priv->source->value);
      if (priv->last_location)
        {
          if (g_file_query_file_type (priv->last_location, 0, NULL) == G_FILE_TYPE_DIRECTORY)
            sit_file_dialog_set_initial_folder (dialog, priv->last_location);
          else
            sit_file_dialog_set_initial_file (dialog, priv->last_location);
        }
    }

  sit_file_dialog_save (dialog,
                        SIT_WINDOW (sit_widget_get_root (SIT_WIDGET (widget))),
                        NULL,
                        dialog_response_callback, widget);
}

static char *
filter_numeric (const char *val,
                gboolean     allow_neg,
		gboolean     allow_dec,
                gboolean    *changed_out)
{
  char *filtered_val;
  int i, j;
  int len = strlen (val);
  gboolean dec_set = FALSE;

  filtered_val = g_malloc (len + 1);

  for (i = 0, j = 0; i < len; i++)
    {
      if (isdigit (val[i]))
        {
          filtered_val[j] = val[i];
	  j++;
	}
      else if (allow_dec && !dec_set &&
               (val[i] == '.' || val[i] == ','))
        {
	  /* allow one period or comma
	   * we should be checking locals
	   * but this is good enough for now
	   */
          filtered_val[j] = val[i];
	  dec_set = TRUE;
	  j++;
	}
      else if (allow_neg && i == 0 && val[0] == '-')
        {
          filtered_val[0] = val[0];
	  j++;
	}
    }

  filtered_val[j] = '\0';
  *changed_out = !(i == j);

  return filtered_val;
}

static void
handle_combo_entry_change (SitPrinterOptionWidget *widget)
{
  SitPrinterOptionWidgetPrivate *priv = widget->priv;
  char *value;
  char *filtered_val = NULL;
  gboolean changed;
  gboolean custom = TRUE;

  g_signal_handler_block (priv->source, priv->source_changed_handler);

  value = combo_box_get (priv->combo, &custom);

  /* Handle constraints if the user entered a custom value. */
  if (custom)
    {
      switch (priv->source->type)
        {
        case SIT_PRINTER_OPTION_TYPE_PICKONE_PASSCODE:
          filtered_val = filter_numeric (value, FALSE, FALSE, &changed);
          break;
        case SIT_PRINTER_OPTION_TYPE_PICKONE_INT:
          filtered_val = filter_numeric (value, TRUE, FALSE, &changed);
          break;
        case SIT_PRINTER_OPTION_TYPE_PICKONE_REAL:
          filtered_val = filter_numeric (value, TRUE, TRUE, &changed);
          break;
        case SIT_PRINTER_OPTION_TYPE_BOOLEAN:
        case SIT_PRINTER_OPTION_TYPE_PICKONE:
        case SIT_PRINTER_OPTION_TYPE_PICKONE_PASSWORD:
        case SIT_PRINTER_OPTION_TYPE_PICKONE_STRING:
        case SIT_PRINTER_OPTION_TYPE_ALTERNATIVE:
        case SIT_PRINTER_OPTION_TYPE_STRING:
        case SIT_PRINTER_OPTION_TYPE_FILESAVE:
        case SIT_PRINTER_OPTION_TYPE_INFO:
        default:
          break;
        }
    }

  if (filtered_val)
    {
      g_free (value);

      if (changed)
        {
          SitWidget *entry = sit_widget_get_first_child (priv->combo);
          gssize     buffer_length, filtered_buffer_length;
          gint       position;

          position = sit_editable_get_position (SIT_EDITABLE (entry));
          buffer_length = sit_entry_buffer_get_length (sit_entry_get_buffer (SIT_ENTRY (entry)));

          g_signal_handler_block (entry, priv->comboentry_changed_handler_id);
          sit_editable_set_text (SIT_EDITABLE (entry), filtered_val);
          g_signal_handler_unblock (entry, priv->comboentry_changed_handler_id);

          filtered_buffer_length = sit_entry_buffer_get_length (sit_entry_get_buffer (SIT_ENTRY (entry)));

          /* Maintain position of the cursor with respect to the end of the buffer. */
          if (position > 0 && filtered_buffer_length < buffer_length)
            sit_editable_set_position (SIT_EDITABLE (entry), position - (buffer_length - filtered_buffer_length));
        }
      value = filtered_val;
    }

  if (value)
    sit_printer_option_set (priv->source, value);
  g_free (value);
  g_signal_handler_unblock (priv->source, priv->source_changed_handler);
  emit_changed (widget);
}

static void
combo_changed_cb (SitWidget              *combo,
                  GParamSpec             *pspec,
                  SitPrinterOptionWidget *widget)
{
  handle_combo_entry_change (widget);
}

static void
comboentry_changed_cb (SitEditable            *editable,
                       SitPrinterOptionWidget *widget)
{
  handle_combo_entry_change (widget);
}

static void
entry_changed_cb (SitWidget              *entry,
		  SitPrinterOptionWidget *widget)
{
  SitPrinterOptionWidgetPrivate *priv = widget->priv;
  const char *value;

  g_signal_handler_block (priv->source, priv->source_changed_handler);
  value = sit_editable_get_text (SIT_EDITABLE (entry));
  if (value)
    sit_printer_option_set (priv->source, value);
  g_signal_handler_unblock (priv->source, priv->source_changed_handler);
  emit_changed (widget);
}


static void
radio_changed_cb (SitWidget              *button,
		  SitPrinterOptionWidget *widget)
{
  SitPrinterOptionWidgetPrivate *priv = widget->priv;
  char *value;

  g_signal_handler_block (priv->source, priv->source_changed_handler);
  value = g_object_get_data (G_OBJECT (button), "value");
  if (value)
    sit_printer_option_set (priv->source, value);
  g_signal_handler_unblock (priv->source, priv->source_changed_handler);
  emit_changed (widget);
}

static void
alternative_set (SitWidget   *box,
                 const char *value)
{
  SitWidget *child;

  for (child = sit_widget_get_first_child (box);
       child != NULL;
       child = sit_widget_get_next_sibling (child))
    {
      char *v = g_object_get_data (G_OBJECT (child), "value");

      if (strcmp (value, v) == 0)
        {
          sit_check_button_set_active (SIT_CHECK_BUTTON (child), TRUE);
          break;
        }
    }
}

static void
alternative_append (SitWidget              *box,
		    const char             *label,
                    const char             *value,
		    SitPrinterOptionWidget *widget,
		    SitWidget              **group)
{
  SitWidget *button;

  button = sit_check_button_new_with_label (label);
  if (*group)
    sit_check_button_set_group (SIT_CHECK_BUTTON (button), SIT_CHECK_BUTTON (*group));
  else
    *group = button;

  sit_widget_set_valign (button, SIT_ALIGN_BASELINE_FILL);
  sit_box_append (SIT_BOX (box), button);

  g_object_set_data (G_OBJECT (button), "value", (gpointer)value);
  g_signal_connect (button, "toggled", G_CALLBACK (radio_changed_cb), widget);
}

static void
construct_widgets (SitPrinterOptionWidget *widget)
{
  SitPrinterOptionWidgetPrivate *priv = widget->priv;
  SitPrinterOption *source;
  char *text;
  int i;
  SitWidget *group;

  source = priv->source;

  deconstruct_widgets (widget);

  sit_widget_set_sensitive (SIT_WIDGET (widget), TRUE);

  if (source == NULL)
    {
      const char * strings[2];
      strings[0] = _("Not available");
      strings[1] = NULL;
      priv->combo = sit_drop_down_new_from_strings (strings);
      sit_drop_down_set_selected (SIT_DROP_DOWN (priv->combo), 0);
      sit_widget_set_sensitive (SIT_WIDGET (widget), FALSE);
      sit_box_append (SIT_BOX (widget), priv->combo);
    }
  else switch (source->type)
    {
    case SIT_PRINTER_OPTION_TYPE_BOOLEAN:
      priv->check = sit_check_button_new_with_mnemonic (source->display_text);
      g_signal_connect (priv->check, "toggled", G_CALLBACK (check_toggled_cb), widget);
      sit_box_append (SIT_BOX (widget), priv->check);
      break;
    case SIT_PRINTER_OPTION_TYPE_PICKONE:
    case SIT_PRINTER_OPTION_TYPE_PICKONE_PASSWORD:
    case SIT_PRINTER_OPTION_TYPE_PICKONE_PASSCODE:
    case SIT_PRINTER_OPTION_TYPE_PICKONE_REAL:
    case SIT_PRINTER_OPTION_TYPE_PICKONE_INT:
    case SIT_PRINTER_OPTION_TYPE_PICKONE_STRING:
      if (source->type == SIT_PRINTER_OPTION_TYPE_PICKONE)
        {
          priv->combo = combo_box_new ();
        }
      else
        {
          priv->combo = combo_box_entry_new ();

          if (source->type == SIT_PRINTER_OPTION_TYPE_PICKONE_PASSWORD ||
              source->type == SIT_PRINTER_OPTION_TYPE_PICKONE_PASSCODE)
            {
              SitWidget *entry = sit_widget_get_first_child (priv->combo);
              sit_entry_set_visibility (SIT_ENTRY (entry), FALSE);
              sit_entry_set_input_purpose (SIT_ENTRY (entry), 
                                          source->type == SIT_PRINTER_OPTION_TYPE_PICKONE_PASSWORD ?
                                          SIT_INPUT_PURPOSE_PASSWORD : SIT_INPUT_PURPOSE_PIN);
            }
        }

      for (i = 0; i < source->num_choices; i++)
        combo_box_append (priv->combo,
                          source->choices_display[i],
                          source->choices[i]);
      sit_box_append (SIT_BOX (widget), priv->combo);
      if (SIT_IS_DROP_DOWN (priv->combo))
        {
          g_signal_connect (priv->combo, "notify::selected", G_CALLBACK (combo_changed_cb),widget);
        }
      else
        {
          g_signal_connect (sit_widget_get_last_child (priv->combo), "notify::selected", G_CALLBACK (combo_changed_cb), widget);
          priv->comboentry_changed_handler_id = g_signal_connect (sit_widget_get_first_child (priv->combo), "changed", G_CALLBACK (comboentry_changed_cb), widget);
        }


      text = g_strdup_printf ("%s:", source->display_text);
      priv->label = sit_label_new_with_mnemonic (text);
      g_free (text);
      break;

    case SIT_PRINTER_OPTION_TYPE_ALTERNATIVE:
      group = NULL;
      priv->box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 12);
      sit_widget_set_valign (priv->box, SIT_ALIGN_BASELINE_FILL);
      sit_box_append (SIT_BOX (widget), priv->box);
      for (i = 0; i < source->num_choices; i++)
        {
          alternative_append (priv->box,
                              source->choices_display[i],
                              source->choices[i],
                              widget,
                              &group);
          /* for mnemonic activation */
          if (i == 0)
            priv->button = group;
        }

      if (source->display_text)
	{
	  text = g_strdup_printf ("%s:", source->display_text);
	  priv->label = sit_label_new_with_mnemonic (text);
          sit_widget_set_valign (priv->label, SIT_ALIGN_BASELINE_FILL);
	  g_free (text);
	}
      break;

    case SIT_PRINTER_OPTION_TYPE_STRING:
      priv->entry = sit_entry_new ();
      sit_entry_set_activates_default (SIT_ENTRY (priv->entry),
                                       sit_printer_option_get_activates_default (source));
      sit_box_append (SIT_BOX (widget), priv->entry);
      g_signal_connect (priv->entry, "changed", G_CALLBACK (entry_changed_cb), widget);

      text = g_strdup_printf ("%s:", source->display_text);
      priv->label = sit_label_new_with_mnemonic (text);
      g_free (text);

      break;

    case SIT_PRINTER_OPTION_TYPE_FILESAVE:
      priv->button = sit_button_new ();
      sit_box_append (SIT_BOX (widget), priv->button);
      g_signal_connect (priv->button, "clicked", G_CALLBACK (filesave_choose_cb), widget);

      text = g_strdup_printf ("%s:", source->display_text);
      priv->label = sit_label_new_with_mnemonic (text);
      g_free (text);

      break;

    case SIT_PRINTER_OPTION_TYPE_INFO:
      priv->info_label = sit_label_new (NULL);
      sit_label_set_selectable (SIT_LABEL (priv->info_label), TRUE);
      sit_box_append (SIT_BOX (widget), priv->info_label);

      text = g_strdup_printf ("%s:", source->display_text);
      priv->label = sit_label_new_with_mnemonic (text);
      g_free (text);

      break;

    default:
      break;
    }

  priv->image = sit_image_new_from_icon_name ("dialog-warning");
  sit_box_append (SIT_BOX (widget), priv->image);
}

/*
 * If the filename exceeds FILENAME_LENGTH_MAX, then trim it and replace
 * the first three letters with three dots.
 */
static char *
trim_long_filename (const char *filename)
{
  const char *home;
  int len, offset;
  char *result;

  home = g_get_home_dir ();
  if (g_str_has_prefix (filename, home))
    {
      char *homeless_filename;

      offset = g_utf8_strlen (home, -1);
      len = g_utf8_strlen (filename, -1);
      homeless_filename = g_utf8_substring (filename, offset, len);
      result = g_strconcat ("~", homeless_filename, NULL);
      g_free (homeless_filename);
    }
  else
    result = g_strdup (filename);

  len = g_utf8_strlen (result, -1);
  if (len > FILENAME_LENGTH_MAX)
    {
      char *suffix;

      suffix = g_utf8_substring (result, len - FILENAME_LENGTH_MAX, len);
      g_free (result);
      result = g_strconcat ("...", suffix, NULL);
      g_free (suffix);
    }

  return result;
}

static void
update_widgets (SitPrinterOptionWidget *widget)
{
  SitPrinterOptionWidgetPrivate *priv = widget->priv;
  SitPrinterOption *source;

  source = priv->source;

  if (source == NULL)
    {
      sit_widget_set_visible (priv->image, FALSE);
      return;
    }

  switch (source->type)
    {
    case SIT_PRINTER_OPTION_TYPE_BOOLEAN:
      if (g_ascii_strcasecmp (source->value, "True") == 0)
	sit_check_button_set_active (SIT_CHECK_BUTTON (priv->check), TRUE);
      else
	sit_check_button_set_active (SIT_CHECK_BUTTON (priv->check), FALSE);
      break;
    case SIT_PRINTER_OPTION_TYPE_PICKONE:
      combo_box_set (priv->combo, source->value);
      break;
    case SIT_PRINTER_OPTION_TYPE_ALTERNATIVE:
      alternative_set (priv->box, source->value);
      break;
    case SIT_PRINTER_OPTION_TYPE_STRING:
      sit_editable_set_text (SIT_EDITABLE (priv->entry), source->value);
      break;
    case SIT_PRINTER_OPTION_TYPE_PICKONE_PASSWORD:
    case SIT_PRINTER_OPTION_TYPE_PICKONE_PASSCODE:
    case SIT_PRINTER_OPTION_TYPE_PICKONE_REAL:
    case SIT_PRINTER_OPTION_TYPE_PICKONE_INT:
    case SIT_PRINTER_OPTION_TYPE_PICKONE_STRING:
      {
        SitWidget *entry = sit_widget_get_first_child (priv->combo);
        if (sit_printer_option_has_choice (source, source->value))
          combo_box_set (priv->combo, source->value);
        else
          sit_editable_set_text (SIT_EDITABLE (entry), source->value);

        break;
      }
    case SIT_PRINTER_OPTION_TYPE_FILESAVE:
      {
        char *text;
        char *filename;

        filename = g_filename_from_uri (source->value, NULL, NULL);
        if (filename != NULL)
          {
            text = g_filename_to_utf8 (filename, -1, NULL, NULL, NULL);
            if (text != NULL)
              {
                char *short_filename;

                short_filename = trim_long_filename (text);
                sit_button_set_label (SIT_BUTTON (priv->button), short_filename);
                g_free (short_filename);
              }

            g_free (text);
            g_free (filename);
          }
        else
          sit_button_set_label (SIT_BUTTON (priv->button), source->value);
        break;
      }
    case SIT_PRINTER_OPTION_TYPE_INFO:
      sit_label_set_text (SIT_LABEL (priv->info_label), source->value);
      break;
    default:
      break;
    }

  sit_widget_set_visible (priv->image, source->has_conflict);
}

gboolean
sit_printer_option_widget_has_external_label (SitPrinterOptionWidget *widget)
{
  return widget->priv->label != NULL;
}

SitWidget *
sit_printer_option_widget_get_external_label (SitPrinterOptionWidget  *widget)
{
  return widget->priv->label;
}

const char *
sit_printer_option_widget_get_value (SitPrinterOptionWidget *widget)
{
  SitPrinterOptionWidgetPrivate *priv = widget->priv;

  if (priv->source)
    return priv->source->value;

  return "";
}
