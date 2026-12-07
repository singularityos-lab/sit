/* sitatspicontext.c: AT-SPI SitATContext implementation
 *
 * Copyright 2020  GNOME Foundation
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see <http://www.gnu.org/licenses/>.
 */

#include "config.h"

#include "sitatspicontextprivate.h"

#include "sitaccessibleprivate.h"
#include "sitaccessibletextprivate.h"

#include "sitatspiactionprivate.h"
#include "sitatspieditabletextprivate.h"
#include "sitatspiprivate.h"
#include "sitatspirootprivate.h"
#include "sitatspiselectionprivate.h"
#include "sitatspisocketprivate.h"
#include "sitatspitextprivate.h"
#include "sitatspiutilsprivate.h"
#include "sitatspivalueprivate.h"
#include "sitatspicomponentprivate.h"
#include "sitatspihypertextprivate.h"
#include "sitatspihyperlinkprivate.h"
#include "a11y/atspi/atspi-accessible.h"
#include "a11y/atspi/atspi-action.h"
#include "a11y/atspi/atspi-editabletext.h"
#include "a11y/atspi/atspi-text.h"
#include "a11y/atspi/atspi-value.h"
#include "a11y/atspi/atspi-selection.h"
#include "a11y/atspi/atspi-component.h"
#include "a11y/atspi/atspi-hyperlink.h"
#include "a11y/atspi/atspi-hypertext.h"

#include "sitdebug.h"
#include "sitprivate.h"
#include "siteditable.h"
#include "sitentryprivate.h"
#include "sitroot.h"
#include "sitstack.h"
#include "sittextview.h"
#include "sittypebuiltins.h"
#include "sitwindow.h"
#include "sitlabel.h"

#include <gio/gio.h>

#include <locale.h>

#if defined(GDK_WINDOWING_WAYLAND)
# include <gdk/wayland/gdkwaylanddisplay.h>
#endif
#if defined(GDK_WINDOWING_X11)
# include <gdk/x11/gdkx11display.h>
# include <gdk/x11/gdkx11property.h>
#endif

/* We create a SitAtSpiContext object for (almost) every widget.
 *
 * Each context implements a number of Atspi interfaces on a D-Bus
 * object. The context objects are connected into a tree by the
 * Parent property and GetChildAtIndex method of the Accessible
 * interface.
 *
 * The tree is an almost perfect mirror image of the widget tree,
 * with a few notable exceptions:
 *
 * - We don't create contexts for the SitText widgets inside
 *   entry wrappers, since the Text functionality is represented
 *   on the entry contexts.
 *
 * - We insert non-widget backed context objects for each page
 *   of a stack. The main purpose of these extra context is to
 *   hold the TAB_PANEL role and be the target of the CONTROLS
 *   relation with their corresponding tabs (in the stack
 *   switcher or notebook).
 *
 * These are the exceptions implemented by GTK itself, but note that application
 * developers can customize the accessibility tree by implementing the
 * [iface@Sit.Accessible] interface in any way they choose.
 */

struct _SitAtSpiContext
{
  SitATContext parent_instance;

  /* The root object, used as a entry point */
  SitAtSpiRoot *root;

  /* The object path of the ATContext on the bus */
  char *context_path;

  /* Just a pointer; the connection is owned by the SitAtSpiRoot
   * associated to the SitATContext
   */
  GDBusConnection *connection;

  /* Accerciser refuses to work unless we implement a GetInterface
   * call that returns a list of all implemented interfaces. We
   * collect the answer here.
   */
  GVariant *interfaces;

  guint registration_ids[20];
  guint n_registered_objects;
};

G_DEFINE_TYPE (SitAtSpiContext, sit_at_spi_context, SIT_TYPE_AT_CONTEXT)

/* {{{ State handling */
static void
set_atspi_state (guint64        *states,
                 AtspiStateType  state)
{
  *states |= (G_GUINT64_CONSTANT (1) << state);
}

static void
unset_atspi_state (guint64        *states,
                   AtspiStateType  state)
{
  *states &= ~(G_GUINT64_CONSTANT (1) << state);
}

static void
collect_states (SitAtSpiContext    *self,
                GVariantBuilder *builder)
{
  SitATContext *ctx = SIT_AT_CONTEXT (self);
  SitAccessibleValue *value;
  SitAccessible *accessible;
  guint64 states = 0;

  accessible = sit_at_context_get_accessible (ctx);

  set_atspi_state (&states, ATSPI_STATE_VISIBLE);
  set_atspi_state (&states, ATSPI_STATE_SHOWING);

  if (sit_accessible_get_platform_state (accessible, SIT_ACCESSIBLE_PLATFORM_STATE_ACTIVE))
    set_atspi_state (&states, ATSPI_STATE_ACTIVE);

  if (ctx->accessible_role == SIT_ACCESSIBLE_ROLE_TEXT_BOX ||
      ctx->accessible_role == SIT_ACCESSIBLE_ROLE_SEARCH_BOX ||
      ctx->accessible_role == SIT_ACCESSIBLE_ROLE_SPIN_BUTTON)
    set_atspi_state (&states, ATSPI_STATE_EDITABLE);

  if (sit_at_context_has_accessible_property (ctx, SIT_ACCESSIBLE_PROPERTY_READ_ONLY))
    {
      value = sit_at_context_get_accessible_property (ctx, SIT_ACCESSIBLE_PROPERTY_READ_ONLY);
      if (sit_boolean_accessible_value_get (value))
        {
          set_atspi_state (&states, ATSPI_STATE_READ_ONLY);
          unset_atspi_state (&states, ATSPI_STATE_EDITABLE);
        }
    }

  if (sit_accessible_get_platform_state (accessible, SIT_ACCESSIBLE_PLATFORM_STATE_FOCUSABLE))
    set_atspi_state (&states, ATSPI_STATE_FOCUSABLE);

  if (sit_accessible_get_platform_state (accessible, SIT_ACCESSIBLE_PLATFORM_STATE_FOCUSED))
    set_atspi_state (&states, ATSPI_STATE_FOCUSED);

  if (sit_at_context_has_accessible_property (ctx, SIT_ACCESSIBLE_PROPERTY_ORIENTATION))
    {
      value = sit_at_context_get_accessible_property (ctx, SIT_ACCESSIBLE_PROPERTY_ORIENTATION);
      if (sit_orientation_accessible_value_get (value) == SIT_ORIENTATION_HORIZONTAL)
        set_atspi_state (&states, ATSPI_STATE_HORIZONTAL);
      else
        set_atspi_state (&states, ATSPI_STATE_VERTICAL);
    }

  if (sit_at_context_has_accessible_property (ctx, SIT_ACCESSIBLE_PROPERTY_MODAL))
    {
      value = sit_at_context_get_accessible_property (ctx, SIT_ACCESSIBLE_PROPERTY_MODAL);
      if (sit_boolean_accessible_value_get (value))
        set_atspi_state (&states, ATSPI_STATE_MODAL);
    }

  if (sit_at_context_has_accessible_property (ctx, SIT_ACCESSIBLE_PROPERTY_MULTI_LINE))
    {
      value = sit_at_context_get_accessible_property (ctx, SIT_ACCESSIBLE_PROPERTY_MULTI_LINE);
      if (sit_boolean_accessible_value_get (value))
        set_atspi_state (&states, ATSPI_STATE_MULTI_LINE);
    }

  if (sit_at_context_has_accessible_state (ctx, SIT_ACCESSIBLE_STATE_BUSY))
    {
      value = sit_at_context_get_accessible_state (ctx, SIT_ACCESSIBLE_STATE_BUSY);
      if (sit_boolean_accessible_value_get (value))
        set_atspi_state (&states, ATSPI_STATE_BUSY);
    }

  if (sit_at_context_has_accessible_state (ctx, SIT_ACCESSIBLE_STATE_CHECKED))
    {
      set_atspi_state (&states, ATSPI_STATE_CHECKABLE);
      value = sit_at_context_get_accessible_state (ctx, SIT_ACCESSIBLE_STATE_CHECKED);
      switch (sit_tristate_accessible_value_get (value))
        {
        case SIT_ACCESSIBLE_TRISTATE_TRUE:
          set_atspi_state (&states, ATSPI_STATE_CHECKED);
          break;
        case SIT_ACCESSIBLE_TRISTATE_MIXED:
          set_atspi_state (&states, ATSPI_STATE_INDETERMINATE);
          break;
        case SIT_ACCESSIBLE_TRISTATE_FALSE:
        default:
          break;
        }
    }

  if (sit_at_context_has_accessible_state (ctx, SIT_ACCESSIBLE_STATE_DISABLED))
    {
      value = sit_at_context_get_accessible_state (ctx, SIT_ACCESSIBLE_STATE_DISABLED);
      if (!sit_boolean_accessible_value_get (value))
        set_atspi_state (&states, ATSPI_STATE_SENSITIVE);
    }
  else
    set_atspi_state (&states, ATSPI_STATE_SENSITIVE);

  if (sit_at_context_has_accessible_state (ctx, SIT_ACCESSIBLE_STATE_EXPANDED))
    {
      value = sit_at_context_get_accessible_state (ctx, SIT_ACCESSIBLE_STATE_EXPANDED);
      if (value->value_class->type == SIT_ACCESSIBLE_VALUE_TYPE_BOOLEAN)
        {
          set_atspi_state (&states, ATSPI_STATE_EXPANDABLE);
          if (sit_boolean_accessible_value_get (value))
            set_atspi_state (&states, ATSPI_STATE_EXPANDED);
        }
    }

  if (sit_at_context_has_accessible_state (ctx, SIT_ACCESSIBLE_STATE_INVALID))
    {
      value = sit_at_context_get_accessible_state (ctx, SIT_ACCESSIBLE_STATE_INVALID);
      switch (sit_invalid_accessible_value_get (value))
        {
        case SIT_ACCESSIBLE_INVALID_TRUE:
        case SIT_ACCESSIBLE_INVALID_GRAMMAR:
        case SIT_ACCESSIBLE_INVALID_SPELLING:
          set_atspi_state (&states, ATSPI_STATE_INVALID_ENTRY);
          break;
        case SIT_ACCESSIBLE_INVALID_FALSE:
        default:
          break;
        }
    }

  if (sit_at_context_has_accessible_state (ctx, SIT_ACCESSIBLE_STATE_PRESSED))
    {
      value = sit_at_context_get_accessible_state (ctx, SIT_ACCESSIBLE_STATE_PRESSED);
      switch (sit_tristate_accessible_value_get (value))
        {
        case SIT_ACCESSIBLE_TRISTATE_TRUE:
          set_atspi_state (&states, ATSPI_STATE_PRESSED);
          break;
        case SIT_ACCESSIBLE_TRISTATE_MIXED:
          set_atspi_state (&states, ATSPI_STATE_INDETERMINATE);
          break;
        case SIT_ACCESSIBLE_TRISTATE_FALSE:
        default:
          break;
        }
    }

  if (sit_at_context_has_accessible_state (ctx, SIT_ACCESSIBLE_STATE_SELECTED))
    {
      value = sit_at_context_get_accessible_state (ctx, SIT_ACCESSIBLE_STATE_SELECTED);
      if (value->value_class->type == SIT_ACCESSIBLE_VALUE_TYPE_BOOLEAN)
        {
          set_atspi_state (&states, ATSPI_STATE_SELECTABLE);
          if (sit_boolean_accessible_value_get (value))
            set_atspi_state (&states, ATSPI_STATE_SELECTED);
        }
    }

  if (sit_at_context_has_accessible_state (ctx, SIT_ACCESSIBLE_STATE_VISITED))
    {
      value = sit_at_context_get_accessible_state (ctx, SIT_ACCESSIBLE_STATE_VISITED);
      if (value->value_class->type == SIT_ACCESSIBLE_VALUE_TYPE_BOOLEAN)
        {
          if (sit_boolean_accessible_value_get (value))
            set_atspi_state (&states, ATSPI_STATE_VISITED);
        }
    }

  if (sit_at_context_has_accessible_property (ctx, SIT_ACCESSIBLE_PROPERTY_REQUIRED))
    {
      value = sit_at_context_get_accessible_property (ctx, SIT_ACCESSIBLE_PROPERTY_REQUIRED);
      if (sit_boolean_accessible_value_get (value))
        set_atspi_state (&states, ATSPI_STATE_REQUIRED);
    }

  if (sit_at_context_has_accessible_property (ctx, SIT_ACCESSIBLE_PROPERTY_MULTI_SELECTABLE))
    {
      value = sit_at_context_get_accessible_property (ctx, SIT_ACCESSIBLE_PROPERTY_MULTI_SELECTABLE);
      if (sit_boolean_accessible_value_get (value))
        set_atspi_state (&states, ATSPI_STATE_MULTISELECTABLE);
    }

  if (sit_at_context_has_accessible_property (ctx, SIT_ACCESSIBLE_PROPERTY_HAS_POPUP))
    {
      value = sit_at_context_get_accessible_property (ctx, SIT_ACCESSIBLE_PROPERTY_HAS_POPUP);
      if (sit_boolean_accessible_value_get (value))
        set_atspi_state (&states, ATSPI_STATE_HAS_POPUP);
    }

  if (sit_at_context_has_accessible_property (ctx, SIT_ACCESSIBLE_PROPERTY_AUTOCOMPLETE))
    {
      value = sit_at_context_get_accessible_property (ctx, SIT_ACCESSIBLE_PROPERTY_AUTOCOMPLETE);
      if (sit_autocomplete_accessible_value_get (value) != SIT_ACCESSIBLE_AUTOCOMPLETE_NONE)
        set_atspi_state (&states, ATSPI_STATE_SUPPORTS_AUTOCOMPLETION);
    }

  g_variant_builder_add (builder, "u", (guint32) (states & 0xffffffff));
  g_variant_builder_add (builder, "u", (guint32) (states >> 32));
}
/* }}} */
/* {{{ Relation handling */
static void
collect_relations (SitAtSpiContext *self,
                   GVariantBuilder *builder)
{
  SitATContext *ctx = SIT_AT_CONTEXT (self);
  struct {
    SitAccessibleRelation r;
    AtspiRelationType s;
  } map[] = {
    { SIT_ACCESSIBLE_RELATION_LABELLED_BY, ATSPI_RELATION_LABELLED_BY },
    { SIT_ACCESSIBLE_RELATION_LABEL_FOR, ATSPI_RELATION_LABEL_FOR },
    { SIT_ACCESSIBLE_RELATION_CONTROLS, ATSPI_RELATION_CONTROLLER_FOR },
    { SIT_ACCESSIBLE_RELATION_CONTROLLED_BY, ATSPI_RELATION_CONTROLLED_BY },
    { SIT_ACCESSIBLE_RELATION_DESCRIBED_BY, ATSPI_RELATION_DESCRIBED_BY },
    { SIT_ACCESSIBLE_RELATION_DESCRIPTION_FOR, ATSPI_RELATION_DESCRIPTION_FOR },
    { SIT_ACCESSIBLE_RELATION_DETAILS, ATSPI_RELATION_DETAILS },
    { SIT_ACCESSIBLE_RELATION_DETAILS, ATSPI_RELATION_DETAILS },
    { SIT_ACCESSIBLE_RELATION_DETAILS_FOR, ATSPI_RELATION_DETAILS_FOR },
    { SIT_ACCESSIBLE_RELATION_ERROR_MESSAGE, ATSPI_RELATION_ERROR_MESSAGE},
    { SIT_ACCESSIBLE_RELATION_ERROR_MESSAGE_FOR, ATSPI_RELATION_ERROR_FOR},
    { SIT_ACCESSIBLE_RELATION_FLOW_TO, ATSPI_RELATION_FLOWS_TO},
    { SIT_ACCESSIBLE_RELATION_FLOW_FROM, ATSPI_RELATION_FLOWS_FROM},
  };
  SitAccessibleValue *value;
  GList *list, *l;
  int i;

  for (i = 0; i < G_N_ELEMENTS (map); i++)
    {
      if (!sit_at_context_has_accessible_relation (ctx, map[i].r))
        continue;

      GVariantBuilder b = G_VARIANT_BUILDER_INIT (G_VARIANT_TYPE ("a(so)"));

      value = sit_at_context_get_accessible_relation (ctx, map[i].r);
      list = sit_reference_list_accessible_value_get (value);

      for (l = list; l; l = l->next)
        {
          SitATContext *target_ctx =
            sit_accessible_get_at_context (SIT_ACCESSIBLE (l->data));

          /* Realize the ATContext of the target, so we can ask for its ref */
          sit_at_context_realize (target_ctx);

          g_variant_builder_add (&b, "@(so)",
                                 sit_at_spi_context_to_ref (SIT_AT_SPI_CONTEXT (target_ctx)));

          g_object_unref (target_ctx);
        }

      g_variant_builder_add (builder, "(ua(so))", map[i].s, &b);
    }
}
/* }}} */
/* {{{ Accessible implementation */
static int
get_index_in (SitAccessible *parent,
              SitAccessible *child)
{
  if (parent == NULL)
    return -1;

  guint res = 0;
  SitAccessible *candidate;
  for (candidate = sit_accessible_get_first_accessible_child (parent);
       candidate != NULL;
       candidate = sit_accessible_get_next_accessible_sibling (candidate))
    {
      g_object_unref (candidate);

      if (candidate == child)
        return res;

      if (!sit_accessible_should_present (candidate))
        continue;

      res++;
    }

  return -1;
}

static int
get_index_in_parent (SitAccessible *accessible)
{
  SitAccessible *parent = sit_accessible_get_accessible_parent (accessible);

  if (parent != NULL)
    {
      int res = get_index_in (parent, accessible);

      g_object_unref (parent);

      return res;
    }

  return -1;
}

static int
get_index_in_toplevels (SitWidget *widget)
{
  GListModel *toplevels = sit_window_get_toplevels ();
  guint n_toplevels = g_list_model_get_n_items (toplevels);
  SitWidget *window;
  int idx;

  idx = 0;
  for (guint i = 0; i < n_toplevels; i++)
    {
      window = g_list_model_get_item (toplevels, i);

      g_object_unref (window);

      if (window == widget)
        return idx;

      if (!sit_accessible_should_present (SIT_ACCESSIBLE (window)))
        continue;

      idx += 1;
    }

  return -1;
}

static GVariant *
get_parent_context_ref (SitAccessible *accessible)
{
  GVariant *res = NULL;
  SitAccessible *parent = sit_accessible_get_accessible_parent (accessible);

  if (parent == NULL)
    {
      SitATContext *context = sit_accessible_get_at_context (accessible);
      SitAtSpiContext *self = SIT_AT_SPI_CONTEXT (context);

      res = sit_at_spi_root_to_ref (self->root);

      g_object_unref (context);
    }
  else
    {
      SitATContext *parent_context = sit_accessible_get_at_context (parent);

      sit_at_context_realize (parent_context);

      res = sit_at_spi_context_to_ref (SIT_AT_SPI_CONTEXT (parent_context));

      g_object_unref (parent_context);
      g_object_unref (parent);
    }

  if (res == NULL)
    res = sit_at_spi_null_ref ();

  return res;
}

static void
handle_accessible_method (GDBusConnection       *connection,
                          const gchar           *sender,
                          const gchar           *object_path,
                          const gchar           *interface_name,
                          const gchar           *method_name,
                          GVariant              *parameters,
                          GDBusMethodInvocation *invocation,
                          gpointer               user_data)
{
  SitAtSpiContext *self = user_data;

  SIT_DEBUG (A11Y, "handling %s on %s", method_name, object_path);

  if (g_strcmp0 (method_name, "GetRole") == 0)
    {
      guint atspi_role = sit_atspi_role_for_context (SIT_AT_CONTEXT (self));

      g_dbus_method_invocation_return_value (invocation, g_variant_new ("(u)", atspi_role));
    }
  else if (g_strcmp0 (method_name, "GetRoleName") == 0)
    {
      SitAccessibleRole role = sit_at_context_get_accessible_role (SIT_AT_CONTEXT (self));
      const char *name = sit_accessible_role_to_name (role, NULL);
      g_dbus_method_invocation_return_value (invocation, g_variant_new ("(s)", name));
    }
  else if (g_strcmp0 (method_name, "GetLocalizedRoleName") == 0)
    {
      SitAccessibleRole role = sit_at_context_get_accessible_role (SIT_AT_CONTEXT (self));
      const char *name = sit_accessible_role_to_name (role, GETTEXT_PACKAGE);
      g_dbus_method_invocation_return_value (invocation, g_variant_new ("(s)", name));
    }
  else if (g_strcmp0 (method_name, "GetState") == 0)
    {
      GVariantBuilder builder = G_VARIANT_BUILDER_INIT (G_VARIANT_TYPE ("(au)"));

      g_variant_builder_open (&builder, G_VARIANT_TYPE ("au"));
      collect_states (self, &builder);
      g_variant_builder_close (&builder);

      g_dbus_method_invocation_return_value (invocation, g_variant_builder_end (&builder));
    }
  else if (g_strcmp0 (method_name, "GetAttributes") == 0)
    {
      GVariantBuilder builder = G_VARIANT_BUILDER_INIT (G_VARIANT_TYPE ("(a{ss})"));

      g_variant_builder_open (&builder, G_VARIANT_TYPE ("a{ss}"));
      g_variant_builder_add (&builder, "{ss}", "toolkit", "GTK");

      if (sit_at_context_has_accessible_property (SIT_AT_CONTEXT (self), SIT_ACCESSIBLE_PROPERTY_VALUE_TEXT))
        {
          SitAccessibleValue *value = sit_at_context_get_accessible_property (SIT_AT_CONTEXT (self),
                                                                              SIT_ACCESSIBLE_PROPERTY_VALUE_TEXT);
          g_variant_builder_add (&builder, "{ss}",
                                 "valuetext", sit_string_accessible_value_get (value));
        }

      if (sit_at_context_has_accessible_property (SIT_AT_CONTEXT (self), SIT_ACCESSIBLE_PROPERTY_LEVEL))
        {
          SitAccessibleValue *value = sit_at_context_get_accessible_property (SIT_AT_CONTEXT (self),
                                                                              SIT_ACCESSIBLE_PROPERTY_LEVEL);
          char *level = g_strdup_printf ("%d", sit_int_accessible_value_get (value));
          g_variant_builder_add (&builder, "{ss}", "level", level);
          g_free (level);
        }

      if (sit_at_context_has_accessible_property (SIT_AT_CONTEXT (self), SIT_ACCESSIBLE_PROPERTY_PLACEHOLDER))
        {
          SitAccessibleValue *value;

          value = sit_at_context_get_accessible_property (SIT_AT_CONTEXT (self), SIT_ACCESSIBLE_PROPERTY_PLACEHOLDER);

          g_variant_builder_add (&builder, "{ss}",
                                 "placeholder-text", sit_string_accessible_value_get (value));
        }

      if (sit_at_context_has_accessible_relation (SIT_AT_CONTEXT (self), SIT_ACCESSIBLE_RELATION_COL_INDEX_TEXT))
        {
          SitAccessibleValue *value = sit_at_context_get_accessible_relation (SIT_AT_CONTEXT (self),
                                                                              SIT_ACCESSIBLE_RELATION_COL_INDEX_TEXT);

          g_variant_builder_add (&builder, "{ss}",
                                 "colindextext", sit_string_accessible_value_get (value));
        }

      if (sit_at_context_has_accessible_relation (SIT_AT_CONTEXT (self), SIT_ACCESSIBLE_RELATION_ROW_INDEX_TEXT))
        {
          SitAccessibleValue *value = sit_at_context_get_accessible_relation (SIT_AT_CONTEXT (self),
                                                                              SIT_ACCESSIBLE_RELATION_ROW_INDEX_TEXT);

          g_variant_builder_add (&builder, "{ss}",
                                 "rowindextext", sit_string_accessible_value_get (value));
        }

      if (sit_at_context_has_accessible_relation (SIT_AT_CONTEXT (self), SIT_ACCESSIBLE_RELATION_POS_IN_SET))
        {
          SitAccessibleValue *value = sit_at_context_get_accessible_relation (SIT_AT_CONTEXT (self),
                                                                              SIT_ACCESSIBLE_RELATION_POS_IN_SET);

          char *pos = g_strdup_printf ("%d", sit_int_accessible_value_get (value));
          g_variant_builder_add (&builder, "{ss}", "posinset", pos);
          g_free (pos);
        }

      if (sit_at_context_has_accessible_relation (SIT_AT_CONTEXT (self), SIT_ACCESSIBLE_RELATION_SET_SIZE))
        {
          SitAccessibleValue *value = sit_at_context_get_accessible_relation (SIT_AT_CONTEXT (self),
                                                                              SIT_ACCESSIBLE_RELATION_SET_SIZE);

          char *size = g_strdup_printf ("%d", sit_int_accessible_value_get (value));
          g_variant_builder_add (&builder, "{ss}", "setsize", size);
          g_free (size);
        }

      if (sit_at_context_has_accessible_property (SIT_AT_CONTEXT (self), SIT_ACCESSIBLE_PROPERTY_KEY_SHORTCUTS) ||
          sit_at_context_has_accessible_relation (SIT_AT_CONTEXT (self), SIT_ACCESSIBLE_RELATION_LABELLED_BY))
        {
          SitAccessibleValue *value;
          GString *s;

          s = g_string_new ("");

          if (sit_at_context_has_accessible_property (SIT_AT_CONTEXT (self), SIT_ACCESSIBLE_PROPERTY_KEY_SHORTCUTS))
            {
              value = sit_at_context_get_accessible_property (SIT_AT_CONTEXT (self), SIT_ACCESSIBLE_PROPERTY_KEY_SHORTCUTS);
              g_string_append (s, sit_string_accessible_value_get (value));
            }

          if (sit_at_context_has_accessible_relation (SIT_AT_CONTEXT (self), SIT_ACCESSIBLE_RELATION_LABELLED_BY))
            {
              value = sit_at_context_get_accessible_relation (SIT_AT_CONTEXT (self), SIT_ACCESSIBLE_RELATION_LABELLED_BY);

              for (GList *l = sit_reference_list_accessible_value_get (value); l; l = l->next)
                {
                  SitAccessible *accessible = l->data;
                  if (SIT_IS_LABEL (accessible))
                    {
                      guint keyval = sit_label_get_mnemonic_keyval (SIT_LABEL (accessible));
                      if (keyval != GDK_KEY_VoidSymbol)
                        {
                          if (s->len > 0)
                            g_string_append_c (s, ' ');
                          g_string_append (s, "Alt+");
                          g_string_append (s, gdk_keyval_name (gdk_keyval_to_lower (keyval)));
                        }
                    }
                }
            }

          g_variant_builder_add (&builder, "{ss}", "keyshortcuts", s->str);
          g_string_free (s, TRUE);
        }

      g_variant_builder_close (&builder);

      g_dbus_method_invocation_return_value (invocation, g_variant_builder_end (&builder));
    }
  else if (g_strcmp0 (method_name, "GetApplication") == 0)
    {
      g_dbus_method_invocation_return_value (invocation,
                                             g_variant_new ("(@(so))", sit_at_spi_root_to_ref (self->root)));
    }
  else if (g_strcmp0 (method_name, "GetChildAtIndex") == 0)
    {
      SitATContext *context = NULL;
      SitAccessible *accessible;
      SitAccessible *child = NULL;
      int idx, presentable_idx;

      g_variant_get (parameters, "(i)", &idx);

      accessible = sit_at_context_get_accessible (SIT_AT_CONTEXT (self));

      if (SIT_IS_AT_SPI_SOCKET (accessible))
        {
          SitAtSpiSocket *socket = SIT_AT_SPI_SOCKET (accessible);
          GVariant *ref = sit_at_spi_socket_to_ref (socket);

          g_dbus_method_invocation_return_value (invocation, g_variant_new ("(@(so))", ref));
          return;
        }

      presentable_idx = 0;

      for (child = sit_accessible_get_first_accessible_child (accessible);
           child != NULL;
           child = sit_accessible_get_next_accessible_sibling (child))
        {
          g_object_unref (child);

          if (!sit_accessible_should_present (child))
            continue;

          if (presentable_idx == idx)
            break;

          presentable_idx += 1;
        }

      if (child != NULL)
        context = sit_accessible_get_at_context (child);

      if (context == NULL)
        {
          g_dbus_method_invocation_return_error (invocation,
                                                 G_IO_ERROR,
                                                 G_IO_ERROR_INVALID_ARGUMENT,
                                                 "No child with index %d", idx);
          return;
        }

      /* Realize the child ATContext in order to get its ref */
      sit_at_context_realize (context);

      GVariant *ref = sit_at_spi_context_to_ref (SIT_AT_SPI_CONTEXT (context));
      g_dbus_method_invocation_return_value (invocation, g_variant_new ("(@(so))", ref));

      g_object_unref (context);
    }
  else if (g_strcmp0 (method_name, "GetChildren") == 0)
    {
      GVariantBuilder builder = G_VARIANT_BUILDER_INIT (G_VARIANT_TYPE ("a(so)"));

      SitAccessible *accessible = sit_at_context_get_accessible (SIT_AT_CONTEXT (self));
      SitAccessible *child = NULL;

      if (SIT_IS_AT_SPI_SOCKET (accessible))
        {
          SitAtSpiSocket *socket = SIT_AT_SPI_SOCKET (accessible);
          GVariant *ref = sit_at_spi_socket_to_ref (socket);
          g_variant_builder_add (&builder, "@(so)", ref);
        }

      for (child = sit_accessible_get_first_accessible_child (accessible);
           child != NULL;
           child = sit_accessible_get_next_accessible_sibling (child))
        {
          g_object_unref (child);

          if (!sit_accessible_should_present (child))
            continue;

          SitATContext *context = sit_accessible_get_at_context (child);

          /* Realize the child ATContext in order to get its ref */
          sit_at_context_realize (context);

          GVariant *ref = sit_at_spi_context_to_ref (SIT_AT_SPI_CONTEXT (context));

          if (ref != NULL)
            g_variant_builder_add (&builder, "@(so)", ref);

          g_object_unref (context);
        }

      g_dbus_method_invocation_return_value (invocation, g_variant_new ("(a(so))", &builder));
    }
  else if (g_strcmp0 (method_name, "GetIndexInParent") == 0)
    {
      int idx = sit_at_spi_context_get_index_in_parent (self);

      if (idx == -1)
        g_dbus_method_invocation_return_error (invocation, G_DBUS_ERROR, G_DBUS_ERROR_FAILED, "Not found");
      else
        g_dbus_method_invocation_return_value (invocation, g_variant_new ("(i)", idx));
    }
  else if (g_strcmp0 (method_name, "GetRelationSet") == 0)
    {
      GVariantBuilder builder = G_VARIANT_BUILDER_INIT (G_VARIANT_TYPE ("a(ua(so))"));
      collect_relations (self, &builder);
      g_dbus_method_invocation_return_value (invocation, g_variant_new ("(a(ua(so)))", &builder));
    }
  else if (g_strcmp0 (method_name, "GetInterfaces") == 0)
    {
      g_dbus_method_invocation_return_value (invocation, g_variant_new ("(@as)", self->interfaces));
    }

}

static GVariant *
handle_accessible_get_property (GDBusConnection       *connection,
                                const gchar           *sender,
                                const gchar           *object_path,
                                const gchar           *interface_name,
                                const gchar           *property_name,
                                GError               **error,
                                gpointer               user_data)
{
  SitAtSpiContext *self = user_data;
  GVariant *res = NULL;

  SitAccessible *accessible = sit_at_context_get_accessible (SIT_AT_CONTEXT (self));

  SIT_DEBUG (A11Y, "handling GetProperty %s on %s", property_name, object_path);

  if (g_strcmp0 (property_name, "Name") == 0)
    {
      char *label = sit_at_context_get_name (SIT_AT_CONTEXT (self));
      res = g_variant_new_string (label ? label : "");
      g_free (label);
    }
  else if (g_strcmp0 (property_name, "Description") == 0)
    {
      char *label = sit_at_context_get_description (SIT_AT_CONTEXT (self));
      res = g_variant_new_string (label ? label : "");
      g_free (label);
    }
  else if (g_strcmp0 (property_name, "Locale") == 0)
    res = g_variant_new_string (setlocale (LC_MESSAGES, NULL));
  else if (g_strcmp0 (property_name, "AccessibleId") == 0)
    {
      char *id = sit_accessible_get_accessible_id (accessible);
      if (id)
        res = g_variant_new_take_string (id);
      else
        res = g_variant_new_string ("");
    }
  else if (g_strcmp0 (property_name, "Parent") == 0)
    res = get_parent_context_ref (accessible);
  else if (g_strcmp0 (property_name, "ChildCount") == 0)
    res = g_variant_new_int32 (sit_at_spi_context_get_child_count (self));
  else if (g_strcmp0 (property_name, "HelpText") == 0)
    {
      if (sit_at_context_has_accessible_property (SIT_AT_CONTEXT (self), SIT_ACCESSIBLE_PROPERTY_HELP_TEXT))
        {
          SitAccessibleValue *value = sit_at_context_get_accessible_property (SIT_AT_CONTEXT (self), SIT_ACCESSIBLE_PROPERTY_HELP_TEXT);
          res = g_variant_new_string (sit_string_accessible_value_get (value));
        }
      else
        res = g_variant_new_string ("");
    }
  else
    g_set_error (error, G_IO_ERROR, G_IO_ERROR_NOT_SUPPORTED,
                 "Unknown property '%s'", property_name);

  return res;
}

static const GDBusInterfaceVTable accessible_vtable = {
  handle_accessible_method,
  handle_accessible_get_property,
  NULL,
};
/* }}} */
/* {{{ Change notification */
static void
emit_text_changed (SitAtSpiContext *self,
                   const char      *kind,
                   int              start,
                   int              end,
                   const char      *text)
{
  if (self->connection == NULL || !sit_at_spi_root_has_event_listeners (self->root))
    return;

  g_dbus_connection_emit_signal (self->connection,
                                 NULL,
                                 self->context_path,
                                 "org.a11y.atspi.Event.Object",
                                 "TextChanged",
                                 g_variant_new ("(siiva{sv})",
                                                kind, start, end,
                                                g_variant_new_string (text),
                                                NULL),
                                 NULL);
}

static void
emit_text_selection_changed (SitAtSpiContext *self,
                             const char      *kind,
                             int              cursor_position)
{
  if (self->connection == NULL || !sit_at_spi_root_has_event_listeners (self->root))
    return;

  if (strcmp (kind, "text-caret-moved") == 0)
    g_dbus_connection_emit_signal (self->connection,
                                   NULL,
                                   self->context_path,
                                   "org.a11y.atspi.Event.Object",
                                   "TextCaretMoved",
                                   g_variant_new ("(siiva{sv})",
                                                  "", cursor_position, 0, g_variant_new_int32 (0), NULL),
                                 NULL);
  else
    g_dbus_connection_emit_signal (self->connection,
                                   NULL,
                                   self->context_path,
                                   "org.a11y.atspi.Event.Object",
                                   "TextSelectionChanged",
                                   g_variant_new ("(siiva{sv})",
                                                  "", 0, 0, g_variant_new_string (""), NULL),
                                   NULL);
}

static void
emit_selection_changed (SitAtSpiContext *self,
                        const char      *kind)
{
  if (self->connection == NULL || !sit_at_spi_root_has_event_listeners (self->root))
    return;

  g_dbus_connection_emit_signal (self->connection,
                                 NULL,
                                 self->context_path,
                                 "org.a11y.atspi.Event.Object",
                                 "SelectionChanged",
                                 g_variant_new ("(siiva{sv})",
                                                "", 0, 0, g_variant_new_string (""), NULL),
                                 NULL);
}

static void
emit_state_changed (SitAtSpiContext *self,
                    const char      *name,
                    gboolean         enabled)
{
  if (self->connection == NULL || !sit_at_spi_root_has_event_listeners (self->root))
    return;

  g_dbus_connection_emit_signal (self->connection,
                                 NULL,
                                 self->context_path,
                                 "org.a11y.atspi.Event.Object",
                                 "StateChanged",
                                 g_variant_new ("(siiva{sv})",
                                                name, enabled, 0, g_variant_new_string ("0"), NULL),
                                 NULL);
}

static void
emit_defunct (SitAtSpiContext *self)
{
  if (self->connection == NULL || !sit_at_spi_root_has_event_listeners (self->root))
    return;

  g_dbus_connection_emit_signal (self->connection,
                                 NULL,
                                 self->context_path,
                                 "org.a11y.atspi.Event.Object",
                                 "StateChanged",
                                 g_variant_new ("(siiva{sv})", "defunct", TRUE, 0, g_variant_new_string ("0"), NULL),
                                 NULL);
}

static void
emit_property_changed (SitAtSpiContext *self,
                       const char      *name,
                       GVariant        *value)
{
  GVariant *value_owned = g_variant_ref_sink (value);

  if (self->connection != NULL && sit_at_spi_root_has_event_listeners (self->root))
    g_dbus_connection_emit_signal (self->connection,
                                   NULL,
                                   self->context_path,
                                   "org.a11y.atspi.Event.Object",
                                   "PropertyChange",
                                   g_variant_new ("(siiva{sv})",
                                                  name, 0, 0, value_owned, NULL),
                                   NULL);

  g_variant_unref (value_owned);
}

static void
emit_bounds_changed (SitAtSpiContext *self,
                     int              x,
                     int              y,
                     int              width,
                     int              height)
{
  if (self->connection == NULL || !sit_at_spi_root_has_event_listeners (self->root))
    return;

  g_dbus_connection_emit_signal (self->connection,
                                 NULL,
                                 self->context_path,
                                 "org.a11y.atspi.Event.Object",
                                 "BoundsChanged",
                                 g_variant_new ("(siiva{sv})",
                                                "", 0, 0, g_variant_new ("(iiii)", x, y, width, height), NULL),
                                 NULL);
}

static void
emit_children_changed (SitAtSpiContext         *self,
                       SitAtSpiContext         *child_context,
                       int                      idx,
                       SitAccessibleChildState  state)
{
  /* If we don't have a connection on either contexts, we cannot emit a signal */
  if (self->connection == NULL ||
      child_context->connection == NULL ||
      !sit_at_spi_root_has_event_listeners (self->root))
    return;

  GVariant *child_ref = sit_at_spi_context_to_ref (child_context);

  sit_at_spi_emit_children_changed (self->connection,
                                    self->context_path,
                                    state,
                                    idx,
                                    child_ref);
}

static void
emit_window_event (SitAtSpiContext *self,
                   const char      *event_type)
{
  if (self->connection == NULL || !sit_at_spi_root_has_event_listeners (self->root))
    return;

  g_dbus_connection_emit_signal (self->connection,
                                 NULL,
                                 self->context_path,
                                 "org.a11y.atspi.Event.Window",
                                 event_type,
                                 g_variant_new ("(siiva{sv})",
                                                "", 0, 0,
                                                g_variant_new_string("0"),
                                                NULL),
                                 NULL);
}

static void
sit_at_spi_context_state_change (SitATContext                *ctx,
                                 SitAccessibleStateChange     changed_states,
                                 SitAccessiblePropertyChange  changed_properties,
                                 SitAccessibleRelationChange  changed_relations,
                                 SitAccessibleAttributeSet   *states,
                                 SitAccessibleAttributeSet   *properties,
                                 SitAccessibleAttributeSet   *relations)
{
  SitAtSpiContext *self = SIT_AT_SPI_CONTEXT (ctx);
  SitAccessible *accessible = sit_at_context_get_accessible (ctx);
  SitAccessibleValue *value;

  if (SIT_IS_WIDGET (accessible) && !sit_widget_get_realized (SIT_WIDGET (accessible)))
    return;

  if (changed_states & SIT_ACCESSIBLE_STATE_CHANGE_HIDDEN)
    {
      SitAccessibleChildChange change;

      value = sit_accessible_attribute_set_get_value (states, SIT_ACCESSIBLE_STATE_HIDDEN);
      if (sit_boolean_accessible_value_get (value))
        change = SIT_ACCESSIBLE_CHILD_CHANGE_REMOVED;
      else
        change = SIT_ACCESSIBLE_CHILD_CHANGE_ADDED;

      if (SIT_IS_ROOT (accessible))
        {
          sit_at_spi_root_child_changed (self->root, change, accessible);
          emit_state_changed (self, "showing", sit_boolean_accessible_value_get (value));
          emit_state_changed (self, "visible", sit_boolean_accessible_value_get (value));
        }
      else
        {
          SitAccessible *parent =
            sit_accessible_get_accessible_parent (accessible);
          SitATContext *context =
            sit_accessible_get_at_context (parent);

          sit_at_context_child_changed (context, change, accessible);

          g_object_unref (context);
          g_object_unref (parent);
        }
    }

  if (changed_states & SIT_ACCESSIBLE_STATE_CHANGE_BUSY)
    {
      value = sit_accessible_attribute_set_get_value (states, SIT_ACCESSIBLE_STATE_BUSY);
      emit_state_changed (self, "busy", sit_boolean_accessible_value_get (value));
    }

  if (changed_states & SIT_ACCESSIBLE_STATE_CHANGE_CHECKED)
    {
      value = sit_accessible_attribute_set_get_value (states, SIT_ACCESSIBLE_STATE_CHECKED);

      if (value->value_class->type == SIT_ACCESSIBLE_VALUE_TYPE_TRISTATE)
        {
          switch (sit_tristate_accessible_value_get (value))
            {
            case SIT_ACCESSIBLE_TRISTATE_TRUE:
              emit_state_changed (self, "checked", TRUE);
              emit_state_changed (self, "indeterminate", FALSE);
              break;
            case SIT_ACCESSIBLE_TRISTATE_MIXED:
              emit_state_changed (self, "checked", FALSE);
              emit_state_changed (self, "indeterminate", TRUE);
              break;
            case SIT_ACCESSIBLE_TRISTATE_FALSE:
              emit_state_changed (self, "checked", FALSE);
              emit_state_changed (self, "indeterminate", FALSE);
              break;
            default:
              break;
            }
        }
      else
        {
          emit_state_changed (self, "checked", FALSE);
          emit_state_changed (self, "indeterminate", TRUE);
        }
    }

  if (changed_states & SIT_ACCESSIBLE_STATE_CHANGE_DISABLED)
    {
      value = sit_accessible_attribute_set_get_value (states, SIT_ACCESSIBLE_STATE_DISABLED);
      emit_state_changed (self, "sensitive", !sit_boolean_accessible_value_get (value));
    }

  if (changed_states & SIT_ACCESSIBLE_STATE_CHANGE_EXPANDED)
    {
      value = sit_accessible_attribute_set_get_value (states, SIT_ACCESSIBLE_STATE_EXPANDED);
      if (value->value_class->type == SIT_ACCESSIBLE_VALUE_TYPE_BOOLEAN)
        {
          emit_state_changed (self, "expandable", TRUE);
          emit_state_changed (self, "expanded",sit_boolean_accessible_value_get (value));
        }
      else
        {
          emit_state_changed (self, "expanded", FALSE);
          emit_state_changed (self, "expandable", FALSE);
        }
    }

  if (changed_states & SIT_ACCESSIBLE_STATE_CHANGE_INVALID)
    {
      value = sit_accessible_attribute_set_get_value (states, SIT_ACCESSIBLE_STATE_INVALID);
      switch (sit_invalid_accessible_value_get (value))
        {
        case SIT_ACCESSIBLE_INVALID_TRUE:
        case SIT_ACCESSIBLE_INVALID_GRAMMAR:
        case SIT_ACCESSIBLE_INVALID_SPELLING:
          emit_state_changed (self, "invalid-entry", TRUE);
          break;
        case SIT_ACCESSIBLE_INVALID_FALSE:
          emit_state_changed (self, "invalid-entry", FALSE);
          break;
        default:
          break;
        }
    }

  if (changed_states & SIT_ACCESSIBLE_STATE_CHANGE_PRESSED)
    {
      value = sit_accessible_attribute_set_get_value (states, SIT_ACCESSIBLE_STATE_PRESSED);

      if (value->value_class->type == SIT_ACCESSIBLE_VALUE_TYPE_TRISTATE)
        {
          switch (sit_tristate_accessible_value_get (value))
            {
            case SIT_ACCESSIBLE_TRISTATE_TRUE:
              emit_state_changed (self, "pressed", TRUE);
              emit_state_changed (self, "indeterminate", FALSE);
              break;
            case SIT_ACCESSIBLE_TRISTATE_MIXED:
              emit_state_changed (self, "pressed", FALSE);
              emit_state_changed (self, "indeterminate", TRUE);
              break;
            case SIT_ACCESSIBLE_TRISTATE_FALSE:
              emit_state_changed (self, "pressed", FALSE);
              emit_state_changed (self, "indeterminate", FALSE);
              break;
            default:
              break;
            }
        }
      else
        {
          emit_state_changed (self, "pressed", FALSE);
          emit_state_changed (self, "indeterminate", TRUE);
        }
    }

  if (changed_states & SIT_ACCESSIBLE_STATE_CHANGE_SELECTED)
    {
      value = sit_accessible_attribute_set_get_value (states, SIT_ACCESSIBLE_STATE_SELECTED);
      if (value->value_class->type == SIT_ACCESSIBLE_VALUE_TYPE_BOOLEAN)
        {
          emit_state_changed (self, "selectable", TRUE);
          emit_state_changed (self, "selected",sit_boolean_accessible_value_get (value));
        }
      else
        emit_state_changed (self, "selectable", FALSE);
    }

  if (changed_states & SIT_ACCESSIBLE_STATE_CHANGE_VISITED)
    {
      value = sit_accessible_attribute_set_get_value (states, SIT_ACCESSIBLE_STATE_VISITED);
      if (value->value_class->type == SIT_ACCESSIBLE_VALUE_TYPE_BOOLEAN)
        {
          emit_state_changed (self, "visited",sit_boolean_accessible_value_get (value));
        }
    }

  if (changed_properties & SIT_ACCESSIBLE_PROPERTY_CHANGE_READ_ONLY)
    {
      gboolean readonly;

      value = sit_accessible_attribute_set_get_value (properties, SIT_ACCESSIBLE_PROPERTY_READ_ONLY);
      readonly = sit_boolean_accessible_value_get (value);

      emit_state_changed (self, "read-only", readonly);
      if (ctx->accessible_role == SIT_ACCESSIBLE_ROLE_TEXT_BOX)
        emit_state_changed (self, "editable", !readonly);
    }

  if (changed_properties & SIT_ACCESSIBLE_PROPERTY_CHANGE_ORIENTATION)
    {
      value = sit_accessible_attribute_set_get_value (properties, SIT_ACCESSIBLE_PROPERTY_ORIENTATION);
      if (sit_orientation_accessible_value_get (value) == SIT_ORIENTATION_HORIZONTAL)
        {
          emit_state_changed (self, "horizontal", TRUE);
          emit_state_changed (self, "vertical", FALSE);
        }
      else
        {
          emit_state_changed (self, "horizontal", FALSE);
          emit_state_changed (self, "vertical", TRUE);
        }
    }

  if (changed_properties & SIT_ACCESSIBLE_PROPERTY_CHANGE_MODAL)
    {
      value = sit_accessible_attribute_set_get_value (properties, SIT_ACCESSIBLE_PROPERTY_MODAL);
      emit_state_changed (self, "modal", sit_boolean_accessible_value_get (value));
    }

  if (changed_properties & SIT_ACCESSIBLE_PROPERTY_CHANGE_MULTI_LINE)
    {
      value = sit_accessible_attribute_set_get_value (properties, SIT_ACCESSIBLE_PROPERTY_MULTI_LINE);
      emit_state_changed (self, "multi-line", sit_boolean_accessible_value_get (value));
    }

  if (changed_properties & SIT_ACCESSIBLE_PROPERTY_CHANGE_LABEL)
    {
      char *label = sit_at_context_get_name (SIT_AT_CONTEXT (self));
      GVariant *v = g_variant_new_take_string (label);
      emit_property_changed (self, "accessible-name", v);
    }

  if (changed_properties & SIT_ACCESSIBLE_PROPERTY_CHANGE_DESCRIPTION)
    {
      char *label = sit_at_context_get_description (SIT_AT_CONTEXT (self));
      GVariant *v = g_variant_new_take_string (label);
      emit_property_changed (self, "accessible-description", v);
    }

  if (changed_properties & SIT_ACCESSIBLE_PROPERTY_CHANGE_VALUE_NOW)
    {
      value = sit_accessible_attribute_set_get_value (properties, SIT_ACCESSIBLE_PROPERTY_VALUE_NOW);
      emit_property_changed (self,
                             "accessible-value",
                             g_variant_new_double (sit_number_accessible_value_get (value)));
    }

  if (changed_properties & SIT_ACCESSIBLE_PROPERTY_CHANGE_HELP_TEXT)
    {
      value = sit_accessible_attribute_set_get_value (properties, SIT_ACCESSIBLE_PROPERTY_HELP_TEXT);
      emit_property_changed (self,
                             "accessible-help-text",
                             g_variant_new_string (sit_string_accessible_value_get (value)));
    }
}

static void
sit_at_spi_context_platform_change (SitATContext                *ctx,
                                    SitAccessiblePlatformChange  changed_platform)
{
  SitAtSpiContext *self = SIT_AT_SPI_CONTEXT (ctx);
  SitAccessible *accessible = sit_at_context_get_accessible (ctx);

  /* Do not emit state changes for unrealized widgets; this may happen during
   * construction, but since the widget is not realized, there's nothing to be
   * perceived
   */
  if (SIT_IS_WIDGET (accessible) && !sit_widget_get_realized (SIT_WIDGET (accessible)))
    return;

  if (changed_platform & SIT_ACCESSIBLE_PLATFORM_CHANGE_FOCUSABLE)
    {
      gboolean state = sit_accessible_get_platform_state (accessible,
                                                          SIT_ACCESSIBLE_PLATFORM_STATE_FOCUSABLE);
      emit_state_changed (self, "focusable", state);
    }

  if (changed_platform & SIT_ACCESSIBLE_PLATFORM_CHANGE_FOCUSED)
    {
      gboolean state = sit_accessible_get_platform_state (accessible,
                                                          SIT_ACCESSIBLE_PLATFORM_STATE_FOCUSED);
      emit_state_changed (self, "focused", state);
    }

  if (changed_platform & SIT_ACCESSIBLE_PLATFORM_CHANGE_ACTIVE)
    {
      gboolean state = sit_accessible_get_platform_state (accessible,
                                                          SIT_ACCESSIBLE_PLATFORM_STATE_ACTIVE);
      emit_state_changed (self, "active", state);

      /* Orca tracks the window:activate and window:deactivate events on top
       * levels to decide whether to track other AT-SPI events
       */
      if (sit_accessible_get_accessible_role (accessible) == SIT_ACCESSIBLE_ROLE_WINDOW)
        {
          if (state)
            emit_window_event (self, "Activate");
          else
            emit_window_event (self, "Deactivate");
        }
    }
}

static void
sit_at_spi_context_bounds_change (SitATContext *ctx)
{
  SitAtSpiContext *self = SIT_AT_SPI_CONTEXT (ctx);
  SitAccessible *accessible = sit_at_context_get_accessible (ctx);
  int x, y, width, height;
  if (sit_accessible_get_bounds (accessible, &x, &y, &width, &height))
    emit_bounds_changed (self, x, y, width, height);
}

static void
sit_at_spi_context_child_change (SitATContext             *ctx,
                                 SitAccessibleChildChange  change,
                                 SitAccessible            *child)
{
  SitAtSpiContext *self = SIT_AT_SPI_CONTEXT (ctx);
  SitAccessible *accessible = sit_at_context_get_accessible (ctx);
  SitATContext *child_context = sit_accessible_get_at_context (child);

  if (child_context == NULL)
    return;

  SitAccessible *parent = sit_accessible_get_accessible_parent (child);
  int idx = 0;

  if (parent == NULL)
    {
      idx = -1;
    }
  else if (parent == accessible)
    {
      idx = get_index_in (accessible, child);
      g_object_unref (parent);
    }
  else
    {
      g_object_unref (parent);
    }

  if (change & SIT_ACCESSIBLE_CHILD_CHANGE_ADDED)
  {
    sit_at_context_realize (child_context);
    emit_children_changed (self,
                           SIT_AT_SPI_CONTEXT (child_context),
                           idx,
                           SIT_ACCESSIBLE_CHILD_STATE_ADDED);
  }
  else if (change & SIT_ACCESSIBLE_CHILD_CHANGE_REMOVED)
    emit_children_changed (self,
                           SIT_AT_SPI_CONTEXT (child_context),
                           idx,
                           SIT_ACCESSIBLE_CHILD_STATE_REMOVED);

  g_object_unref (child_context);
}
/* }}} */
/* {{{ D-Bus Registration */
static void
sit_at_spi_context_register_object (SitAtSpiContext *self)
{
  SitAccessible *accessible = sit_at_context_get_accessible (SIT_AT_CONTEXT (self));
  GVariantBuilder interfaces = G_VARIANT_BUILDER_INIT (G_VARIANT_TYPE_STRING_ARRAY);
  const GDBusInterfaceVTable *vtable;

  g_variant_builder_add (&interfaces, "s", atspi_accessible_interface.name);
  self->registration_ids[self->n_registered_objects] =
      g_dbus_connection_register_object (self->connection,
                                         self->context_path,
                                         (GDBusInterfaceInfo *) &atspi_accessible_interface,
                                         &accessible_vtable,
                                         self,
                                         NULL,
                                         NULL);
  self->n_registered_objects++;

  vtable = sit_atspi_get_component_vtable (accessible);
  if (vtable)
    {
      g_variant_builder_add (&interfaces, "s", atspi_component_interface.name);
      self->registration_ids[self->n_registered_objects] =
          g_dbus_connection_register_object (self->connection,
                                             self->context_path,
                                             (GDBusInterfaceInfo *) &atspi_component_interface,
                                             vtable,
                                             self,
                                             NULL,
                                             NULL);
      self->n_registered_objects++;
    }

  vtable = sit_atspi_get_text_vtable (accessible);
  if (vtable)
    {
      g_variant_builder_add (&interfaces, "s", atspi_text_interface.name);
      self->registration_ids[self->n_registered_objects] =
          g_dbus_connection_register_object (self->connection,
                                             self->context_path,
                                             (GDBusInterfaceInfo *) &atspi_text_interface,
                                             vtable,
                                             self,
                                             NULL,
                                             NULL);
      self->n_registered_objects++;
    }

  vtable = sit_atspi_get_editable_text_vtable (accessible);
  if (vtable)
    {
      g_variant_builder_add (&interfaces, "s", atspi_editable_text_interface.name);
      self->registration_ids[self->n_registered_objects] =
          g_dbus_connection_register_object (self->connection,
                                             self->context_path,
                                             (GDBusInterfaceInfo *) &atspi_editable_text_interface,
                                             vtable,
                                             self,
                                             NULL,
                                             NULL);
      self->n_registered_objects++;
    }
  vtable = sit_atspi_get_value_vtable (accessible);
  if (vtable)
    {
      g_variant_builder_add (&interfaces, "s", atspi_value_interface.name);
      self->registration_ids[self->n_registered_objects] =
          g_dbus_connection_register_object (self->connection,
                                             self->context_path,
                                             (GDBusInterfaceInfo *) &atspi_value_interface,
                                             vtable,
                                             self,
                                             NULL,
                                             NULL);
      self->n_registered_objects++;
    }

  /* Calling sit_accessible_get_accessible_role() in here will recurse,
   * so pass the role in explicitly.
   */
  vtable = sit_atspi_get_selection_vtable (accessible,
                                           SIT_AT_CONTEXT (self)->accessible_role);
  if (vtable)
    {
      g_variant_builder_add (&interfaces, "s", atspi_selection_interface.name);
      self->registration_ids[self->n_registered_objects] =
          g_dbus_connection_register_object (self->connection,
                                             self->context_path,
                                             (GDBusInterfaceInfo *) &atspi_selection_interface,
                                             vtable,
                                             self,
                                             NULL,
                                             NULL);
      self->n_registered_objects++;
    }

  vtable = sit_atspi_get_action_vtable (accessible);
  if (vtable)
    {
      g_variant_builder_add (&interfaces, "s", atspi_action_interface.name);
      self->registration_ids[self->n_registered_objects] =
        g_dbus_connection_register_object (self->connection,
                                           self->context_path,
                                           (GDBusInterfaceInfo *) &atspi_action_interface,
                                           vtable,
                                           self,
                                           NULL,
                                           NULL);
      self->n_registered_objects++;
    }

  vtable = sit_atspi_get_hypertext_vtable (accessible);
  if (vtable)
    {
      g_variant_builder_add (&interfaces, "s", atspi_hypertext_interface.name);
      self->registration_ids[self->n_registered_objects] =
        g_dbus_connection_register_object (self->connection,
                                           self->context_path,
                                           (GDBusInterfaceInfo *) &atspi_hypertext_interface,
                                           vtable,
                                           self,
                                           NULL,
                                           NULL);
      self->n_registered_objects++;
    }

  vtable = sit_atspi_get_hyperlink_vtable (accessible);
  if (vtable)
    {
      g_variant_builder_add (&interfaces, "s", atspi_hyperlink_interface.name);
      self->registration_ids[self->n_registered_objects] =
        g_dbus_connection_register_object (self->connection,
                                           self->context_path,
                                           (GDBusInterfaceInfo *) &atspi_hyperlink_interface,
                                           vtable,
                                           self,
                                           NULL,
                                           NULL);
      self->n_registered_objects++;
    }

  self->interfaces = g_variant_ref_sink (g_variant_builder_end (&interfaces));

  SIT_DEBUG (A11Y, "Registered %d interfaces on object path '%s'",
                   self->n_registered_objects,
                   self->context_path);

  if (SIT_IS_AT_SPI_SOCKET (accessible))
    {
      SitAtSpiSocket *socket = SIT_AT_SPI_SOCKET (accessible);

      sit_at_spi_socket_embed (socket, self->connection);

      SIT_DEBUG (A11Y, "Embedded plug %s:%s in socket %s",
                 sit_at_spi_socket_get_bus_name (socket),
                 sit_at_spi_socket_get_object_path (socket),
                 self->context_path);
    }
}

static void
sit_at_spi_context_unregister_object (SitAtSpiContext *self)
{
  while (self->n_registered_objects > 0)
    {
      self->n_registered_objects--;
      g_dbus_connection_unregister_object (self->connection,
                                           self->registration_ids[self->n_registered_objects]);
      self->registration_ids[self->n_registered_objects] = 0;
    }

  g_clear_pointer (&self->interfaces, g_variant_unref);
}
/* }}} */
/* {{{ GObject boilerplate */
static void
sit_at_spi_context_finalize (GObject *gobject)
{
  SitAtSpiContext *self = SIT_AT_SPI_CONTEXT (gobject);

  sit_at_spi_context_unregister_object (self);

  g_clear_object (&self->root);

  g_free (self->context_path);

  G_OBJECT_CLASS (sit_at_spi_context_parent_class)->finalize (gobject);
}

static const char *get_bus_address (GdkDisplay *display);

static void
register_object (SitAtSpiRoot *root,
                 SitAtSpiContext *context)
{
  SitAccessible *accessible = sit_at_context_get_accessible (SIT_AT_CONTEXT (context));

  sit_atspi_connect_text_signals (accessible,
                                  (SitAtspiTextChangedCallback *)emit_text_changed,
                                  (SitAtspiTextSelectionCallback *)emit_text_selection_changed,
                                  context);
  sit_atspi_connect_selection_signals (accessible,
                                       (SitAtspiSelectionCallback *)emit_selection_changed,
                                       context);
  sit_at_spi_context_register_object (context);
}

static void
sit_at_spi_context_realize (SitATContext *context)
{
  SitAtSpiContext *self = SIT_AT_SPI_CONTEXT (context);
  GdkDisplay *display = sit_at_context_get_display (context);

  /* Every GTK application has a single root AT-SPI object, which
   * handles all the global state, including the cache of accessible
   * objects. We use the GdkDisplay to store it, so it's guaranteed
   * to be a unique per-display connection
   */
  self->root =
    g_object_get_data (G_OBJECT (display), "-gtk-atspi-root");

  if (self->root == NULL)
    {
      self->root = sit_at_spi_root_new (get_bus_address (display));
      g_object_set_data_full (G_OBJECT (display), "-gtk-atspi-root",
                              g_object_ref (self->root),
                              g_object_unref);
    }
  else
    {
      g_object_ref (self->root);
    }

  /* UUIDs use '-' as the separator, but that's not a valid character
   * for a DBus object path
   */
  char *uuid = g_uuid_string_random ();
  size_t len = strlen (uuid);
  for (size_t i = 0; i < len; i++)
    {
      if (uuid[i] == '-')
        uuid[i] = '_';
    }

  self->context_path =
    g_strconcat (sit_at_spi_root_get_base_path (self->root), "/", uuid, NULL);

  g_free (uuid);

  self->connection = sit_at_spi_root_get_connection (self->root);
  if (self->connection == NULL)
    return;

  if (SIT_DEBUG_CHECK (A11Y))
    {
      SitAccessible *accessible = sit_at_context_get_accessible (context);
      SitAccessibleRole role = sit_at_context_get_accessible_role (context);
      char *role_name = g_enum_to_string (SIT_TYPE_ACCESSIBLE_ROLE, role);
      g_message ("Realizing ATSPI context “%s” for accessible “%s”, with role: “%s”",
                 self->context_path,
                 G_OBJECT_TYPE_NAME (accessible),
                 role_name);
      g_free (role_name);
    }

  sit_at_spi_root_queue_register (self->root, self, register_object);
}

static void
sit_at_spi_context_unrealize (SitATContext *context)
{
  SitAtSpiContext *self = SIT_AT_SPI_CONTEXT (context);
  SitAccessible *accessible = sit_at_context_get_accessible (context);

  SIT_DEBUG (A11Y, "Unrealizing ATSPI context at '%s' for accessible '%s'",
                   self->context_path,
                   G_OBJECT_TYPE_NAME (accessible));

  /* Notify ATs that the accessible object is going away */
  emit_defunct (self);
  sit_at_spi_root_unregister (self->root, self);

  sit_atspi_disconnect_text_signals (accessible);
  sit_atspi_disconnect_selection_signals (accessible);
  sit_at_spi_context_unregister_object (self);

  g_clear_pointer (&self->context_path, g_free);
  g_clear_object (&self->root);
}

static void
sit_at_spi_context_announce (SitATContext                      *context,
                             const char                        *message,
                             SitAccessibleAnnouncementPriority  priority)
{
  SitAtSpiContext *self = SIT_AT_SPI_CONTEXT (context);
  AtspiLive live;

  if (self->connection == NULL)
    return;

  switch (priority)
    {
    case SIT_ACCESSIBLE_ANNOUNCEMENT_PRIORITY_LOW:
    case SIT_ACCESSIBLE_ANNOUNCEMENT_PRIORITY_MEDIUM:
      live = ATSPI_LIVE_POLITE;
      break;
    case SIT_ACCESSIBLE_ANNOUNCEMENT_PRIORITY_HIGH:
      live = ATSPI_LIVE_ASSERTIVE;
      break;
    default:
      g_assert_not_reached ();
    }

  g_dbus_connection_emit_signal (self->connection,
                                 NULL,
                                 self->context_path,
                                 "org.a11y.atspi.Event.Object",
                                 "Announcement",
                                 g_variant_new ("(siiva{sv})",
                                                "", live, 0,
                                                g_variant_new_string (message),
                                                NULL),
                                 NULL);
}

static void
sit_at_spi_context_update_caret_position (SitATContext *context)
{
  SitAtSpiContext *self = SIT_AT_SPI_CONTEXT (context);
  SitAccessible *accessible = sit_at_context_get_accessible (context);
  SitAccessibleText *accessible_text = SIT_ACCESSIBLE_TEXT (accessible);
  guint offset;

  if (self->connection == NULL || !sit_at_spi_root_has_event_listeners (self->root))
    return;

  offset = sit_accessible_text_get_caret_position (accessible_text);

  g_dbus_connection_emit_signal (self->connection,
                                 NULL,
                                 self->context_path,
                                 "org.a11y.atspi.Event.Object",
                                 "TextCaretMoved",
                                 g_variant_new ("(siiva{sv})",
                                                "",
                                                (int) offset,
                                                0,
                                                g_variant_new_int32 (0),
                                                NULL),
                                 NULL);
}

static void
sit_at_spi_context_update_selection_bound (SitATContext *context)
{
  SitAtSpiContext *self = SIT_AT_SPI_CONTEXT (context);

  if (self->connection == NULL || !sit_at_spi_root_has_event_listeners (self->root))
    return;

  g_dbus_connection_emit_signal (self->connection,
                                 NULL,
                                 self->context_path,
                                 "org.a11y.atspi.Event.Object",
                                 "TextSelectionChanged",
                                 g_variant_new ("(siiva{sv})",
                                                "",
                                                0,
                                                0,
                                                g_variant_new_string (""),
                                                NULL),
                                 NULL);
}

static void
sit_at_spi_context_update_text_contents (SitATContext *context,
                                         SitAccessibleTextContentChange change,
                                         unsigned int start,
                                         unsigned int end)
{
  SitAtSpiContext *self = SIT_AT_SPI_CONTEXT (context);

  if (self->connection == NULL || !sit_at_spi_root_has_event_listeners (self->root))
    return;

  SitAccessible *accessible = sit_at_context_get_accessible (context);
  if (!SIT_IS_ACCESSIBLE_TEXT (accessible))
    return;

  const char *kind = "";

  switch (change)
    {
    case SIT_ACCESSIBLE_TEXT_CONTENT_CHANGE_INSERT:
      kind = "insert";
      break;

    case SIT_ACCESSIBLE_TEXT_CONTENT_CHANGE_REMOVE:
      kind = "delete";
      break;

    default:
      g_assert_not_reached ();
    }

  /* Retrieve the text using the given range */
  GBytes *contents = sit_accessible_text_get_contents (SIT_ACCESSIBLE_TEXT (accessible),
                                                       start, end);
  if (contents == NULL)
    goto out;

  const char *text = g_bytes_get_data (contents, NULL);
  if (text == NULL)
    goto out;

  /* Using G_MAXUINT in GTK maps to the text length */
  if (end == G_MAXUINT)
    end = g_utf8_strlen (text, -1);

  g_dbus_connection_emit_signal (self->connection,
                                 NULL,
                                 self->context_path,
                                 "org.a11y.atspi.Event.Object",
                                 "TextChanged",
                                 g_variant_new ("(siiva{sv})",
                                                kind,
                                                start,
                                                end - start,
                                                g_variant_new_string (text),
                                                NULL),
                                 NULL);

out:
  g_clear_pointer (&contents, g_bytes_unref);
}

static void
sit_at_spi_context_class_init (SitAtSpiContextClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);
  SitATContextClass *context_class = SIT_AT_CONTEXT_CLASS (klass);

  gobject_class->finalize = sit_at_spi_context_finalize;

  context_class->realize = sit_at_spi_context_realize;
  context_class->unrealize = sit_at_spi_context_unrealize;
  context_class->state_change = sit_at_spi_context_state_change;
  context_class->platform_change = sit_at_spi_context_platform_change;
  context_class->bounds_change = sit_at_spi_context_bounds_change;
  context_class->child_change = sit_at_spi_context_child_change;
  context_class->announce = sit_at_spi_context_announce;
  context_class->update_caret_position = sit_at_spi_context_update_caret_position;
  context_class->update_selection_bound = sit_at_spi_context_update_selection_bound;
  context_class->update_text_contents = sit_at_spi_context_update_text_contents;
}

static void
sit_at_spi_context_init (SitAtSpiContext *self)
{
}
/* }}} */
/* {{{ Bus address discovery */
#ifdef GDK_WINDOWING_X11

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static char *
get_bus_address_x11 (GdkDisplay *display)
{
  SIT_DEBUG (A11Y, "Acquiring a11y bus via X11...");

  Display *xdisplay = gdk_x11_display_get_xdisplay (display);
  Atom type_return;
  int format_return;
  gulong nitems_return;
  gulong bytes_after_return;
  guchar *data = NULL;
  char *address = NULL;

  gdk_x11_display_error_trap_push (display);
  XGetWindowProperty (xdisplay, DefaultRootWindow (xdisplay),
                      gdk_x11_get_xatom_by_name_for_display (display, "AT_SPI_BUS"),
                      0L, BUFSIZ, False,
                      (Atom) 31,
                      &type_return, &format_return, &nitems_return,
                      &bytes_after_return, &data);
  gdk_x11_display_error_trap_pop_ignored (display);

  address = g_strdup ((char *) data);

  XFree (data);

  return address;
}

G_GNUC_END_IGNORE_DEPRECATIONS

#endif

#if defined(GDK_WINDOWING_WAYLAND) || defined(GDK_WINDOWING_X11)
static char *
get_bus_address_dbus (GdkDisplay *display)
{
  SIT_DEBUG (A11Y, "Acquiring a11y bus via DBus...");

  GError *error = NULL;
  GDBusConnection *connection = g_bus_get_sync (G_BUS_TYPE_SESSION, NULL, &error);

  if (error != NULL)
    {
      g_warning ("Unable to acquire session bus: %s", error->message);
      g_error_free (error);
      return NULL;
    }

  GVariant *res =
    g_dbus_connection_call_sync (connection, "org.a11y.Bus",
                                  "/org/a11y/bus",
                                  "org.a11y.Bus",
                                  "GetAddress",
                                  NULL, NULL,
                                  G_DBUS_CALL_FLAGS_NONE,
                                  -1,
                                  NULL,
                                  &error);
  if (error != NULL)
    {
      g_warning ("Unable to acquire the address of the accessibility bus: %s. "
                 "If you are attempting to run GTK without a11y support, "
                 "SIT_A11Y should be set to 'none'.",
                 error->message);
      g_error_free (error);
    }

  char *address = NULL;
  if (res != NULL)
    {
      g_variant_get (res, "(s)", &address);
      g_variant_unref (res);
    }

  g_object_unref (connection);

  return address;
}
#endif

static const char *
get_bus_address (GdkDisplay *display)
{
  const char *bus_address;

  bus_address = g_object_get_data (G_OBJECT (display), "-gtk-atspi-bus-address");
  if (bus_address != NULL)
    return bus_address;

  /* The bus address environment variable takes precedence; this is the
   * mechanism used by Flatpak to handle the accessibility bus portal
   * between the sandbox and the outside world
   */
  bus_address = g_getenv ("AT_SPI_BUS_ADDRESS");
  if (bus_address != NULL && *bus_address != '\0')
    {
      SIT_DEBUG (A11Y, "Using ATSPI bus address from environment: %s", bus_address);
      g_object_set_data_full (G_OBJECT (display), "-gtk-atspi-bus-address",
                              g_strdup (bus_address),
                              g_free);
      goto out;
    }

#if defined(GDK_WINDOWING_WAYLAND)
  if (bus_address == NULL)
    {
      if (GDK_IS_WAYLAND_DISPLAY (display))
        {
          char *addr = get_bus_address_dbus (display);

          SIT_DEBUG (A11Y, "Using ATSPI bus address from D-Bus: %s", addr);
          g_object_set_data_full (G_OBJECT (display), "-gtk-atspi-bus-address",
                                  addr,
                                  g_free);

          bus_address = addr;
        }
    }
#endif
#if defined(GDK_WINDOWING_X11)
  if (bus_address == NULL)
    {
      if (GDK_IS_X11_DISPLAY (display))
        {
          char *addr = get_bus_address_dbus (display);

          if (addr == NULL)
            {
              addr = get_bus_address_x11 (display);
              SIT_DEBUG (A11Y, "Using ATSPI bus address from X11: %s", addr);
            }
          else
            {
              SIT_DEBUG (A11Y, "Using ATSPI bus address from D-Bus: %s", addr);
            }

          g_object_set_data_full (G_OBJECT (display), "-gtk-atspi-bus-address",
                                  addr,
                                  g_free);

          bus_address = addr;
        }
    }
#endif

out:

  if (bus_address == NULL)
    g_object_set_data_full (G_OBJECT (display), "-gtk-atspi-bus-address",
                            g_strdup (""),
                            g_free);

  return bus_address;
}

/* }}} */
/* {{{ API */
SitATContext *
sit_at_spi_create_context (SitAccessibleRole  accessible_role,
                           SitAccessible     *accessible,
                           GdkDisplay        *display)
{
  const char *bus_address;

  g_return_val_if_fail (SIT_IS_ACCESSIBLE (accessible), NULL);
  g_return_val_if_fail (GDK_IS_DISPLAY (display), NULL);

  bus_address = get_bus_address (display);

  if (bus_address == NULL)
    bus_address = "";

  if (*bus_address == '\0')
    return NULL;

#if defined(GDK_WINDOWING_WAYLAND)
  if (GDK_IS_WAYLAND_DISPLAY (display))
    return g_object_new (SIT_TYPE_AT_SPI_CONTEXT,
                         "accessible-role", accessible_role,
                         "accessible", accessible,
                         "display", display,
                         NULL);
#endif
#if defined(GDK_WINDOWING_X11)
  if (GDK_IS_X11_DISPLAY (display))
    return g_object_new (SIT_TYPE_AT_SPI_CONTEXT,
                         "accessible-role", accessible_role,
                         "accessible", accessible,
                         "display", display,
                         NULL);
#endif

  return NULL;
}

const char *
sit_at_spi_context_get_context_path (SitAtSpiContext *self)
{
  g_return_val_if_fail (SIT_IS_AT_SPI_CONTEXT (self), NULL);

  return self->context_path;
}

/*< private >
 * sit_at_spi_context_to_ref:
 * @self: a `SitAtSpiContext`
 *
 * Returns an ATSPI object reference for the `SitAtSpiContext`.
 *
 * Returns: (transfer floating): a `GVariant` with the reference
 */
GVariant *
sit_at_spi_context_to_ref (SitAtSpiContext *self)
{
  g_return_val_if_fail (SIT_IS_AT_SPI_CONTEXT (self), NULL);

  if (self->context_path == NULL)
    return sit_at_spi_null_ref ();

  const char *name = g_dbus_connection_get_unique_name (self->connection);

  return g_variant_new ("(so)", name, self->context_path);
}

GVariant *
sit_at_spi_context_get_interfaces (SitAtSpiContext *self)
{
  g_return_val_if_fail (SIT_IS_AT_SPI_CONTEXT (self), NULL);

  return self->interfaces;
}

GVariant *
sit_at_spi_context_get_states (SitAtSpiContext *self)
{
  GVariantBuilder builder = G_VARIANT_BUILDER_INIT (G_VARIANT_TYPE ("au"));

  collect_states (self, &builder);

  return g_variant_builder_end (&builder);
}

GVariant *
sit_at_spi_context_get_parent_ref (SitAtSpiContext *self)
{
  g_return_val_if_fail (SIT_IS_AT_SPI_CONTEXT (self), NULL);

  SitAccessible *accessible = sit_at_context_get_accessible (SIT_AT_CONTEXT (self));

  return get_parent_context_ref (accessible);
}

SitAtSpiRoot *
sit_at_spi_context_get_root (SitAtSpiContext *self)
{
  g_return_val_if_fail (SIT_IS_AT_SPI_CONTEXT (self), NULL);

  return self->root;
}

int
sit_at_spi_context_get_index_in_parent (SitAtSpiContext *self)
{
  g_return_val_if_fail (SIT_IS_AT_SPI_CONTEXT (self), -1);

  SitAccessible *accessible = sit_at_context_get_accessible (SIT_AT_CONTEXT (self));
  int idx;

  if (SIT_IS_ROOT (accessible))
    idx = get_index_in_toplevels (SIT_WIDGET (accessible));
  else
    idx = get_index_in_parent  (accessible);

  return idx;
}

int
sit_at_spi_context_get_child_count (SitAtSpiContext *self)
{
  g_return_val_if_fail (SIT_IS_AT_SPI_CONTEXT (self), -1);

  SitAccessible *accessible = sit_at_context_get_accessible (SIT_AT_CONTEXT (self));
  int n_children = 0;

  /* A socket always has exactly one child: the remote plug */
  if (SIT_IS_AT_SPI_SOCKET (accessible))
    return 1;

  SitAccessible *child = NULL;
  for (child = sit_accessible_get_first_accessible_child (accessible);
       child != NULL;
       child = sit_accessible_get_next_accessible_sibling (child))
    {
      g_object_unref (child);

      if (!sit_accessible_should_present (child))
        continue;

      n_children += 1;
    }

  return n_children;
}
/* }}} */

/* vim:set foldmethod=marker: */
