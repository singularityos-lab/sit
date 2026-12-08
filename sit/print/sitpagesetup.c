/* GTK - The GIMP Toolkit
 * sitpagesetup.c: Page Setup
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

#include <glib/gi18n-lib.h>

#include <sit/sit.h>

#include "sitpagesetup.h"
#include "sitprintutilsprivate.h"
#include "sitprintoperation.h" /* for SitPrintError */

/**
 * SitPageSetup:
 *
 * Stores page size, orientation and margins for printing.
 *
 * The idea is that you can get one of these from the page setup dialog
 * and then pass it to the `SitPrintOperation` when printing.
 * The benefit of splitting this out of the `SitPrintSettings` is that
 * these affect the actual layout of the page, and thus need to be set
 * long before user prints.
 *
 * ## Margins
 *
 * The margins specified in this object are the “print margins”, i.e. the
 * parts of the page that the printer cannot print on. These are different
 * from the layout margins that a word processor uses; they are typically
 * used to determine the minimal size for the layout margins.
 *
 * To obtain a `SitPageSetup` use [ctor@Sit.PageSetup.new] to get the defaults,
 * or use [func@Sit.print_run_page_setup_dialog] to show the page setup dialog
 * and receive the resulting page setup.
 *
 * ## A page setup dialog
 *
 * ```c
 * static SitPrintSettings *settings = NULL;
 * static SitPageSetup *page_setup = NULL;
 *
 * static void
 * do_page_setup (void)
 * {
 *   SitPageSetup *new_page_setup;
 *
 *   if (settings == NULL)
 *     settings = sit_print_settings_new ();
 *
 *   new_page_setup = sit_print_run_page_setup_dialog (SIT_WINDOW (main_window),
 *                                                     page_setup, settings);
 *
 *   if (page_setup)
 *     g_object_unref (page_setup);
 *
 *   page_setup = new_page_setup;
 * }
 * ```
 */

#define KEYFILE_GROUP_NAME "Page Setup"

typedef struct _SitPageSetupClass SitPageSetupClass;

#define SIT_IS_PAGE_SETUP_CLASS(klass)  (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_PAGE_SETUP))
#define SIT_PAGE_SETUP_CLASS(klass)     (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_PAGE_SETUP, SitPageSetupClass))
#define SIT_PAGE_SETUP_GET_CLASS(obj)   (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_PAGE_SETUP, SitPageSetupClass))

struct _SitPageSetup
{
  GObject parent_instance;

  SitPageOrientation orientation;
  SitPaperSize *paper_size;
  /* These are stored in mm */
  double top_margin, bottom_margin, left_margin, right_margin;
};

struct _SitPageSetupClass
{
  GObjectClass parent_class;
};

G_DEFINE_TYPE (SitPageSetup, sit_page_setup, G_TYPE_OBJECT)

static void
sit_page_setup_finalize (GObject *object)
{
  SitPageSetup *setup = SIT_PAGE_SETUP (object);
  
  sit_paper_size_free (setup->paper_size);
  
  G_OBJECT_CLASS (sit_page_setup_parent_class)->finalize (object);
}

static void
sit_page_setup_init (SitPageSetup *setup)
{
  setup->paper_size = sit_paper_size_new (NULL);
  setup->orientation = SIT_PAGE_ORIENTATION_PORTRAIT;
  setup->top_margin = sit_paper_size_get_default_top_margin (setup->paper_size, SIT_UNIT_MM);
  setup->bottom_margin = sit_paper_size_get_default_bottom_margin (setup->paper_size, SIT_UNIT_MM);
  setup->left_margin = sit_paper_size_get_default_left_margin (setup->paper_size, SIT_UNIT_MM);
  setup->right_margin = sit_paper_size_get_default_right_margin (setup->paper_size, SIT_UNIT_MM);
}

static void
sit_page_setup_class_init (SitPageSetupClass *class)
{
  GObjectClass *gobject_class = (GObjectClass *)class;

  gobject_class->finalize = sit_page_setup_finalize;
}

/**
 * sit_page_setup_new:
 *
 * Creates a new `SitPageSetup`.
 *
 * Returns: a new `SitPageSetup`.
 */
SitPageSetup *
sit_page_setup_new (void)
{
  return g_object_new (SIT_TYPE_PAGE_SETUP, NULL);
}

/**
 * sit_page_setup_copy:
 * @other: the `SitPageSetup` to copy
 *
 * Copies a `SitPageSetup`.
 *
 * Returns: (transfer full): a copy of @other
 */
SitPageSetup *
sit_page_setup_copy (SitPageSetup *other)
{
  SitPageSetup *copy;

  copy = sit_page_setup_new ();
  copy->orientation = other->orientation;
  sit_paper_size_free (copy->paper_size);
  copy->paper_size = sit_paper_size_copy (other->paper_size);
  copy->top_margin = other->top_margin;
  copy->bottom_margin = other->bottom_margin;
  copy->left_margin = other->left_margin;
  copy->right_margin = other->right_margin;

  return copy;
}

/**
 * sit_page_setup_get_orientation:
 * @setup: a `SitPageSetup`
 *
 * Gets the page orientation of the `SitPageSetup`.
 *
 * Returns: the page orientation
 */
SitPageOrientation
sit_page_setup_get_orientation (SitPageSetup *setup)
{
  return setup->orientation;
}

/**
 * sit_page_setup_set_orientation:
 * @setup: a `SitPageSetup`
 * @orientation: a `SitPageOrientation` value
 *
 * Sets the page orientation of the `SitPageSetup`.
 */
void
sit_page_setup_set_orientation (SitPageSetup       *setup,
				SitPageOrientation  orientation)
{
  setup->orientation = orientation;
}

/**
 * sit_page_setup_get_paper_size:
 * @setup: a `SitPageSetup`
 *
 * Gets the paper size of the `SitPageSetup`.
 *
 * Returns: (transfer none): the paper size
 */
SitPaperSize *
sit_page_setup_get_paper_size (SitPageSetup *setup)
{
  g_return_val_if_fail (SIT_IS_PAGE_SETUP (setup), NULL);

  return setup->paper_size;
}

/**
 * sit_page_setup_set_paper_size:
 * @setup: a `SitPageSetup`
 * @size: a `SitPaperSize`
 *
 * Sets the paper size of the `SitPageSetup` without
 * changing the margins.
 *
 * See [method@Sit.PageSetup.set_paper_size_and_default_margins].
 */
void
sit_page_setup_set_paper_size (SitPageSetup *setup,
			       SitPaperSize *size)
{
  SitPaperSize *old_size;

  g_return_if_fail (SIT_IS_PAGE_SETUP (setup));
  g_return_if_fail (size != NULL);

  old_size = setup->paper_size;

  setup->paper_size = sit_paper_size_copy (size);

  if (old_size)
    sit_paper_size_free (old_size);
}

/**
 * sit_page_setup_set_paper_size_and_default_margins:
 * @setup: a `SitPageSetup`
 * @size: a `SitPaperSize`
 *
 * Sets the paper size of the `SitPageSetup` and modifies
 * the margins according to the new paper size.
 */
void
sit_page_setup_set_paper_size_and_default_margins (SitPageSetup *setup,
						   SitPaperSize *size)
{
  sit_page_setup_set_paper_size (setup, size);
  setup->top_margin = sit_paper_size_get_default_top_margin (setup->paper_size, SIT_UNIT_MM);
  setup->bottom_margin = sit_paper_size_get_default_bottom_margin (setup->paper_size, SIT_UNIT_MM);
  setup->left_margin = sit_paper_size_get_default_left_margin (setup->paper_size, SIT_UNIT_MM);
  setup->right_margin = sit_paper_size_get_default_right_margin (setup->paper_size, SIT_UNIT_MM);
}

/**
 * sit_page_setup_get_top_margin:
 * @setup: a `SitPageSetup`
 * @unit: the unit for the return value
 *
 * Gets the top margin in units of @unit.
 *
 * Returns: the top margin
 */
double
sit_page_setup_get_top_margin (SitPageSetup *setup,
			       SitUnit       unit)
{
  return _sit_print_convert_from_mm (setup->top_margin, unit);
}

/**
 * sit_page_setup_set_top_margin:
 * @setup: a `SitPageSetup`
 * @margin: the new top margin in units of @unit
 * @unit: the units for @margin
 *
 * Sets the top margin of the `SitPageSetup`.
 */
void
sit_page_setup_set_top_margin (SitPageSetup *setup,
			       double        margin,
			       SitUnit       unit)
{
  setup->top_margin = _sit_print_convert_to_mm (margin, unit);
}

/**
 * sit_page_setup_get_bottom_margin:
 * @setup: a `SitPageSetup`
 * @unit: the unit for the return value
 *
 * Gets the bottom margin in units of @unit.
 *
 * Returns: the bottom margin
 */
double
sit_page_setup_get_bottom_margin (SitPageSetup *setup,
				  SitUnit       unit)
{
  return _sit_print_convert_from_mm (setup->bottom_margin, unit);
}

/**
 * sit_page_setup_set_bottom_margin:
 * @setup: a `SitPageSetup`
 * @margin: the new bottom margin in units of @unit
 * @unit: the units for @margin
 *
 * Sets the bottom margin of the `SitPageSetup`.
 */
void
sit_page_setup_set_bottom_margin (SitPageSetup *setup,
				  double        margin,
				  SitUnit       unit)
{
  setup->bottom_margin = _sit_print_convert_to_mm (margin, unit);
}

/**
 * sit_page_setup_get_left_margin:
 * @setup: a `SitPageSetup`
 * @unit: the unit for the return value
 *
 * Gets the left margin in units of @unit.
 *
 * Returns: the left margin
 */
double
sit_page_setup_get_left_margin (SitPageSetup *setup,
				SitUnit       unit)
{
  return _sit_print_convert_from_mm (setup->left_margin, unit);
}

/**
 * sit_page_setup_set_left_margin:
 * @setup: a `SitPageSetup`
 * @margin: the new left margin in units of @unit
 * @unit: the units for @margin
 *
 * Sets the left margin of the `SitPageSetup`.
 */
void
sit_page_setup_set_left_margin (SitPageSetup *setup,
				double        margin,
				SitUnit       unit)
{
  setup->left_margin = _sit_print_convert_to_mm (margin, unit);
}

/**
 * sit_page_setup_get_right_margin:
 * @setup: a `SitPageSetup`
 * @unit: the unit for the return value
 *
 * Gets the right margin in units of @unit.
 *
 * Returns: the right margin
 */
double
sit_page_setup_get_right_margin (SitPageSetup *setup,
				 SitUnit       unit)
{
  return _sit_print_convert_from_mm (setup->right_margin, unit);
}

/**
 * sit_page_setup_set_right_margin:
 * @setup: a `SitPageSetup`
 * @margin: the new right margin in units of @unit
 * @unit: the units for @margin
 *
 * Sets the right margin of the `SitPageSetup`.
 */
void
sit_page_setup_set_right_margin (SitPageSetup *setup,
				 double        margin,
				 SitUnit       unit)
{
  setup->right_margin = _sit_print_convert_to_mm (margin, unit);
}

/**
 * sit_page_setup_get_paper_width:
 * @setup: a `SitPageSetup`
 * @unit: the unit for the return value
 *
 * Returns the paper width in units of @unit.
 *
 * Note that this function takes orientation,
 * but not margins into consideration.
 * See [method@Sit.PageSetup.get_page_width].
 *
 * Returns: the paper width.
 */
double
sit_page_setup_get_paper_width (SitPageSetup *setup,
				SitUnit       unit)
{
  if (setup->orientation == SIT_PAGE_ORIENTATION_PORTRAIT ||
      setup->orientation == SIT_PAGE_ORIENTATION_REVERSE_PORTRAIT)
    return sit_paper_size_get_width (setup->paper_size, unit);
  else
    return sit_paper_size_get_height (setup->paper_size, unit);
}

/**
 * sit_page_setup_get_paper_height:
 * @setup: a `SitPageSetup`
 * @unit: the unit for the return value
 *
 * Returns the paper height in units of @unit.
 *
 * Note that this function takes orientation,
 * but not margins into consideration.
 * See [method@Sit.PageSetup.get_page_height].
 *
 * Returns: the paper height.
 */
double
sit_page_setup_get_paper_height (SitPageSetup *setup,
				 SitUnit       unit)
{
  if (setup->orientation == SIT_PAGE_ORIENTATION_PORTRAIT ||
      setup->orientation == SIT_PAGE_ORIENTATION_REVERSE_PORTRAIT)
    return sit_paper_size_get_height (setup->paper_size, unit);
  else
    return sit_paper_size_get_width (setup->paper_size, unit);
}

/**
 * sit_page_setup_get_page_width:
 * @setup: a `SitPageSetup`
 * @unit: the unit for the return value
 *
 * Returns the page width in units of @unit.
 *
 * Note that this function takes orientation
 * and margins into consideration.
 * See [method@Sit.PageSetup.get_paper_width].
 *
 * Returns: the page width.
 */
double
sit_page_setup_get_page_width (SitPageSetup *setup,
			       SitUnit       unit)
{
  double width;

  width = sit_page_setup_get_paper_width (setup, SIT_UNIT_MM);
  if (setup->orientation == SIT_PAGE_ORIENTATION_PORTRAIT ||
      setup->orientation == SIT_PAGE_ORIENTATION_REVERSE_PORTRAIT)
    width -= setup->left_margin + setup->right_margin;
  else
    width -= setup->top_margin + setup->bottom_margin;

  return _sit_print_convert_from_mm (width, unit);
}

/**
 * sit_page_setup_get_page_height:
 * @setup: a `SitPageSetup`
 * @unit: the unit for the return value
 *
 * Returns the page height in units of @unit.
 *
 * Note that this function takes orientation
 * and margins into consideration.
 * See [method@Sit.PageSetup.get_paper_height].
 *
 * Returns: the page height.
 */
double
sit_page_setup_get_page_height (SitPageSetup *setup,
				SitUnit       unit)
{
  double height;

  height = sit_page_setup_get_paper_height (setup, SIT_UNIT_MM);
  if (setup->orientation == SIT_PAGE_ORIENTATION_PORTRAIT ||
      setup->orientation == SIT_PAGE_ORIENTATION_REVERSE_PORTRAIT)
    height -= setup->top_margin + setup->bottom_margin;
  else
    height -= setup->left_margin + setup->right_margin;

  return _sit_print_convert_from_mm (height, unit);
}

/**
 * sit_page_setup_load_file:
 * @setup: a `SitPageSetup`
 * @file_name: (type filename): the filename to read the page setup from
 * @error: (nullable): return location for an error
 *
 * Reads the page setup from the file @file_name.
 *
 * See [method@Sit.PageSetup.to_file].
 *
 * Returns: %TRUE on success
 */
gboolean
sit_page_setup_load_file (SitPageSetup *setup,
                          const char   *file_name,
			  GError      **error)
{
  gboolean retval = FALSE;
  GKeyFile *key_file;

  g_return_val_if_fail (SIT_IS_PAGE_SETUP (setup), FALSE);
  g_return_val_if_fail (file_name != NULL, FALSE);

  key_file = g_key_file_new ();

  if (g_key_file_load_from_file (key_file, file_name, 0, error) &&
      sit_page_setup_load_key_file (setup, key_file, NULL, error))
    retval = TRUE;

  g_key_file_free (key_file);

  return retval;
}

/**
 * sit_page_setup_new_from_file:
 * @file_name: (type filename): the filename to read the page setup from
 * @error: (nullable): return location for an error
 *
 * Reads the page setup from the file @file_name.
 *
 * Returns a new `SitPageSetup` object with the restored
 * page setup, or %NULL if an error occurred.
 * See [method@Sit.PageSetup.to_file].
 *
 * Returns: the restored `SitPageSetup`
 */
SitPageSetup *
sit_page_setup_new_from_file (const char   *file_name,
			      GError      **error)
{
  SitPageSetup *setup = sit_page_setup_new ();

  if (!sit_page_setup_load_file (setup, file_name, error))
    {
      g_object_unref (setup);
      setup = NULL;
    }

  return setup;
}

/* something like this should really be in gobject! */
static guint
string_to_enum (GType type,
                const char *enum_string)
{
  GEnumClass *enum_class;
  const GEnumValue *value;
  guint retval = 0;

  g_return_val_if_fail (enum_string != NULL, 0);

  enum_class = g_type_class_ref (type);
  value = g_enum_get_value_by_nick (enum_class, enum_string);
  if (value)
    retval = value->value;

  g_type_class_unref (enum_class);

  return retval;
}

/**
 * sit_page_setup_load_key_file:
 * @setup: a `SitPageSetup`
 * @key_file: the `GKeyFile` to retrieve the page_setup from
 * @group_name: (nullable): the name of the group in the key_file to read
 *   to use the default name “Page Setup”
 * @error: (nullable): return location for an error
 *
 * Reads the page setup from the group @group_name in the key file
 * @key_file.
 *
 * Returns: %TRUE on success
 */
gboolean
sit_page_setup_load_key_file (SitPageSetup *setup,
                              GKeyFile     *key_file,
                              const char   *group_name,
                              GError      **error)
{
  SitPaperSize *paper_size;
  double top, bottom, left, right;
  char *orientation = NULL, *freeme = NULL;
  gboolean retval = FALSE;
  GError *err = NULL;

  g_return_val_if_fail (SIT_IS_PAGE_SETUP (setup), FALSE);
  g_return_val_if_fail (key_file != NULL, FALSE);

  if (!group_name)
    group_name = KEYFILE_GROUP_NAME;

  if (!g_key_file_has_group (key_file, group_name))
    {
      g_set_error_literal (error,
                           SIT_PRINT_ERROR,
                           SIT_PRINT_ERROR_INVALID_FILE,
                           _("Not a valid page setup file"));
      goto out;
    }

#define GET_DOUBLE(kf, group, name, v) \
  v = g_key_file_get_double (kf, group, name, &err); \
  if (err != NULL) \
    { \
      g_propagate_error (error, err);\
      goto out;\
    }

  GET_DOUBLE (key_file, group_name, "MarginTop", top);
  GET_DOUBLE (key_file, group_name, "MarginBottom", bottom);
  GET_DOUBLE (key_file, group_name, "MarginLeft", left);
  GET_DOUBLE (key_file, group_name, "MarginRight", right);

#undef GET_DOUBLE

  paper_size = sit_paper_size_new_from_key_file (key_file, group_name, &err);
  if (!paper_size)
    {
      g_propagate_error (error, err);
      goto out;
    }

  sit_page_setup_set_paper_size (setup, paper_size);
  sit_paper_size_free (paper_size);

  sit_page_setup_set_top_margin (setup, top, SIT_UNIT_MM);
  sit_page_setup_set_bottom_margin (setup, bottom, SIT_UNIT_MM);
  sit_page_setup_set_left_margin (setup, left, SIT_UNIT_MM);
  sit_page_setup_set_right_margin (setup, right, SIT_UNIT_MM);

  orientation = g_key_file_get_string (key_file, group_name,
				       "Orientation", NULL);
  if (orientation)
    {
      sit_page_setup_set_orientation (setup,
				      string_to_enum (SIT_TYPE_PAGE_ORIENTATION,
						      orientation));
      g_free (orientation);
    }

  retval = TRUE;

out:
  g_free (freeme);
  return retval;
}

/**
 * sit_page_setup_new_from_key_file:
 * @key_file: the `GKeyFile` to retrieve the page_setup from
 * @group_name: (nullable): the name of the group in the key_file to read
 *    to use the default name “Page Setup”
 * @error: (nullable): return location for an error
 *
 * Reads the page setup from the group @group_name in the key file
 * @key_file.
 *
 * Returns a new `SitPageSetup` object with the restored
 * page setup, or %NULL if an error occurred.
 *
 * Returns: the restored `SitPageSetup`
 */
SitPageSetup *
sit_page_setup_new_from_key_file (GKeyFile     *key_file,
				  const char   *group_name,
				  GError      **error)
{
  SitPageSetup *setup = sit_page_setup_new ();

  if (!sit_page_setup_load_key_file (setup, key_file, group_name, error))
    {
      g_object_unref (setup);
      setup = NULL;
    }

  return setup;
}

/**
 * sit_page_setup_to_file:
 * @setup: a `SitPageSetup`
 * @file_name: (type filename): the file to save to
 * @error: (nullable): return location for errors
 *
 * This function saves the information from @setup to @file_name.
 *
 * Returns: %TRUE on success
 */
gboolean
sit_page_setup_to_file (SitPageSetup  *setup,
		        const char    *file_name,
			GError       **error)
{
  GKeyFile *key_file;
  gboolean retval = FALSE;
  char *data = NULL;
  gsize len;

  g_return_val_if_fail (SIT_IS_PAGE_SETUP (setup), FALSE);
  g_return_val_if_fail (file_name != NULL, FALSE);

  key_file = g_key_file_new ();
  sit_page_setup_to_key_file (setup, key_file, NULL);

  data = g_key_file_to_data (key_file, &len, error);
  if (!data)
    goto out;

  retval = g_file_set_contents (file_name, data, len, error);

out:
  g_key_file_free (key_file);
  g_free (data);

  return retval;
}

/* something like this should really be in gobject! */
static char *
enum_to_string (GType type,
                guint enum_value)
{
  GEnumClass *enum_class;
  GEnumValue *value;
  char *retval = NULL;

  enum_class = g_type_class_ref (type);

  value = g_enum_get_value (enum_class, enum_value);
  if (value)
    retval = g_strdup (value->value_nick);

  g_type_class_unref (enum_class);

  return retval;
}

/**
 * sit_page_setup_to_key_file:
 * @setup: a `SitPageSetup`
 * @key_file: the `GKeyFile` to save the page setup to
 * @group_name: (nullable): the group to add the settings to in @key_file,
 *   or %NULL to use the default name “Page Setup”
 *
 * This function adds the page setup from @setup to @key_file.
 */
void
sit_page_setup_to_key_file (SitPageSetup *setup,
			    GKeyFile     *key_file,
			    const char   *group_name)
{
  SitPaperSize *paper_size;
  char *orientation;

  g_return_if_fail (SIT_IS_PAGE_SETUP (setup));
  g_return_if_fail (key_file != NULL);

  if (!group_name)
    group_name = KEYFILE_GROUP_NAME;

  paper_size = sit_page_setup_get_paper_size (setup);
  g_assert (paper_size != NULL);

  sit_paper_size_to_key_file (paper_size, key_file, group_name);

  g_key_file_set_double (key_file, group_name,
			 "MarginTop", sit_page_setup_get_top_margin (setup, SIT_UNIT_MM));
  g_key_file_set_double (key_file, group_name,
			 "MarginBottom", sit_page_setup_get_bottom_margin (setup, SIT_UNIT_MM));
  g_key_file_set_double (key_file, group_name,
			 "MarginLeft", sit_page_setup_get_left_margin (setup, SIT_UNIT_MM));
  g_key_file_set_double (key_file, group_name,
			 "MarginRight", sit_page_setup_get_right_margin (setup, SIT_UNIT_MM));

  orientation = enum_to_string (SIT_TYPE_PAGE_ORIENTATION,
				sit_page_setup_get_orientation (setup));
  g_key_file_set_string (key_file, group_name,
			 "Orientation", orientation);
  g_free (orientation);
}

/**
 * sit_page_setup_to_gvariant:
 * @setup: a `SitPageSetup`
 *
 * Serialize page setup to an a{sv} variant.
 *
 * Return: (transfer none): a new, floating, `GVariant`
 */
GVariant *
sit_page_setup_to_gvariant (SitPageSetup *setup)
{
  SitPaperSize *paper_size;
  GVariant *variant;
  int i;
  GVariantBuilder builder;
  char *orientation;

  g_variant_builder_init (&builder, G_VARIANT_TYPE_VARDICT);

  paper_size = sit_page_setup_get_paper_size (setup);

  variant = g_variant_ref_sink (sit_paper_size_to_gvariant (paper_size));
  for (i = 0; i < g_variant_n_children (variant); i++)
    g_variant_builder_add_value (&builder, g_variant_get_child_value (variant, i));
  g_variant_unref (variant);

  g_variant_builder_add (&builder, "{sv}", "MarginTop", g_variant_new_double (sit_page_setup_get_top_margin (setup, SIT_UNIT_MM)));
  g_variant_builder_add (&builder, "{sv}", "MarginBottom", g_variant_new_double (sit_page_setup_get_bottom_margin (setup, SIT_UNIT_MM)));
  g_variant_builder_add (&builder, "{sv}", "MarginLeft", g_variant_new_double (sit_page_setup_get_left_margin (setup, SIT_UNIT_MM)));
  g_variant_builder_add (&builder, "{sv}", "MarginRight", g_variant_new_double (sit_page_setup_get_right_margin (setup, SIT_UNIT_MM)));

  orientation = enum_to_string (SIT_TYPE_PAGE_ORIENTATION,
                                sit_page_setup_get_orientation (setup));
  g_variant_builder_add (&builder, "{sv}", "Orientation", g_variant_new_take_string (orientation));

  return g_variant_builder_end (&builder);
}

/**
 * sit_page_setup_new_from_gvariant:
 * @variant: an a{sv} `GVariant`
 *
 * Desrialize a page setup from an a{sv} variant.
 *
 * The variant must be in the format produced by
 * [method@Sit.PageSetup.to_gvariant].
 *
 * Returns: (transfer full): a new `SitPageSetup` object
 */
SitPageSetup *
sit_page_setup_new_from_gvariant (GVariant *variant)
{
  SitPageSetup *setup;
  const char *orientation;
  double margin;
  SitPaperSize *paper_size;

  g_return_val_if_fail (g_variant_is_of_type (variant, G_VARIANT_TYPE_VARDICT), NULL);

  setup = sit_page_setup_new ();

  paper_size = sit_paper_size_new_from_gvariant (variant);
  if (paper_size)
    {
      sit_page_setup_set_paper_size (setup, paper_size);
      sit_paper_size_free (paper_size);
    }

  if (g_variant_lookup (variant, "MarginTop", "d", &margin))
    sit_page_setup_set_top_margin (setup, margin, SIT_UNIT_MM);
  if (g_variant_lookup (variant, "MarginBottom", "d", &margin))
    sit_page_setup_set_bottom_margin (setup, margin, SIT_UNIT_MM);
  if (g_variant_lookup (variant, "MarginLeft", "d", &margin))
    sit_page_setup_set_left_margin (setup, margin, SIT_UNIT_MM);
  if (g_variant_lookup (variant, "MarginRight", "d", &margin))
    sit_page_setup_set_right_margin (setup, margin, SIT_UNIT_MM);

  if (g_variant_lookup (variant, "Orientation", "&s", &orientation))
    sit_page_setup_set_orientation (setup, string_to_enum (SIT_TYPE_PAGE_ORIENTATION,
                                                           orientation));

  return setup;
}
