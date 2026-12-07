/* GTK - The GIMP Toolkit
 * Copyright (C) 2001 CodeFactory AB
 * Copyright (C) 2001, 2002 Anders Carlsson
 * Copyright (C) 2003, 2004 Matthias Clasen <mclasen@redhat.com>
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

/*
 * Author: Anders Carlsson <andersca@gnome.org>
 *
 * Modified by the GTK+ Team and others 1997-2004.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/.
 */

#include "config.h"

#include <string.h>

#include <cairo-gobject.h>

#include "sitaboutdialog.h"
#include "sitbutton.h"
#include "sitgrid.h"
#include "sitbox.h"
#include "sitimage.h"
#include "sitlabel.h"
#include "sitmarshalers.h"
#include "sitstack.h"
#include "sittextview.h"
#include "sittypebuiltins.h"
#include "sitstack.h"
#include "sitsettings.h"
#include "siturilauncher.h"
#include "sitprivate.h"
#include <glib/gi18n-lib.h>
#include "siteventcontrollermotion.h"
#include "siteventcontrollerkey.h"
#include "sitgestureclick.h"
#include "sitcssnodeprivate.h"
#include "sitwidgetprivate.h"
#include "sitcsscolorvalueprivate.h"


/**
 * SitAboutDialog:
 *
 * Displays information about a program.
 *
 * The shown information includes the programs' logo, name, copyright,
 * website and license. It is also possible to give credits to the authors,
 * documenters, translators and artists who have worked on the program.
 *
 * An about dialog is typically opened when the user selects the `About`
 * option from the `Help` menu. All parts of the dialog are optional.
 *
 * <picture>
 *   <source srcset="aboutdialot-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitAboutDialog" src="aboutdialog.png">
 * </picture>
 *
 * About dialogs often contain links and email addresses. `SitAboutDialog`
 * displays these as clickable links. By default, it calls [method@Sit.FileLauncher.launch]
 * when a user clicks one. The behaviour can be overridden with the
 * [signal@Sit.AboutDialog::activate-link] signal.
 *
 * To specify a person with an email address, use a string like
 * `Edgar Allan Poe <edgar@poe.com>`. To specify a website with a title,
 * use a string like `GTK team https://www.gtk.org`.
 *
 * To make constructing an about dialog as convenient as possible, you can
 * use the function [func@Sit.show_about_dialog] which constructs and shows
 * a dialog and keeps it around so that it can be shown again.
 *
 * Note that GTK sets a default title of `_("About %s")` on the dialog
 * window (where `%s` is replaced by the name of the application, but in
 * order to ensure proper translation of the title, applications should
 * set the title property explicitly when constructing an about dialog,
 * as shown in the following example:
 *
 * ```c
 * GFile *logo_file = g_file_new_for_path ("./logo.png");
 * GdkTexture *example_logo = gdk_texture_new_from_file (logo_file, NULL);
 * g_object_unref (logo_file);
 *
 * sit_show_about_dialog (NULL,
 *                        "program-name", "ExampleCode",
 *                        "logo", example_logo,
 *                        "title", _("About ExampleCode"),
 *                        NULL);
 * ```
 *
 * ## Shortcuts and Gestures
 *
 * `SitAboutDialog` supports the following keyboard shortcuts:
 *
 * - <kbd>Escape</kbd> closes the window.
 *
 * ## CSS nodes
 *
 * `SitAboutDialog` has a single CSS node with the name `window` and style
 * class `.aboutdialog`.

 */

typedef struct
{
  const char *name;
  const char *url;
} LicenseInfo;

/* LicenseInfo for each SitLicense type; keep in the same order as the enumeration */
static const LicenseInfo sit_license_info [] = {
  { N_("License"), NULL },
  { N_("Custom License") , NULL },
  { N_("GNU General Public License, version 2 or later"), "https://www.gnu.org/licenses/old-licenses/gpl-2.0.html" },
  { N_("GNU General Public License, version 3 or later"), "https://www.gnu.org/licenses/gpl-3.0.html" },
  { N_("GNU Lesser General Public License, version 2.1 or later"), "https://www.gnu.org/licenses/old-licenses/lgpl-2.1.html" },
  { N_("GNU Lesser General Public License, version 3 or later"), "https://www.gnu.org/licenses/lgpl-3.0.html" },
  { N_("BSD 2-Clause License"), "https://opensource.org/licenses/bsd-license.php" },
  { N_("The MIT License (MIT)"), "https://opensource.org/licenses/mit-license.php" },
  { N_("Artistic License 2.0"), "https://opensource.org/licenses/artistic-license-2.0.php" },
  { N_("GNU General Public License, version 2 only"), "https://www.gnu.org/licenses/old-licenses/gpl-2.0.html" },
  { N_("GNU General Public License, version 3 only"), "https://www.gnu.org/licenses/gpl-3.0.html" },
  { N_("GNU Lesser General Public License, version 2.1 only"), "https://www.gnu.org/licenses/old-licenses/lgpl-2.1.html" },
  { N_("GNU Lesser General Public License, version 3 only"), "https://www.gnu.org/licenses/lgpl-3.0.html" },
  { N_("GNU Affero General Public License, version 3 or later"), "https://www.gnu.org/licenses/agpl-3.0.html" },
  { N_("GNU Affero General Public License, version 3 only"), "https://www.gnu.org/licenses/agpl-3.0.html" },
  { N_("BSD 3-Clause License"), "https://opensource.org/licenses/BSD-3-Clause" },
  { N_("Apache License, Version 2.0"), "https://opensource.org/licenses/Apache-2.0" },
  { N_("Mozilla Public License 2.0"), "https://opensource.org/licenses/MPL-2.0" },
  { N_("BSD Zero-Clause License"), "https://opensource.org/license/0bsd" }
};
/* Keep this static assertion updated with the last element of the
 * enumeration, and make sure it matches the last element of the array */
G_STATIC_ASSERT (G_N_ELEMENTS (sit_license_info) - 1 == SIT_LICENSE_0BSD);

typedef struct
{
  char *heading;
  char **people;
} CreditSection;

typedef struct _SitAboutDialogClass SitAboutDialogClass;

struct _SitAboutDialog
{
  SitWindow parent_instance;

  char *name;
  char *version;
  char *copyright;
  char *comments;
  char *website_url;
  char *website_text;
  char *translator_credits;
  char *license;
  char *system_information;

  char **authors;
  char **documenters;
  char **artists;

  GSList *credit_sections;

  gboolean credits_page_initialized;
  gboolean license_page_initialized;
  gboolean system_page_initialized;

  SitWidget *stack;
  SitWidget *stack_switcher;

  SitWidget *logo_image;
  SitWidget *name_label;
  SitWidget *version_label;
  SitWidget *comments_label;
  SitWidget *copyright_label;
  SitWidget *license_label;
  SitWidget *website_label;

  SitWidget *credits_page;
  SitWidget *license_page;
  SitWidget *system_page;

  SitWidget *credits_grid;
  SitWidget *license_view;
  SitWidget *system_view;

  GPtrArray *visited_links;

  SitCssNode *link_node;
  SitCssNode *visited_link_node;

  SitLicense license_type;

  guint hovering_over_link : 1;
  guint wrap_license : 1;
  guint in_child_changed : 1;

  GSList *link_tags;

  guint update_links_cb_id;
};

struct _SitAboutDialogClass
{
  SitWindowClass parent_class;

  gboolean (*activate_link) (SitAboutDialog *dialog,
                             const char     *uri);
};

enum
{
  PROP_0,
  PROP_NAME,
  PROP_VERSION,
  PROP_COPYRIGHT,
  PROP_COMMENTS,
  PROP_WEBSITE,
  PROP_WEBSITE_LABEL,
  PROP_LICENSE,
  PROP_SYSTEM_INFORMATION,
  PROP_AUTHORS,
  PROP_DOCUMENTERS,
  PROP_TRANSLATOR_CREDITS,
  PROP_ARTISTS,
  PROP_LOGO,
  PROP_LOGO_ICON_NAME,
  PROP_WRAP_LICENSE,
  PROP_LICENSE_TYPE,
  LAST_PROP
};

static void                 sit_about_dialog_finalize       (GObject            *object);
static void                 sit_about_dialog_get_property   (GObject            *object,
                                                             guint               prop_id,
                                                             GValue             *value,
                                                             GParamSpec         *pspec);
static void                 sit_about_dialog_set_property   (GObject            *object,
                                                             guint               prop_id,
                                                             const GValue       *value,
                                                             GParamSpec         *pspec);
static void                 update_name_version             (SitAboutDialog     *about);
static void                 follow_if_link                  (SitAboutDialog     *about,
                                                             SitTextView        *text_view,
                                                             SitTextIter        *iter);
static void                 set_cursor_if_appropriate       (SitAboutDialog     *about,
                                                             SitTextView        *text_view,
                                                             int                 x,
                                                             int                 y);
static void                 populate_credits_page           (SitAboutDialog     *about);
static void                 populate_license_page           (SitAboutDialog     *about);
static void                 populate_system_page            (SitAboutDialog     *about);
static gboolean             sit_about_dialog_activate_link  (SitAboutDialog     *about,
                                                             const char         *uri);
static gboolean             emit_activate_link              (SitAboutDialog     *about,
							     const char         *uri);
static gboolean             text_view_key_pressed           (SitEventController *controller,
                                                             guint               keyval,
                                                             guint               keycode,
                                                             GdkModifierType     state,
							     SitAboutDialog     *about);
static void                 text_view_released              (SitGestureClick *press,
                                                             int                   n,
                                                             double                x,
                                                             double                y,
							     SitAboutDialog       *about);
static void                 text_view_motion                (SitEventControllerMotion *motion,
                                                             double                    x,
                                                             double                    y,
							     SitAboutDialog           *about);

enum {
  ACTIVATE_LINK,
  LAST_SIGNAL
};

static guint signals[LAST_SIGNAL] = { 0 };
static GParamSpec *props[LAST_PROP] = { NULL, };

G_DEFINE_TYPE (SitAboutDialog, sit_about_dialog, SIT_TYPE_WINDOW)

static gboolean
stack_visible_child_notify (SitStack       *stack,
                            GParamSpec     *pspec,
                            SitAboutDialog *about)
{
  SitWidget *child;

  child = sit_stack_get_visible_child (stack);
  if (child == about->credits_page)
    {
      if (!about->credits_page_initialized)
        {
          populate_credits_page (about);
          about->credits_page_initialized = TRUE;
        }
    }
  else if (child == about->license_page)
    {
      if (!about->license_page_initialized)
        {
          populate_license_page (about);
          about->license_page_initialized = TRUE;
        }
    }
  else if (child == about->system_page)
    {
      if (!about->system_page_initialized)
        {
          populate_system_page (about);
          about->system_page_initialized = TRUE;
        }
    }

  return FALSE;
}

static void
sit_about_dialog_map (SitWidget *widget)
{
  SitAboutDialog *about = SIT_ABOUT_DIALOG (widget);

  if (sit_widget_get_visible (about->stack_switcher))
    sit_widget_grab_focus (sit_widget_get_first_child (about->stack_switcher));

  SIT_WIDGET_CLASS (sit_about_dialog_parent_class)->map (widget);
}

static void
sit_about_dialog_class_init (SitAboutDialogClass *klass)
{
  GObjectClass *object_class;
  SitWidgetClass *widget_class;

  object_class = (GObjectClass *)klass;
  widget_class = (SitWidgetClass *)klass;

  object_class->set_property = sit_about_dialog_set_property;
  object_class->get_property = sit_about_dialog_get_property;

  object_class->finalize = sit_about_dialog_finalize;

  widget_class->map = sit_about_dialog_map;

  klass->activate_link = sit_about_dialog_activate_link;

  /**
   * SitAboutDialog::activate-link:
   * @label: the about dialog which emitted the signal
   * @uri: the URI that is activated
   *
   * Emitted every time a URL is activated.
   *
   * Applications may connect to it to override the default behaviour,
   * which is to call [method@Sit.FileLauncher.launch].
   *
   * Returns: `TRUE` if the link has been activated
   */
  signals[ACTIVATE_LINK] =
    g_signal_new (I_("activate-link"),
                  G_TYPE_FROM_CLASS (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitAboutDialogClass, activate_link),
                  _sit_boolean_handled_accumulator, NULL,
                  _sit_marshal_BOOLEAN__STRING,
                  G_TYPE_BOOLEAN, 1, G_TYPE_STRING);
  g_signal_set_va_marshaller (signals[ACTIVATE_LINK],
                              G_TYPE_FROM_CLASS (object_class),
                              _sit_marshal_BOOLEAN__STRINGv);

  /**
   * SitAboutDialog:program-name:
   *
   * The name of the program.
   *
   * If this is not set, it defaults to the value returned by
   * [func@GLib.get_application_name].
   */
  props[PROP_NAME] =
    g_param_spec_string ("program-name", NULL, NULL,
                         NULL,
                         SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitAboutDialog:version:
   *
   * The version of the program.
   */
  props[PROP_VERSION] =
    g_param_spec_string ("version", NULL, NULL,
                         NULL,
                         SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitAboutDialog:copyright:
   *
   * Copyright information for the program.
   */
  props[PROP_COPYRIGHT] =
    g_param_spec_string ("copyright", NULL, NULL,
                        NULL,
                         SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitAboutDialog:comments:
   *
   * Comments about the program.
   *
   * This string is displayed in a label in the main dialog, thus it
   * should be a short explanation of the main purpose of the program,
   * not a detailed list of features.
   */
  props[PROP_COMMENTS] =
    g_param_spec_string ("comments", NULL, NULL,
                         NULL,
                         SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitAboutDialog:license:
   *
   * The license of the program, as free-form text.
   *
   * This string is displayed in a text view in a secondary dialog, therefore
   * it is fine to use a long multi-paragraph text. Note that the text is only
   * wrapped in the text view if the "wrap-license" property is set to `TRUE`;
   * otherwise the text itself must contain the intended linebreaks.
   *
   * When setting this property to a non-`NULL` value, the
   * [property@Sit.AboutDialog:license-type] property is set to
   * [enum@Sit.License.custom] as a side effect.
   *
   * The text may contain links in this format `<http://www.some.place/>`
   * and email references in the form `<mail-to@some.body>`, and these will
   * be converted into clickable links.
   */
  props[PROP_LICENSE] =
    g_param_spec_string ("license", NULL, NULL,
                         NULL,
                         SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitAboutDialog:system-information:
   *
   * Information about the system on which the program is running.
   *
   * This information is displayed in a separate page, therefore it is fine
   * to use a long multi-paragraph text. Note that the text should contain
   * the intended linebreaks.
   *
   * The text may contain links in this format `<http://www.some.place/>`
   * and email references in the form `<mail-to@some.body>`, and these will
   * be converted into clickable links.
   */
  props[PROP_SYSTEM_INFORMATION] =
    g_param_spec_string ("system-information", NULL, NULL,
                         NULL,
                         SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitAboutDialog:license-type:
   *
   * The license of the program.
   *
   * The `SitAboutDialog` will automatically fill out a standard disclaimer
   * and link the user to the appropriate online resource for the license
   * text.
   *
   * If [enum@Sit.License.unknown] is used, the link used will be the same
   * specified in the [property@Sit.AboutDialog:website] property.
   *
   * If [enum@Sit.License.custom] is used, the current contents of the
   * [property@Sit.AboutDialog:license] property are used.
   *
   * For any other [enum@Sit.License] value, the contents of the
   * [property@Sit.AboutDialog:license] property are also set by
   * this property as a side effect.
   */
  props[PROP_LICENSE_TYPE] =
    g_param_spec_enum ("license-type", NULL, NULL,
                       SIT_TYPE_LICENSE,
                       SIT_LICENSE_UNKNOWN,
                       SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitAboutDialog:website:
   *
   * The URL for the link to the website of the program.
   *
   * This should be a string starting with `http://` or `https://`.
   */
  props[PROP_WEBSITE] =
    g_param_spec_string ("website", NULL, NULL,
                         NULL,
                         SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitAboutDialog:website-label:
   *
   * The label for the link to the website of the program.
   */
  props[PROP_WEBSITE_LABEL] =
    g_param_spec_string ("website-label", NULL, NULL,
                         NULL,
                         SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitAboutDialog:authors:
   *
   * The authors of the program.
   *
   * Each string may contain email addresses and URLs, which will be displayed
   * as links, see the introduction for more details.
   */
  props[PROP_AUTHORS] =
    g_param_spec_boxed ("authors", NULL, NULL,
                        G_TYPE_STRV,
                        SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitAboutDialog:documenters:
   *
   * The people documenting the program.
   *
   * Each string may contain email addresses and URLs, which will be displayed
   * as links, see the introduction for more details.
   */
  props[PROP_DOCUMENTERS] =
    g_param_spec_boxed ("documenters", NULL, NULL,
                        G_TYPE_STRV,
                        SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitAboutDialog:artists:
   *
   * The people who contributed artwork to the program.
   *
   * Each string may contain email addresses and URLs, which will be displayed
   * as links.
   */
  props[PROP_ARTISTS] =
    g_param_spec_boxed ("artists", NULL, NULL,
                        G_TYPE_STRV,
                        SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitAboutDialog:translator-credits:
   *
   * Credits to the translators.
   *
   * This string should be marked as translatable.
   *
   * The string may contain email addresses and URLs, which will be displayed
   * as links, see the introduction for more details.
   */
  props[PROP_TRANSLATOR_CREDITS] =
    g_param_spec_string ("translator-credits", NULL, NULL,
                         NULL,
                         SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitAboutDialog:logo:
   *
   * A logo for the about box.
   *
   * If it is `NULL`, the default window icon set with
   * [func@Sit.Window.set_default_icon_name] will be used.
   */
  props[PROP_LOGO] =
    g_param_spec_object ("logo", NULL, NULL,
                         GDK_TYPE_PAINTABLE,
                         SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitAboutDialog:logo-icon-name:
   *
   * A named icon to use as the logo for the about box.
   *
   * This property overrides the [property@Sit.AboutDialog:logo] property.
   */
  props[PROP_LOGO_ICON_NAME] =
    g_param_spec_string ("logo-icon-name", NULL, NULL,
                         NULL,
                         SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitAboutDialog:wrap-license:
   *
   * Whether to wrap the text in the license dialog.
   */
  props[PROP_WRAP_LICENSE] =
    g_param_spec_boolean ("wrap-license", NULL, NULL,
                          FALSE,
                          SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, LAST_PROP, props);

  /*
   * Key bindings
   */

  sit_widget_class_add_binding_action (widget_class, GDK_KEY_Escape, 0, "window.close", NULL);

  /* Bind class to template
   */
  sit_widget_class_set_template_from_resource (widget_class,
					       "/org/gtk/libgtk/ui/sitaboutdialog.ui");

  sit_widget_class_bind_template_child (widget_class, SitAboutDialog, stack);
  sit_widget_class_bind_template_child (widget_class, SitAboutDialog, stack_switcher);
  sit_widget_class_bind_template_child (widget_class, SitAboutDialog, logo_image);
  sit_widget_class_bind_template_child (widget_class, SitAboutDialog, name_label);
  sit_widget_class_bind_template_child (widget_class, SitAboutDialog, version_label);
  sit_widget_class_bind_template_child (widget_class, SitAboutDialog, comments_label);
  sit_widget_class_bind_template_child (widget_class, SitAboutDialog, copyright_label);
  sit_widget_class_bind_template_child (widget_class, SitAboutDialog, license_label);
  sit_widget_class_bind_template_child (widget_class, SitAboutDialog, website_label);
  sit_widget_class_bind_template_child (widget_class, SitAboutDialog, credits_page);
  sit_widget_class_bind_template_child (widget_class, SitAboutDialog, license_page);
  sit_widget_class_bind_template_child (widget_class, SitAboutDialog, system_page);
  sit_widget_class_bind_template_child (widget_class, SitAboutDialog, credits_grid);
  sit_widget_class_bind_template_child (widget_class, SitAboutDialog, license_view);
  sit_widget_class_bind_template_child (widget_class, SitAboutDialog, system_view);

  sit_widget_class_bind_template_callback (widget_class, emit_activate_link);
  sit_widget_class_bind_template_callback (widget_class, text_view_released);
  sit_widget_class_bind_template_callback (widget_class, text_view_motion);
  sit_widget_class_bind_template_callback (widget_class, text_view_key_pressed);
  sit_widget_class_bind_template_callback (widget_class, stack_visible_child_notify);
}

static gboolean
emit_activate_link (SitAboutDialog *about,
                    const char     *uri)
{
  gboolean handled = FALSE;

  g_signal_emit (about, signals[ACTIVATE_LINK], 0, uri, &handled);

  return TRUE;
}

static void
update_stack_switcher_visibility (SitAboutDialog *about)
{
  SitStackPage *page;
  gboolean any_visible = FALSE;

  page = sit_stack_get_page (SIT_STACK (about->stack), about->credits_page);
  any_visible |= sit_stack_page_get_visible (page);
  page = sit_stack_get_page (SIT_STACK (about->stack), about->license_page);
  any_visible |= sit_stack_page_get_visible (page);
  page = sit_stack_get_page (SIT_STACK (about->stack), about->system_page);
  any_visible |= sit_stack_page_get_visible (page);

  sit_widget_set_visible (about->stack_switcher, any_visible);
}

static void
update_license_button_visibility (SitAboutDialog *about)
{
  SitStackPage *page;

  page = sit_stack_get_page (SIT_STACK (about->stack), about->license_page);
  sit_stack_page_set_visible (page,
                              about->license_type == SIT_LICENSE_CUSTOM &&
                              about->license != NULL &&
                              about->license[0] != '\0');

  update_stack_switcher_visibility (about);
}

static void
update_system_button_visibility (SitAboutDialog *about)
{
  SitStackPage *page;

  page = sit_stack_get_page (SIT_STACK (about->stack), about->system_page);
  sit_stack_page_set_visible (page,
                              about->system_information != NULL &&
                              about->system_information[0] != '\0');

  update_stack_switcher_visibility (about);
}

static void
update_credits_button_visibility (SitAboutDialog *about)
{
  gboolean show;
  SitStackPage *page;

  page = sit_stack_get_page (SIT_STACK (about->stack), about->credits_page);

  show = (about->authors != NULL ||
          about->documenters != NULL ||
          about->artists != NULL ||
          about->credit_sections != NULL ||
          (about->translator_credits != NULL &&
           strcmp (about->translator_credits, "translator_credits") &&
           strcmp (about->translator_credits, "translator-credits")));
  sit_stack_page_set_visible (page, show);

  update_stack_switcher_visibility (about);
}

static void
update_links_cb (SitAboutDialog *about)
{
  SitCssStyle *style;
  GdkRGBA link_color, visited_link_color;
  GSList *l;

  style = sit_css_node_get_style (about->link_node);
  link_color = *sit_css_color_value_get_rgba (style->used->color);

  style = sit_css_node_get_style (about->visited_link_node);
  visited_link_color = *sit_css_color_value_get_rgba (style->used->color);

  for (l = about->link_tags; l != NULL; l = l->next)
    {
      SitTextTag *tag = l->data;
      GdkRGBA color;
      const char *uri = g_object_get_data (G_OBJECT (tag), "uri");

      if (uri && g_ptr_array_find_with_equal_func (about->visited_links, uri, (GCompareFunc)strcmp, NULL))
        color = visited_link_color;
      else
        color = link_color;

      g_object_set (G_OBJECT (tag), "foreground-rgba", &color, NULL);
    }

  about->update_links_cb_id = 0;
}

static void
link_style_changed_cb (SitCssNode        *node,
                       SitCssStyleChange *change,
                       SitAboutDialog    *about)
{
  if (sit_css_style_change_affects (change, SIT_CSS_AFFECTS_REDRAW))
    {
      /* If we access the node right here, we'll end up with infinite recursion */
      if (about->link_tags && !about->update_links_cb_id)
        {
          about->update_links_cb_id =
            g_idle_add_once ((GSourceOnceFunc) update_links_cb, about);
        }
    }
}

static void
sit_about_dialog_init (SitAboutDialog *about)
{
  SitCssNode *node;
  SitStateFlags state;

  /* Data */
  about->name = NULL;
  about->version = NULL;
  about->copyright = NULL;
  about->comments = NULL;
  about->website_url = NULL;
  about->website_text = NULL;
  about->translator_credits = NULL;
  about->license = NULL;
  about->authors = NULL;
  about->documenters = NULL;
  about->artists = NULL;

  about->hovering_over_link = FALSE;
  about->wrap_license = FALSE;

  about->license_type = SIT_LICENSE_UNKNOWN;

  about->visited_links = g_ptr_array_new_with_free_func (g_free);

  sit_widget_init_template (SIT_WIDGET (about));

  sit_stack_set_visible_child_name (SIT_STACK (about->stack), "main");
  update_stack_switcher_visibility (about);

  /* force defaults */
  sit_about_dialog_set_program_name (about, NULL);
  sit_about_dialog_set_logo (about, NULL);

  node = sit_widget_get_css_node (SIT_WIDGET (about));
  state = sit_css_node_get_state (node);

  about->link_node = sit_css_node_new ();
  sit_css_node_set_name (about->link_node, g_quark_from_static_string ("link"));
  sit_css_node_set_parent (about->link_node, node);
  sit_css_node_set_state (about->link_node, state | SIT_STATE_FLAG_LINK);
  g_signal_connect (about->link_node, "style-changed",
                    G_CALLBACK (link_style_changed_cb), about);
  g_object_unref (about->link_node);

  about->visited_link_node = sit_css_node_new ();
  sit_css_node_set_name (about->visited_link_node, g_quark_from_static_string ("link"));
  sit_css_node_set_parent (about->visited_link_node, node);
  sit_css_node_set_state (about->visited_link_node, state | SIT_STATE_FLAG_LINK);
  g_signal_connect (about->visited_link_node, "style-changed",
                    G_CALLBACK (link_style_changed_cb), about);
  g_object_unref (about->visited_link_node);
}

static void
destroy_credit_section (gpointer data)
{
  CreditSection *cs = data;
  g_free (cs->heading);
  g_strfreev (cs->people);
  g_free (data);
}

static void
sit_about_dialog_finalize (GObject *object)
{
  SitAboutDialog *about = SIT_ABOUT_DIALOG (object);

  g_free (about->name);
  g_free (about->version);
  g_free (about->copyright);
  g_free (about->comments);
  g_free (about->license);
  g_free (about->website_url);
  g_free (about->website_text);
  g_free (about->translator_credits);
  g_free (about->system_information);

  g_strfreev (about->authors);
  g_strfreev (about->documenters);
  g_strfreev (about->artists);

  g_slist_free_full (about->credit_sections, destroy_credit_section);
  g_ptr_array_unref (about->visited_links);

  g_slist_free (about->link_tags);

  g_clear_handle_id (&about->update_links_cb_id, g_source_remove);

  G_OBJECT_CLASS (sit_about_dialog_parent_class)->finalize (object);
}

static void
sit_about_dialog_set_property (GObject      *object,
                               guint         prop_id,
                               const GValue *value,
                               GParamSpec   *pspec)
{
  SitAboutDialog *about = SIT_ABOUT_DIALOG (object);

  switch (prop_id)
    {
    case PROP_NAME:
      sit_about_dialog_set_program_name (about, g_value_get_string (value));
      break;
    case PROP_VERSION:
      sit_about_dialog_set_version (about, g_value_get_string (value));
      break;
    case PROP_COMMENTS:
      sit_about_dialog_set_comments (about, g_value_get_string (value));
      break;
    case PROP_WEBSITE:
      sit_about_dialog_set_website (about, g_value_get_string (value));
      break;
    case PROP_WEBSITE_LABEL:
      sit_about_dialog_set_website_label (about, g_value_get_string (value));
      break;
    case PROP_LICENSE:
      sit_about_dialog_set_license (about, g_value_get_string (value));
      break;
    case PROP_SYSTEM_INFORMATION:
      sit_about_dialog_set_system_information (about, g_value_get_string (value));
      break;
    case PROP_LICENSE_TYPE:
      sit_about_dialog_set_license_type (about, g_value_get_enum (value));
      break;
    case PROP_COPYRIGHT:
      sit_about_dialog_set_copyright (about, g_value_get_string (value));
      break;
    case PROP_LOGO:
      sit_about_dialog_set_logo (about, g_value_get_object (value));
      break;
    case PROP_AUTHORS:
      sit_about_dialog_set_authors (about, (const char **)g_value_get_boxed (value));
      break;
    case PROP_DOCUMENTERS:
      sit_about_dialog_set_documenters (about, (const char **)g_value_get_boxed (value));
      break;
    case PROP_ARTISTS:
      sit_about_dialog_set_artists (about, (const char **)g_value_get_boxed (value));
      break;
    case PROP_TRANSLATOR_CREDITS:
      sit_about_dialog_set_translator_credits (about, g_value_get_string (value));
      break;
    case PROP_LOGO_ICON_NAME:
      sit_about_dialog_set_logo_icon_name (about, g_value_get_string (value));
      break;
    case PROP_WRAP_LICENSE:
      sit_about_dialog_set_wrap_license (about, g_value_get_boolean (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_about_dialog_get_property (GObject    *object,
                               guint       prop_id,
                               GValue     *value,
                               GParamSpec *pspec)
{
  SitAboutDialog *about = SIT_ABOUT_DIALOG (object);

  switch (prop_id)
    {
    case PROP_NAME:
      g_value_set_string (value, about->name);
      break;
    case PROP_VERSION:
      g_value_set_string (value, about->version);
      break;
    case PROP_COPYRIGHT:
      g_value_set_string (value, about->copyright);
      break;
    case PROP_COMMENTS:
      g_value_set_string (value, about->comments);
      break;
    case PROP_WEBSITE:
      g_value_set_string (value, about->website_url);
      break;
    case PROP_WEBSITE_LABEL:
      g_value_set_string (value, about->website_text);
      break;
    case PROP_LICENSE:
      g_value_set_string (value, about->license);
      break;
    case PROP_SYSTEM_INFORMATION:
      g_value_set_string (value, about->system_information);
      break;
    case PROP_LICENSE_TYPE:
      g_value_set_enum (value, about->license_type);
      break;
    case PROP_TRANSLATOR_CREDITS:
      g_value_set_string (value, about->translator_credits);
      break;
    case PROP_AUTHORS:
      g_value_set_boxed (value, about->authors);
      break;
    case PROP_DOCUMENTERS:
      g_value_set_boxed (value, about->documenters);
      break;
    case PROP_ARTISTS:
      g_value_set_boxed (value, about->artists);
      break;
    case PROP_LOGO:
      if (sit_image_get_storage_type (SIT_IMAGE (about->logo_image)) == SIT_IMAGE_PAINTABLE)
        g_value_set_object (value, sit_image_get_paintable (SIT_IMAGE (about->logo_image)));
      else
        g_value_set_object (value, NULL);
      break;
    case PROP_LOGO_ICON_NAME:
      if (sit_image_get_storage_type (SIT_IMAGE (about->logo_image)) == SIT_IMAGE_ICON_NAME)
        g_value_set_string (value, sit_image_get_icon_name (SIT_IMAGE (about->logo_image)));
      else
        g_value_set_string (value, NULL);
      break;
    case PROP_WRAP_LICENSE:
      g_value_set_boolean (value, about->wrap_license);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static gboolean
sit_about_dialog_activate_link (SitAboutDialog *about,
                                const char     *uri)
{
  SitUriLauncher *launcher;

  launcher = sit_uri_launcher_new (uri);

  sit_uri_launcher_launch (launcher, SIT_WINDOW (about), NULL, NULL, NULL);

  g_object_unref (launcher);

  return TRUE;
}

static void
update_website (SitAboutDialog *about)
{
  sit_widget_set_visible (about->website_label, TRUE);

  if (about->website_url)
    {
      char *markup, *tooltip;

      if (about->website_text)
        {
          char *escaped;

          escaped = g_markup_escape_text (about->website_text, -1);
          markup = g_strdup_printf ("<a href=\"%s\">%s</a>",
                                    about->website_url, escaped);
          g_free (escaped);
        }
      else
        {
          markup = g_strdup_printf ("<a href=\"%s\">%s</a>",
                                    about->website_url, _("Website"));
        }

      sit_label_set_markup (SIT_LABEL (about->website_label), markup);
      g_free (markup);

      tooltip = g_uri_unescape_string (about->website_url, NULL);
      sit_widget_set_tooltip_text (about->website_label, tooltip);
      g_free (tooltip);
    }
  else
    {
      if (about->website_text)
        sit_label_set_text (SIT_LABEL (about->website_label), about->website_text);
      else
        sit_widget_set_visible (about->website_label, FALSE);

      sit_widget_set_tooltip_text (about->website_label, NULL);
    }
}

/**
 * sit_about_dialog_get_program_name:
 * @about: an about dialog
 *
 * Returns the program name displayed in the about dialog.
 *
 * Returns: (nullable): the program name
 */
const char *
sit_about_dialog_get_program_name (SitAboutDialog *about)
{
  g_return_val_if_fail (SIT_IS_ABOUT_DIALOG (about), NULL);

  return about->name;
}

static void
update_name_version (SitAboutDialog *about)
{
  char *title_string, *name_string;

  title_string = g_strdup_printf (_("About %s"), about->name);
  sit_window_set_title (SIT_WINDOW (about), title_string);
  g_free (title_string);

  sit_widget_set_visible (about->version_label, about->version != NULL);
  if (about->version != NULL)
    sit_label_set_markup (SIT_LABEL (about->version_label), about->version);

  name_string = g_markup_printf_escaped ("<span weight=\"bold\">%s</span>",
                                         about->name);
  sit_label_set_markup (SIT_LABEL (about->name_label), name_string);
  g_free (name_string);
}

/**
 * sit_about_dialog_set_program_name:
 * @about: an about dialog
 * @name: (nullable): the program name
 *
 * Sets the name to display in the about dialog.
 *
 * If `name` is not set, the string returned
 * by `g_get_application_name()` is used.
 */
void
sit_about_dialog_set_program_name (SitAboutDialog *about,
                                   const char     *name)
{
  char *tmp;

  g_return_if_fail (SIT_IS_ABOUT_DIALOG (about));

  tmp = about->name;
  about->name = g_strdup (name ? name : g_get_application_name ());
  g_free (tmp);

  update_name_version (about);

  g_object_notify_by_pspec (G_OBJECT (about), props[PROP_NAME]);
}


/**
 * sit_about_dialog_get_version:
 * @about: an about dialog
 *
 * Returns the version string.
 *
 * Returns: (nullable): The version string
 */
const char *
sit_about_dialog_get_version (SitAboutDialog *about)
{
  g_return_val_if_fail (SIT_IS_ABOUT_DIALOG (about), NULL);

  return about->version;
}

/**
 * sit_about_dialog_set_version:
 * @about: an about dialog
 * @version: (nullable): the version string
 *
 * Sets the version string to display in the about dialog.
 */
void
sit_about_dialog_set_version (SitAboutDialog *about,
                              const char     *version)
{
  char *tmp;

  g_return_if_fail (SIT_IS_ABOUT_DIALOG (about));

  tmp = about->version;
  about->version = g_strdup (version);
  g_free (tmp);

  update_name_version (about);

  g_object_notify_by_pspec (G_OBJECT (about), props[PROP_VERSION]);
}

/**
 * sit_about_dialog_get_copyright:
 * @about: an about dialog
 *
 * Returns the copyright string.
 *
 * Returns: (nullable): The copyright string
 */
const char *
sit_about_dialog_get_copyright (SitAboutDialog *about)
{
  g_return_val_if_fail (SIT_IS_ABOUT_DIALOG (about), NULL);

  return about->copyright;
}

/**
 * sit_about_dialog_set_copyright:
 * @about: an about dialog
 * @copyright: (nullable): the copyright string
 *
 * Sets the copyright string to display in the about dialog.
 *
 * This should be a short string of one or two lines.
 */
void
sit_about_dialog_set_copyright (SitAboutDialog *about,
                                const char     *copyright)
{
  char *copyright_string, *tmp;

  g_return_if_fail (SIT_IS_ABOUT_DIALOG (about));

  tmp = about->copyright;
  about->copyright = g_strdup (copyright);
  g_free (tmp);

  sit_widget_set_visible (about->copyright_label, about->copyright != NULL);
  if (about->copyright != NULL)
    {
      copyright_string = g_markup_printf_escaped ("<span size=\"small\">%s</span>",
                                                  about->copyright);
      sit_label_set_markup (SIT_LABEL (about->copyright_label), copyright_string);
      g_free (copyright_string);
    }

  g_object_notify_by_pspec (G_OBJECT (about), props[PROP_COPYRIGHT]);
}

/**
 * sit_about_dialog_get_comments:
 * @about: an about dialog
 *
 * Returns the comments string.
 *
 * Returns: (nullable): The comments
 */
const char *
sit_about_dialog_get_comments (SitAboutDialog *about)
{
  g_return_val_if_fail (SIT_IS_ABOUT_DIALOG (about), NULL);

  return about->comments;
}

/**
 * sit_about_dialog_set_comments:
 * @about: an about dialog
 * @comments: (nullable): a comments string
 *
 * Sets the comments string to display in the about dialog.
 *
 * This should be a short string of one or two lines.
 */
void
sit_about_dialog_set_comments (SitAboutDialog *about,
                               const char     *comments)
{
  char *tmp;

  g_return_if_fail (SIT_IS_ABOUT_DIALOG (about));

  tmp = about->comments;
  if (comments)
    {
      about->comments = g_strdup (comments);
      sit_label_set_text (SIT_LABEL (about->comments_label), about->comments);
    }
  else
    {
      about->comments = NULL;
    }

  sit_widget_set_visible (about->comments_label, about->comments != NULL);
  g_free (tmp);

  g_object_notify_by_pspec (G_OBJECT (about), props[PROP_COMMENTS]);
}

/**
 * sit_about_dialog_get_license:
 * @about: an about dialog
 *
 * Returns the license information.
 *
 * Returns: (nullable): The license information
 */
const char *
sit_about_dialog_get_license (SitAboutDialog *about)
{
  g_return_val_if_fail (SIT_IS_ABOUT_DIALOG (about), NULL);

  return about->license;
}

/**
 * sit_about_dialog_set_license:
 * @about: an about dialog
 * @license: (nullable): the license information
 *
 * Sets the license information to be displayed in the
 * about dialog.
 *
 * If `license` is `NULL`, the license page is hidden.
 */
void
sit_about_dialog_set_license (SitAboutDialog *about,
                              const char     *license)
{
  char *tmp;

  g_return_if_fail (SIT_IS_ABOUT_DIALOG (about));

  tmp = about->license;
  if (license)
    {
      about->license = g_strdup (license);
      about->license_type = SIT_LICENSE_CUSTOM;
    }
  else
    {
      about->license = NULL;
      about->license_type = SIT_LICENSE_UNKNOWN;
    }
  g_free (tmp);

  sit_widget_set_visible (about->license_label, FALSE);

  update_license_button_visibility (about);

  g_object_notify_by_pspec (G_OBJECT (about), props[PROP_LICENSE]);
  g_object_notify_by_pspec (G_OBJECT (about), props[PROP_LICENSE_TYPE]);
}

/**
 * sit_about_dialog_get_system_information:
 * @about: an about dialog
 *
 * Returns the system information that is shown in the about dialog.
 *
 * Returns: (nullable): the system information
 */
const char *
sit_about_dialog_get_system_information (SitAboutDialog *about)
{
  g_return_val_if_fail (SIT_IS_ABOUT_DIALOG (about), NULL);

  return about->system_information;
}

/**
 * sit_about_dialog_set_system_information:
 * @about: an about dialog
 * @system_information: (nullable): system information
 *
 * Sets the system information to be displayed in the about
 * dialog.
 *
 * If `system_information` is `NULL`, the system information
 * page is hidden.
 *
 * See [property@Sit.AboutDialog:system-information].
 */
void
sit_about_dialog_set_system_information (SitAboutDialog *about,
                                         const char     *system_information)
{
  g_return_if_fail (SIT_IS_ABOUT_DIALOG (about));

  g_free (about->system_information);
  about->system_information = g_strdup (system_information);
  update_system_button_visibility (about);

  g_object_notify_by_pspec (G_OBJECT (about), props[PROP_SYSTEM_INFORMATION]);
}

/**
 * sit_about_dialog_get_wrap_license:
 * @about: an about dialog
 *
 * Returns whether the license text in the about dialog is
 * automatically wrapped.
 *
 * Returns: `TRUE` if the license text is wrapped
 */
gboolean
sit_about_dialog_get_wrap_license (SitAboutDialog *about)
{
  g_return_val_if_fail (SIT_IS_ABOUT_DIALOG (about), FALSE);

  return about->wrap_license;
}

/**
 * sit_about_dialog_set_wrap_license:
 * @about: an about dialog
 * @wrap_license: whether to wrap the license
 *
 * Sets whether the license text in the about dialog should be
 * automatically wrapped.
 */
void
sit_about_dialog_set_wrap_license (SitAboutDialog *about,
                                   gboolean        wrap_license)
{
  g_return_if_fail (SIT_IS_ABOUT_DIALOG (about));

  wrap_license = wrap_license != FALSE;

  if (about->wrap_license != wrap_license)
    {
       about->wrap_license = wrap_license;

       g_object_notify_by_pspec (G_OBJECT (about), props[PROP_WRAP_LICENSE]);
    }
}

/**
 * sit_about_dialog_get_website:
 * @about: an about dialog
 *
 * Returns the website URL.
 *
 * Returns: (nullable) (transfer none): The website URL
 */
const char *
sit_about_dialog_get_website (SitAboutDialog *about)
{
  g_return_val_if_fail (SIT_IS_ABOUT_DIALOG (about), NULL);

  return about->website_url;
}

/**
 * sit_about_dialog_set_website:
 * @about: an about dialog
 * @website: (nullable): a URL string starting with `http://`
 *
 * Sets the URL to use for the website link.
 */
void
sit_about_dialog_set_website (SitAboutDialog *about,
                              const char     *website)
{
  char *tmp;

  g_return_if_fail (SIT_IS_ABOUT_DIALOG (about));

  tmp = about->website_url;
  about->website_url = g_strdup (website);
  g_free (tmp);

  update_website (about);

  g_object_notify_by_pspec (G_OBJECT (about), props[PROP_WEBSITE]);
}

/**
 * sit_about_dialog_get_website_label:
 * @about: an about dialog
 *
 * Returns the label used for the website link.
 *
 * Returns: (nullable) (transfer none): The label used for the website link
 */
const char *
sit_about_dialog_get_website_label (SitAboutDialog *about)
{
  g_return_val_if_fail (SIT_IS_ABOUT_DIALOG (about), NULL);

  return about->website_text;
}

/**
 * sit_about_dialog_set_website_label:
 * @about: an about dialog
 * @website_label: the label used for the website link
 *
 * Sets the label to be used for the website link.
 */
void
sit_about_dialog_set_website_label (SitAboutDialog *about,
                                    const char     *website_label)
{
  char *tmp;

  g_return_if_fail (SIT_IS_ABOUT_DIALOG (about));

  tmp = about->website_text;
  about->website_text = g_strdup (website_label);
  g_free (tmp);

  update_website (about);

  g_object_notify_by_pspec (G_OBJECT (about), props[PROP_WEBSITE_LABEL]);
}

/**
 * sit_about_dialog_get_authors:
 * @about: an about dialog
 *
 * Returns the names of the authors which are displayed
 * in the credits page.
 *
 * Returns: (array zero-terminated=1) (transfer none): A
 *   `NULL`-terminated string array containing the authors
 */
const char * const *
sit_about_dialog_get_authors (SitAboutDialog *about)
{
  g_return_val_if_fail (SIT_IS_ABOUT_DIALOG (about), NULL);

  return (const char * const *) about->authors;
}

/**
 * sit_about_dialog_set_authors:
 * @about: an about dialog
 * @authors: (array zero-terminated=1): the authors of the application
 *
 * Sets the names of the authors which are displayed
 * in the "Credits" page of the about dialog.
 */
void
sit_about_dialog_set_authors (SitAboutDialog  *about,
                              const char     **authors)
{
  char **tmp;

  g_return_if_fail (SIT_IS_ABOUT_DIALOG (about));

  tmp = about->authors;
  about->authors = g_strdupv ((char **)authors);
  g_strfreev (tmp);

  update_credits_button_visibility (about);

  g_object_notify_by_pspec (G_OBJECT (about), props[PROP_AUTHORS]);
}

/**
 * sit_about_dialog_get_documenters:
 * @about: an about dialog
 *
 * Returns the name of the documenters which are displayed
 * in the credits page.
 *
 * Returns: (array zero-terminated=1) (transfer none): A
 *   `NULL`-terminated string array containing the documenters
 */
const char * const *
sit_about_dialog_get_documenters (SitAboutDialog *about)
{
  g_return_val_if_fail (SIT_IS_ABOUT_DIALOG (about), NULL);

  return (const char * const *)about->documenters;
}

/**
 * sit_about_dialog_set_documenters:
 * @about: an about dialog
 * @documenters: (array zero-terminated=1): the authors of the documentation
 *   of the application
 *
 * Sets the names of the documenters which are displayed
 * in the "Credits" page.
 */
void
sit_about_dialog_set_documenters (SitAboutDialog *about,
                                  const char    **documenters)
{
  char **tmp;

  g_return_if_fail (SIT_IS_ABOUT_DIALOG (about));

  tmp = about->documenters;
  about->documenters = g_strdupv ((char **)documenters);
  g_strfreev (tmp);

  update_credits_button_visibility (about);

  g_object_notify_by_pspec (G_OBJECT (about), props[PROP_DOCUMENTERS]);
}

/**
 * sit_about_dialog_get_artists:
 * @about: an about dialog
 *
 * Returns the names of the artists which are displayed
 * in the credits page.
 *
 * Returns: (array zero-terminated=1) (transfer none): A
 *   `NULL`-terminated string array containing the artists
 */
const char * const *
sit_about_dialog_get_artists (SitAboutDialog *about)
{
  g_return_val_if_fail (SIT_IS_ABOUT_DIALOG (about), NULL);

  return (const char * const *)about->artists;
}

/**
 * sit_about_dialog_set_artists:
 * @about: an about dialog
 * @artists: (array zero-terminated=1): the authors of the artwork
 *   of the application
 *
 * Sets the names of the artists to be displayed
 * in the "Credits" page.
 */
void
sit_about_dialog_set_artists (SitAboutDialog *about,
                              const char    **artists)
{
  char **tmp;

  g_return_if_fail (SIT_IS_ABOUT_DIALOG (about));

  tmp = about->artists;
  about->artists = g_strdupv ((char **)artists);
  g_strfreev (tmp);

  update_credits_button_visibility (about);

  g_object_notify_by_pspec (G_OBJECT (about), props[PROP_ARTISTS]);
}

/**
 * sit_about_dialog_get_translator_credits:
 * @about: an about dialog
 *
 * Returns the translator credits string which is displayed
 * in the credits page.
 *
 * Returns: (nullable): The translator credits string
 */
const char *
sit_about_dialog_get_translator_credits (SitAboutDialog *about)
{
  g_return_val_if_fail (SIT_IS_ABOUT_DIALOG (about), NULL);

  return about->translator_credits;
}

/**
 * sit_about_dialog_set_translator_credits:
 * @about: an about dialog
 * @translator_credits: (nullable): the translator credits
 *
 * Sets the translator credits string which is displayed in
 * the credits page.
 *
 * The intended use for this string is to display the translator
 * of the language which is currently used in the user interface.
 * Using `gettext()`, a simple way to achieve that is to mark the
 * string for translation:
 *
 * ```c
 * SitWidget *about = sit_about_dialog_new ();
 *  sit_about_dialog_set_translator_credits (SIT_ABOUT_DIALOG (about),
 *                                           _("translator-credits"));
 * ```
 *
 * It is a good idea to use the customary `msgid` “translator-credits”
 * for this purpose, since translators will already know the purpose of
 * that `msgid`, and since `SitAboutDialog` will detect if “translator-credits”
 * is untranslated and omit translator credits.
 */
void
sit_about_dialog_set_translator_credits (SitAboutDialog *about,
                                         const char     *translator_credits)
{
  char *tmp;

  g_return_if_fail (SIT_IS_ABOUT_DIALOG (about));

  tmp = about->translator_credits;
  about->translator_credits = g_strdup (translator_credits);
  g_free (tmp);

  update_credits_button_visibility (about);

  g_object_notify_by_pspec (G_OBJECT (about), props[PROP_TRANSLATOR_CREDITS]);
}

/**
 * sit_about_dialog_get_logo:
 * @about: an about dialog
 *
 * Returns the paintable displayed as logo in the about dialog.
 *
 * Returns: (transfer none) (nullable): the paintable displayed as
 *   logo or `NULL` if the logo is unset or has been set via
 *   [method@Sit.AboutDialog.set_logo_icon_name]
 */
GdkPaintable *
sit_about_dialog_get_logo (SitAboutDialog *about)
{
  g_return_val_if_fail (SIT_IS_ABOUT_DIALOG (about), NULL);

  if (sit_image_get_storage_type (SIT_IMAGE (about->logo_image)) == SIT_IMAGE_PAINTABLE)
    return sit_image_get_paintable (SIT_IMAGE (about->logo_image));
  else
    return NULL;
}

/**
 * sit_about_dialog_set_logo:
 * @about: an about dialog
 * @logo: (nullable): a `GdkPaintable`
 *
 * Sets the logo in the about dialog.
 */
void
sit_about_dialog_set_logo (SitAboutDialog *about,
                           GdkPaintable   *logo)
{
  g_return_if_fail (SIT_IS_ABOUT_DIALOG (about));
  g_return_if_fail (logo == NULL || GDK_IS_PAINTABLE (logo));

  g_object_freeze_notify (G_OBJECT (about));

  if (sit_image_get_storage_type (SIT_IMAGE (about->logo_image)) == SIT_IMAGE_ICON_NAME)
    g_object_notify_by_pspec (G_OBJECT (about), props[PROP_LOGO_ICON_NAME]);

  sit_image_set_from_paintable (SIT_IMAGE (about->logo_image), logo);

  g_object_notify_by_pspec (G_OBJECT (about), props[PROP_LOGO]);

  g_object_thaw_notify (G_OBJECT (about));
}

/**
 * sit_about_dialog_get_logo_icon_name:
 * @about: an about dialog
 *
 * Returns the icon name displayed as logo in the about dialog.
 *
 * Returns: (transfer none) (nullable): the icon name displayed as logo,
 *   or `NULL` if the logo has been set via [method@Sit.AboutDialog.set_logo]
 */
const char *
sit_about_dialog_get_logo_icon_name (SitAboutDialog *about)
{
  g_return_val_if_fail (SIT_IS_ABOUT_DIALOG (about), NULL);

  if (sit_image_get_storage_type (SIT_IMAGE (about->logo_image)) != SIT_IMAGE_ICON_NAME)
    return NULL;

  return sit_image_get_icon_name (SIT_IMAGE (about->logo_image));
}

/**
 * sit_about_dialog_set_logo_icon_name:
 * @about: an about dialog
 * @icon_name: (nullable): an icon name
 *
 * Sets the icon name to be displayed as logo in the about dialog.
 */
void
sit_about_dialog_set_logo_icon_name (SitAboutDialog *about,
                                     const char     *icon_name)
{
  g_return_if_fail (SIT_IS_ABOUT_DIALOG (about));

  g_object_freeze_notify (G_OBJECT (about));

  if (sit_image_get_storage_type (SIT_IMAGE (about->logo_image)) == SIT_IMAGE_PAINTABLE)
    g_object_notify_by_pspec (G_OBJECT (about), props[PROP_LOGO]);

  sit_image_set_from_icon_name (SIT_IMAGE (about->logo_image), icon_name);

  g_object_notify_by_pspec (G_OBJECT (about), props[PROP_LOGO_ICON_NAME]);

  g_object_thaw_notify (G_OBJECT (about));
}

static void
follow_if_link (SitAboutDialog *about,
                SitTextView    *text_view,
                SitTextIter    *iter)
{
  GSList *tags = NULL, *tagp = NULL;
  char *uri = NULL;

  tags = sit_text_iter_get_tags (iter);
  for (tagp = tags; tagp != NULL && !uri; tagp = tagp->next)
    {
      SitTextTag *tag = tagp->data;

      uri = g_object_get_data (G_OBJECT (tag), "uri");
      if (uri)
        emit_activate_link (about, uri);

      if (uri && !g_ptr_array_find_with_equal_func (about->visited_links, uri, (GCompareFunc)strcmp, NULL))
        {
          const GdkRGBA *visited_link_color;
          SitCssStyle *style;

          style = sit_css_node_get_style (about->visited_link_node);
          visited_link_color = sit_css_color_value_get_rgba (style->used->color);
          g_object_set (G_OBJECT (tag), "foreground-rgba", visited_link_color, NULL);

          g_ptr_array_add (about->visited_links, g_strdup (uri));
        }
    }

  g_slist_free (tags);
}

static gboolean
text_view_key_pressed (SitEventController *controller,
                       guint               keyval,
                       guint               keycode,
                       GdkModifierType     state,
                       SitAboutDialog     *about)
{
  SitWidget *text_view;
  SitTextIter iter;
  SitTextBuffer *buffer;

  text_view = sit_event_controller_get_widget (controller);

  switch (keyval)
    {
      case GDK_KEY_Return:
      case GDK_KEY_ISO_Enter:
      case GDK_KEY_KP_Enter:
        buffer = sit_text_view_get_buffer (SIT_TEXT_VIEW (text_view));
        sit_text_buffer_get_iter_at_mark (buffer, &iter,
                                          sit_text_buffer_get_insert (buffer));
        follow_if_link (about, SIT_TEXT_VIEW (text_view), &iter);
        break;

      default:
        break;
    }

  return FALSE;
}

static void
text_view_released (SitGestureClick *gesture,
                    int                   n_press,
                    double                x,
                    double                y,
                    SitAboutDialog       *about)
{
  SitWidget *text_view;
  SitTextIter start, end, iter;
  SitTextBuffer *buffer;
  int tx, ty;

  if (sit_gesture_single_get_current_button (SIT_GESTURE_SINGLE (gesture)) != GDK_BUTTON_PRIMARY)
    return;

  text_view = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (gesture));
  buffer = sit_text_view_get_buffer (SIT_TEXT_VIEW (text_view));

  /* we shouldn't follow a link if the user has selected something */
  sit_text_buffer_get_selection_bounds (buffer, &start, &end);
  if (sit_text_iter_get_offset (&start) != sit_text_iter_get_offset (&end))
    return;

  sit_text_view_window_to_buffer_coords (SIT_TEXT_VIEW (text_view),
                                         SIT_TEXT_WINDOW_WIDGET,
                                         x, y, &tx, &ty);

  sit_text_view_get_iter_at_location (SIT_TEXT_VIEW (text_view), &iter, tx, ty);

  follow_if_link (about, SIT_TEXT_VIEW (text_view), &iter);
}

static void
set_cursor_if_appropriate (SitAboutDialog *about,
                           SitTextView    *text_view,
                           int             x,
                           int             y)
{
  GSList *tags = NULL, *tagp = NULL;
  SitTextIter iter;
  gboolean hovering_over_link = FALSE;

  sit_text_view_get_iter_at_location (text_view, &iter, x, y);

  tags = sit_text_iter_get_tags (&iter);
  for (tagp = tags;  tagp != NULL;  tagp = tagp->next)
    {
      SitTextTag *tag = tagp->data;
      char *uri = g_object_get_data (G_OBJECT (tag), "uri");

      if (uri != NULL)
        {
          hovering_over_link = TRUE;
          break;
        }
    }

  if (hovering_over_link != about->hovering_over_link)
    {
      about->hovering_over_link = hovering_over_link;

      if (hovering_over_link)
        sit_widget_set_cursor_from_name (SIT_WIDGET (text_view), "pointer");
      else
        sit_widget_set_cursor_from_name (SIT_WIDGET (text_view), "text");
    }

  g_slist_free (tags);
}

static void
text_view_motion (SitEventControllerMotion *motion,
                  double                    x,
                  double                    y,
                  SitAboutDialog           *about)
{
  int tx, ty;
  SitWidget *widget;

  widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (motion));

  sit_text_view_window_to_buffer_coords (SIT_TEXT_VIEW (widget),
                                         SIT_TEXT_WINDOW_WIDGET,
                                         x, y, &tx, &ty);

  set_cursor_if_appropriate (about, SIT_TEXT_VIEW (widget), tx, ty);
}

static SitTextBuffer *
text_buffer_new (SitAboutDialog  *about,
		 char           **strings)
{
  char **p;
  char *q0, *q1, *q2, *r1, *r2;
  SitTextBuffer *buffer;
  const GdkRGBA *color;
  const GdkRGBA *link_color;
  const GdkRGBA *visited_link_color;
  SitTextIter start_iter, end_iter;
  SitTextTag *tag;
  SitCssStyle *style;

  style = sit_css_node_get_style (about->link_node);
  link_color = sit_css_color_value_get_rgba (style->used->color);

  style = sit_css_node_get_style (about->visited_link_node);
  visited_link_color = sit_css_color_value_get_rgba (style->used->color);

  buffer = sit_text_buffer_new (NULL);

  for (p = strings; *p; p++)
    {
      q0  = *p;
      while (*q0)
        {
          q1 = strchr (q0, '<');
          q2 = q1 ? strchr (q1, '>') : NULL;
          r1 = strstr (q0, "http://");
          r2 = strstr (q0, "https://");
          if (!r1 || (r1 && r2 && r2 < r1))
            r1 = r2;
          if (r1)
            {
              r2 = strpbrk (r1, " \n\t>");
              if (!r2)
                r2 = strchr (r1, '\0');
            }
          else
            r2 = NULL;

          if (r1 && r2 && (!q1 || !q2 || (r1 <= q1 + 1)))
            {
              q1 = r1;
              q2 = r2;
            }

          if (q1 && q2)
            {
              SitTextIter end;
              char *link;
              char *uri;
              const char *link_type;

              if (*q1 == '<')
                {
                  sit_text_buffer_insert_at_cursor (buffer, q0, q1 - q0 + 1);
                  sit_text_buffer_get_end_iter (buffer, &end);
                  q1++;
                  link_type = "email";
                }
              else
                {
                  sit_text_buffer_insert_at_cursor (buffer, q0, q1 - q0);
                  sit_text_buffer_get_end_iter (buffer, &end);
                  link_type = "uri";
                }

              q0 = q2;

              link = g_strndup (q1, q2 - q1);

              if (g_ptr_array_find_with_equal_func (about->visited_links, link, (GCompareFunc)strcmp, NULL))
                color = visited_link_color;
              else
                color = link_color;

              tag = sit_text_buffer_create_tag (buffer, NULL,
                                                "foreground-rgba", color,
                                                "underline", PANGO_UNDERLINE_SINGLE,
                                                NULL);

              about->link_tags = g_slist_prepend (about->link_tags, tag);

              if (strcmp (link_type, "email") == 0)
                {
                  char *escaped;

                  escaped = g_uri_escape_string (link, NULL, FALSE);
                  uri = g_strconcat ("mailto:", escaped, NULL);
                  g_free (escaped);
                }
              else
                {
                  uri = g_strdup (link);
                }
              g_object_set_data_full (G_OBJECT (tag), I_("uri"), uri, g_free);
              sit_text_buffer_insert_with_tags (buffer, &end, link, -1, tag, NULL);

              g_free (link);
            }
          else
            {
              sit_text_buffer_insert_at_cursor (buffer, q0, -1);
              break;
            }
        }

      if (p[1])
        sit_text_buffer_insert_at_cursor (buffer, "\n", 1);
    }

  tag = sit_text_buffer_create_tag (buffer, NULL,
                                    "scale", PANGO_SCALE_SMALL,
                                    NULL);

  sit_text_buffer_get_start_iter (buffer, &start_iter);
  sit_text_buffer_get_end_iter (buffer, &end_iter);
  sit_text_buffer_apply_tag (buffer, tag, &start_iter, &end_iter);

  sit_text_buffer_set_enable_undo (buffer, FALSE);

  return buffer;
}

static void
add_credits_section (SitAboutDialog  *about,
                     SitGrid         *grid,
                     int             *row,
                     char            *title,
                     char           **people)
{
  SitWidget *label;
  char *markup;
  char **p;
  char *q0, *q1, *q2, *r1, *r2;

  if (people == NULL)
    return;

  markup = g_strdup_printf ("<span size=\"small\">%s</span>", title);
  label = sit_label_new (markup);
  sit_label_set_use_markup (SIT_LABEL (label), TRUE);
  g_free (markup);
  sit_widget_set_halign (label, SIT_ALIGN_END);
  sit_widget_set_valign (label, SIT_ALIGN_CENTER);
  sit_grid_attach (grid, label, 0, *row, 1, 1);

  for (p = people; *p; p++)
    {
      GString *str;

      str = g_string_new ("<span size=\"small\">");

      q0 = *p;
      while (*q0)
        {
          q1 = strchr (q0, '<');
          q2 = q1 ? strchr (q1, '>') : NULL;
          r1 = strstr (q0, "http://");
          r2 = strstr (q0, "https://");
          if (!r1 || (r1 && r2 && r2 < r1))
            r1 = r2;
          if (r1)
            {
              r2 = strpbrk (r1, " \n\t");
              if (!r2)
                r2 = strchr (r1, '\0');
            }
          else
            r2 = NULL;

          if (r1 && r2 && (!q1 || !q2 || (r1 < q1)))
            {
              q1 = r1;
              q2 = r2;
            }
          else if (q1 && (q1[1] == 'a' || q1[1] == 'A') && q1[2] == ' ')
            {
              /* if it is a <a> link leave it for the label to parse */
              q1 = NULL;
            }

          if (q1 && q2)
            {
              char *link;
              char *text;
              char *name;

              if (*q1 == '<')
                {
                  /* email */
                  char *escaped;

                  text = g_strstrip (g_strndup (q0, q1 - q0));
                  name = g_markup_escape_text (text, -1);
                  q1++;
                  link = g_strndup (q1, q2 - q1);
                  q2++;
                  escaped = g_uri_escape_string (link, NULL, FALSE);
                  g_string_append_printf (str,
                                          "<a href=\"mailto:%s\">%s</a>",
                                          escaped,
                                          name[0] ? name : link);
                  g_free (escaped);
                  g_free (link);
                  g_free (text);
                  g_free (name);
                }
              else
                {
                  /* uri */
                  text = g_strstrip (g_strndup (q0, q1 - q0));
                  name = g_markup_escape_text (text, -1);
                  link = g_strndup (q1, q2 - q1);
                  g_string_append_printf (str,
                                          "<a href=\"%s\">%s</a>",
                                          link,
                                          name[0] ? name : link);
                  g_free (link);
                  g_free (text);
                  g_free (name);
                }

              q0 = q2;
            }
          else
            {
              g_string_append (str, q0);
              break;
            }
        }
      g_string_append (str, "</span>");

      label = sit_label_new (str->str);
      sit_label_set_use_markup (SIT_LABEL (label), TRUE);
      sit_label_set_selectable (SIT_LABEL (label), TRUE);
      g_signal_connect_swapped (label, "activate-link",
                                G_CALLBACK (emit_activate_link), about);
      g_string_free (str, TRUE);
      sit_widget_set_halign (label, SIT_ALIGN_START);
      sit_widget_set_valign (label, SIT_ALIGN_CENTER);
      sit_grid_attach (grid, label, 1, *row, 1, 1);
      sit_widget_set_visible (label, TRUE);
      (*row)++;
    }

  /* skip one at the end */
  label = sit_label_new ("");
  sit_grid_attach (grid, label, 1, *row, 1, 1);
  (*row)++;
}

static void
populate_credits_page (SitAboutDialog *about)
{
  int row;

  row = 0;

  if (about->authors != NULL)
    add_credits_section (about, SIT_GRID (about->credits_grid), &row, _("Created by"), about->authors);

  if (about->documenters != NULL)
    add_credits_section (about, SIT_GRID (about->credits_grid), &row, _("Documented by"), about->documenters);

  /* Don't show an untranslated gettext msgid */
  if (about->translator_credits != NULL &&
      strcmp (about->translator_credits, "translator_credits") != 0 &&
      strcmp (about->translator_credits, "translator-credits") != 0)
    {
      char **translators;

      translators = g_strsplit (about->translator_credits, "\n", 0);
      add_credits_section (about, SIT_GRID (about->credits_grid), &row, _("Translated by"), translators);
      g_strfreev (translators);
    }

  if (about->artists != NULL)
    add_credits_section (about, SIT_GRID (about->credits_grid), &row, _("Design by"), about->artists);

  if (about->credit_sections != NULL)
    {
      GSList *cs;
      for (cs = about->credit_sections; cs != NULL; cs = cs->next)
	{
	  CreditSection *section = cs->data;
	  add_credits_section (about, SIT_GRID (about->credits_grid), &row, section->heading, section->people);
	}
    }
}

static void
populate_license_page (SitAboutDialog *about)
{
  SitTextBuffer *buffer;
  char *strings[2];

  sit_text_view_set_wrap_mode (SIT_TEXT_VIEW (about->license_view), about->wrap_license ? SIT_WRAP_WORD : SIT_WRAP_NONE);

  strings[0] = about->license;
  strings[1] = NULL;
  buffer = text_buffer_new (about, strings);
  sit_text_view_set_buffer (SIT_TEXT_VIEW (about->license_view), buffer);
  g_object_unref (buffer);
}

static void
populate_system_page (SitAboutDialog *about)
{
  SitTextBuffer *buffer;
  char *strings[2];

  strings[0] = about->system_information;
  strings[1] = NULL;
  buffer = text_buffer_new (about, strings);
  sit_text_view_set_buffer (SIT_TEXT_VIEW (about->system_view), buffer);
  g_object_unref (buffer);
}

/**
 * sit_about_dialog_new:
 *
 * Creates a new `SitAboutDialog`.
 *
 * Returns: a newly created `SitAboutDialog`
 */
SitWidget *
sit_about_dialog_new (void)
{
  return g_object_new (SIT_TYPE_ABOUT_DIALOG, NULL);
}

static gboolean
close_cb (SitAboutDialog *about,
          gpointer        user_data)
{
  sit_stack_set_visible_child_name (SIT_STACK (about->stack), "main");
  sit_widget_set_visible (SIT_WIDGET (about), FALSE);

  return TRUE;
}

/**
 * sit_show_about_dialog:
 * @parent: (nullable): the parent top-level window
 * @first_property_name: the name of the first property
 * @...: value of first property, followed by more pairs of property
 *   name and value, `NULL`-terminated
 *
 * A convenience function for showing an application’s about dialog.
 *
 * The constructed dialog is associated with the parent window and
 * reused for future invocations of this function.
 */
void
sit_show_about_dialog (SitWindow   *parent,
                       const char *first_property_name,
                       ...)
{
  static SitWidget *global_about_dialog = NULL;
  SitWidget *dialog = NULL;
  va_list var_args;

  if (parent)
    dialog = g_object_get_data (G_OBJECT (parent), "gtk-about-dialog");
  else
    dialog = global_about_dialog;

  if (!dialog)
    {
      dialog = sit_about_dialog_new ();
      sit_window_set_hide_on_close (SIT_WINDOW (dialog), TRUE);

      g_object_ref_sink (dialog);

      /* Hide the dialog on close request */
      g_signal_connect (dialog, "close-request",
                        G_CALLBACK (close_cb), NULL);

      va_start (var_args, first_property_name);
      g_object_set_valist (G_OBJECT (dialog), first_property_name, var_args);
      va_end (var_args);

      if (parent)
        {
          sit_window_set_modal (SIT_WINDOW (dialog), TRUE);
          sit_window_set_transient_for (SIT_WINDOW (dialog), parent);
          sit_window_set_destroy_with_parent (SIT_WINDOW (dialog), TRUE);
          g_object_set_data_full (G_OBJECT (parent),
                                  I_("gtk-about-dialog"),
                                  dialog, g_object_unref);
        }
      else
        global_about_dialog = dialog;

    }

  sit_window_present (SIT_WINDOW (dialog));
}

/**
 * sit_about_dialog_set_license_type:
 * @about: an about dialog
 * @license_type: the type of license
 *
 * Sets the license of the application showing the about dialog
 * from a list of known licenses.
 *
 * This function overrides the license set using
 * [method@Sit.AboutDialog.set_license].
 */
void
sit_about_dialog_set_license_type (SitAboutDialog *about,
                                   SitLicense      license_type)
{
  g_return_if_fail (SIT_IS_ABOUT_DIALOG (about));
  g_return_if_fail (license_type >= SIT_LICENSE_UNKNOWN &&
                    license_type < G_N_ELEMENTS (sit_license_info));

  if (about->license_type != license_type)
    {
      g_object_freeze_notify (G_OBJECT (about));

      about->license_type = license_type;

      sit_widget_set_visible (about->license_label, TRUE);
      /* custom licenses use the contents of the :license property */
      if (about->license_type != SIT_LICENSE_CUSTOM)
        {
          const char *name;
          const char *url;
          char *license_string;
          GString *str;

          name = _(sit_license_info[about->license_type].name);
          url = sit_license_info[about->license_type].url;
          if (url == NULL)
            url = about->website_url;

          str = g_string_sized_new (256);
          /* Translators: this is the license preamble; the string at the end
           * contains the name of the license as link text.
           */
          g_string_append_printf (str, _("This program comes with absolutely no warranty.\nSee the <a href=\"%s\">%s</a> for details."), url, name);

          g_free (about->license);
          about->license = g_string_free (str, FALSE);
          about->wrap_license = TRUE;

          license_string = g_strdup_printf ("<span size=\"small\">%s</span>",
                                            about->license);
          sit_label_set_markup (SIT_LABEL (about->license_label), license_string);
          g_free (license_string);

          g_object_notify_by_pspec (G_OBJECT (about), props[PROP_WRAP_LICENSE]);
          g_object_notify_by_pspec (G_OBJECT (about), props[PROP_LICENSE]);
        }

      update_license_button_visibility (about);

      g_object_notify_by_pspec (G_OBJECT (about), props[PROP_LICENSE_TYPE]);

      g_object_thaw_notify (G_OBJECT (about));
    }
}

/**
 * sit_about_dialog_get_license_type:
 * @about: an about dialog
 *
 * Retrieves the license type.
 *
 * Returns: a [enum@Sit.License] value
 */
SitLicense
sit_about_dialog_get_license_type (SitAboutDialog *about)
{
  g_return_val_if_fail (SIT_IS_ABOUT_DIALOG (about), SIT_LICENSE_UNKNOWN);

  return about->license_type;
}

/**
 * sit_about_dialog_add_credit_section:
 * @about: an about dialog
 * @section_name: The name of the section
 * @people: (array zero-terminated=1): the people who belong to that section
 *
 * Creates a new section in the "Credits" page.
 */
void
sit_about_dialog_add_credit_section (SitAboutDialog  *about,
                                     const char      *section_name,
                                     const char     **people)
{
  CreditSection *new_entry;

  g_return_if_fail (SIT_IS_ABOUT_DIALOG (about));
  g_return_if_fail (section_name != NULL);
  g_return_if_fail (people != NULL);

  new_entry = g_new (CreditSection, 1);
  new_entry->heading = g_strdup ((char *)section_name);
  new_entry->people = g_strdupv ((char **)people);

  about->credit_sections = g_slist_append (about->credit_sections, new_entry);
  update_credits_button_visibility (about);
}
