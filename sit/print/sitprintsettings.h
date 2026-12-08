/* GTK - The GIMP Toolkit
 * sitprintsettings.h: Print Settings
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

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/print/sitpapersize.h>

G_BEGIN_DECLS

typedef struct _SitPrintSettings SitPrintSettings;

#define SIT_TYPE_PRINT_SETTINGS    (sit_print_settings_get_type ())
#define SIT_PRINT_SETTINGS(obj)    (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_PRINT_SETTINGS, SitPrintSettings))
#define SIT_IS_PRINT_SETTINGS(obj) (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_PRINT_SETTINGS))

/**
 * SitPrintSettingsFunc:
 * @key: the setting key
 * @value: the setting value
 * @user_data: (closure): The user data provided with the function
 *
 * Function called by [method@Sit.PrintSettings.foreach] on every key/value pair
 * inside a [class@Sit.PrintSettings].
 */
typedef void  (*SitPrintSettingsFunc)  (const char *key,
					const char *value,
					gpointer     user_data);

typedef struct _SitPageRange SitPageRange;

/**
 * SitPageRange:
 * @start: start of page range.
 * @end: end of page range.
 *
 * A range of pages to print.
 *
 * See also [method@Sit.PrintSettings.set_page_ranges].
 */
struct _SitPageRange
{
  int start;
  int end;
};

GDK_AVAILABLE_IN_ALL
GType             sit_print_settings_get_type                (void) G_GNUC_CONST;
GDK_AVAILABLE_IN_ALL
SitPrintSettings *sit_print_settings_new                     (void);

GDK_AVAILABLE_IN_ALL
SitPrintSettings *sit_print_settings_copy                    (SitPrintSettings     *other);

GDK_AVAILABLE_IN_ALL
SitPrintSettings *sit_print_settings_new_from_file           (const char           *file_name,
							      GError              **error);
GDK_AVAILABLE_IN_ALL
gboolean          sit_print_settings_load_file               (SitPrintSettings     *settings,
							      const char           *file_name,
							      GError              **error);
GDK_AVAILABLE_IN_ALL
gboolean          sit_print_settings_to_file                 (SitPrintSettings     *settings,
							      const char           *file_name,
							      GError              **error);
GDK_AVAILABLE_IN_ALL
SitPrintSettings *sit_print_settings_new_from_key_file       (GKeyFile             *key_file,
							      const char           *group_name,
							      GError              **error);
GDK_AVAILABLE_IN_ALL
gboolean          sit_print_settings_load_key_file           (SitPrintSettings     *settings,
							      GKeyFile             *key_file,
							      const char           *group_name,
							      GError              **error);
GDK_AVAILABLE_IN_ALL
void              sit_print_settings_to_key_file             (SitPrintSettings     *settings,
							      GKeyFile             *key_file,
							      const char           *group_name);
GDK_AVAILABLE_IN_ALL
gboolean          sit_print_settings_has_key                 (SitPrintSettings     *settings,
							      const char           *key);
GDK_AVAILABLE_IN_ALL
const char *     sit_print_settings_get                     (SitPrintSettings     *settings,
							      const char           *key);
GDK_AVAILABLE_IN_ALL
void              sit_print_settings_set                     (SitPrintSettings     *settings,
							      const char           *key,
							      const char           *value);
GDK_AVAILABLE_IN_ALL
void              sit_print_settings_unset                   (SitPrintSettings     *settings,
							      const char           *key);
GDK_AVAILABLE_IN_ALL
void              sit_print_settings_foreach                 (SitPrintSettings     *settings,
							      SitPrintSettingsFunc  func,
							      gpointer              user_data);
GDK_AVAILABLE_IN_ALL
gboolean          sit_print_settings_get_bool                (SitPrintSettings     *settings,
							      const char           *key);
GDK_AVAILABLE_IN_ALL
void              sit_print_settings_set_bool                (SitPrintSettings     *settings,
							      const char           *key,
							      gboolean              value);
GDK_AVAILABLE_IN_ALL
double            sit_print_settings_get_double              (SitPrintSettings     *settings,
							      const char           *key);
GDK_AVAILABLE_IN_ALL
double            sit_print_settings_get_double_with_default (SitPrintSettings     *settings,
							      const char           *key,
							      double                def);
GDK_AVAILABLE_IN_ALL
void              sit_print_settings_set_double              (SitPrintSettings     *settings,
							      const char           *key,
							      double                value);
GDK_AVAILABLE_IN_ALL
double            sit_print_settings_get_length              (SitPrintSettings     *settings,
							      const char           *key,
							      SitUnit               unit);
GDK_AVAILABLE_IN_ALL
void              sit_print_settings_set_length              (SitPrintSettings     *settings,
							      const char           *key,
							      double                value,
							      SitUnit               unit);
GDK_AVAILABLE_IN_ALL
int               sit_print_settings_get_int                 (SitPrintSettings     *settings,
							      const char           *key);
GDK_AVAILABLE_IN_ALL
int               sit_print_settings_get_int_with_default    (SitPrintSettings     *settings,
							      const char           *key,
							      int                   def);
GDK_AVAILABLE_IN_ALL
void              sit_print_settings_set_int                 (SitPrintSettings     *settings,
							      const char           *key,
							      int                   value);

/**
 * SIT_PRINT_SETTINGS_PRINTER:
 *
 * The key used by the “Print to file” printer to store the printer name.
 */
#define SIT_PRINT_SETTINGS_PRINTER          "printer"

/**
 * SIT_PRINT_SETTINGS_ORIENTATION:
 *
 * The key used by the “Print to file” printer to store the orientation.
 */
#define SIT_PRINT_SETTINGS_ORIENTATION      "orientation"

/**
 * SIT_PRINT_SETTINGS_PAPER_FORMAT:
 *
 * The key used by the “Print to file” printer to store the page format.
 */
#define SIT_PRINT_SETTINGS_PAPER_FORMAT     "paper-format"

/**
 * SIT_PRINT_SETTINGS_PAPER_WIDTH:
 *
 * The key used by the “Print to file” printer to store the paper width.
 */
#define SIT_PRINT_SETTINGS_PAPER_WIDTH      "paper-width"

/**
 * SIT_PRINT_SETTINGS_PAPER_HEIGHT:
 *
 * The key used by the “Print to file” printer to store the page height.
 */
#define SIT_PRINT_SETTINGS_PAPER_HEIGHT     "paper-height"

/**
 * SIT_PRINT_SETTINGS_N_COPIES:
 *
 * The key used by the “Print to file” printer to store the number of copies.
 */
#define SIT_PRINT_SETTINGS_N_COPIES         "n-copies"

/**
 * SIT_PRINT_SETTINGS_DEFAULT_SOURCE:
 *
 * The key used by the “Print to file” printer to store the default source.
 */
#define SIT_PRINT_SETTINGS_DEFAULT_SOURCE   "default-source"

/**
 * SIT_PRINT_SETTINGS_QUALITY:
 *
 * The key used by the “Print to file” printer to store the printing quality.
 */
#define SIT_PRINT_SETTINGS_QUALITY          "quality"

/**
 * SIT_PRINT_SETTINGS_RESOLUTION:
 *
 * The key used by the “Print to file” printer to store the resolution in DPI.
 */
#define SIT_PRINT_SETTINGS_RESOLUTION       "resolution"

/**
 * SIT_PRINT_SETTINGS_USE_COLOR:
 *
 * The key used by the “Print to file” printer to store whether to print with
 * colors.
 */
#define SIT_PRINT_SETTINGS_USE_COLOR        "use-color"

/**
 * SIT_PRINT_SETTINGS_DUPLEX:
 *
 * The key used by the “Print to file” printer to store whether to print the
 * output in duplex.
 */
#define SIT_PRINT_SETTINGS_DUPLEX           "duplex"

/**
 * SIT_PRINT_SETTINGS_COLLATE:
 *
 * The key used by the “Print to file” printer to store whether to collate the
 * printed pages.
 */
#define SIT_PRINT_SETTINGS_COLLATE          "collate"

/**
 * SIT_PRINT_SETTINGS_REVERSE:
 *
 * The key used by the “Print to file” printer to store whether to reverse the
 * order of the printed pages.
 */
#define SIT_PRINT_SETTINGS_REVERSE          "reverse"

/**
 * SIT_PRINT_SETTINGS_MEDIA_TYPE:
 *
 * The key used by the “Print to file” printer to store the media type.
 *
 * The set of media types is defined in PWG 5101.1-2002 PWG.
 */
#define SIT_PRINT_SETTINGS_MEDIA_TYPE       "media-type"

/**
 * SIT_PRINT_SETTINGS_DITHER:
 *
 * The key used by the “Print to file” printer to store the dither used.
 */
#define SIT_PRINT_SETTINGS_DITHER           "dither"

/**
 * SIT_PRINT_SETTINGS_SCALE:
 *
 * The key used by the “Print to file” printer to store the scale.
 */
#define SIT_PRINT_SETTINGS_SCALE            "scale"

/**
 * SIT_PRINT_SETTINGS_PRINT_PAGES:
 *
 * The key used by the “Print to file” printer to store which pages to print.
 */
#define SIT_PRINT_SETTINGS_PRINT_PAGES      "print-pages"

/**
 * SIT_PRINT_SETTINGS_PAGE_RANGES:
 *
 * The key used by the “Print to file” printer to store the array of page ranges
 * to print.
 */
#define SIT_PRINT_SETTINGS_PAGE_RANGES      "page-ranges"

/**
 * SIT_PRINT_SETTINGS_PAGE_SET:
 *
 * The key used by the “Print to file” printer to store the set of pages to print.
 */
#define SIT_PRINT_SETTINGS_PAGE_SET         "page-set"

/**
 * SIT_PRINT_SETTINGS_FINISHINGS:
 *
 * The key used by the “Print to file” printer to store the finishings.
 */
#define SIT_PRINT_SETTINGS_FINISHINGS       "finishings"

/**
 * SIT_PRINT_SETTINGS_NUMBER_UP:
 *
 * The key used by the “Print to file” printer to store the number of pages per
 * sheet.
 */
#define SIT_PRINT_SETTINGS_NUMBER_UP        "number-up"

/**
 * SIT_PRINT_SETTINGS_NUMBER_UP_LAYOUT:
 *
 * The key used by the “Print to file” printer to store the number of pages per
 * sheet in number-up mode.
 */
#define SIT_PRINT_SETTINGS_NUMBER_UP_LAYOUT "number-up-layout"

/**
 * SIT_PRINT_SETTINGS_OUTPUT_BIN:
 *
 * The key used by the “Print to file” printer to store the output bin.
 */
#define SIT_PRINT_SETTINGS_OUTPUT_BIN       "output-bin"

/**
 * SIT_PRINT_SETTINGS_RESOLUTION_X:
 *
 * The key used by the “Print to file” printer to store the horizontal
 * resolution in DPI.
 */
#define SIT_PRINT_SETTINGS_RESOLUTION_X     "resolution-x"

/**
 * SIT_PRINT_SETTINGS_RESOLUTION_Y:
 *
 * The key used by the “Print to file” printer to store the vertical resolution
 * in DPI.
 */
#define SIT_PRINT_SETTINGS_RESOLUTION_Y     "resolution-y"

/**
 * SIT_PRINT_SETTINGS_PRINTER_LPI:
 *
 * The key used by the “Print to file” printer to store the resolution in lines
 * per inch.
 */
#define SIT_PRINT_SETTINGS_PRINTER_LPI      "printer-lpi"

/**
 * SIT_PRINT_SETTINGS_OUTPUT_DIR:
 *
 * The key used by the “Print to file” printer to store the
 * directory to which the output should be written.
 */
#define SIT_PRINT_SETTINGS_OUTPUT_DIR       "output-dir"

/**
 * SIT_PRINT_SETTINGS_OUTPUT_BASENAME:
 *
 * The key used by the “Print to file” printer to store the file
 * name of the output without the path to the directory and the
 * file extension.
 */
#define SIT_PRINT_SETTINGS_OUTPUT_BASENAME  "output-basename"

/**
 * SIT_PRINT_SETTINGS_OUTPUT_FILE_FORMAT:
 *
 * The key used by the “Print to file” printer to store the format
 * of the output. The supported values are “PS” and “PDF”.
 */
#define SIT_PRINT_SETTINGS_OUTPUT_FILE_FORMAT  "output-file-format"

/**
 * SIT_PRINT_SETTINGS_OUTPUT_URI:
 *
 * The key used by the “Print to file” printer to store the URI
 * to which the output should be written. GTK itself supports
 * only “file://” URIs.
 */
#define SIT_PRINT_SETTINGS_OUTPUT_URI          "output-uri"

/**
 * SIT_PRINT_SETTINGS_WIN32_DRIVER_VERSION:
 *
 * The key used by the “Print to file” printer to store the 32-bit Windows
 * driver version.
 */
#define SIT_PRINT_SETTINGS_WIN32_DRIVER_VERSION "win32-driver-version"

/**
 * SIT_PRINT_SETTINGS_WIN32_DRIVER_EXTRA:
 *
 * The key used by the “Print to file” printer to store 32-bit Windows extra
 * driver.
 */
#define SIT_PRINT_SETTINGS_WIN32_DRIVER_EXTRA   "win32-driver-extra"

/* Helpers: */

GDK_AVAILABLE_IN_ALL
const char *         sit_print_settings_get_printer           (SitPrintSettings   *settings);
GDK_AVAILABLE_IN_ALL
void                  sit_print_settings_set_printer           (SitPrintSettings   *settings,
								const char         *printer);
GDK_AVAILABLE_IN_ALL
SitPageOrientation    sit_print_settings_get_orientation       (SitPrintSettings   *settings);
GDK_AVAILABLE_IN_ALL
void                  sit_print_settings_set_orientation       (SitPrintSettings   *settings,
								SitPageOrientation  orientation);
GDK_AVAILABLE_IN_ALL
SitPaperSize *        sit_print_settings_get_paper_size        (SitPrintSettings   *settings);
GDK_AVAILABLE_IN_ALL
void                  sit_print_settings_set_paper_size        (SitPrintSettings   *settings,
								SitPaperSize       *paper_size);
GDK_AVAILABLE_IN_ALL
double                sit_print_settings_get_paper_width       (SitPrintSettings   *settings,
								SitUnit             unit);
GDK_AVAILABLE_IN_ALL
void                  sit_print_settings_set_paper_width       (SitPrintSettings   *settings,
								double              width,
								SitUnit             unit);
GDK_AVAILABLE_IN_ALL
double                sit_print_settings_get_paper_height      (SitPrintSettings   *settings,
								SitUnit             unit);
GDK_AVAILABLE_IN_ALL
void                  sit_print_settings_set_paper_height      (SitPrintSettings   *settings,
								double              height,
								SitUnit             unit);
GDK_AVAILABLE_IN_ALL
gboolean              sit_print_settings_get_use_color         (SitPrintSettings   *settings);
GDK_AVAILABLE_IN_ALL
void                  sit_print_settings_set_use_color         (SitPrintSettings   *settings,
								gboolean            use_color);
GDK_AVAILABLE_IN_ALL
gboolean              sit_print_settings_get_collate           (SitPrintSettings   *settings);
GDK_AVAILABLE_IN_ALL
void                  sit_print_settings_set_collate           (SitPrintSettings   *settings,
								gboolean            collate);
GDK_AVAILABLE_IN_ALL
gboolean              sit_print_settings_get_reverse           (SitPrintSettings   *settings);
GDK_AVAILABLE_IN_ALL
void                  sit_print_settings_set_reverse           (SitPrintSettings   *settings,
								gboolean            reverse);
GDK_AVAILABLE_IN_ALL
SitPrintDuplex        sit_print_settings_get_duplex            (SitPrintSettings   *settings);
GDK_AVAILABLE_IN_ALL
void                  sit_print_settings_set_duplex            (SitPrintSettings   *settings,
								SitPrintDuplex      duplex);
GDK_AVAILABLE_IN_ALL
SitPrintQuality       sit_print_settings_get_quality           (SitPrintSettings   *settings);
GDK_AVAILABLE_IN_ALL
void                  sit_print_settings_set_quality           (SitPrintSettings   *settings,
								SitPrintQuality     quality);
GDK_AVAILABLE_IN_ALL
int                   sit_print_settings_get_n_copies          (SitPrintSettings   *settings);
GDK_AVAILABLE_IN_ALL
void                  sit_print_settings_set_n_copies          (SitPrintSettings   *settings,
								int                 num_copies);
GDK_AVAILABLE_IN_ALL
int                   sit_print_settings_get_number_up         (SitPrintSettings   *settings);
GDK_AVAILABLE_IN_ALL
void                  sit_print_settings_set_number_up         (SitPrintSettings   *settings,
								int                 number_up);
GDK_AVAILABLE_IN_ALL
SitNumberUpLayout     sit_print_settings_get_number_up_layout  (SitPrintSettings   *settings);
GDK_AVAILABLE_IN_ALL
void                  sit_print_settings_set_number_up_layout  (SitPrintSettings   *settings,
								SitNumberUpLayout   number_up_layout);
GDK_AVAILABLE_IN_ALL
int                   sit_print_settings_get_resolution        (SitPrintSettings   *settings);
GDK_AVAILABLE_IN_ALL
void                  sit_print_settings_set_resolution        (SitPrintSettings   *settings,
								int                 resolution);
GDK_AVAILABLE_IN_ALL
int                   sit_print_settings_get_resolution_x      (SitPrintSettings   *settings);
GDK_AVAILABLE_IN_ALL
int                   sit_print_settings_get_resolution_y      (SitPrintSettings   *settings);
GDK_AVAILABLE_IN_ALL
void                  sit_print_settings_set_resolution_xy     (SitPrintSettings   *settings,
								int                 resolution_x,
								int                 resolution_y);
GDK_AVAILABLE_IN_ALL
double                sit_print_settings_get_printer_lpi       (SitPrintSettings   *settings);
GDK_AVAILABLE_IN_ALL
void                  sit_print_settings_set_printer_lpi       (SitPrintSettings   *settings,
								double              lpi);
GDK_AVAILABLE_IN_ALL
double                sit_print_settings_get_scale             (SitPrintSettings   *settings);
GDK_AVAILABLE_IN_ALL
void                  sit_print_settings_set_scale             (SitPrintSettings   *settings,
								double              scale);
GDK_AVAILABLE_IN_ALL
SitPrintPages         sit_print_settings_get_print_pages       (SitPrintSettings   *settings);
GDK_AVAILABLE_IN_ALL
void                  sit_print_settings_set_print_pages       (SitPrintSettings   *settings,
								SitPrintPages       pages);
GDK_AVAILABLE_IN_ALL
SitPageRange *        sit_print_settings_get_page_ranges       (SitPrintSettings   *settings,
								int                *num_ranges);
GDK_AVAILABLE_IN_ALL
void                  sit_print_settings_set_page_ranges       (SitPrintSettings   *settings,
								SitPageRange       *page_ranges,
								int                 num_ranges);
GDK_AVAILABLE_IN_ALL
SitPageSet            sit_print_settings_get_page_set          (SitPrintSettings   *settings);
GDK_AVAILABLE_IN_ALL
void                  sit_print_settings_set_page_set          (SitPrintSettings   *settings,
								SitPageSet          page_set);
GDK_AVAILABLE_IN_ALL
const char *         sit_print_settings_get_default_source    (SitPrintSettings   *settings);
GDK_AVAILABLE_IN_ALL
void                  sit_print_settings_set_default_source    (SitPrintSettings   *settings,
								const char         *default_source);
GDK_AVAILABLE_IN_ALL
const char *         sit_print_settings_get_media_type        (SitPrintSettings   *settings);
GDK_AVAILABLE_IN_ALL
void                  sit_print_settings_set_media_type        (SitPrintSettings   *settings,
								const char         *media_type);
GDK_AVAILABLE_IN_ALL
const char *         sit_print_settings_get_dither            (SitPrintSettings   *settings);
GDK_AVAILABLE_IN_ALL
void                  sit_print_settings_set_dither            (SitPrintSettings   *settings,
								const char         *dither);
GDK_AVAILABLE_IN_ALL
const char *         sit_print_settings_get_finishings        (SitPrintSettings   *settings);
GDK_AVAILABLE_IN_ALL
void                  sit_print_settings_set_finishings        (SitPrintSettings   *settings,
								const char         *finishings);
GDK_AVAILABLE_IN_ALL
const char *         sit_print_settings_get_output_bin        (SitPrintSettings   *settings);
GDK_AVAILABLE_IN_ALL
void                  sit_print_settings_set_output_bin        (SitPrintSettings   *settings,
								const char         *output_bin);

GDK_AVAILABLE_IN_ALL
GVariant             *sit_print_settings_to_gvariant           (SitPrintSettings   *settings);
GDK_AVAILABLE_IN_ALL
SitPrintSettings     *sit_print_settings_new_from_gvariant     (GVariant           *variant);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitPrintSettings, g_object_unref)

G_END_DECLS

