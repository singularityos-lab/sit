/* GTK - The GIMP Toolkit
 * sitprintsettings.c: Print Settings
 * Copyright (C) 2006, Red Hat, Inc.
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
#include <stdlib.h>

#include <glib/gprintf.h>

#include <sit/sit.h>

#include "sitprintsettings.h"
#include "sitprintutilsprivate.h"


/**
 * SitPrintSettings:
 *
 * Collects the settings of a print dialog in a system-independent way.
 *
 * The main use for this object is that once you’ve printed you can get a
 * settings object that represents the settings the user chose, and the next
 * time you print you can pass that object in so that the user doesn’t have
 * to re-set all his settings.
 *
 * Its also possible to enumerate the settings so that you can easily save
 * the settings for the next time your app runs, or even store them in a
 * document. The predefined keys try to use shared values as much as possible
 * so that moving such a document between systems still works.
 */

typedef struct _SitPrintSettingsClass SitPrintSettingsClass;

#define SIT_IS_PRINT_SETTINGS_CLASS(klass)  (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_PRINT_SETTINGS))
#define SIT_PRINT_SETTINGS_CLASS(klass)     (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_PRINT_SETTINGS, SitPrintSettingsClass))
#define SIT_PRINT_SETTINGS_GET_CLASS(obj)   (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_PRINT_SETTINGS, SitPrintSettingsClass))

struct _SitPrintSettings
{
  GObject parent_instance;

  GHashTable *hash;
};

struct _SitPrintSettingsClass
{
  GObjectClass parent_class;
};

#define KEYFILE_GROUP_NAME "Print Settings"

G_DEFINE_TYPE (SitPrintSettings, sit_print_settings, G_TYPE_OBJECT)

static void
sit_print_settings_finalize (GObject *object)
{
  SitPrintSettings *settings = SIT_PRINT_SETTINGS (object);

  g_hash_table_destroy (settings->hash);

  G_OBJECT_CLASS (sit_print_settings_parent_class)->finalize (object);
}

static void
sit_print_settings_init (SitPrintSettings *settings)
{
  settings->hash = g_hash_table_new_full (g_str_hash, g_str_equal,
					  g_free, g_free);
}

static void
sit_print_settings_class_init (SitPrintSettingsClass *class)
{
  GObjectClass *gobject_class = (GObjectClass *)class;

  gobject_class->finalize = sit_print_settings_finalize;
}

/**
 * sit_print_settings_new:
 *
 * Creates a new `SitPrintSettings` object.
 *
 * Returns: a new `SitPrintSettings` object
 */
SitPrintSettings *
sit_print_settings_new (void)
{
  return g_object_new (SIT_TYPE_PRINT_SETTINGS, NULL);
}

static void
copy_hash_entry  (gpointer  key,
		  gpointer  value,
		  gpointer  user_data)
{
  SitPrintSettings *settings = user_data;

  g_hash_table_insert (settings->hash,
		       g_strdup (key),
		       g_strdup (value));
}



/**
 * sit_print_settings_copy:
 * @other: a `SitPrintSettings`
 *
 * Copies a `SitPrintSettings` object.
 *
 * Returns: (transfer full): a newly allocated copy of @other
 */
SitPrintSettings *
sit_print_settings_copy (SitPrintSettings *other)
{
  SitPrintSettings *settings;

  if (other == NULL)
    return NULL;

  g_return_val_if_fail (SIT_IS_PRINT_SETTINGS (other), NULL);

  settings = sit_print_settings_new ();

  g_hash_table_foreach (other->hash,
			copy_hash_entry,
			settings);

  return settings;
}

/**
 * sit_print_settings_get:
 * @settings: a `SitPrintSettings`
 * @key: a key
 *
 * Looks up the string value associated with @key.
 *
 * Returns: (nullable): the string value for @key
 */
const char *
sit_print_settings_get (SitPrintSettings *settings,
			const char       *key)
{
  return g_hash_table_lookup (settings->hash, key);
}

/**
 * sit_print_settings_set:
 * @settings: a `SitPrintSettings`
 * @key: a key
 * @value: (nullable): a string value
 *
 * Associates @value with @key.
 */
void
sit_print_settings_set (SitPrintSettings *settings,
			const char       *key,
			const char       *value)
{
  if (value == NULL)
    sit_print_settings_unset (settings, key);
  else
    g_hash_table_insert (settings->hash,
			 g_strdup (key),
			 g_strdup (value));
}

/**
 * sit_print_settings_unset:
 * @settings: a `SitPrintSettings`
 * @key: a key
 *
 * Removes any value associated with @key.
 *
 * This has the same effect as setting the value to %NULL.
 */
void
sit_print_settings_unset (SitPrintSettings *settings,
			  const char       *key)
{
  g_hash_table_remove (settings->hash, key);
}

/**
 * sit_print_settings_has_key:
 * @settings: a `SitPrintSettings`
 * @key: a key
 *
 * Returns %TRUE, if a value is associated with @key.
 *
 * Returns: %TRUE, if @key has a value
 */
gboolean
sit_print_settings_has_key (SitPrintSettings *settings,
			    const char       *key)
{
  return sit_print_settings_get (settings, key) != NULL;
}


/**
 * sit_print_settings_get_bool:
 * @settings: a `SitPrintSettings`
 * @key: a key
 *
 * Returns the boolean represented by the value
 * that is associated with @key.
 *
 * The string “true” represents %TRUE, any other
 * string %FALSE.
 *
 * Returns: %TRUE, if @key maps to a true value.
 */
gboolean
sit_print_settings_get_bool (SitPrintSettings *settings,
			     const char       *key)
{
  const char *val;

  val = sit_print_settings_get (settings, key);
  if (g_strcmp0 (val, "true") == 0)
    return TRUE;

  return FALSE;
}

/**
 * sit_print_settings_get_bool_with_default:
 * @settings: a `SitPrintSettings`
 * @key: a key
 * @default_val: the default value
 *
 * Returns the boolean represented by the value
 * that is associated with @key, or @default_val
 * if the value does not represent a boolean.
 *
 * The string “true” represents %TRUE, the string
 * “false” represents %FALSE.
 *
 * Returns: the boolean value associated with @key
 */
static gboolean
sit_print_settings_get_bool_with_default (SitPrintSettings *settings,
					  const char       *key,
					  gboolean          default_val)
{
  const char *val;

  val = sit_print_settings_get (settings, key);
  if (g_strcmp0 (val, "true") == 0)
    return TRUE;

  if (g_strcmp0 (val, "false") == 0)
    return FALSE;

  return default_val;
}

/**
 * sit_print_settings_set_bool:
 * @settings: a `SitPrintSettings`
 * @key: a key
 * @value: a boolean
 *
 * Sets @key to a boolean value.
 */
void
sit_print_settings_set_bool (SitPrintSettings *settings,
			     const char       *key,
			     gboolean          value)
{
  if (value)
    sit_print_settings_set (settings, key, "true");
  else
    sit_print_settings_set (settings, key, "false");
}

/**
 * sit_print_settings_get_double_with_default:
 * @settings: a `SitPrintSettings`
 * @key: a key
 * @def: the default value
 *
 * Returns the floating point number represented by
 * the value that is associated with @key, or @default_val
 * if the value does not represent a floating point number.
 *
 * Floating point numbers are parsed with g_ascii_strtod().
 *
 * Returns: the floating point number associated with @key
 */
double
sit_print_settings_get_double_with_default (SitPrintSettings *settings,
					    const char       *key,
					    double            def)
{
  const char *val;

  val = sit_print_settings_get (settings, key);
  if (val == NULL)
    return def;

  return g_ascii_strtod (val, NULL);
}

/**
 * sit_print_settings_get_double:
 * @settings: a `SitPrintSettings`
 * @key: a key
 *
 * Returns the double value associated with @key, or 0.
 *
 * Returns: the double value of @key
 */
double
sit_print_settings_get_double (SitPrintSettings *settings,
			       const char       *key)
{
  return sit_print_settings_get_double_with_default (settings, key, 0.0);
}

/**
 * sit_print_settings_set_double:
 * @settings: a `SitPrintSettings`
 * @key: a key
 * @value: a double value
 *
 * Sets @key to a double value.
 */
void
sit_print_settings_set_double (SitPrintSettings *settings,
			       const char       *key,
			       double            value)
{
  char buf[G_ASCII_DTOSTR_BUF_SIZE];

  g_ascii_dtostr (buf, G_ASCII_DTOSTR_BUF_SIZE, value);
  sit_print_settings_set (settings, key, buf);
}

/**
 * sit_print_settings_get_length:
 * @settings: a `SitPrintSettings`
 * @key: a key
 * @unit: the unit of the return value
 *
 * Returns the value associated with @key, interpreted
 * as a length.
 *
 * The returned value is converted to @units.
 *
 * Returns: the length value of @key, converted to @unit
 */
double
sit_print_settings_get_length (SitPrintSettings *settings,
			       const char       *key,
			       SitUnit           unit)
{
  double length = sit_print_settings_get_double (settings, key);
  return _sit_print_convert_from_mm (length, unit);
}

/**
 * sit_print_settings_set_length:
 * @settings: a `SitPrintSettings`
 * @key: a key
 * @value: a length
 * @unit: the unit of @length
 *
 * Associates a length in units of @unit with @key.
 */
void
sit_print_settings_set_length (SitPrintSettings *settings,
			       const char       *key,
			       double            value,
			       SitUnit           unit)
{
  sit_print_settings_set_double (settings, key,
				 _sit_print_convert_to_mm (value, unit));
}

/**
 * sit_print_settings_get_int_with_default:
 * @settings: a `SitPrintSettings`
 * @key: a key
 * @def: the default value
 *
 * Returns the value of @key, interpreted as
 * an integer, or the default value.
 *
 * Returns: the integer value of @key
 */
int
sit_print_settings_get_int_with_default (SitPrintSettings *settings,
					 const char       *key,
					 int               def)
{
  const char *val;

  val = sit_print_settings_get (settings, key);
  if (val == NULL)
    return def;

  return atoi (val);
}

/**
 * sit_print_settings_get_int:
 * @settings: a `SitPrintSettings`
 * @key: a key
 *
 * Returns the integer value of @key, or 0.
 *
 * Returns: the integer value of @key
 */
int
sit_print_settings_get_int (SitPrintSettings *settings,
			    const char       *key)
{
  return sit_print_settings_get_int_with_default (settings, key, 0);
}

/**
 * sit_print_settings_set_int:
 * @settings: a `SitPrintSettings`
 * @key: a key
 * @value: an integer
 *
 * Sets @key to an integer value.
 */
void
sit_print_settings_set_int (SitPrintSettings *settings,
			    const char       *key,
			    int               value)
{
  char buf[128];
  g_sprintf (buf, "%d", value);
  sit_print_settings_set (settings, key, buf);
}

/**
 * sit_print_settings_foreach:
 * @settings: a `SitPrintSettings`
 * @func: (scope call) (closure user_data): the function to call
 * @user_data: user data for @func
 *
 * Calls @func for each key-value pair of @settings.
 */
void
sit_print_settings_foreach (SitPrintSettings    *settings,
			    SitPrintSettingsFunc func,
			    gpointer             user_data)
{
  g_hash_table_foreach (settings->hash, (GHFunc)func, user_data);
}

/**
 * sit_print_settings_get_printer:
 * @settings: a `SitPrintSettings`
 *
 * Convenience function to obtain the value of
 * %SIT_PRINT_SETTINGS_PRINTER.
 *
 * Returns: (nullable): the printer name
 */
const char *
sit_print_settings_get_printer (SitPrintSettings *settings)
{
  return sit_print_settings_get (settings, SIT_PRINT_SETTINGS_PRINTER);
}


/**
 * sit_print_settings_set_printer:
 * @settings: a `SitPrintSettings`
 * @printer: the printer name
 *
 * Convenience function to set %SIT_PRINT_SETTINGS_PRINTER
 * to @printer.
 */
void
sit_print_settings_set_printer (SitPrintSettings *settings,
				const char       *printer)
{
  sit_print_settings_set (settings, SIT_PRINT_SETTINGS_PRINTER, printer);
}

/**
 * sit_print_settings_get_orientation:
 * @settings: a `SitPrintSettings`
 *
 * Get the value of %SIT_PRINT_SETTINGS_ORIENTATION,
 * converted to a `SitPageOrientation`.
 *
 * Returns: the orientation
 */
SitPageOrientation
sit_print_settings_get_orientation (SitPrintSettings *settings)
{
  const char *val;

  val = sit_print_settings_get (settings, SIT_PRINT_SETTINGS_ORIENTATION);

  if (val == NULL || strcmp (val, "portrait") == 0)
    return SIT_PAGE_ORIENTATION_PORTRAIT;

  if (strcmp (val, "landscape") == 0)
    return SIT_PAGE_ORIENTATION_LANDSCAPE;

  if (strcmp (val, "reverse_portrait") == 0)
    return SIT_PAGE_ORIENTATION_REVERSE_PORTRAIT;

  if (strcmp (val, "reverse_landscape") == 0)
    return SIT_PAGE_ORIENTATION_REVERSE_LANDSCAPE;

  return SIT_PAGE_ORIENTATION_PORTRAIT;
}

/**
 * sit_print_settings_set_orientation:
 * @settings: a `SitPrintSettings`
 * @orientation: a page orientation
 *
 * Sets the value of %SIT_PRINT_SETTINGS_ORIENTATION.
 */
void
sit_print_settings_set_orientation (SitPrintSettings   *settings,
				    SitPageOrientation  orientation)
{
  const char *val;

  switch (orientation)
    {
    case SIT_PAGE_ORIENTATION_LANDSCAPE:
      val = "landscape";
      break;
    default:
    case SIT_PAGE_ORIENTATION_PORTRAIT:
      val = "portrait";
      break;
    case SIT_PAGE_ORIENTATION_REVERSE_LANDSCAPE:
      val = "reverse_landscape";
      break;
    case SIT_PAGE_ORIENTATION_REVERSE_PORTRAIT:
      val = "reverse_portrait";
      break;
    }
  sit_print_settings_set (settings, SIT_PRINT_SETTINGS_ORIENTATION, val);
}

/**
 * sit_print_settings_get_paper_size:
 * @settings: a `SitPrintSettings`
 *
 * Gets the value of %SIT_PRINT_SETTINGS_PAPER_FORMAT,
 * converted to a `SitPaperSize`.
 *
 * Returns: (nullable): the paper size
 */
SitPaperSize *
sit_print_settings_get_paper_size (SitPrintSettings *settings)
{
  const char *val;
  const char *name;
  double w, h;

  val = sit_print_settings_get (settings, SIT_PRINT_SETTINGS_PAPER_FORMAT);
  if (val == NULL)
    return NULL;

  if (g_str_has_prefix (val, "custom-"))
    {
      name = val + strlen ("custom-");
      w = sit_print_settings_get_paper_width (settings, SIT_UNIT_MM);
      h = sit_print_settings_get_paper_height (settings, SIT_UNIT_MM);
      return sit_paper_size_new_custom (name, name, w, h, SIT_UNIT_MM);
    }

  return sit_paper_size_new (val);
}

/**
 * sit_print_settings_set_paper_size:
 * @settings: a `SitPrintSettings`
 * @paper_size: a paper size
 *
 * Sets the value of %SIT_PRINT_SETTINGS_PAPER_FORMAT,
 * %SIT_PRINT_SETTINGS_PAPER_WIDTH and
 * %SIT_PRINT_SETTINGS_PAPER_HEIGHT.
 */
void
sit_print_settings_set_paper_size (SitPrintSettings *settings,
				   SitPaperSize     *paper_size)
{
  char *custom_name;

  if (paper_size == NULL)
    {
      sit_print_settings_set (settings, SIT_PRINT_SETTINGS_PAPER_FORMAT, NULL);
      sit_print_settings_set (settings, SIT_PRINT_SETTINGS_PAPER_WIDTH, NULL);
      sit_print_settings_set (settings, SIT_PRINT_SETTINGS_PAPER_HEIGHT, NULL);
    }
  else if (sit_paper_size_is_custom (paper_size))
    {
      custom_name = g_strdup_printf ("custom-%s",
				     sit_paper_size_get_name (paper_size));
      sit_print_settings_set (settings, SIT_PRINT_SETTINGS_PAPER_FORMAT, custom_name);
      g_free (custom_name);
      sit_print_settings_set_paper_width (settings,
					  sit_paper_size_get_width (paper_size,
								    SIT_UNIT_MM),
					  SIT_UNIT_MM);
      sit_print_settings_set_paper_height (settings,
					   sit_paper_size_get_height (paper_size,
								      SIT_UNIT_MM),
					   SIT_UNIT_MM);
    }
  else
    sit_print_settings_set (settings, SIT_PRINT_SETTINGS_PAPER_FORMAT,
			    sit_paper_size_get_name (paper_size));
}

/**
 * sit_print_settings_get_paper_width:
 * @settings: a `SitPrintSettings`
 * @unit: the unit for the return value
 *
 * Gets the value of %SIT_PRINT_SETTINGS_PAPER_WIDTH,
 * converted to @unit.
 *
 * Returns: the paper width, in units of @unit
 */
double
sit_print_settings_get_paper_width (SitPrintSettings *settings,
				    SitUnit           unit)
{
  return sit_print_settings_get_length (settings, SIT_PRINT_SETTINGS_PAPER_WIDTH, unit);
}

/**
 * sit_print_settings_set_paper_width:
 * @settings: a `SitPrintSettings`
 * @width: the paper width
 * @unit: the units of @width
 *
 * Sets the value of %SIT_PRINT_SETTINGS_PAPER_WIDTH.
 */
void
sit_print_settings_set_paper_width (SitPrintSettings *settings,
				    double            width,
				    SitUnit           unit)
{
  sit_print_settings_set_length (settings, SIT_PRINT_SETTINGS_PAPER_WIDTH, width, unit);
}

/**
 * sit_print_settings_get_paper_height:
 * @settings: a `SitPrintSettings`
 * @unit: the unit for the return value
 *
 * Gets the value of %SIT_PRINT_SETTINGS_PAPER_HEIGHT,
 * converted to @unit.
 *
 * Returns: the paper height, in units of @unit
 */
double
sit_print_settings_get_paper_height (SitPrintSettings *settings,
				     SitUnit           unit)
{
  return sit_print_settings_get_length (settings,
					SIT_PRINT_SETTINGS_PAPER_HEIGHT,
					unit);
}

/**
 * sit_print_settings_set_paper_height:
 * @settings: a `SitPrintSettings`
 * @height: the paper height
 * @unit: the units of @height
 *
 * Sets the value of %SIT_PRINT_SETTINGS_PAPER_HEIGHT.
 */
void
sit_print_settings_set_paper_height (SitPrintSettings *settings,
				     double            height,
				     SitUnit           unit)
{
  sit_print_settings_set_length (settings,
				 SIT_PRINT_SETTINGS_PAPER_HEIGHT,
				 height, unit);
}

/**
 * sit_print_settings_get_use_color:
 * @settings: a `SitPrintSettings`
 *
 * Gets the value of %SIT_PRINT_SETTINGS_USE_COLOR.
 *
 * Returns: whether to use color
 */
gboolean
sit_print_settings_get_use_color (SitPrintSettings *settings)
{
  return sit_print_settings_get_bool_with_default (settings,
						   SIT_PRINT_SETTINGS_USE_COLOR,
						   TRUE);
}

/**
 * sit_print_settings_set_use_color:
 * @settings: a `SitPrintSettings`
 * @use_color: whether to use color
 *
 * Sets the value of %SIT_PRINT_SETTINGS_USE_COLOR.
 */
void
sit_print_settings_set_use_color (SitPrintSettings *settings,
				  gboolean          use_color)
{
  sit_print_settings_set_bool (settings,
			       SIT_PRINT_SETTINGS_USE_COLOR,
			       use_color);
}

/**
 * sit_print_settings_get_collate:
 * @settings: a `SitPrintSettings`
 *
 * Gets the value of %SIT_PRINT_SETTINGS_COLLATE.
 *
 * Returns: whether to collate the printed pages
 */
gboolean
sit_print_settings_get_collate (SitPrintSettings *settings)
{
  return sit_print_settings_get_bool_with_default (settings,
                                                   SIT_PRINT_SETTINGS_COLLATE,
                                                   TRUE);
}

/**
 * sit_print_settings_set_collate:
 * @settings: a `SitPrintSettings`
 * @collate: whether to collate the output
 *
 * Sets the value of %SIT_PRINT_SETTINGS_COLLATE.
 */
void
sit_print_settings_set_collate (SitPrintSettings *settings,
				gboolean          collate)
{
  sit_print_settings_set_bool (settings,
			       SIT_PRINT_SETTINGS_COLLATE,
			       collate);
}

/**
 * sit_print_settings_get_reverse:
 * @settings: a `SitPrintSettings`
 *
 * Gets the value of %SIT_PRINT_SETTINGS_REVERSE.
 *
 * Returns: whether to reverse the order of the printed pages
 */
gboolean
sit_print_settings_get_reverse (SitPrintSettings *settings)
{
  return sit_print_settings_get_bool (settings,
				      SIT_PRINT_SETTINGS_REVERSE);
}

/**
 * sit_print_settings_set_reverse:
 * @settings: a `SitPrintSettings`
 * @reverse: whether to reverse the output
 *
 * Sets the value of %SIT_PRINT_SETTINGS_REVERSE.
 */
void
sit_print_settings_set_reverse (SitPrintSettings *settings,
				  gboolean        reverse)
{
  sit_print_settings_set_bool (settings,
			       SIT_PRINT_SETTINGS_REVERSE,
			       reverse);
}

/**
 * sit_print_settings_get_duplex:
 * @settings: a `SitPrintSettings`
 *
 * Gets the value of %SIT_PRINT_SETTINGS_DUPLEX.
 *
 * Returns: whether to print the output in duplex.
 */
SitPrintDuplex
sit_print_settings_get_duplex (SitPrintSettings *settings)
{
  const char *val;

  val = sit_print_settings_get (settings, SIT_PRINT_SETTINGS_DUPLEX);

  if (val == NULL || (strcmp (val, "simplex") == 0))
    return SIT_PRINT_DUPLEX_SIMPLEX;

  if (strcmp (val, "horizontal") == 0)
    return SIT_PRINT_DUPLEX_HORIZONTAL;

  if (strcmp (val, "vertical") == 0)
    return SIT_PRINT_DUPLEX_VERTICAL;

  return SIT_PRINT_DUPLEX_SIMPLEX;
}

/**
 * sit_print_settings_set_duplex:
 * @settings: a `SitPrintSettings`
 * @duplex: a `SitPrintDuplex` value
 *
 * Sets the value of %SIT_PRINT_SETTINGS_DUPLEX.
 */
void
sit_print_settings_set_duplex (SitPrintSettings *settings,
			       SitPrintDuplex    duplex)
{
  const char *str;

  switch (duplex)
    {
    default:
    case SIT_PRINT_DUPLEX_SIMPLEX:
      str = "simplex";
      break;
    case SIT_PRINT_DUPLEX_HORIZONTAL:
      str = "horizontal";
      break;
    case SIT_PRINT_DUPLEX_VERTICAL:
      str = "vertical";
      break;
    }

  sit_print_settings_set (settings, SIT_PRINT_SETTINGS_DUPLEX, str);
}

/**
 * sit_print_settings_get_quality:
 * @settings: a `SitPrintSettings`
 *
 * Gets the value of %SIT_PRINT_SETTINGS_QUALITY.
 *
 * Returns: the print quality
 */
SitPrintQuality
sit_print_settings_get_quality (SitPrintSettings *settings)
{
  const char *val;

  val = sit_print_settings_get (settings, SIT_PRINT_SETTINGS_QUALITY);

  if (val == NULL || (strcmp (val, "normal") == 0))
    return SIT_PRINT_QUALITY_NORMAL;

  if (strcmp (val, "high") == 0)
    return SIT_PRINT_QUALITY_HIGH;

  if (strcmp (val, "low") == 0)
    return SIT_PRINT_QUALITY_LOW;

  if (strcmp (val, "draft") == 0)
    return SIT_PRINT_QUALITY_DRAFT;

  return SIT_PRINT_QUALITY_NORMAL;
}

/**
 * sit_print_settings_set_quality:
 * @settings: a `SitPrintSettings`
 * @quality: a `SitPrintQuality` value
 *
 * Sets the value of %SIT_PRINT_SETTINGS_QUALITY.
 */
void
sit_print_settings_set_quality (SitPrintSettings *settings,
				SitPrintQuality   quality)
{
  const char *str;

  switch (quality)
    {
    default:
    case SIT_PRINT_QUALITY_NORMAL:
      str = "normal";
      break;
    case SIT_PRINT_QUALITY_HIGH:
      str = "high";
      break;
    case SIT_PRINT_QUALITY_LOW:
      str = "low";
      break;
    case SIT_PRINT_QUALITY_DRAFT:
      str = "draft";
      break;
    }

  sit_print_settings_set (settings, SIT_PRINT_SETTINGS_QUALITY, str);
}

/**
 * sit_print_settings_get_page_set:
 * @settings: a `SitPrintSettings`
 *
 * Gets the value of %SIT_PRINT_SETTINGS_PAGE_SET.
 *
 * Returns: the set of pages to print
 */
SitPageSet
sit_print_settings_get_page_set (SitPrintSettings *settings)
{
  const char *val;

  val = sit_print_settings_get (settings, SIT_PRINT_SETTINGS_PAGE_SET);

  if (val == NULL || (strcmp (val, "all") == 0))
    return SIT_PAGE_SET_ALL;

  if (strcmp (val, "even") == 0)
    return SIT_PAGE_SET_EVEN;

  if (strcmp (val, "odd") == 0)
    return SIT_PAGE_SET_ODD;

  return SIT_PAGE_SET_ALL;
}

/**
 * sit_print_settings_set_page_set:
 * @settings: a `SitPrintSettings`
 * @page_set: a `SitPageSet` value
 *
 * Sets the value of %SIT_PRINT_SETTINGS_PAGE_SET.
 */
void
sit_print_settings_set_page_set (SitPrintSettings *settings,
				 SitPageSet        page_set)
{
  const char *str;

  switch (page_set)
    {
    default:
    case SIT_PAGE_SET_ALL:
      str = "all";
      break;
    case SIT_PAGE_SET_EVEN:
      str = "even";
      break;
    case SIT_PAGE_SET_ODD:
      str = "odd";
      break;
    }

  sit_print_settings_set (settings, SIT_PRINT_SETTINGS_PAGE_SET, str);
}

/**
 * sit_print_settings_get_number_up_layout:
 * @settings: a `SitPrintSettings`
 *
 * Gets the value of %SIT_PRINT_SETTINGS_NUMBER_UP_LAYOUT.
 *
 * Returns: layout of page in number-up mode
 */
SitNumberUpLayout
sit_print_settings_get_number_up_layout (SitPrintSettings *settings)
{
  SitNumberUpLayout layout;
  SitTextDirection  text_direction;
  GEnumClass       *enum_class;
  GEnumValue       *enum_value;
  const char       *val;

  g_return_val_if_fail (SIT_IS_PRINT_SETTINGS (settings), SIT_NUMBER_UP_LAYOUT_LEFT_TO_RIGHT_TOP_TO_BOTTOM);

  val = sit_print_settings_get (settings, SIT_PRINT_SETTINGS_NUMBER_UP_LAYOUT);
  text_direction = sit_widget_get_default_direction ();

  if (text_direction == SIT_TEXT_DIR_LTR)
    layout = SIT_NUMBER_UP_LAYOUT_LEFT_TO_RIGHT_TOP_TO_BOTTOM;
  else
    layout = SIT_NUMBER_UP_LAYOUT_RIGHT_TO_LEFT_TOP_TO_BOTTOM;

  if (val == NULL)
    return layout;

  enum_class = g_type_class_ref (SIT_TYPE_NUMBER_UP_LAYOUT);
  enum_value = g_enum_get_value_by_nick (enum_class, val);
  if (enum_value)
    layout = enum_value->value;
  g_type_class_unref (enum_class);

  return layout;
}

/**
 * sit_print_settings_set_number_up_layout:
 * @settings: a `SitPrintSettings`
 * @number_up_layout: a `SitNumberUpLayout` value
 *
 * Sets the value of %SIT_PRINT_SETTINGS_NUMBER_UP_LAYOUT.
 */
void
sit_print_settings_set_number_up_layout (SitPrintSettings  *settings,
					 SitNumberUpLayout  number_up_layout)
{
  GEnumClass *enum_class;
  GEnumValue *enum_value;

  g_return_if_fail (SIT_IS_PRINT_SETTINGS (settings));

  enum_class = g_type_class_ref (SIT_TYPE_NUMBER_UP_LAYOUT);
  enum_value = g_enum_get_value (enum_class, number_up_layout);
  g_return_if_fail (enum_value != NULL);

  sit_print_settings_set (settings, SIT_PRINT_SETTINGS_NUMBER_UP_LAYOUT, enum_value->value_nick);
  g_type_class_unref (enum_class);
}

/**
 * sit_print_settings_get_n_copies:
 * @settings: a `SitPrintSettings`
 *
 * Gets the value of %SIT_PRINT_SETTINGS_N_COPIES.
 *
 * Returns: the number of copies to print
 */
int
sit_print_settings_get_n_copies (SitPrintSettings *settings)
{
  return sit_print_settings_get_int_with_default (settings, SIT_PRINT_SETTINGS_N_COPIES, 1);
}

/**
 * sit_print_settings_set_n_copies:
 * @settings: a `SitPrintSettings`
 * @num_copies: the number of copies
 *
 * Sets the value of %SIT_PRINT_SETTINGS_N_COPIES.
 */
void
sit_print_settings_set_n_copies (SitPrintSettings *settings,
				 int               num_copies)
{
  sit_print_settings_set_int (settings, SIT_PRINT_SETTINGS_N_COPIES,
			      num_copies);
}

/**
 * sit_print_settings_get_number_up:
 * @settings: a `SitPrintSettings`
 *
 * Gets the value of %SIT_PRINT_SETTINGS_NUMBER_UP.
 *
 * Returns: the number of pages per sheet
 */
int
sit_print_settings_get_number_up (SitPrintSettings *settings)
{
  return sit_print_settings_get_int_with_default (settings, SIT_PRINT_SETTINGS_NUMBER_UP, 1);
}

/**
 * sit_print_settings_set_number_up:
 * @settings: a `SitPrintSettings`
 * @number_up: the number of pages per sheet
 *
 * Sets the value of %SIT_PRINT_SETTINGS_NUMBER_UP.
 */
void
sit_print_settings_set_number_up (SitPrintSettings *settings,
				  int               number_up)
{
  sit_print_settings_set_int (settings, SIT_PRINT_SETTINGS_NUMBER_UP,
				number_up);
}

/**
 * sit_print_settings_get_resolution:
 * @settings: a `SitPrintSettings`
 *
 * Gets the value of %SIT_PRINT_SETTINGS_RESOLUTION.
 *
 * Returns: the resolution in dpi
 */
int
sit_print_settings_get_resolution (SitPrintSettings *settings)
{
  return sit_print_settings_get_int_with_default (settings, SIT_PRINT_SETTINGS_RESOLUTION, 300);
}

/**
 * sit_print_settings_set_resolution:
 * @settings: a `SitPrintSettings`
 * @resolution: the resolution in dpi
 *
 * Sets the values of %SIT_PRINT_SETTINGS_RESOLUTION,
 * %SIT_PRINT_SETTINGS_RESOLUTION_X and
 * %SIT_PRINT_SETTINGS_RESOLUTION_Y.
 */
void
sit_print_settings_set_resolution (SitPrintSettings *settings,
				   int               resolution)
{
  sit_print_settings_set_int (settings, SIT_PRINT_SETTINGS_RESOLUTION,
			      resolution);
  sit_print_settings_set_int (settings, SIT_PRINT_SETTINGS_RESOLUTION_X,
			      resolution);
  sit_print_settings_set_int (settings, SIT_PRINT_SETTINGS_RESOLUTION_Y,
			      resolution);
}

/**
 * sit_print_settings_get_resolution_x:
 * @settings: a `SitPrintSettings`
 *
 * Gets the value of %SIT_PRINT_SETTINGS_RESOLUTION_X.
 *
 * Returns: the horizontal resolution in dpi
 */
int
sit_print_settings_get_resolution_x (SitPrintSettings *settings)
{
  return sit_print_settings_get_int_with_default (settings, SIT_PRINT_SETTINGS_RESOLUTION_X, 300);
}

/**
 * sit_print_settings_get_resolution_y:
 * @settings: a `SitPrintSettings`
 *
 * Gets the value of %SIT_PRINT_SETTINGS_RESOLUTION_Y.
 *
 * Returns: the vertical resolution in dpi
 */
int
sit_print_settings_get_resolution_y (SitPrintSettings *settings)
{
  return sit_print_settings_get_int_with_default (settings, SIT_PRINT_SETTINGS_RESOLUTION_Y, 300);
}

/**
 * sit_print_settings_set_resolution_xy:
 * @settings: a `SitPrintSettings`
 * @resolution_x: the horizontal resolution in dpi
 * @resolution_y: the vertical resolution in dpi
 *
 * Sets the values of %SIT_PRINT_SETTINGS_RESOLUTION,
 * %SIT_PRINT_SETTINGS_RESOLUTION_X and
 * %SIT_PRINT_SETTINGS_RESOLUTION_Y.
 */
void
sit_print_settings_set_resolution_xy (SitPrintSettings *settings,
				      int               resolution_x,
				      int               resolution_y)
{
  sit_print_settings_set_int (settings, SIT_PRINT_SETTINGS_RESOLUTION_X,
			      resolution_x);
  sit_print_settings_set_int (settings, SIT_PRINT_SETTINGS_RESOLUTION_Y,
			      resolution_y);
  sit_print_settings_set_int (settings, SIT_PRINT_SETTINGS_RESOLUTION,
			      resolution_x);
}

/**
 * sit_print_settings_get_printer_lpi:
 * @settings: a `SitPrintSettings`
 *
 * Gets the value of %SIT_PRINT_SETTINGS_PRINTER_LPI.
 *
 * Returns: the resolution in lpi (lines per inch)
 */
double
sit_print_settings_get_printer_lpi (SitPrintSettings *settings)
{
  return sit_print_settings_get_double_with_default (settings, SIT_PRINT_SETTINGS_PRINTER_LPI, 150.0);
}

/**
 * sit_print_settings_set_printer_lpi:
 * @settings: a `SitPrintSettings`
 * @lpi: the resolution in lpi (lines per inch)
 *
 * Sets the value of %SIT_PRINT_SETTINGS_PRINTER_LPI.
 */
void
sit_print_settings_set_printer_lpi (SitPrintSettings *settings,
				    double            lpi)
{
  sit_print_settings_set_double (settings, SIT_PRINT_SETTINGS_PRINTER_LPI,
			         lpi);
}

/**
 * sit_print_settings_get_scale:
 * @settings: a `SitPrintSettings`
 *
 * Gets the value of %SIT_PRINT_SETTINGS_SCALE.
 *
 * Returns: the scale in percent
 */
double
sit_print_settings_get_scale (SitPrintSettings *settings)
{
  return sit_print_settings_get_double_with_default (settings,
						     SIT_PRINT_SETTINGS_SCALE,
						     100.0);
}

/**
 * sit_print_settings_set_scale:
 * @settings: a `SitPrintSettings`
 * @scale: the scale in percent
 *
 * Sets the value of %SIT_PRINT_SETTINGS_SCALE.
 */
void
sit_print_settings_set_scale (SitPrintSettings *settings,
			      double            scale)
{
  sit_print_settings_set_double (settings, SIT_PRINT_SETTINGS_SCALE,
				 scale);
}

/**
 * sit_print_settings_get_print_pages:
 * @settings: a `SitPrintSettings`
 *
 * Gets the value of %SIT_PRINT_SETTINGS_PRINT_PAGES.
 *
 * Returns: which pages to print
 */
SitPrintPages
sit_print_settings_get_print_pages (SitPrintSettings *settings)
{
  const char *val;

  val = sit_print_settings_get (settings, SIT_PRINT_SETTINGS_PRINT_PAGES);

  if (val == NULL || (strcmp (val, "all") == 0))
    return SIT_PRINT_PAGES_ALL;

  if (strcmp (val, "selection") == 0)
    return SIT_PRINT_PAGES_SELECTION;

  if (strcmp (val, "current") == 0)
    return SIT_PRINT_PAGES_CURRENT;

  if (strcmp (val, "ranges") == 0)
    return SIT_PRINT_PAGES_RANGES;

  return SIT_PRINT_PAGES_ALL;
}

/**
 * sit_print_settings_set_print_pages:
 * @settings: a `SitPrintSettings`
 * @pages: a `SitPrintPages` value
 *
 * Sets the value of %SIT_PRINT_SETTINGS_PRINT_PAGES.
 */
void
sit_print_settings_set_print_pages (SitPrintSettings *settings,
				    SitPrintPages     pages)
{
  const char *str;

  switch (pages)
    {
    default:
    case SIT_PRINT_PAGES_ALL:
      str = "all";
      break;
    case SIT_PRINT_PAGES_CURRENT:
      str = "current";
      break;
    case SIT_PRINT_PAGES_SELECTION:
      str = "selection";
      break;
    case SIT_PRINT_PAGES_RANGES:
      str = "ranges";
      break;
    }

  sit_print_settings_set (settings, SIT_PRINT_SETTINGS_PRINT_PAGES, str);
}

/**
 * sit_print_settings_get_page_ranges:
 * @settings: a `SitPrintSettings`
 * @num_ranges: (out): return location for the length of the returned array
 *
 * Gets the value of %SIT_PRINT_SETTINGS_PAGE_RANGES.
 *
 * Returns: (array length=num_ranges) (transfer full): an array
 *   of `SitPageRange`s. Use g_free() to free the array when
 *   it is no longer needed.
 */
SitPageRange *
sit_print_settings_get_page_ranges (SitPrintSettings *settings,
				    int              *num_ranges)
{
  const char *val;
  char **range_strs;
  SitPageRange *ranges;
  int i, n;

  val = sit_print_settings_get (settings, SIT_PRINT_SETTINGS_PAGE_RANGES);

  if (val == NULL)
    {
      *num_ranges = 0;
      return NULL;
    }

  range_strs = g_strsplit (val, ",", 0);

  for (i = 0; range_strs[i] != NULL; i++)
    ;

  n = i;

  ranges = g_new0 (SitPageRange, n);

  for (i = 0; i < n; i++)
    {
      int start, end;
      char *str;

      start = (int)strtol (range_strs[i], &str, 10);
      end = start;

      if (*str == '-')
	{
	  str++;
	  end = (int)strtol (str, NULL, 10);
	}

      ranges[i].start = start;
      ranges[i].end = end;
    }

  g_strfreev (range_strs);

  *num_ranges = n;
  return ranges;
}

/**
 * sit_print_settings_set_page_ranges:
 * @settings: a `SitPrintSettings`
 * @page_ranges: (array length=num_ranges): an array of `SitPageRange`s
 * @num_ranges: the length of @page_ranges
 *
 * Sets the value of %SIT_PRINT_SETTINGS_PAGE_RANGES.
 */
void
sit_print_settings_set_page_ranges  (SitPrintSettings *settings,
				     SitPageRange     *page_ranges,
				     int               num_ranges)
{
  GString *s;
  int i;

  s = g_string_new ("");

  for (i = 0; i < num_ranges; i++)
    {
      if (page_ranges[i].start == page_ranges[i].end)
	g_string_append_printf (s, "%d", page_ranges[i].start);
      else
	g_string_append_printf (s, "%d-%d",
				page_ranges[i].start,
				page_ranges[i].end);
      if (i < num_ranges - 1)
	g_string_append (s, ",");
    }


  sit_print_settings_set (settings, SIT_PRINT_SETTINGS_PAGE_RANGES,
			  s->str);

  g_string_free (s, TRUE);
}

/**
 * sit_print_settings_get_default_source:
 * @settings: a `SitPrintSettings`
 *
 * Gets the value of %SIT_PRINT_SETTINGS_DEFAULT_SOURCE.
 *
 * Returns: (nullable): the default source
 */
const char *
sit_print_settings_get_default_source (SitPrintSettings *settings)
{
  return sit_print_settings_get (settings, SIT_PRINT_SETTINGS_DEFAULT_SOURCE);
}

/**
 * sit_print_settings_set_default_source:
 * @settings: a `SitPrintSettings`
 * @default_source: the default source
 *
 * Sets the value of %SIT_PRINT_SETTINGS_DEFAULT_SOURCE.
 */
void
sit_print_settings_set_default_source (SitPrintSettings *settings,
				       const char       *default_source)
{
  sit_print_settings_set (settings, SIT_PRINT_SETTINGS_DEFAULT_SOURCE, default_source);
}

/**
 * sit_print_settings_get_media_type:
 * @settings: a `SitPrintSettings`
 *
 * Gets the value of %SIT_PRINT_SETTINGS_MEDIA_TYPE.
 *
 * The set of media types is defined in PWG 5101.1-2002 PWG.
 *
 * Returns: (nullable): the media type
 */
const char *
sit_print_settings_get_media_type (SitPrintSettings *settings)
{
  return sit_print_settings_get (settings, SIT_PRINT_SETTINGS_MEDIA_TYPE);
}

/**
 * sit_print_settings_set_media_type:
 * @settings: a `SitPrintSettings`
 * @media_type: the media type
 *
 * Sets the value of %SIT_PRINT_SETTINGS_MEDIA_TYPE.
 *
 * The set of media types is defined in PWG 5101.1-2002 PWG.
 */
void
sit_print_settings_set_media_type (SitPrintSettings *settings,
				   const char       *media_type)
{
  sit_print_settings_set (settings, SIT_PRINT_SETTINGS_MEDIA_TYPE, media_type);
}

/**
 * sit_print_settings_get_dither:
 * @settings: a `SitPrintSettings`
 *
 * Gets the value of %SIT_PRINT_SETTINGS_DITHER.
 *
 * Returns: (nullable): the dithering that is used
 */
const char *
sit_print_settings_get_dither (SitPrintSettings *settings)
{
  return sit_print_settings_get (settings, SIT_PRINT_SETTINGS_DITHER);
}

/**
 * sit_print_settings_set_dither:
 * @settings: a `SitPrintSettings`
 * @dither: the dithering that is used
 *
 * Sets the value of %SIT_PRINT_SETTINGS_DITHER.
 */
void
sit_print_settings_set_dither (SitPrintSettings *settings,
			       const char       *dither)
{
  sit_print_settings_set (settings, SIT_PRINT_SETTINGS_DITHER, dither);
}

/**
 * sit_print_settings_get_finishings:
 * @settings: a `SitPrintSettings`
 *
 * Gets the value of %SIT_PRINT_SETTINGS_FINISHINGS.
 *
 * Returns: (nullable): the finishings
 */
const char *
sit_print_settings_get_finishings (SitPrintSettings *settings)
{
  return sit_print_settings_get (settings, SIT_PRINT_SETTINGS_FINISHINGS);
}

/**
 * sit_print_settings_set_finishings:
 * @settings: a `SitPrintSettings`
 * @finishings: the finishings
 *
 * Sets the value of %SIT_PRINT_SETTINGS_FINISHINGS.
 */
void
sit_print_settings_set_finishings (SitPrintSettings *settings,
				   const char       *finishings)
{
  sit_print_settings_set (settings, SIT_PRINT_SETTINGS_FINISHINGS, finishings);
}

/**
 * sit_print_settings_get_output_bin:
 * @settings: a `SitPrintSettings`
 *
 * Gets the value of %SIT_PRINT_SETTINGS_OUTPUT_BIN.
 *
 * Returns: (nullable): the output bin
 */
const char *
sit_print_settings_get_output_bin (SitPrintSettings *settings)
{
  return sit_print_settings_get (settings, SIT_PRINT_SETTINGS_OUTPUT_BIN);
}

/**
 * sit_print_settings_set_output_bin:
 * @settings: a `SitPrintSettings`
 * @output_bin: the output bin
 *
 * Sets the value of %SIT_PRINT_SETTINGS_OUTPUT_BIN.
 */
void
sit_print_settings_set_output_bin (SitPrintSettings *settings,
				   const char       *output_bin)
{
  sit_print_settings_set (settings, SIT_PRINT_SETTINGS_OUTPUT_BIN, output_bin);
}

/**
 * sit_print_settings_load_file:
 * @settings: a `SitPrintSettings`
 * @file_name: (type filename): the filename to read the settings from
 * @error: (nullable): return location for errors
 *
 * Reads the print settings from @file_name.
 *
 * If the file could not be loaded then error is set to either
 * a `GFileError` or `GKeyFileError`.
 *
 * See [method@Sit.PrintSettings.to_file].
 *
 * Returns: %TRUE on success
 */
gboolean
sit_print_settings_load_file (SitPrintSettings *settings,
                              const char       *file_name,
                              GError          **error)
{
  gboolean retval = FALSE;
  GKeyFile *key_file;

  g_return_val_if_fail (SIT_IS_PRINT_SETTINGS (settings), FALSE);
  g_return_val_if_fail (file_name != NULL, FALSE);

  key_file = g_key_file_new ();

  if (g_key_file_load_from_file (key_file, file_name, 0, error) &&
      sit_print_settings_load_key_file (settings, key_file, NULL, error))
    retval = TRUE;

  g_key_file_free (key_file);

  return retval;
}

/**
 * sit_print_settings_new_from_file:
 * @file_name: (type filename): the filename to read the settings from
 * @error: (nullable): return location for errors
 *
 * Reads the print settings from @file_name.
 *
 * Returns a new `SitPrintSettings` object with the restored settings,
 * or %NULL if an error occurred. If the file could not be loaded then
 * error is set to either a `GFileError` or `GKeyFileError`.
 *
 * See [method@Sit.PrintSettings.to_file].
 *
 * Returns: the restored `SitPrintSettings`
 */
SitPrintSettings *
sit_print_settings_new_from_file (const char   *file_name,
			          GError      **error)
{
  SitPrintSettings *settings = sit_print_settings_new ();

  if (!sit_print_settings_load_file (settings, file_name, error))
    {
      g_object_unref (settings);
      settings = NULL;
    }

  return settings;
}

/**
 * sit_print_settings_load_key_file:
 * @settings: a `SitPrintSettings`
 * @key_file: the `GKeyFile` to retrieve the settings from
 * @group_name: (nullable): the name of the group to use, or %NULL
 *   to use the default “Print Settings”
 * @error: (nullable): return location for errors
 *
 * Reads the print settings from the group @group_name in @key_file.
 *
 * If the file could not be loaded then error is set to either a
 * `GFileError` or `GKeyFileError`.
 *
 * Returns: %TRUE on success
 */
gboolean
sit_print_settings_load_key_file (SitPrintSettings *settings,
				  GKeyFile         *key_file,
				  const char       *group_name,
				  GError          **error)
{
  char **keys;
  gsize n_keys, i;
  GError *err = NULL;

  g_return_val_if_fail (SIT_IS_PRINT_SETTINGS (settings), FALSE);
  g_return_val_if_fail (key_file != NULL, FALSE);

  if (!group_name)
    group_name = KEYFILE_GROUP_NAME;

  keys = g_key_file_get_keys (key_file,
			      group_name,
			      &n_keys,
			      &err);
  if (err != NULL)
    {
      g_propagate_error (error, err);
      return FALSE;
    }

  for (i = 0 ; i < n_keys; ++i)
    {
      char *value;

      value = g_key_file_get_string (key_file,
				     group_name,
				     keys[i],
				     NULL);
      if (!value)
        continue;

      sit_print_settings_set (settings, keys[i], value);
      g_free (value);
    }

  g_strfreev (keys);

  return TRUE;
}

/**
 * sit_print_settings_new_from_key_file:
 * @key_file: the `GKeyFile` to retrieve the settings from
 * @group_name: (nullable): the name of the group to use, or %NULL to use
 *   the default “Print Settings”
 * @error: (nullable): return location for errors
 *
 * Reads the print settings from the group @group_name in @key_file.
 *
 * Returns a new `SitPrintSettings` object with the restored settings,
 * or %NULL if an error occurred. If the file could not be loaded then
 * error is set to either `GFileError` or `GKeyFileError`.
 *
 * Returns: the restored `SitPrintSettings`
 */
SitPrintSettings *
sit_print_settings_new_from_key_file (GKeyFile     *key_file,
				      const char   *group_name,
				      GError      **error)
{
  SitPrintSettings *settings = sit_print_settings_new ();

  if (!sit_print_settings_load_key_file (settings, key_file,
                                         group_name, error))
    {
      g_object_unref (settings);
      settings = NULL;
    }

  return settings;
}

/**
 * sit_print_settings_to_file:
 * @settings: a `SitPrintSettings`
 * @file_name: (type filename): the file to save to
 * @error: (nullable): return location for errors
 *
 * This function saves the print settings from @settings to @file_name.
 *
 * If the file could not be written then error is set to either a
 * `GFileError` or `GKeyFileError`.
 *
 * Returns: %TRUE on success
 */
gboolean
sit_print_settings_to_file (SitPrintSettings  *settings,
			    const char        *file_name,
			    GError           **error)
{
  GKeyFile *key_file;
  gboolean retval = FALSE;
  char *data = NULL;
  gsize len;
  GError *err = NULL;

  g_return_val_if_fail (SIT_IS_PRINT_SETTINGS (settings), FALSE);
  g_return_val_if_fail (file_name != NULL, FALSE);

  key_file = g_key_file_new ();
  sit_print_settings_to_key_file (settings, key_file, NULL);

  data = g_key_file_to_data (key_file, &len, &err);
  if (!data)
    goto out;

  retval = g_file_set_contents (file_name, data, len, &err);

out:
  if (err != NULL)
    g_propagate_error (error, err);

  g_key_file_free (key_file);
  g_free (data);

  return retval;
}

typedef struct {
  GKeyFile *key_file;
  const char *group_name;
} SettingsData;

static void
add_value_to_key_file (const char   *key,
		       const char   *value,
		       SettingsData *data)
{
  g_key_file_set_string (data->key_file, data->group_name, key, value);
}

/**
 * sit_print_settings_to_key_file:
 * @settings: a `SitPrintSettings`
 * @key_file: the `GKeyFile` to save the print settings to
 * @group_name: (nullable): the group to add the settings to in @key_file, or
 *   %NULL to use the default “Print Settings”
 *
 * This function adds the print settings from @settings to @key_file.
 */
void
sit_print_settings_to_key_file (SitPrintSettings  *settings,
			        GKeyFile          *key_file,
				const char        *group_name)
{
  SettingsData data;

  g_return_if_fail (SIT_IS_PRINT_SETTINGS (settings));
  g_return_if_fail (key_file != NULL);

  if (!group_name)
    group_name = KEYFILE_GROUP_NAME;

  data.key_file = key_file;
  data.group_name = group_name;

  sit_print_settings_foreach (settings,
			      (SitPrintSettingsFunc) add_value_to_key_file,
			      &data);
}

static void
add_to_variant (const char *key,
                const char *value,
                gpointer     data)
{
  GVariantBuilder *builder = data;
  g_variant_builder_add (builder, "{sv}", key, g_variant_new_string (value));
}

/**
 * sit_print_settings_to_gvariant:
 * @settings: a `SitPrintSettings`
 *
 * Serialize print settings to an a{sv} variant.
 *
 * Returns: (transfer none): a new, floating, `GVariant`
 */
GVariant *
sit_print_settings_to_gvariant (SitPrintSettings *settings)
{
  GVariantBuilder builder;

  g_variant_builder_init (&builder, G_VARIANT_TYPE_VARDICT);
  sit_print_settings_foreach (settings, add_to_variant, &builder);

  return g_variant_builder_end (&builder);
}

/**
 * sit_print_settings_new_from_gvariant:
 * @variant: an a{sv} `GVariant`
 *
 * Deserialize print settings from an a{sv} variant.
 *
 * The variant must be in the format produced by
 * [method@Sit.PrintSettings.to_gvariant].
 *
 * Returns: (transfer full): a new `SitPrintSettings` object
 */
SitPrintSettings *
sit_print_settings_new_from_gvariant (GVariant *variant)
{
  SitPrintSettings *settings;
  int i;

  g_return_val_if_fail (g_variant_is_of_type (variant, G_VARIANT_TYPE_VARDICT), NULL);

  settings = sit_print_settings_new ();

  for (i = 0; i < g_variant_n_children (variant); i++)
    {
      const char *key;
      GVariant *v;

      g_variant_get_child (variant, i, "{&sv}", &key, &v);
      if (g_variant_is_of_type (v, G_VARIANT_TYPE_STRING))
        sit_print_settings_set (settings, key, g_variant_get_string (v, NULL));
      g_variant_unref (v);
    }

  return settings;
}
