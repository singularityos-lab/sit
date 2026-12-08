/* sitatcontext.c: Assistive technology context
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

/**
 * SitATContext:
 *
 * Communicates with platform-specific assistive technologies API.
 *
 * Each platform supported by GTK implements a `SitATContext` subclass, and
 * is responsible for updating the accessible state in response to state
 * changes in `SitAccessible`.
 */

#include "config.h"

#include "sitatcontextprivate.h"

#include "sitaccessiblevalueprivate.h"
#include "sitaccessibleprivate.h"
#include "sitdebug.h"
#include "sitprivate.h"
#include "sittestatcontextprivate.h"
#include "sittypebuiltins.h"

#include "sitbutton.h"
#include "sittogglebutton.h"
#include "sitmenubutton.h"
#include "sitdropdown.h"
#include "sitcolordialogbutton.h"
#include "sitfontdialogbutton.h"
#include "sitscalebutton.h"
#include "print/sitprinteroptionwidgetprivate.h"

#ifdef HAVE_ACCESSKIT
#include "a11y/sitaccesskitcontextprivate.h"
#endif
#if defined(GDK_WINDOWING_X11) || defined(GDK_WINDOWING_WAYLAND)
#include "a11y/sitatspicontextprivate.h"
#endif

G_DEFINE_ABSTRACT_TYPE (SitATContext, sit_at_context, G_TYPE_OBJECT)

enum
{
  PROP_ACCESSIBLE_ROLE = 1,
  PROP_ACCESSIBLE,
  PROP_DISPLAY,
  PROP_REALIZED,

  N_PROPS
};

enum
{
  STATE_CHANGE,
  REALIZED,

  LAST_SIGNAL
};

static GParamSpec *obj_props[N_PROPS];

static guint obj_signals[LAST_SIGNAL];

static char *sit_at_context_get_description_internal (SitATContext*self, gboolean check_duplicates);
static char *sit_at_context_get_name_internal (SitATContext*self, gboolean check_duplicates);

static void
sit_at_context_finalize (GObject *gobject)
{
  SitATContext *self = SIT_AT_CONTEXT (gobject);

  sit_accessible_attribute_set_unref (self->properties);
  sit_accessible_attribute_set_unref (self->relations);
  sit_accessible_attribute_set_unref (self->states);

  G_OBJECT_CLASS (sit_at_context_parent_class)->finalize (gobject);
}

static void
sit_at_context_dispose (GObject *gobject)
{
  SitATContext *self = SIT_AT_CONTEXT (gobject);

  sit_at_context_unrealize (self);

  if (self->accessible_parent != NULL)
    {
      g_object_remove_weak_pointer (G_OBJECT (self->accessible_parent),
                                    (gpointer *) &self->accessible_parent);
      self->accessible_parent = NULL;
    }

  if (self->next_accessible_sibling != NULL)
    {
      g_object_remove_weak_pointer (G_OBJECT (self->next_accessible_sibling),
                                    (gpointer *) &self->next_accessible_sibling);
      self->next_accessible_sibling = NULL;
    }

  G_OBJECT_CLASS (sit_at_context_parent_class)->dispose (gobject);
}

static void
sit_at_context_set_property (GObject      *gobject,
                             guint         prop_id,
                             const GValue *value,
                             GParamSpec   *pspec)
{
  SitATContext *self = SIT_AT_CONTEXT (gobject);

  switch (prop_id)
    {
    case PROP_ACCESSIBLE_ROLE:
      sit_at_context_set_accessible_role (self, g_value_get_enum (value));
      break;

    case PROP_ACCESSIBLE:
      self->accessible = g_value_get_object (value);
      break;

    case PROP_DISPLAY:
      sit_at_context_set_display (self, g_value_get_object (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (gobject, prop_id, pspec);
    }
}

static void
sit_at_context_get_property (GObject    *gobject,
                             guint       prop_id,
                             GValue     *value,
                             GParamSpec *pspec)
{
  SitATContext *self = SIT_AT_CONTEXT (gobject);

  switch (prop_id)
    {
    case PROP_ACCESSIBLE_ROLE:
      g_value_set_enum (value, self->accessible_role);
      break;

    case PROP_ACCESSIBLE:
      g_value_set_object (value, self->accessible);
      break;

    case PROP_DISPLAY:
      g_value_set_object (value, self->display);
      break;

    case PROP_REALIZED:
      g_value_set_boolean (value, self->realized);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (gobject, prop_id, pspec);
    }
}

static void
sit_at_context_real_state_change (SitATContext                *self,
                                  SitAccessibleStateChange     changed_states,
                                  SitAccessiblePropertyChange  changed_properties,
                                  SitAccessibleRelationChange  changed_relations,
                                  SitAccessibleAttributeSet   *states,
                                  SitAccessibleAttributeSet   *properties,
                                  SitAccessibleAttributeSet   *relations)
{
}

static void
sit_at_context_real_platform_change (SitATContext                *self,
                                     SitAccessiblePlatformChange  change)
{
}

static void
sit_at_context_real_bounds_change (SitATContext *self)
{
}

static void
sit_at_context_real_child_change (SitATContext             *self,
                                  SitAccessibleChildChange  change,
                                  SitAccessible            *child)
{
}

static void
sit_at_context_real_announce (SitATContext                      *self,
                              const char                        *message,
                              SitAccessibleAnnouncementPriority  priority)
{
}

static void
sit_at_context_real_realize (SitATContext *self)
{
}

static void
sit_at_context_real_unrealize (SitATContext *self)
{
}

static void
sit_at_context_real_update_caret_position (SitATContext *self)
{
}

static void
sit_at_context_real_update_selection_bound (SitATContext *self)
{
}

static void
sit_at_context_real_update_text_contents (SitATContext *self,
                                          SitAccessibleTextContentChange change,
                                          unsigned int start,
                                          unsigned int end)
{
}

static void
sit_at_context_class_init (SitATContextClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  gobject_class->set_property = sit_at_context_set_property;
  gobject_class->get_property = sit_at_context_get_property;
  gobject_class->dispose = sit_at_context_dispose;
  gobject_class->finalize = sit_at_context_finalize;

  klass->realize = sit_at_context_real_realize;
  klass->unrealize = sit_at_context_real_unrealize;
  klass->state_change = sit_at_context_real_state_change;
  klass->platform_change = sit_at_context_real_platform_change;
  klass->bounds_change = sit_at_context_real_bounds_change;
  klass->child_change = sit_at_context_real_child_change;
  klass->update_caret_position = sit_at_context_real_update_caret_position;
  klass->update_selection_bound = sit_at_context_real_update_selection_bound;
  klass->update_text_contents = sit_at_context_real_update_text_contents;
  klass->announce = sit_at_context_real_announce;

  /**
   * SitATContext:accessible-role:
   *
   * The accessible role used by the AT context.
   *
   * Depending on the given role, different states and properties can be
   * set or retrieved.
   */
  obj_props[PROP_ACCESSIBLE_ROLE] =
    g_param_spec_enum ("accessible-role", NULL, NULL,
                       SIT_TYPE_ACCESSIBLE_ROLE,
                       SIT_ACCESSIBLE_ROLE_NONE,
                       G_PARAM_READWRITE |
                       G_PARAM_CONSTRUCT |
                       G_PARAM_STATIC_STRINGS);

  /**
   * SitATContext:accessible:
   *
   * The `SitAccessible` that created the `SitATContext` instance.
   */
  obj_props[PROP_ACCESSIBLE] =
    g_param_spec_object ("accessible", NULL, NULL,
                         SIT_TYPE_ACCESSIBLE,
                         G_PARAM_READWRITE |
                         G_PARAM_CONSTRUCT_ONLY |
                         G_PARAM_STATIC_STRINGS);

  /**
   * SitATContext:display:
   *
   * The `GdkDisplay` for the `SitATContext`.
   */
  obj_props[PROP_DISPLAY] =
    g_param_spec_object ("display", NULL, NULL,
                         GDK_TYPE_DISPLAY,
                         G_PARAM_READWRITE |
                         G_PARAM_STATIC_STRINGS |
                         G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitATContext:realized:
   *
   * Whether the `SitATContext` has been realized or not.
   *
   * Since: 4.24
   */
  obj_props[PROP_REALIZED] =
    g_param_spec_boolean ("realized", NULL, NULL,
                          FALSE,
                          G_PARAM_READABLE |
                          G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitATContext::state-change:
   * @self: the `SitATContext`
   *
   * Emitted when the attributes of the accessible for the
   * `SitATContext` instance change.
   */
  obj_signals[STATE_CHANGE] =
    g_signal_new ("state-change",
                  G_TYPE_FROM_CLASS (gobject_class),
                  G_SIGNAL_RUN_FIRST,
                  0,
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

  g_object_class_install_properties (gobject_class, N_PROPS, obj_props);
}

#define N_PROPERTIES    (SIT_ACCESSIBLE_PROPERTY_VALUE_TEXT + 1)
#define N_RELATIONS     (SIT_ACCESSIBLE_RELATION_FLOW_FROM + 1)
#define N_STATES        (SIT_ACCESSIBLE_STATE_SELECTED + 1)

static const char *property_attrs[] = {
  [SIT_ACCESSIBLE_PROPERTY_AUTOCOMPLETE]        = "autocomplete",
  [SIT_ACCESSIBLE_PROPERTY_DESCRIPTION]         = "description",
  [SIT_ACCESSIBLE_PROPERTY_HAS_POPUP]           = "haspopup",
  [SIT_ACCESSIBLE_PROPERTY_KEY_SHORTCUTS]       = "keyshortcuts",
  [SIT_ACCESSIBLE_PROPERTY_LABEL]               = "label",
  [SIT_ACCESSIBLE_PROPERTY_LEVEL]               = "level",
  [SIT_ACCESSIBLE_PROPERTY_MODAL]               = "modal",
  [SIT_ACCESSIBLE_PROPERTY_MULTI_LINE]          = "multiline",
  [SIT_ACCESSIBLE_PROPERTY_MULTI_SELECTABLE]    = "multiselectable",
  [SIT_ACCESSIBLE_PROPERTY_ORIENTATION]         = "orientation",
  [SIT_ACCESSIBLE_PROPERTY_PLACEHOLDER]         = "placeholder",
  [SIT_ACCESSIBLE_PROPERTY_READ_ONLY]           = "readonly",
  [SIT_ACCESSIBLE_PROPERTY_REQUIRED]            = "required",
  [SIT_ACCESSIBLE_PROPERTY_ROLE_DESCRIPTION]    = "roledescription",
  [SIT_ACCESSIBLE_PROPERTY_SORT]                = "sort",
  [SIT_ACCESSIBLE_PROPERTY_VALUE_MAX]           = "valuemax",
  [SIT_ACCESSIBLE_PROPERTY_VALUE_MIN]           = "valuemin",
  [SIT_ACCESSIBLE_PROPERTY_VALUE_NOW]           = "valuenow",
  [SIT_ACCESSIBLE_PROPERTY_VALUE_TEXT]          = "valuetext",
  [SIT_ACCESSIBLE_PROPERTY_HELP_TEXT]           = "helptext",
};

/*< private >
 * sit_accessible_property_get_attribute_name:
 * @property: a `SitAccessibleProperty`
 *
 * Retrieves the name of a `SitAccessibleProperty`.
 *
 * Returns: (transfer none): the name of the accessible property
 */
const char *
sit_accessible_property_get_attribute_name (SitAccessibleProperty property)
{
  g_return_val_if_fail (property >= SIT_ACCESSIBLE_PROPERTY_AUTOCOMPLETE &&
                        property <= SIT_ACCESSIBLE_PROPERTY_HELP_TEXT,
                        "<none>");

  return property_attrs[property];
}

static const char *relation_attrs[] = {
  [SIT_ACCESSIBLE_RELATION_ACTIVE_DESCENDANT]   = "activedescendant",
  [SIT_ACCESSIBLE_RELATION_COL_COUNT]           = "colcount",
  [SIT_ACCESSIBLE_RELATION_COL_INDEX]           = "colindex",
  [SIT_ACCESSIBLE_RELATION_COL_INDEX_TEXT]      = "colindextext",
  [SIT_ACCESSIBLE_RELATION_COL_SPAN]            = "colspan",
  [SIT_ACCESSIBLE_RELATION_CONTROLS]            = "controls",
  [SIT_ACCESSIBLE_RELATION_DESCRIBED_BY]        = "describedby",
  [SIT_ACCESSIBLE_RELATION_DETAILS]             = "details",
  [SIT_ACCESSIBLE_RELATION_ERROR_MESSAGE]       = "errormessage",
  [SIT_ACCESSIBLE_RELATION_FLOW_TO]             = "flowto",
  [SIT_ACCESSIBLE_RELATION_LABELLED_BY]         = "labelledby",
  [SIT_ACCESSIBLE_RELATION_OWNS]                = "owns",
  [SIT_ACCESSIBLE_RELATION_POS_IN_SET]          = "posinset",
  [SIT_ACCESSIBLE_RELATION_ROW_COUNT]           = "rowcount",
  [SIT_ACCESSIBLE_RELATION_ROW_INDEX]           = "rowindex",
  [SIT_ACCESSIBLE_RELATION_ROW_INDEX_TEXT]      = "rowindextext",
  [SIT_ACCESSIBLE_RELATION_ROW_SPAN]            = "rowspan",
  [SIT_ACCESSIBLE_RELATION_SET_SIZE]            = "setsize",
  [SIT_ACCESSIBLE_RELATION_LABEL_FOR]           = "labelfor",
  [SIT_ACCESSIBLE_RELATION_DESCRIPTION_FOR]     = "descriptionfor",
  [SIT_ACCESSIBLE_RELATION_CONTROLLED_BY]       = "controlledby",
  [SIT_ACCESSIBLE_RELATION_DETAILS_FOR]         = "detailsfor",
  [SIT_ACCESSIBLE_RELATION_ERROR_MESSAGE_FOR]   = "errormessagefor",
  [SIT_ACCESSIBLE_RELATION_FLOW_FROM]           = "flowfrom",
};

/*< private >
 * sit_accessible_relation_get_attribute_name:
 * @relation: a `SitAccessibleRelation`
 *
 * Retrieves the name of a `SitAccessibleRelation`.
 *
 * Returns: (transfer none): the name of the accessible relation
 */
const char *
sit_accessible_relation_get_attribute_name (SitAccessibleRelation relation)
{
  g_return_val_if_fail (relation >= SIT_ACCESSIBLE_RELATION_ACTIVE_DESCENDANT &&
                        relation <= SIT_ACCESSIBLE_RELATION_FLOW_FROM,
                        "<none>");

  return relation_attrs[relation];
}

static const char *state_attrs[] = {
  [SIT_ACCESSIBLE_STATE_BUSY]           = "busy",
  [SIT_ACCESSIBLE_STATE_CHECKED]        = "checked",
  [SIT_ACCESSIBLE_STATE_DISABLED]       = "disabled",
  [SIT_ACCESSIBLE_STATE_EXPANDED]       = "expanded",
  [SIT_ACCESSIBLE_STATE_HIDDEN]         = "hidden",
  [SIT_ACCESSIBLE_STATE_INVALID]        = "invalid",
  [SIT_ACCESSIBLE_STATE_PRESSED]        = "pressed",
  [SIT_ACCESSIBLE_STATE_SELECTED]       = "selected",
  [SIT_ACCESSIBLE_STATE_VISITED]        = "visited",
};

/*< private >
 * sit_accessible_state_get_attribute_name:
 * @state: a `SitAccessibleState`
 *
 * Retrieves the name of a `SitAccessibleState`.
 *
 * Returns: (transfer none): the name of the accessible state
 */
const char *
sit_accessible_state_get_attribute_name (SitAccessibleState state)
{
  g_return_val_if_fail (state >= SIT_ACCESSIBLE_STATE_BUSY &&
                        state <= SIT_ACCESSIBLE_STATE_SELECTED,
                        "<none>");

  return state_attrs[state];
}

static void
sit_at_context_init (SitATContext *self)
{
  self->accessible_role = SIT_ACCESSIBLE_ROLE_NONE;

  self->properties =
    sit_accessible_attribute_set_new (G_N_ELEMENTS (property_attrs),
                                      (SitAccessibleAttributeNameFunc) sit_accessible_property_get_attribute_name,
                                      (SitAccessibleAttributeDefaultFunc) sit_accessible_value_get_default_for_property);
  self->relations =
    sit_accessible_attribute_set_new (G_N_ELEMENTS (relation_attrs),
                                      (SitAccessibleAttributeNameFunc) sit_accessible_relation_get_attribute_name,
                                      (SitAccessibleAttributeDefaultFunc) sit_accessible_value_get_default_for_relation);
  self->states =
    sit_accessible_attribute_set_new (G_N_ELEMENTS (state_attrs),
                                      (SitAccessibleAttributeNameFunc) sit_accessible_state_get_attribute_name,
                                      (SitAccessibleAttributeDefaultFunc) sit_accessible_value_get_default_for_state);
}

/**
 * sit_at_context_get_accessible:
 * @self: a `SitATContext`
 *
 * Retrieves the `SitAccessible` using this context.
 *
 * Returns: (transfer none): a `SitAccessible`
 */
SitAccessible *
sit_at_context_get_accessible (SitATContext *self)
{
  g_return_val_if_fail (SIT_IS_AT_CONTEXT (self), NULL);

  return self->accessible;
}

/*< private >
 * sit_at_context_set_accessible_role:
 * @self: a `SitATContext`
 * @role: the accessible role for the context
 *
 * Sets the accessible role for the given `SitATContext`.
 *
 * This function can only be called if the `SitATContext` is unrealized.
 */
void
sit_at_context_set_accessible_role (SitATContext      *self,
                                    SitAccessibleRole  role)
{
  g_return_if_fail (SIT_IS_AT_CONTEXT (self));
  g_return_if_fail (!self->realized);

  if (self->accessible_role == role)
    return;

  self->accessible_role = role;

  g_object_notify_by_pspec (G_OBJECT (self), obj_props[PROP_ACCESSIBLE_ROLE]);
}

/**
 * sit_at_context_get_accessible_role:
 * @self: a `SitATContext`
 *
 * Retrieves the accessible role of this context.
 *
 * Returns: a `SitAccessibleRole`
 */
SitAccessibleRole
sit_at_context_get_accessible_role (SitATContext *self)
{
  g_return_val_if_fail (SIT_IS_AT_CONTEXT (self), SIT_ACCESSIBLE_ROLE_NONE);

  return self->accessible_role;
}

/*< private >
 * sit_at_context_get_accessible_parent:
 * @self: a `SitAtContext`
 *
 * Retrieves the parent accessible object of the given `SitAtContext`.
 *
 * Returns: (nullable) (transfer none): the parent accessible object, or `NULL` if not set.
 */
SitAccessible *
sit_at_context_get_accessible_parent (SitATContext *self)
{
  g_return_val_if_fail (SIT_IS_AT_CONTEXT (self), NULL);

  return self->accessible_parent;
}


static SitATContext * get_parent_context (SitATContext *self);

static inline void
maybe_realize_context (SitATContext *self)
{
  if (SIT_IS_WIDGET (self->accessible))
    {
      SitATContext *parent_context = get_parent_context (self);

      if (parent_context && parent_context->realized)
        sit_at_context_realize (self);

      g_clear_object (&parent_context);
    }
  else
    {
      SitAccessible *accessible_parent;

      sit_at_context_realize (self);

      accessible_parent = self->accessible_parent;
      while (accessible_parent && !SIT_IS_WIDGET (accessible_parent))
        {
          SitATContext *parent_context = sit_accessible_get_at_context (accessible_parent);

          if (!parent_context)
            break;

          sit_at_context_realize (parent_context);
          accessible_parent = parent_context->accessible_parent;

          g_clear_object (&parent_context);
        }
    }
}

/*< private >
 * sit_at_context_set_accessible_parent:
 * @self: a `SitAtContext`
 * @parent: (nullable): the parent `SitAccessible` to set
 *
 * Sets the parent accessible object of the given `SitAtContext`.
 */
void
sit_at_context_set_accessible_parent (SitATContext *self,
                                      SitAccessible *parent)
{
  g_return_if_fail (SIT_IS_AT_CONTEXT (self));

  if (self->accessible_parent != parent)
    {
      if (self->accessible_parent != NULL)
        g_object_remove_weak_pointer (G_OBJECT (self->accessible_parent),
                                      (gpointer *) &self->accessible_parent);

      self->accessible_parent = parent;
      if (self->accessible_parent != NULL)
        {
          g_object_add_weak_pointer (G_OBJECT (self->accessible_parent),
                                     (gpointer *) &self->accessible_parent);

          maybe_realize_context (self);
        }
    }
}

/*< private >
 * sit_at_context_get_next_accessible_sibling:
 * @self: a `SitAtContext`
 *
 * Retrieves the next accessible sibling of the given `SitAtContext`.
 *
 * Returns: (nullable) (transfer none): the next accessible sibling.
 */
SitAccessible *
sit_at_context_get_next_accessible_sibling (SitATContext *self)
{
  g_return_val_if_fail (SIT_IS_AT_CONTEXT (self), NULL);

  return self->next_accessible_sibling;
}

/*< private >
 * sit_at_context_set_next_accessible_sibling:
 * @self: a `SitAtContext`
 * @sibling: (nullable): the next accessible sibling
 *
 * Sets the next accessible sibling object of the given `SitAtContext`.
 */
void
sit_at_context_set_next_accessible_sibling (SitATContext *self,
                                            SitAccessible *sibling)
{
  g_return_if_fail (SIT_IS_AT_CONTEXT (self));

  if (self->next_accessible_sibling != sibling)
    {
      if (self->next_accessible_sibling != NULL)
        g_object_remove_weak_pointer (G_OBJECT (self->next_accessible_sibling),
                                      (gpointer *) &self->next_accessible_sibling);

      self->next_accessible_sibling = sibling;

      if (self->next_accessible_sibling != NULL)
        g_object_add_weak_pointer (G_OBJECT (self->next_accessible_sibling),
                                   (gpointer *) &self->next_accessible_sibling);
    }
}

/*< private >
 * sit_at_context_set_display:
 * @self: a `SitATContext`
 * @display: a `GdkDisplay`
 *
 * Sets the `GdkDisplay` used by the `SitATContext`.
 *
 * This function can only be called if the `SitATContext` is
 * not realized.
 */
void
sit_at_context_set_display (SitATContext *self,
                            GdkDisplay   *display)
{
  g_return_if_fail (SIT_IS_AT_CONTEXT (self));
  g_return_if_fail (display == NULL || GDK_IS_DISPLAY (display));

  if (self->display == display)
    return;

  if (self->realized)
    return;

  self->display = display;

  g_object_notify_by_pspec (G_OBJECT (self), obj_props[PROP_DISPLAY]);
}

/*< private >
 * sit_at_context_get_display:
 * @self: a `SitATContext`
 *
 * Retrieves the `GdkDisplay` used to create the context.
 *
 * Returns: (transfer none): a `GdkDisplay`
 */
GdkDisplay *
sit_at_context_get_display (SitATContext *self)
{
  g_return_val_if_fail (SIT_IS_AT_CONTEXT (self), NULL);

  return self->display;
}

static const struct {
  const char *name;
  const char *env_name;
  SitATContext * (* create_context) (SitAccessibleRole accessible_role,
                                     SitAccessible    *accessible,
                                     GdkDisplay       *display);
} a11y_backends[] = {
#if defined(GDK_WINDOWING_WAYLAND) || defined(GDK_WINDOWING_X11)
  { "AT-SPI", "atspi", sit_at_spi_create_context },
#endif
#ifdef HAVE_ACCESSKIT
  { "AccessKit", "accesskit", sit_accesskit_create_context },
#endif
  { "Test", "test", sit_test_at_context_new },
};

/**
 * sit_at_context_create: (constructor)
 * @accessible_role: the accessible role used by the `SitATContext`
 * @accessible: the `SitAccessible` implementation using the `SitATContext`
 * @display: the `GdkDisplay` used by the `SitATContext`
 *
 * Creates a new `SitATContext` instance for the given accessible role,
 * accessible instance, and display connection.
 *
 * The `SitATContext` implementation being instantiated will depend on the
 * platform.
 *
 * Returns: (nullable) (transfer full): the `SitATContext`
 */
SitATContext *
sit_at_context_create (SitAccessibleRole  accessible_role,
                       SitAccessible     *accessible,
                       GdkDisplay        *display)
{
  static const char *sit_a11y_env;
  SitATContext *res = NULL;

  if (sit_a11y_env == NULL)
    {
      sit_a11y_env = g_getenv ("SIT_A11Y");
      if (sit_a11y_env == NULL)
        sit_a11y_env = "0";

      if (g_ascii_strcasecmp (sit_a11y_env, "help") == 0)
        {
          g_print ("Supported arguments for SIT_A11Y environment variable:\n");
#ifdef HAVE_ACCESSKIT
          g_print ("   accesskit - Use the AccessKit accessibility backend\n");
#else
          g_print ("   accesskit - Disabled during GTK build\n");
#endif
#if defined(GDK_WINDOWING_X11) || defined(GDK_WINDOWING_WAYLAND)
          g_print ("       atspi - Use the AT-SPI accessibility backend\n");
#else
          g_print ("       atspi - Not available on this platform\n");
#endif
          g_print ("        test - Use the test accessibility backend\n");
          g_print ("        none - Disable the accessibility backend\n");
          g_print ("        help - Print this help\n\n");
          g_print ("Other arguments will cause a warning and be ignored.\n");

          sit_a11y_env = "0";
        }
    }

  /* Short-circuit disabling the accessibility support */
  if (g_ascii_strcasecmp (sit_a11y_env, "none") == 0)
    return NULL;

  for (size_t i = 0; i < G_N_ELEMENTS (a11y_backends); i++)
    {
      g_assert (a11y_backends[i].name != NULL);

      if (a11y_backends[i].create_context != NULL &&
          (*sit_a11y_env == '0' || g_ascii_strcasecmp (a11y_backends[i].env_name, sit_a11y_env) == 0))
        {
          res = a11y_backends[i].create_context (accessible_role, accessible, display);
          if (res != NULL)
            break;
        }
    }

  if (*sit_a11y_env != '0' && res == NULL)
    g_warning ("Unrecognized accessibility backend \"%s\". Try SIT_A11Y=help", sit_a11y_env);

  /* Fall back to the test context, so we can get debugging data */
  if (res == NULL)
    res = g_object_new (SIT_TYPE_TEST_AT_CONTEXT,
                        "accessible_role", accessible_role,
                        "accessible", accessible,
                        "display", display,
                        NULL);

  return res;
}

/*< private >
 * sit_at_context_clone: (constructor)
 * @self: the `SitATContext` to clone
 * @role: the accessible role of the clone, or %SIT_ACCESSIBLE_ROLE_NONE to
 *   use the same accessible role of @self
 * @accessible: (nullable): the accessible creating the context, or %NULL to
 *   use the same `SitAccessible` of @self
 * @display: (nullable): the display connection, or %NULL to use the same
 *   `GdkDisplay` of @self
 *
 * Clones the state of the given `SitATContext`, using @role, @accessible,
 * and @display.
 *
 * If @self is realized, the returned `SitATContext` will also be realized.
 *
 * Returns: (transfer full): the newly created `SitATContext`
 */
SitATContext *
sit_at_context_clone (SitATContext      *self,
                      SitAccessibleRole  role,
                      SitAccessible     *accessible,
                      GdkDisplay        *display)
{
  g_return_val_if_fail (self == NULL || SIT_IS_AT_CONTEXT (self), NULL);
  g_return_val_if_fail (accessible == NULL || SIT_IS_ACCESSIBLE (accessible), NULL);
  g_return_val_if_fail (display == NULL || GDK_IS_DISPLAY (display), NULL);

  if (self != NULL && role == SIT_ACCESSIBLE_ROLE_NONE)
    role = self->accessible_role;

  if (self != NULL && accessible == NULL)
    accessible = self->accessible;

  if (self != NULL && display == NULL)
    display = self->display;

  SitATContext *res = sit_at_context_create (role, accessible, display);

  if (self != NULL)
    {
      g_clear_pointer (&res->states, sit_accessible_attribute_set_unref);
      g_clear_pointer (&res->properties, sit_accessible_attribute_set_unref);
      g_clear_pointer (&res->relations, sit_accessible_attribute_set_unref);

      res->states = sit_accessible_attribute_set_ref (self->states);
      res->properties = sit_accessible_attribute_set_ref (self->properties);
      res->relations = sit_accessible_attribute_set_ref (self->relations);

      if (self->realized)
        sit_at_context_realize (res);
    }

  return res;
}

gboolean
sit_at_context_is_realized (SitATContext *self)
{
  return self->realized;
}

void
sit_at_context_realize (SitATContext *self)
{
  if (self->realized)
    return;

  SIT_DEBUG (A11Y, "Realizing AT context '%s'", G_OBJECT_TYPE_NAME (self));
  SIT_AT_CONTEXT_GET_CLASS (self)->realize (self);

  self->realized = TRUE;

  g_object_notify_by_pspec (G_OBJECT (self), obj_props[PROP_REALIZED]);
}

void
sit_at_context_unrealize (SitATContext *self)
{
  if (!self->realized)
    return;

  SIT_DEBUG (A11Y, "Unrealizing AT context '%s'", G_OBJECT_TYPE_NAME (self));
  SIT_AT_CONTEXT_GET_CLASS (self)->unrealize (self);

  self->realized = FALSE;
}

/*< private >
 * sit_at_context_update:
 * @self: a `SitATContext`
 *
 * Notifies the AT connected to this `SitATContext` that the accessible
 * state and its properties have changed.
 */
void
sit_at_context_update (SitATContext *self)
{
  g_return_if_fail (SIT_IS_AT_CONTEXT (self));

  if (!self->realized)
    return;

  /* There's no point in notifying of state changes if there weren't any */
  if (self->updated_properties == 0 &&
      self->updated_relations == 0 &&
      self->updated_states == 0)
    return;

  SIT_AT_CONTEXT_GET_CLASS (self)->state_change (self,
                                                 self->updated_states, self->updated_properties, self->updated_relations,
                                                 self->states, self->properties, self->relations);
  g_signal_emit (self, obj_signals[STATE_CHANGE], 0);

  self->updated_properties = 0;
  self->updated_relations = 0;
  self->updated_states = 0;
}

/*< private >
 * sit_at_context_set_accessible_state:
 * @self: a `SitATContext`
 * @state: a `SitAccessibleState`
 * @value: (nullable): `SitAccessibleValue`
 *
 * Sets the @value for the given @state of a `SitATContext`.
 *
 * If @value is %NULL, the state is unset.
 *
 * This function will accumulate state changes until sit_at_context_update()
 * is called.
 */
void
sit_at_context_set_accessible_state (SitATContext       *self,
                                     SitAccessibleState  state,
                                     SitAccessibleValue *value)
{
  g_return_if_fail (SIT_IS_AT_CONTEXT (self));

  gboolean res = FALSE;

  if (value != NULL)
    res = sit_accessible_attribute_set_add (self->states, state, value);
  else
    res = sit_accessible_attribute_set_remove (self->states, state);

  if (res)
    self->updated_states |= (1 << state);
}

/*< private >
 * sit_at_context_has_accessible_state:
 * @self: a `SitATContext`
 * @state: a `SitAccessibleState`
 *
 * Checks whether a `SitATContext` has the given @state set.
 *
 * Returns: %TRUE, if the accessible state is set
 */
gboolean
sit_at_context_has_accessible_state (SitATContext       *self,
                                     SitAccessibleState  state)
{
  g_return_val_if_fail (SIT_IS_AT_CONTEXT (self), FALSE);

  return sit_accessible_attribute_set_contains (self->states, state);
}

/*< private >
 * sit_at_context_get_accessible_state:
 * @self: a `SitATContext`
 * @state: a `SitAccessibleState`
 *
 * Retrieves the value for the accessible state of a `SitATContext`.
 *
 * Returns: (transfer none): the value for the given state
 */
SitAccessibleValue *
sit_at_context_get_accessible_state (SitATContext       *self,
                                     SitAccessibleState  state)
{
  g_return_val_if_fail (SIT_IS_AT_CONTEXT (self), NULL);

  return sit_accessible_attribute_set_get_value (self->states, state);
}

/*< private >
 * sit_at_context_set_accessible_property:
 * @self: a `SitATContext`
 * @property: a `SitAccessibleProperty`
 * @value: (nullable): `SitAccessibleValue`
 *
 * Sets the @value for the given @property of a `SitATContext`.
 *
 * If @value is %NULL, the property is unset.
 *
 * This function will accumulate property changes until sit_at_context_update()
 * is called.
 */
void
sit_at_context_set_accessible_property (SitATContext          *self,
                                        SitAccessibleProperty  property,
                                        SitAccessibleValue    *value)
{
  g_return_if_fail (SIT_IS_AT_CONTEXT (self));

  gboolean res = FALSE;

  if (value != NULL)
    res = sit_accessible_attribute_set_add (self->properties, property, value);
  else
    res = sit_accessible_attribute_set_remove (self->properties, property);

  if (res && self->realized)
    self->updated_properties |= (1 << property);
}

/*< private >
 * sit_at_context_has_accessible_property:
 * @self: a `SitATContext`
 * @property: a `SitAccessibleProperty`
 *
 * Checks whether a `SitATContext` has the given @property set.
 *
 * Returns: %TRUE, if the accessible property is set
 */
gboolean
sit_at_context_has_accessible_property (SitATContext          *self,
                                        SitAccessibleProperty  property)
{
  g_return_val_if_fail (SIT_IS_AT_CONTEXT (self), FALSE);

  return sit_accessible_attribute_set_contains (self->properties, property);
}

/*< private >
 * sit_at_context_get_accessible_property:
 * @self: a `SitATContext`
 * @property: a `SitAccessibleProperty`
 *
 * Retrieves the value for the accessible property of a `SitATContext`.
 *
 * Returns: (transfer none): the value for the given property
 */
SitAccessibleValue *
sit_at_context_get_accessible_property (SitATContext          *self,
                                        SitAccessibleProperty  property)
{
  g_return_val_if_fail (SIT_IS_AT_CONTEXT (self), NULL);

  return sit_accessible_attribute_set_get_value (self->properties, property);
}

static void
append_to_accessible_relation (SitATContext          *self,
                               SitAccessibleRelation  relation,
                               SitAccessible         *accessible)
{
  g_return_if_fail (SIT_IS_AT_CONTEXT (self));
  SitAccessibleValue *target_value;

  if (sit_accessible_attribute_set_contains (self->relations, relation))
    {
      target_value = sit_accessible_value_ref (sit_accessible_attribute_set_get_value (self->relations, relation));
    }
  else
    {
      target_value = sit_reference_list_accessible_value_new (NULL);
      sit_accessible_attribute_set_add (self->relations, relation, target_value);
    }

  sit_reference_list_accessible_value_append (target_value, accessible);

  sit_accessible_value_unref (target_value);

  self->updated_relations |= (1 << relation);
}

static void
remove_from_accessible_relation (SitATContext          *self,
                                 SitAccessibleRelation  relation,
                                 SitAccessible         *accessible)
{
  g_return_if_fail (SIT_IS_AT_CONTEXT (self));
  SitAccessibleValue * target_value;

  if (!sit_accessible_attribute_set_contains (self->relations, relation))
    return;

  target_value = sit_accessible_attribute_set_get_value (self->relations, relation);
  sit_reference_list_accessible_value_remove (target_value, accessible);

  self->updated_relations |= (1 << relation);
}

static void
update_reverse_relation (SitATContext *self, SitAccessibleRelation relation, SitAccessibleValue *value)
{
  struct {
    SitAccessibleRelation rel;
    SitAccessibleRelation reverse_rel;
  } reverse_rels_map[] = {
    { SIT_ACCESSIBLE_RELATION_LABELLED_BY, SIT_ACCESSIBLE_RELATION_LABEL_FOR },
    { SIT_ACCESSIBLE_RELATION_DESCRIBED_BY, SIT_ACCESSIBLE_RELATION_DESCRIPTION_FOR },
    { SIT_ACCESSIBLE_RELATION_CONTROLS, SIT_ACCESSIBLE_RELATION_CONTROLLED_BY },
    { SIT_ACCESSIBLE_RELATION_DETAILS, SIT_ACCESSIBLE_RELATION_DETAILS_FOR },
    { SIT_ACCESSIBLE_RELATION_ERROR_MESSAGE, SIT_ACCESSIBLE_RELATION_ERROR_MESSAGE_FOR },
    { SIT_ACCESSIBLE_RELATION_FLOW_TO, SIT_ACCESSIBLE_RELATION_FLOW_FROM },
  };

  GList *l;
  SitATContext *related_context;
  for (int i = 0; i < G_N_ELEMENTS (reverse_rels_map); i++)
    {
      if (relation == reverse_rels_map[i].rel)
        {
          if (value)
            {
              for (l = sit_reference_list_accessible_value_get (value); l; l = l->next)
                {
                  related_context = sit_accessible_get_at_context (l->data);
                  append_to_accessible_relation (related_context, reverse_rels_map[i].reverse_rel, self->accessible);
                  g_clear_object (&related_context);
                }
            }
          else
            {
              if (sit_accessible_attribute_set_contains (self->relations, relation))
                {
                  SitAccessibleValue *val = sit_accessible_attribute_set_get_value (self->relations, relation);
                  for (l = sit_reference_list_accessible_value_get (val); l; l = l->next)
                    {
                      related_context = sit_accessible_get_at_context (l->data);
                      if (!related_context)
                        continue;
                      remove_from_accessible_relation (related_context, reverse_rels_map[i].reverse_rel, self->accessible);
                      g_clear_object (&related_context);
                    }
                }
            }
          break;
        }
    }
}

/*< private >
 * sit_at_context_set_accessible_relation:
 * @self: a `SitATContext`
 * @relation: a `SitAccessibleRelation`
 * @value: (nullable): `SitAccessibleValue`
 *
 * Sets the @value for the given @relation of a `SitATContext`.
 *
 * If @value is %NULL, the relation is unset.
 *
 * This function will accumulate relation changes until sit_at_context_update()
 * is called.
 */
void
sit_at_context_set_accessible_relation (SitATContext          *self,
                                        SitAccessibleRelation  relation,
                                        SitAccessibleValue    *value)
{
  g_return_if_fail (SIT_IS_AT_CONTEXT (self));

  gboolean res = FALSE;

  /* We are setting the relation to a new value,
  * so we must get rid of the reverse relations first.
  */
  update_reverse_relation (self, relation, NULL);
  /* Now, we can create the new reverse relations if it makes sense. */
  if (value != NULL)
    update_reverse_relation (self, relation, value);

  if (value != NULL)
    res = sit_accessible_attribute_set_add (self->relations, relation, value);
  else
    res = sit_accessible_attribute_set_remove (self->relations, relation);

  if (res)
    self->updated_relations |= (1 << relation);

}

/*< private >
 * sit_at_context_has_accessible_relation:
 * @self: a `SitATContext`
 * @relation: a `SitAccessibleRelation`
 *
 * Checks whether a `SitATContext` has the given @relation set.
 *
 * Returns: %TRUE, if the accessible relation is set
 */
gboolean
sit_at_context_has_accessible_relation (SitATContext          *self,
                                        SitAccessibleRelation  relation)
{
  g_return_val_if_fail (SIT_IS_AT_CONTEXT (self), FALSE);

  return sit_accessible_attribute_set_contains (self->relations, relation);
}

/*< private >
 * sit_at_context_get_accessible_relation:
 * @self: a `SitATContext`
 * @relation: a `SitAccessibleRelation`
 *
 * Retrieves the value for the accessible relation of a `SitATContext`.
 *
 * Returns: (transfer none): the value for the given relation
 */
SitAccessibleValue *
sit_at_context_get_accessible_relation (SitATContext          *self,
                                        SitAccessibleRelation  relation)
{
  g_return_val_if_fail (SIT_IS_AT_CONTEXT (self), NULL);

  return sit_accessible_attribute_set_get_value (self->relations, relation);
}

/* See ARIA 5.2.8.4, 5.2.8.5 and 5.2.8.6 for the prohibited, from author
 * and from content parts, and the table in
 * https://www.w3.org/WAI/ARIA/apg/practices/names-and-descriptions/
 * for the recommended / not recommended parts. We've made a few changes
 * to the recommendations:
 * - We don't recommend against labelling listitems, sincd SitListView
 *   will put the focus on listitems sometimes.
 * - We don't recommend tab lists being labelled, since SitNotebook does
 *   not have a practical way of doing that.
 */

#define NAME_FROM_AUTHOR  (1 << 6)
#define NAME_FROM_CONTENT (1 << 7)

static guint8 naming[] = {
  [SIT_ACCESSIBLE_ROLE_ALERT] = NAME_FROM_AUTHOR,
  [SIT_ACCESSIBLE_ROLE_ALERT_DIALOG] = NAME_FROM_AUTHOR|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_APPLICATION] = NAME_FROM_AUTHOR|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_ARTICLE] = NAME_FROM_AUTHOR,
  [SIT_ACCESSIBLE_ROLE_BANNER] = NAME_FROM_AUTHOR,
  [SIT_ACCESSIBLE_ROLE_BLOCK_QUOTE] = NAME_FROM_AUTHOR,
  [SIT_ACCESSIBLE_ROLE_BUTTON] = NAME_FROM_AUTHOR|NAME_FROM_CONTENT|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_CAPTION] = SIT_ACCESSIBLE_NAME_PROHIBITED,
  [SIT_ACCESSIBLE_ROLE_CELL] = NAME_FROM_AUTHOR|NAME_FROM_CONTENT,
  [SIT_ACCESSIBLE_ROLE_CHECKBOX] = NAME_FROM_AUTHOR|NAME_FROM_CONTENT|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_COLUMN_HEADER] = NAME_FROM_AUTHOR|NAME_FROM_CONTENT|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_COMBO_BOX] = NAME_FROM_AUTHOR|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_COMMAND] = SIT_ACCESSIBLE_NAME_PROHIBITED,
  [SIT_ACCESSIBLE_ROLE_COMMENT] = NAME_FROM_AUTHOR|NAME_FROM_CONTENT,
  [SIT_ACCESSIBLE_ROLE_COMPOSITE] = SIT_ACCESSIBLE_NAME_PROHIBITED,
  [SIT_ACCESSIBLE_ROLE_DIALOG] = NAME_FROM_AUTHOR|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_DOCUMENT] = NAME_FROM_AUTHOR,
  [SIT_ACCESSIBLE_ROLE_FEED] = NAME_FROM_AUTHOR|SIT_ACCESSIBLE_NAME_RECOMMENDED,
  [SIT_ACCESSIBLE_ROLE_FORM] = NAME_FROM_AUTHOR|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_GENERIC] = SIT_ACCESSIBLE_NAME_PROHIBITED,
  [SIT_ACCESSIBLE_ROLE_GRID] = NAME_FROM_AUTHOR|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_GRID_CELL] = NAME_FROM_AUTHOR|NAME_FROM_CONTENT,
  [SIT_ACCESSIBLE_ROLE_GROUP] = NAME_FROM_AUTHOR,
  [SIT_ACCESSIBLE_ROLE_HEADING] = NAME_FROM_AUTHOR|NAME_FROM_CONTENT|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_IMG] = NAME_FROM_AUTHOR|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_INPUT] = SIT_ACCESSIBLE_NAME_PROHIBITED,
  [SIT_ACCESSIBLE_ROLE_LABEL] = NAME_FROM_AUTHOR|NAME_FROM_CONTENT,
  [SIT_ACCESSIBLE_ROLE_LANDMARK] = SIT_ACCESSIBLE_NAME_PROHIBITED,
  [SIT_ACCESSIBLE_ROLE_LEGEND] = SIT_ACCESSIBLE_NAME_PROHIBITED,
  [SIT_ACCESSIBLE_ROLE_LINK] = NAME_FROM_AUTHOR|NAME_FROM_CONTENT|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_LIST] = NAME_FROM_AUTHOR,
  [SIT_ACCESSIBLE_ROLE_LIST_BOX] = NAME_FROM_AUTHOR|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_LIST_ITEM] = NAME_FROM_AUTHOR,
  [SIT_ACCESSIBLE_ROLE_LOG] = NAME_FROM_AUTHOR,
  [SIT_ACCESSIBLE_ROLE_MAIN] = NAME_FROM_AUTHOR,
  [SIT_ACCESSIBLE_ROLE_MARQUEE] = NAME_FROM_AUTHOR,
  [SIT_ACCESSIBLE_ROLE_MATH] = NAME_FROM_AUTHOR|SIT_ACCESSIBLE_NAME_RECOMMENDED,
  [SIT_ACCESSIBLE_ROLE_METER] = NAME_FROM_AUTHOR|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_MENU] = NAME_FROM_AUTHOR|SIT_ACCESSIBLE_NAME_RECOMMENDED,
  [SIT_ACCESSIBLE_ROLE_MENU_BAR] = NAME_FROM_AUTHOR|SIT_ACCESSIBLE_NAME_RECOMMENDED,
  [SIT_ACCESSIBLE_ROLE_MENU_ITEM] = NAME_FROM_AUTHOR|NAME_FROM_CONTENT|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_MENU_ITEM_CHECKBOX] = NAME_FROM_AUTHOR|NAME_FROM_CONTENT|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_MENU_ITEM_RADIO] = NAME_FROM_AUTHOR|NAME_FROM_CONTENT|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_NAVIGATION] = NAME_FROM_AUTHOR|SIT_ACCESSIBLE_NAME_RECOMMENDED,
  [SIT_ACCESSIBLE_ROLE_NONE] = SIT_ACCESSIBLE_NAME_PROHIBITED,
  [SIT_ACCESSIBLE_ROLE_NOTE] = NAME_FROM_AUTHOR,
  [SIT_ACCESSIBLE_ROLE_OPTION] = NAME_FROM_AUTHOR|NAME_FROM_CONTENT|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_PARAGRAPH] = SIT_ACCESSIBLE_NAME_PROHIBITED,
  [SIT_ACCESSIBLE_ROLE_PRESENTATION] = SIT_ACCESSIBLE_NAME_PROHIBITED,
  [SIT_ACCESSIBLE_ROLE_PROGRESS_BAR] = NAME_FROM_AUTHOR|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_RADIO] = NAME_FROM_AUTHOR|NAME_FROM_CONTENT|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_RADIO_GROUP] = NAME_FROM_AUTHOR|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_RANGE] = SIT_ACCESSIBLE_NAME_PROHIBITED,
  [SIT_ACCESSIBLE_ROLE_REGION] = NAME_FROM_AUTHOR|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_ROW] = NAME_FROM_AUTHOR|NAME_FROM_CONTENT,
  [SIT_ACCESSIBLE_ROLE_ROW_GROUP] = NAME_FROM_AUTHOR|SIT_ACCESSIBLE_NAME_NOT_RECOMMENDED,
  [SIT_ACCESSIBLE_ROLE_ROW_HEADER] = NAME_FROM_AUTHOR|NAME_FROM_CONTENT|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_SCROLLBAR] = NAME_FROM_AUTHOR,
  [SIT_ACCESSIBLE_ROLE_SEARCH] = NAME_FROM_AUTHOR|SIT_ACCESSIBLE_NAME_RECOMMENDED,
  [SIT_ACCESSIBLE_ROLE_SEARCH_BOX] = NAME_FROM_AUTHOR|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_SECTION] = SIT_ACCESSIBLE_NAME_PROHIBITED,
  [SIT_ACCESSIBLE_ROLE_SECTION_HEAD] = SIT_ACCESSIBLE_NAME_PROHIBITED,
  [SIT_ACCESSIBLE_ROLE_SELECT] = SIT_ACCESSIBLE_NAME_PROHIBITED,
  [SIT_ACCESSIBLE_ROLE_SEPARATOR] = NAME_FROM_AUTHOR,
  [SIT_ACCESSIBLE_ROLE_SLIDER] = NAME_FROM_AUTHOR|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_SPIN_BUTTON] = NAME_FROM_AUTHOR|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_STATUS] = NAME_FROM_AUTHOR,
  [SIT_ACCESSIBLE_ROLE_STRUCTURE] = SIT_ACCESSIBLE_NAME_PROHIBITED,
  [SIT_ACCESSIBLE_ROLE_SWITCH] = NAME_FROM_AUTHOR|NAME_FROM_CONTENT|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_TAB] = NAME_FROM_AUTHOR|NAME_FROM_CONTENT|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_TABLE] = NAME_FROM_AUTHOR|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_TAB_LIST] = NAME_FROM_AUTHOR,
  [SIT_ACCESSIBLE_ROLE_TAB_PANEL] = NAME_FROM_AUTHOR|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_TERMINAL] = NAME_FROM_AUTHOR|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_TEXT_BOX] = NAME_FROM_AUTHOR|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_TIME] = NAME_FROM_AUTHOR,
  [SIT_ACCESSIBLE_ROLE_TIMER] = NAME_FROM_AUTHOR,
  [SIT_ACCESSIBLE_ROLE_TOGGLE_BUTTON] = NAME_FROM_AUTHOR|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_TOOLBAR] = NAME_FROM_AUTHOR|SIT_ACCESSIBLE_NAME_RECOMMENDED,
  [SIT_ACCESSIBLE_ROLE_TOOLTIP] = NAME_FROM_AUTHOR|NAME_FROM_CONTENT| SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_TREE] = NAME_FROM_AUTHOR|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_TREE_GRID] = NAME_FROM_AUTHOR|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_TREE_ITEM] = NAME_FROM_AUTHOR|NAME_FROM_CONTENT|SIT_ACCESSIBLE_NAME_REQUIRED,
  [SIT_ACCESSIBLE_ROLE_WIDGET] = NAME_FROM_AUTHOR|NAME_FROM_CONTENT,
  [SIT_ACCESSIBLE_ROLE_WINDOW] = NAME_FROM_AUTHOR,
};

/* < private >
 * sit_accessible_role_supports_name_from_author:
 * @role: a `SitAccessibleRole`
 *
 * Returns whether this role supports setting the label and description
 * properties or the labelled-by and described-by relations.
 *
 * Returns: %TRUE if the role allows labelling
 */
gboolean
sit_accessible_role_supports_name_from_author (SitAccessibleRole role)
{
  return (naming[role] & NAME_FROM_AUTHOR) != 0;
}

/* < private >
 * sit_accessible_role_supports_name_from_content:
 * @role: a `SitAccessibleRole`
 *
 * Returns whether this role will use content of child widgets such
 * as labels for its accessible name and description if no explicit
 * labels are provided.
 *
 * Returns: %TRUE if the role content naming
 */
gboolean
sit_accessible_role_supports_name_from_content (SitAccessibleRole role)
{
  return (naming[role] & NAME_FROM_CONTENT) != 0;
}

/* < private >
 * sit_accessible_role_get_nameing:
 * @role: a `SitAccessibleRole`
 *
 * Returns naming information for this role.
 *
 * Returns: information about naming requirements for the role
 */
SitAccessibleNaming
sit_accessible_role_get_naming (SitAccessibleRole role)
{
  return (SitAccessibleNaming) (naming[role] & ~(NAME_FROM_AUTHOR|NAME_FROM_CONTENT));
}

gboolean
sit_at_context_is_nested_button (SitATContext *self)
{
  SitAccessible *accessible;
  SitWidget *widget, *parent;

  accessible = sit_at_context_get_accessible (self);

  if (!SIT_IS_WIDGET (accessible))
    return FALSE;

  widget = SIT_WIDGET (accessible);
  parent = sit_widget_get_parent (widget);

  if ((SIT_IS_TOGGLE_BUTTON (widget) && SIT_IS_DROP_DOWN (parent)) ||
      (SIT_IS_TOGGLE_BUTTON (widget) && SIT_IS_MENU_BUTTON (parent)) ||
      (SIT_IS_BUTTON (widget) && SIT_IS_COLOR_DIALOG_BUTTON (parent)) ||
      (SIT_IS_BUTTON (widget) && SIT_IS_FONT_DIALOG_BUTTON (parent)) ||
      (SIT_IS_BUTTON (widget) && SIT_IS_SCALE_BUTTON (parent))
#ifdef G_OS_UNIX
      || (SIT_IS_PRINTER_OPTION_WIDGET (parent) &&
          (SIT_IS_CHECK_BUTTON (widget) ||
           SIT_IS_DROP_DOWN (widget) ||
           SIT_IS_ENTRY (widget) ||
           SIT_IS_IMAGE (widget) ||
           SIT_IS_LABEL (widget) ||
           SIT_IS_BUTTON (widget)))
#endif
      )
    return TRUE;

  return FALSE;
}

static SitATContext *
get_parent_context (SitATContext *self)
{
  SitAccessible *accessible, *parent;

  accessible = sit_at_context_get_accessible (self);
  parent = sit_accessible_get_accessible_parent (accessible);
  if (parent)
    {
      SitATContext *context = sit_accessible_get_at_context (parent);
      g_object_unref (parent);
      return context;
    }

  return g_object_ref (self);
}

static inline gboolean
not_just_space (const char *text)
{
  for (const char *p = text; *p; p = g_utf8_next_char (p))
    {
      if (!g_unichar_isspace (g_utf8_get_char (p)))
        return TRUE;
    }

  return FALSE;
}

static inline void
append_with_space (GString    *str,
                   const char *text)
{
  if (str->len > 0)
    g_string_append (str, " ");
  g_string_append (str, text);
}

/* See the WAI-ARIA § 4.3, "Accessible Name and Description Computation",
 * and https://www.w3.org/TR/accname-1.2/
 */

static void
sit_at_context_get_text_accumulate (SitATContext          *self,
                                    GPtrArray             *nodes,
                                    GString               *res,
                                    SitAccessibleProperty  property,
                                    SitAccessibleRelation  relation,
                                    gboolean               is_ref,
                                    gboolean               is_child,
                                    gboolean               check_duplicates)
{
  SitAccessibleValue *value = NULL;

  /* Step 2.A */
  if (!is_ref)
    {
      if (sit_accessible_attribute_set_contains (self->states, SIT_ACCESSIBLE_STATE_HIDDEN))
        {
          value = sit_accessible_attribute_set_get_value (self->states, SIT_ACCESSIBLE_STATE_HIDDEN);

          if (sit_boolean_accessible_value_get (value))
            return;
        }
    }

  if (sit_accessible_role_supports_name_from_author (self->accessible_role))
    {
      /* Step 2.B */
      if (!is_ref && sit_accessible_attribute_set_contains (self->relations, relation))
        {
          value = sit_accessible_attribute_set_get_value (self->relations, relation);

          GList *list = sit_reference_list_accessible_value_get (value);

          for (GList *l = list; l != NULL; l = l->next)
            {
              SitAccessible *rel = SIT_ACCESSIBLE (l->data);
              if (!g_ptr_array_find (nodes, rel, NULL))
                {
                  SitATContext *rel_context = sit_accessible_get_at_context (rel);

                  g_ptr_array_add (nodes, rel);
                  sit_at_context_get_text_accumulate (rel_context, nodes, res, property, relation, TRUE, FALSE, check_duplicates);

                  g_object_unref (rel_context);
                }
            }

          return;
        }

      /* Step 2.C */
      if (sit_accessible_attribute_set_contains (self->properties, property))
        {
          value = sit_accessible_attribute_set_get_value (self->properties, property);

          char *str = (char *) sit_string_accessible_value_get (value);
          if (str[0] != '\0')
            {
              append_with_space (res, sit_string_accessible_value_get (value));
              return;
            }
        }
    }

  /* Step 2.E */
  if ((property == SIT_ACCESSIBLE_PROPERTY_LABEL && is_child) || (relation == SIT_ACCESSIBLE_RELATION_LABELLED_BY && is_ref))
    {
      if (self->accessible_role == SIT_ACCESSIBLE_ROLE_TEXT_BOX)
        {
          if (SIT_IS_EDITABLE (self->accessible))
            {
              const char *text = sit_editable_get_text (SIT_EDITABLE (self->accessible));
            if (text && not_just_space (text))
              append_with_space (res, text);
          }
        return;
      }
      else if (sit_accessible_role_is_range_subclass (self->accessible_role))
        {
          if (sit_accessible_attribute_set_contains (self->properties, SIT_ACCESSIBLE_PROPERTY_VALUE_TEXT))
            {
              value = sit_accessible_attribute_set_get_value (self->properties, SIT_ACCESSIBLE_PROPERTY_VALUE_TEXT);
              append_with_space (res, sit_string_accessible_value_get (value));
            }
          else if (sit_accessible_attribute_set_contains (self->properties, SIT_ACCESSIBLE_PROPERTY_VALUE_NOW))
            {
              value = sit_accessible_attribute_set_get_value (self->properties, SIT_ACCESSIBLE_PROPERTY_VALUE_NOW);
              if (res->len > 0)
                g_string_append (res, " ");
              g_string_append_printf (res, "%g", sit_number_accessible_value_get (value));
            }

          return;
        }
      }

  /* Step 2.F */
  if (sit_accessible_role_supports_name_from_content (self->accessible_role) || is_ref || is_child)
    {
      if (SIT_IS_WIDGET (self->accessible))
        {
          GString *s = g_string_new ("");

          for (SitWidget *child = sit_widget_get_first_child (SIT_WIDGET (self->accessible));
               child != NULL;
               child = sit_widget_get_next_sibling (child))
            {
              SitAccessible *rel = SIT_ACCESSIBLE (child);
              SitATContext *rel_context = sit_accessible_get_at_context (rel);

              sit_at_context_get_text_accumulate (rel_context, nodes, s, property, relation, FALSE, TRUE, check_duplicates);

              g_object_unref (rel_context);
            }

           if (s->len > 0)
             {
               append_with_space (res, s->str);
               g_string_free (s, TRUE);
               return;
             }

           g_string_free (s, TRUE);
        }
    }

  /* Step 2.I */
  if (SIT_IS_WIDGET (self->accessible))
    {
      const char *text = sit_widget_get_tooltip_text (SIT_WIDGET (self->accessible));
      if (text && not_just_space (text))
        {
          gboolean append = !check_duplicates;

          if (!append)
            {
              char *description = sit_at_context_get_description_internal (self, FALSE);
              char *name = sit_at_context_get_name_internal (self, FALSE);

              append =
                (property == SIT_ACCESSIBLE_PROPERTY_LABEL && strcmp (text, description) != 0) ||
                (property == SIT_ACCESSIBLE_PROPERTY_DESCRIPTION && strcmp (text, name) != 0);

              g_free (description);
              g_free (name);
            }

          if (append)
            append_with_space (res, text);
        }
    }
}

static char *
sit_at_context_get_text (SitATContext          *self,
                         SitAccessibleProperty  property,
                         SitAccessibleRelation  relation,
gboolean              check_duplicates)
{
  SitATContext *parent = NULL;

  g_return_val_if_fail (SIT_IS_AT_CONTEXT (self), NULL);

  /* Step 1 */
  if (sit_accessible_role_get_naming (self->accessible_role) == SIT_ACCESSIBLE_NAME_PROHIBITED)
    return g_strdup ("");

  /* We special case this here since it is a common pattern:
   * We have a 'wrapper' object, like a SitDropdown which
   * contains a toggle button. The dropdown appears in the
   * ui file and carries all the a11y attributes, but the
   * focus ends up on the toggle button.
   */
  if (sit_at_context_is_nested_button (self))
    {
      parent = get_parent_context (self);
      self = parent;
      if (sit_at_context_is_nested_button (self))
        {
          parent = get_parent_context (parent);
          g_object_unref (self);
          self = parent;
        }
    }

  GPtrArray *nodes = g_ptr_array_new ();
  GString *res = g_string_new ("");

  /* Step 2 */
  sit_at_context_get_text_accumulate (self, nodes, res, property, relation, FALSE, FALSE, check_duplicates);

  g_ptr_array_unref (nodes);

  g_clear_object (&parent);

  return g_string_free (res, FALSE);
}

static char *
sit_at_context_get_name_internal (SitATContext *self, gboolean check_duplicates)
{
  return sit_at_context_get_text (self, SIT_ACCESSIBLE_PROPERTY_LABEL, SIT_ACCESSIBLE_RELATION_LABELLED_BY, check_duplicates);
}

/*< private >
 * sit_at_context_get_name:
 * @self: a `SitATContext`
 *
 * Retrieves the accessible name of the `SitATContext`.
 *
 * This is a convenience function meant to be used by `SitATContext` implementations.
 *
 * Returns: (transfer full): the label of the `SitATContext`
 */
char *
sit_at_context_get_name (SitATContext *self)
{
  /*
  * We intentionally don't check for duplicates here, as the name
  * is more important, and we want the tooltip as the name
  * if everything else fails.
  */
  return sit_at_context_get_name_internal (self, FALSE);
}

static char *
sit_at_context_get_description_internal (SitATContext *self, gboolean check_duplicates)
{
  return sit_at_context_get_text (self, SIT_ACCESSIBLE_PROPERTY_DESCRIPTION, SIT_ACCESSIBLE_RELATION_DESCRIBED_BY, check_duplicates);
}

/*< private >
 * sit_at_context_get_description:
 * @self: a `SitATContext`
 *
 * Retrieves the accessible description of the `SitATContext`.
 *
 * This is a convenience function meant to be used by `SitATContext` implementations.
 *
 * Returns: (transfer full): the label of the `SitATContext`
 */
char *
sit_at_context_get_description (SitATContext *self)
{
  return sit_at_context_get_description_internal (self, TRUE);
}

void
sit_at_context_platform_changed (SitATContext                *self,
                                 SitAccessiblePlatformChange  change)
{
  sit_at_context_realize (self);

  SIT_AT_CONTEXT_GET_CLASS (self)->platform_change (self, change);
}

void
sit_at_context_bounds_changed (SitATContext *self)
{
  if (!self->realized)
    return;

  SIT_AT_CONTEXT_GET_CLASS (self)->bounds_change (self);
}

void
sit_at_context_child_changed (SitATContext             *self,
                              SitAccessibleChildChange  change,
                              SitAccessible            *child)
{
  if (!self->realized)
    return;

  SIT_AT_CONTEXT_GET_CLASS (self)->child_change (self, change, child);
}

void
sit_at_context_announce (SitATContext                      *self,
                         const char                        *message,
                         SitAccessibleAnnouncementPriority  priority)
{
  if (!self->realized)
    return;

  SIT_AT_CONTEXT_GET_CLASS (self)->announce (self, message, priority);
}

void
sit_at_context_update_caret_position (SitATContext *self)
{
  if (!self->realized)
    return;

  SIT_AT_CONTEXT_GET_CLASS (self)->update_caret_position (self);
}

void
sit_at_context_update_selection_bound (SitATContext *self)
{
  if (!self->realized)
    return;

  SIT_AT_CONTEXT_GET_CLASS (self)->update_selection_bound (self);
}

void
sit_at_context_update_text_contents (SitATContext *self,
                                     SitAccessibleTextContentChange change,
                                     unsigned int start,
                                     unsigned int end)
{
  if (!self->realized)
    return;

  SIT_AT_CONTEXT_GET_CLASS (self)->update_text_contents (self, change, start, end);
}
