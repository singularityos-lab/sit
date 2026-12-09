/*
 * Copyright (c) 2013 Red Hat, Inc.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
 * or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU Lesser General Public
 * License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program; if not, write to the Free Software Foundation,
 * Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
 *
 * Author: Alexander Larsson <alexl@redhat.com>
 *
 */

#include "config.h"

#include <sit/sit.h>
#include "sitstack.h"
#include "sitenums.h"
#include "sitaccessibleprivate.h"
#include "sitatcontextprivate.h"
#include "sitprivate.h"
#include "sitprogresstrackerprivate.h"
#include "sitsettingsprivate.h"
#include "sit/render/sitrendersnapshot.h"
#include "sitwidgetprivate.h"
#include "sitsingleselection.h"
#include "sitlistlistmodelprivate.h"
#include <math.h>
#include <string.h>

/**
 * SitStack:
 *
 * Shows one of its children at a time.
 *
 * <picture>
 *   <source srcset="stack-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitStack" src="stack.png">
 * </picture>
 *
 * In contrast to `SitNotebook`, `SitStack` does not provide a means
 * for users to change the visible child. Instead, a separate widget
 * such as [class@Sit.StackSwitcher] or [class@Sit.StackSidebar] can
 * be used with `SitStack` to provide this functionality.
 *
 * Transitions between pages can be animated as slides or fades. This
 * can be controlled with [method@Sit.Stack.set_transition_type].
 * These animations respect the [property@Sit.Settings:sit-enable-animations]
 * setting.
 *
 * `SitStack` maintains a [class@Sit.StackPage] object for each added
 * child, which holds additional per-child properties. You
 * obtain the `SitStackPage` for a child with [method@Sit.Stack.get_page]
 * and you can obtain a `SitSelectionModel` containing all the pages
 * with [method@Sit.Stack.get_pages].
 *
 * # SitStack as SitBuildable
 *
 * To set child-specific properties in a .ui file, create `SitStackPage`
 * objects explicitly, and set the child widget as a property on it:
 *
 * ```xml
 *   <object class="SitStack" id="stack">
 *     <child>
 *       <object class="SitStackPage">
 *         <property name="name">page1</property>
 *         <property name="title">In the beginning…</property>
 *         <property name="child">
 *           <object class="SitLabel">
 *             <property name="label">It was dark</property>
 *           </object>
 *         </property>
 *       </object>
 *     </child>
 * ```
 *
 * # CSS nodes
 *
 * `SitStack` has a single CSS node named stack.
 *
 * # Accessibility
 *
 * `SitStack` uses the [enum@Sit.AccessibleRole.tab_panel] role for the stack
 * pages, which are the accessible parent objects of the child widgets.
 */

/**
 * SitStackTransitionType:
 * @SIT_STACK_TRANSITION_TYPE_NONE: No transition
 * @SIT_STACK_TRANSITION_TYPE_CROSSFADE: A cross-fade
 * @SIT_STACK_TRANSITION_TYPE_SLIDE_RIGHT: Slide from left to right
 * @SIT_STACK_TRANSITION_TYPE_SLIDE_LEFT: Slide from right to left
 * @SIT_STACK_TRANSITION_TYPE_SLIDE_UP: Slide from bottom up
 * @SIT_STACK_TRANSITION_TYPE_SLIDE_DOWN: Slide from top down
 * @SIT_STACK_TRANSITION_TYPE_SLIDE_LEFT_RIGHT: Slide from left or right according to the children order
 * @SIT_STACK_TRANSITION_TYPE_SLIDE_UP_DOWN: Slide from top down or bottom up according to the order
 * @SIT_STACK_TRANSITION_TYPE_OVER_UP: Cover the old page by sliding up
 * @SIT_STACK_TRANSITION_TYPE_OVER_DOWN: Cover the old page by sliding down
 * @SIT_STACK_TRANSITION_TYPE_OVER_LEFT: Cover the old page by sliding to the left
 * @SIT_STACK_TRANSITION_TYPE_OVER_RIGHT: Cover the old page by sliding to the right
 * @SIT_STACK_TRANSITION_TYPE_UNDER_UP: Uncover the new page by sliding up
 * @SIT_STACK_TRANSITION_TYPE_UNDER_DOWN: Uncover the new page by sliding down
 * @SIT_STACK_TRANSITION_TYPE_UNDER_LEFT: Uncover the new page by sliding to the left
 * @SIT_STACK_TRANSITION_TYPE_UNDER_RIGHT: Uncover the new page by sliding to the right
 * @SIT_STACK_TRANSITION_TYPE_OVER_UP_DOWN: Cover the old page sliding up or uncover the new page sliding down, according to order
 * @SIT_STACK_TRANSITION_TYPE_OVER_DOWN_UP: Cover the old page sliding down or uncover the new page sliding up, according to order
 * @SIT_STACK_TRANSITION_TYPE_OVER_LEFT_RIGHT: Cover the old page sliding left or uncover the new page sliding right, according to order
 * @SIT_STACK_TRANSITION_TYPE_OVER_RIGHT_LEFT: Cover the old page sliding right or uncover the new page sliding left, according to order
 * @SIT_STACK_TRANSITION_TYPE_ROTATE_LEFT: Pretend the pages are sides of a cube and rotate that cube to the left
 * @SIT_STACK_TRANSITION_TYPE_ROTATE_RIGHT: Pretend the pages are sides of a cube and rotate that cube to the right
 * @SIT_STACK_TRANSITION_TYPE_ROTATE_LEFT_RIGHT: Pretend the pages are sides of a cube and rotate that cube to the left or right according to the children order
 *
 * Possible transitions between pages in a `SitStack` widget.
 *
 * New values may be added to this enumeration over time.
 */

/**
 * SitStackPage:
 *
 * An auxiliary class used by `SitStack`.
 */

/* TODO:
 *  filter events out events to the last_child widget during transitions
 */

struct _SitStack {
  SitWidget parent_instance;
};

typedef struct _SitStackClass SitStackClass;
struct _SitStackClass {
  SitWidgetClass parent_class;
};

typedef struct {
  GPtrArray *children;

  SitStackPage *visible_child;

  gboolean homogeneous[2];

  SitStackTransitionType transition_type;
  guint transition_duration;

  SitStackPage *last_visible_child;
  guint tick_id;
  SitProgressTracker tracker;
  gboolean first_frame_skipped;

  int last_visible_widget_width;
  int last_visible_widget_height;

  gboolean interpolate_size;

  SitStackTransitionType active_transition_type;

  SitSelectionModel *pages;

} SitStackPrivate;

static void sit_stack_buildable_interface_init (SitBuildableIface *iface);
static void sit_stack_accessible_init (SitAccessibleInterface *iface);

G_DEFINE_TYPE_WITH_CODE (SitStack, sit_stack, SIT_TYPE_WIDGET,
                         G_ADD_PRIVATE (SitStack)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_ACCESSIBLE,
                                                sit_stack_accessible_init)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE,
                                                sit_stack_buildable_interface_init))
enum  {
  PROP_0,
  PROP_HHOMOGENEOUS,
  PROP_VHOMOGENEOUS,
  PROP_VISIBLE_CHILD,
  PROP_VISIBLE_CHILD_NAME,
  PROP_TRANSITION_DURATION,
  PROP_TRANSITION_TYPE,
  PROP_TRANSITION_RUNNING,
  PROP_INTERPOLATE_SIZE,
  PROP_PAGES,
  LAST_PROP
};

enum
{
  CHILD_PROP_0,
  CHILD_PROP_CHILD,
  CHILD_PROP_NAME,
  CHILD_PROP_TITLE,
  CHILD_PROP_ICON_NAME,
  CHILD_PROP_NEEDS_ATTENTION,
  CHILD_PROP_VISIBLE,
  CHILD_PROP_USE_UNDERLINE,
  LAST_CHILD_PROP,

  PROP_ACCESSIBLE_ROLE
};

struct _SitStackPage
{
  GObject parent_instance;

  SitWidget *widget;
  char *name;
  char *title;
  char *icon_name;
  SitWidget *last_focus;

  SitStackPage *next_page;

  SitATContext *at_context;

  guint needs_attention : 1;
  guint visible         : 1;
  guint use_underline   : 1;
  guint in_destruction  : 1;
};

typedef struct _SitStackPageClass SitStackPageClass;
struct _SitStackPageClass
{
  GObjectClass parent_class;
};

static GParamSpec *stack_props[LAST_PROP] = { NULL, };
static GParamSpec *stack_page_props[LAST_CHILD_PROP] = { NULL, };

static SitATContext *
sit_stack_page_accessible_get_at_context (SitAccessible *accessible)
{
  SitStackPage *page = SIT_STACK_PAGE (accessible);

  if (page->in_destruction)
    {
      SIT_DEBUG (A11Y, "ATContext for “%s” [%p] accessed during destruction",
                       G_OBJECT_TYPE_NAME (accessible),
                       accessible);
      return NULL;
    }

  if (page->at_context == NULL)
    {
      SitAccessibleRole role = SIT_ACCESSIBLE_ROLE_TAB_PANEL;
      SitDisplay *display;

      if (page->widget != NULL)
        display = sit_widget_get_display (page->widget);
      else
        display = sit_display_get_default ();

      page->at_context = sit_at_context_create (role, accessible, display);
      if (page->at_context == NULL)
        return NULL;
    }

  return g_object_ref (page->at_context);
}

static gboolean
sit_stack_page_accessible_get_platform_state (SitAccessible              *self,
                                              SitAccessiblePlatformState  state)
{
  return FALSE;
}

static SitAccessible *
sit_stack_page_accessible_get_accessible_parent (SitAccessible *accessible)
{
  SitStackPage *page = SIT_STACK_PAGE (accessible);
  SitWidget *parent;

  if (page->widget == NULL)
    return NULL;

  parent = _sit_widget_get_parent (page->widget);

  return SIT_ACCESSIBLE (g_object_ref (parent));
}

static SitAccessible *
sit_stack_page_accessible_get_first_accessible_child (SitAccessible *accessible)
{
  SitStackPage *page = SIT_STACK_PAGE (accessible);

  if (page->widget == NULL)
    return NULL;

  return SIT_ACCESSIBLE (g_object_ref (page->widget));
}

static SitAccessible *
sit_stack_page_accessible_get_next_accessible_sibling (SitAccessible *accessible)
{
  SitStackPage *page = SIT_STACK_PAGE (accessible);

  if (page->next_page == NULL)
    return NULL;

  return SIT_ACCESSIBLE (g_object_ref (page->next_page));
}

static gboolean
sit_stack_page_accessible_get_bounds (SitAccessible *accessible,
                                      int           *x,
                                      int           *y,
                                      int           *width,
                                      int           *height)
{
  SitStackPage *page = SIT_STACK_PAGE (accessible);
  if (page->widget != NULL)
    return sit_accessible_get_bounds (SIT_ACCESSIBLE (page->widget), x, y, width, height);
  else
    return FALSE;
}

static void
sit_stack_page_accessible_init (SitAccessibleInterface *iface)
{
  iface->get_at_context = sit_stack_page_accessible_get_at_context;
  iface->get_platform_state = sit_stack_page_accessible_get_platform_state;
  iface->get_accessible_parent = sit_stack_page_accessible_get_accessible_parent;
  iface->get_first_accessible_child = sit_stack_page_accessible_get_first_accessible_child;
  iface->get_next_accessible_sibling = sit_stack_page_accessible_get_next_accessible_sibling;
  iface->get_bounds = sit_stack_page_accessible_get_bounds;
}

G_DEFINE_TYPE_WITH_CODE (SitStackPage, sit_stack_page, G_TYPE_OBJECT,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_ACCESSIBLE,
                                                sit_stack_page_accessible_init))

static void
sit_stack_page_init (SitStackPage *page)
{
  page->visible = TRUE;
}

static void
sit_stack_page_finalize (GObject *object)
{
  SitStackPage *page = SIT_STACK_PAGE (object);

  g_clear_object (&page->widget);
  g_free (page->name);
  g_free (page->title);
  g_free (page->icon_name);

  if (page->last_focus)
    g_object_remove_weak_pointer (G_OBJECT (page->last_focus),
                                  (gpointer *)&page->last_focus);

  G_OBJECT_CLASS (sit_stack_page_parent_class)->finalize (object);
}

static void
sit_stack_page_dispose (GObject *object)
{
  SitStackPage *page = SIT_STACK_PAGE (object);

  page->in_destruction = TRUE;

  g_clear_object (&page->at_context);

  G_OBJECT_CLASS (sit_stack_page_parent_class)->dispose (object);
}

static void
sit_stack_page_get_property (GObject      *object,
                             guint         property_id,
                             GValue       *value,
                             GParamSpec   *pspec)
{
  SitStackPage *info = SIT_STACK_PAGE (object);

  switch (property_id)
    {
    case CHILD_PROP_CHILD:
      g_value_set_object (value, info->widget);
      break;

    case CHILD_PROP_NAME:
      g_value_set_string (value, sit_stack_page_get_name (info));
      break;

    case CHILD_PROP_TITLE:
      g_value_set_string (value, sit_stack_page_get_title (info));
      break;

    case CHILD_PROP_ICON_NAME:
      g_value_set_string (value, sit_stack_page_get_icon_name (info));
      break;

    case CHILD_PROP_NEEDS_ATTENTION:
      g_value_set_boolean (value, sit_stack_page_get_needs_attention (info));
      break;

    case CHILD_PROP_VISIBLE:
      g_value_set_boolean (value, sit_stack_page_get_visible (info));
      break;

    case CHILD_PROP_USE_UNDERLINE:
      g_value_set_boolean (value, sit_stack_page_get_use_underline (info));
      break;

    case PROP_ACCESSIBLE_ROLE:
      g_value_set_enum (value, SIT_ACCESSIBLE_ROLE_TAB_PANEL);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_stack_page_set_property (GObject      *object,
                             guint         property_id,
                             const GValue *value,
                             GParamSpec   *pspec)
{
  SitStackPage *info = SIT_STACK_PAGE (object);

  switch (property_id)
    {
    case CHILD_PROP_CHILD:
      g_set_object (&info->widget, g_value_get_object (value));
      sit_accessible_set_accessible_parent (SIT_ACCESSIBLE (info->widget),
                                            SIT_ACCESSIBLE (info),
                                            NULL);
      break;

    case CHILD_PROP_NAME:
      sit_stack_page_set_name (info, g_value_get_string (value));
      break;

    case CHILD_PROP_TITLE:
      sit_stack_page_set_title (info, g_value_get_string (value));
      break;

    case CHILD_PROP_ICON_NAME:
      sit_stack_page_set_icon_name (info, g_value_get_string (value));
      break;

    case CHILD_PROP_NEEDS_ATTENTION:
      sit_stack_page_set_needs_attention (info, g_value_get_boolean (value));
      break;

    case CHILD_PROP_VISIBLE:
      sit_stack_page_set_visible (info, g_value_get_boolean (value));
      break;

    case CHILD_PROP_USE_UNDERLINE:
      sit_stack_page_set_use_underline (info, g_value_get_boolean (value));
      break;

    case PROP_ACCESSIBLE_ROLE:
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_stack_page_constructed (GObject *gobject)
{
  SitStackPage *self = SIT_STACK_PAGE (gobject);

  if (G_UNLIKELY (self->widget == NULL))
    g_error ("SitStackPage '%s' [%p] is missing a child widget",
             self->name != NULL ? self->name : "<unnamed>",
             self);

  G_OBJECT_CLASS (sit_stack_page_parent_class)->constructed (gobject);
}

static void
sit_stack_page_class_init (SitStackPageClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);

  object_class->finalize = sit_stack_page_finalize;
  object_class->dispose = sit_stack_page_dispose;
  object_class->get_property = sit_stack_page_get_property;
  object_class->set_property = sit_stack_page_set_property;
  object_class->constructed = sit_stack_page_constructed;

  /**
   * SitStackPage:child:
   *
   * The child that this page is for.
   */
  stack_page_props[CHILD_PROP_CHILD] =
    g_param_spec_object ("child", NULL, NULL,
                         SIT_TYPE_WIDGET,
                         SIT_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY);

  /**
   * SitStackPage:name:
   *
   * The name of the child page.
   */
  stack_page_props[CHILD_PROP_NAME] =
    g_param_spec_string ("name", NULL, NULL,
                         NULL,
                         SIT_PARAM_READWRITE);

  /**
   * SitStackPage:title:
   *
   * The title of the child page.
   */
  stack_page_props[CHILD_PROP_TITLE] =
    g_param_spec_string ("title", NULL, NULL,
                         NULL,
                         SIT_PARAM_READWRITE);

  /**
   * SitStackPage:icon-name:
   *
   * The icon name of the child page.
   */
  stack_page_props[CHILD_PROP_ICON_NAME] =
    g_param_spec_string ("icon-name", NULL, NULL,
                         NULL,
                         SIT_PARAM_READWRITE);

  /**
   * SitStackPage:needs-attention:
   *
   * Whether the page requires the user attention.
   *
   * This is used by the [class@Sit.StackSwitcher] to change the
   * appearance of the corresponding button when a page needs
   * attention and it is not the current one.
   */
  stack_page_props[CHILD_PROP_NEEDS_ATTENTION] =
    g_param_spec_boolean ("needs-attention", NULL, NULL,
                         FALSE,
                         SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitStackPage:visible:
   *
   * Whether this page is visible.
   */
  stack_page_props[CHILD_PROP_VISIBLE] =
    g_param_spec_boolean ("visible", NULL, NULL,
                         TRUE,
                         SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitStackPage:use-underline:
   *
   * If set, an underline in the title indicates a mnemonic.
   */
  stack_page_props[CHILD_PROP_USE_UNDERLINE] =
    g_param_spec_boolean ("use-underline", NULL, NULL,
                         FALSE,
                         SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, LAST_CHILD_PROP, stack_page_props);

  g_object_class_override_property (object_class, PROP_ACCESSIBLE_ROLE, "accessible-role");
}

#define SIT_TYPE_STACK_PAGES (sit_stack_pages_get_type ())
G_DECLARE_FINAL_TYPE (SitStackPages, sit_stack_pages, SIT, STACK_PAGES, GObject)

struct _SitStackPages
{
  GObject parent_instance;
  SitStack *stack;
};

struct _SitStackPagesClass
{
  GObjectClass parent_class;
};

enum {
  PAGES_PROP_0,
  PAGES_PROP_ITEM_TYPE,
  PAGES_PROP_N_ITEMS,

  PAGES_N_PROPS
};

static GParamSpec *pages_properties[PAGES_N_PROPS] = { NULL, };

static GType
sit_stack_pages_get_item_type (GListModel *model)
{
  return SIT_TYPE_STACK_PAGE;
}

static guint
sit_stack_pages_get_n_items (GListModel *model)
{
  SitStackPages *pages = SIT_STACK_PAGES (model);
  SitStackPrivate *priv = sit_stack_get_instance_private (pages->stack);

  return priv->children->len;
}

static gpointer
sit_stack_pages_get_item (GListModel *model,
                          guint       position)
{
  SitStackPages *pages = SIT_STACK_PAGES (model);
  SitStackPrivate *priv = sit_stack_get_instance_private (pages->stack);
  SitStackPage *page;

  if (position >= priv->children->len)
    return NULL;

  page = g_ptr_array_index (priv->children, position);

  return g_object_ref (page);
}

static void
sit_stack_pages_list_model_init (GListModelInterface *iface)
{
  iface->get_item_type = sit_stack_pages_get_item_type;
  iface->get_n_items = sit_stack_pages_get_n_items;
  iface->get_item = sit_stack_pages_get_item;
}

static gboolean
sit_stack_pages_is_selected (SitSelectionModel *model,
                             guint              position)
{
  SitStackPages *pages = SIT_STACK_PAGES (model);
  SitStackPrivate *priv = sit_stack_get_instance_private (pages->stack);
  SitStackPage *page;

  if (position >= priv->children->len)
    return FALSE;

  page = g_ptr_array_index (priv->children, position);

  return page == priv->visible_child;
}

static void set_visible_child (SitStack               *stack,
                               SitStackPage           *child_info,
                               SitStackTransitionType  transition_type,
                               guint                   transition_duration);

static gboolean
sit_stack_pages_select_item (SitSelectionModel *model,
                             guint              position,
                             gboolean           exclusive)
{
  SitStackPages *pages = SIT_STACK_PAGES (model);
  SitStackPrivate *priv = sit_stack_get_instance_private (pages->stack);
  SitStackPage *page;

  if (position >= priv->children->len)
    return FALSE;

  page = g_ptr_array_index (priv->children, position);

  set_visible_child (pages->stack, page, priv->transition_type, priv->transition_duration);

  return TRUE;
}

static void
sit_stack_pages_selection_model_init (SitSelectionModelInterface *iface)
{
  iface->is_selected = sit_stack_pages_is_selected;
  iface->select_item = sit_stack_pages_select_item;
}

G_DEFINE_TYPE_WITH_CODE (SitStackPages, sit_stack_pages, G_TYPE_OBJECT,
                         G_IMPLEMENT_INTERFACE (G_TYPE_LIST_MODEL, sit_stack_pages_list_model_init)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_SELECTION_MODEL, sit_stack_pages_selection_model_init))

static void
sit_stack_pages_get_property (GObject    *object,
                              guint       prop_id,
                              GValue     *value,
                              GParamSpec *pspec)
{
  SitStackPages *self = SIT_STACK_PAGES (object);

  switch (prop_id)
    {
    case PAGES_PROP_ITEM_TYPE:
      g_value_set_gtype (value, SIT_TYPE_STACK_PAGE);
      break;

    case PAGES_PROP_N_ITEMS:
      g_value_set_uint (value, sit_stack_pages_get_n_items (G_LIST_MODEL (self)));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_stack_pages_init (SitStackPages *pages)
{
}

static void
sit_stack_pages_class_init (SitStackPagesClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->get_property = sit_stack_pages_get_property;

  pages_properties[PAGES_PROP_ITEM_TYPE] =
    g_param_spec_gtype ("item-type", NULL, NULL,
                        SIT_TYPE_STACK_PAGE,
                        G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  pages_properties[PAGES_PROP_N_ITEMS] =
    g_param_spec_uint ("n-items", NULL, NULL,
                       0, G_MAXUINT, 0,
                       G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (object_class, PAGES_N_PROPS, pages_properties);
}

static SitStackPages *
sit_stack_pages_new (SitStack *stack)
{
  SitStackPages *pages;

  pages = g_object_new (SIT_TYPE_STACK_PAGES, NULL);
  pages->stack = stack;

  return pages;
}

static SitStackPage *sit_stack_add_internal (SitStack *stack,
                                             SitWidget  *child,
                                             const char *name,
                                             const char *title);

static SitSizeRequestMode sit_stack_get_request_mode (SitWidget *widget);
static void     sit_stack_compute_expand                 (SitWidget     *widget,
                                                          gboolean      *hexpand,
                                                          gboolean      *vexpand);
static void     sit_stack_size_allocate                  (SitWidget     *widget,
                                                          int            width,
                                                          int            height,
                                                          int            baseline);
static void     sit_stack_snapshot                       (SitWidget     *widget,
                                                          SitSnapshot   *snapshot);
static void     sit_stack_measure                        (SitWidget      *widget,
                                                          SitOrientation  orientation,
                                                          int             for_size,
                                                          int            *minimum,
                                                          int            *natural,
                                                          int            *minimum_baseline,
                                                          int            *natural_baseline);
static void     sit_stack_dispose                        (GObject       *obj);
static void     sit_stack_finalize                       (GObject       *obj);
static void     sit_stack_get_property                   (GObject       *object,
                                                          guint          property_id,
                                                          GValue        *value,
                                                          GParamSpec    *pspec);
static void     sit_stack_set_property                   (GObject       *object,
                                                          guint          property_id,
                                                          const GValue  *value,
                                                          GParamSpec    *pspec);
static void     sit_stack_unschedule_ticks               (SitStack      *stack);


static void     sit_stack_add_page                       (SitStack     *stack,
                                                          SitStackPage *page);

static SitBuildableIface *parent_buildable_iface;

static void
sit_stack_buildable_add_child (SitBuildable *buildable,
                               SitBuilder   *builder,
                               GObject      *child,
                               const char   *type)
{
  if (SIT_IS_STACK_PAGE (child))
    sit_stack_add_page (SIT_STACK (buildable), SIT_STACK_PAGE (child));
  else if (SIT_IS_WIDGET (child))
    sit_stack_add_internal (SIT_STACK (buildable), SIT_WIDGET (child), NULL, NULL);
  else
    parent_buildable_iface->add_child (buildable, builder, child, type);
}

static void
sit_stack_buildable_interface_init (SitBuildableIface *iface)
{
  parent_buildable_iface = g_type_interface_peek_parent (iface);

  iface->add_child = sit_stack_buildable_add_child;
}

static SitAccessible *
sit_stack_accessible_get_first_accessible_child (SitAccessible *accessible)
{
  SitStack *stack = SIT_STACK (accessible);
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);
  SitAccessible *page_accessible = NULL;

  if (priv->children->len > 0)
    page_accessible = SIT_ACCESSIBLE (g_object_ref (g_ptr_array_index (priv->children, 0)));

  return page_accessible;
}

static void
sit_stack_accessible_init (SitAccessibleInterface *iface)
{
  iface->get_first_accessible_child = sit_stack_accessible_get_first_accessible_child;
}

static void stack_remove (SitStack  *stack,
                          SitWidget *child,
                          gboolean   in_dispose);

static void
sit_stack_dispose (GObject *obj)
{
  SitStack *stack = SIT_STACK (obj);
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);
  SitWidget *child;
  guint n_pages = priv->children->len;

  while ((child = sit_widget_get_first_child (SIT_WIDGET (stack))))
    stack_remove (stack, child, TRUE);

  if (priv->pages && n_pages > 0)
    {
      g_list_model_items_changed (G_LIST_MODEL (priv->pages), 0, n_pages, 0);
      g_object_notify_by_pspec (G_OBJECT (priv->pages), pages_properties[PAGES_PROP_N_ITEMS]);
    }

  G_OBJECT_CLASS (sit_stack_parent_class)->dispose (obj);
}

static void
sit_stack_finalize (GObject *obj)
{
  SitStack *stack = SIT_STACK (obj);
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);

  if (priv->pages)
    g_object_remove_weak_pointer (G_OBJECT (priv->pages), (gpointer *)&priv->pages);

  sit_stack_unschedule_ticks (stack);

  g_ptr_array_free (priv->children, TRUE);

  G_OBJECT_CLASS (sit_stack_parent_class)->finalize (obj);
}

static void
sit_stack_get_property (GObject   *object,
                        guint       property_id,
                        GValue     *value,
                        GParamSpec *pspec)
{
  SitStack *stack = SIT_STACK (object);

  switch (property_id)
    {
    case PROP_HHOMOGENEOUS:
      g_value_set_boolean (value, sit_stack_get_hhomogeneous (stack));
      break;
    case PROP_VHOMOGENEOUS:
      g_value_set_boolean (value, sit_stack_get_vhomogeneous (stack));
      break;
    case PROP_VISIBLE_CHILD:
      g_value_set_object (value, sit_stack_get_visible_child (stack));
      break;
    case PROP_VISIBLE_CHILD_NAME:
      g_value_set_string (value, sit_stack_get_visible_child_name (stack));
      break;
    case PROP_TRANSITION_DURATION:
      g_value_set_uint (value, sit_stack_get_transition_duration (stack));
      break;
    case PROP_TRANSITION_TYPE:
      g_value_set_enum (value, sit_stack_get_transition_type (stack));
      break;
    case PROP_TRANSITION_RUNNING:
      g_value_set_boolean (value, sit_stack_get_transition_running (stack));
      break;
    case PROP_INTERPOLATE_SIZE:
      g_value_set_boolean (value, sit_stack_get_interpolate_size (stack));
      break;
    case PROP_PAGES:
      g_value_take_object (value, sit_stack_get_pages (stack));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_stack_set_property (GObject     *object,
                        guint         property_id,
                        const GValue *value,
                        GParamSpec   *pspec)
{
  SitStack *stack = SIT_STACK (object);

  switch (property_id)
    {
    case PROP_HHOMOGENEOUS:
      sit_stack_set_hhomogeneous (stack, g_value_get_boolean (value));
      break;
    case PROP_VHOMOGENEOUS:
      sit_stack_set_vhomogeneous (stack, g_value_get_boolean (value));
      break;
    case PROP_VISIBLE_CHILD:
      sit_stack_set_visible_child (stack, g_value_get_object (value));
      break;
    case PROP_VISIBLE_CHILD_NAME:
      sit_stack_set_visible_child_name (stack, g_value_get_string (value));
      break;
    case PROP_TRANSITION_DURATION:
      sit_stack_set_transition_duration (stack, g_value_get_uint (value));
      break;
    case PROP_TRANSITION_TYPE:
      sit_stack_set_transition_type (stack, g_value_get_enum (value));
      break;
    case PROP_INTERPOLATE_SIZE:
      sit_stack_set_interpolate_size (stack, g_value_get_boolean (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_stack_class_init (SitStackClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->get_property = sit_stack_get_property;
  object_class->set_property = sit_stack_set_property;
  object_class->dispose = sit_stack_dispose;
  object_class->finalize = sit_stack_finalize;

  widget_class->size_allocate = sit_stack_size_allocate;
  widget_class->snapshot = sit_stack_snapshot;
  widget_class->measure = sit_stack_measure;
  widget_class->compute_expand = sit_stack_compute_expand;
  widget_class->get_request_mode = sit_stack_get_request_mode;

  /**
   * SitStack:hhomogeneous:
   *
   * %TRUE if the stack allocates the same width for all children.
   */
  stack_props[PROP_HHOMOGENEOUS] =
      g_param_spec_boolean ("hhomogeneous", NULL, NULL,
                            TRUE,
                            SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitStack:vhomogeneous:
   *
   * %TRUE if the stack allocates the same height for all children.
   */
  stack_props[PROP_VHOMOGENEOUS] =
      g_param_spec_boolean ("vhomogeneous", NULL, NULL,
                            TRUE,
                            SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitStack:visible-child:
   *
   * The widget currently visible in the stack.
   */
  stack_props[PROP_VISIBLE_CHILD] =
      g_param_spec_object ("visible-child", NULL, NULL,
                           SIT_TYPE_WIDGET,
                           SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitStack:visible-child-name:
   *
   * The name of the widget currently visible in the stack.
   */
  stack_props[PROP_VISIBLE_CHILD_NAME] =
      g_param_spec_string ("visible-child-name", NULL, NULL,
                           NULL,
                           SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitStack:transition-duration:
   *
   * The animation duration, in milliseconds.
   */
  stack_props[PROP_TRANSITION_DURATION] =
      g_param_spec_uint ("transition-duration", NULL, NULL,
                         0, G_MAXUINT, 200,
                         SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitStack:transition-type:
   *
   * The type of animation used to transition.
   */
  stack_props[PROP_TRANSITION_TYPE] =
      g_param_spec_enum ("transition-type", NULL, NULL,
                         SIT_TYPE_STACK_TRANSITION_TYPE, SIT_STACK_TRANSITION_TYPE_NONE,
                         SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitStack:transition-running:
   *
   * Whether or not the transition is currently running.
   */
  stack_props[PROP_TRANSITION_RUNNING] =
      g_param_spec_boolean ("transition-running", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READABLE);

  /**
   * SitStack:interpolate-size:
   *
   * Whether or not the size should smoothly change during the transition.
   */
  stack_props[PROP_INTERPOLATE_SIZE] =
      g_param_spec_boolean ("interpolate-size", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitStack:pages:
   *
   * A selection model with the stack pages.
   */
  stack_props[PROP_PAGES] =
      g_param_spec_object ("pages", NULL, NULL,
                           SIT_TYPE_SELECTION_MODEL,
                           SIT_PARAM_READABLE);

  g_object_class_install_properties (object_class, LAST_PROP, stack_props);

  sit_widget_class_set_css_name (widget_class, I_("stack"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_GROUP);
}

/**
 * sit_stack_new:
 *
 * Creates a new `SitStack`.
 *
 * Returns: a new `SitStack`
 */
SitWidget *
sit_stack_new (void)
{
  return g_object_new (SIT_TYPE_STACK, NULL);
}

static SitStackPage *
find_child_info_for_widget (SitStack  *stack,
                            SitWidget *child)
{
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);
  SitStackPage *info;
  guint idx;

  for (idx = 0; idx < priv->children->len; idx++)
    {
      info = g_ptr_array_index (priv->children, idx);
      if (info->widget == child)
        return info;
    }

  return NULL;
}

static inline gboolean
is_left_transition (SitStackTransitionType transition_type)
{
  return (transition_type == SIT_STACK_TRANSITION_TYPE_SLIDE_LEFT ||
          transition_type == SIT_STACK_TRANSITION_TYPE_OVER_LEFT);
}

static inline gboolean
is_right_transition (SitStackTransitionType transition_type)
{
  return (transition_type == SIT_STACK_TRANSITION_TYPE_SLIDE_RIGHT ||
          transition_type == SIT_STACK_TRANSITION_TYPE_OVER_RIGHT);
}

static inline gboolean
is_up_transition (SitStackTransitionType transition_type)
{
  return (transition_type == SIT_STACK_TRANSITION_TYPE_SLIDE_UP ||
          transition_type == SIT_STACK_TRANSITION_TYPE_OVER_UP);
}

static inline gboolean
is_down_transition (SitStackTransitionType transition_type)
{
  return (transition_type == SIT_STACK_TRANSITION_TYPE_SLIDE_DOWN ||
          transition_type == SIT_STACK_TRANSITION_TYPE_OVER_DOWN);
}

/* Transitions that cause the bin window to move */
static inline gboolean
is_window_moving_transition (SitStackTransitionType transition_type)
{
  return (transition_type == SIT_STACK_TRANSITION_TYPE_SLIDE_LEFT ||
          transition_type == SIT_STACK_TRANSITION_TYPE_SLIDE_RIGHT ||
          transition_type == SIT_STACK_TRANSITION_TYPE_SLIDE_UP ||
          transition_type == SIT_STACK_TRANSITION_TYPE_SLIDE_DOWN ||
          transition_type == SIT_STACK_TRANSITION_TYPE_OVER_UP ||
          transition_type == SIT_STACK_TRANSITION_TYPE_OVER_DOWN ||
          transition_type == SIT_STACK_TRANSITION_TYPE_OVER_LEFT ||
          transition_type == SIT_STACK_TRANSITION_TYPE_OVER_RIGHT);
}

/* Transitions that change direction depending on the relative order of the
old and new child */
static inline gboolean
is_direction_dependent_transition (SitStackTransitionType transition_type)
{
  return (transition_type == SIT_STACK_TRANSITION_TYPE_SLIDE_LEFT_RIGHT ||
          transition_type == SIT_STACK_TRANSITION_TYPE_SLIDE_UP_DOWN ||
          transition_type == SIT_STACK_TRANSITION_TYPE_OVER_UP_DOWN ||
          transition_type == SIT_STACK_TRANSITION_TYPE_OVER_DOWN_UP ||
          transition_type == SIT_STACK_TRANSITION_TYPE_OVER_LEFT_RIGHT ||
          transition_type == SIT_STACK_TRANSITION_TYPE_OVER_RIGHT_LEFT ||
          transition_type == SIT_STACK_TRANSITION_TYPE_ROTATE_LEFT_RIGHT);
}

/* Returns simple transition type for a direction dependent transition, given
whether the new child (the one being switched to) is first in the stacking order
(added earlier). */
static inline SitStackTransitionType
get_simple_transition_type (gboolean               new_child_first,
                            SitStackTransitionType transition_type)
{
  switch (transition_type)
    {
    case SIT_STACK_TRANSITION_TYPE_SLIDE_LEFT_RIGHT:
      return new_child_first ? SIT_STACK_TRANSITION_TYPE_SLIDE_RIGHT : SIT_STACK_TRANSITION_TYPE_SLIDE_LEFT;
    case SIT_STACK_TRANSITION_TYPE_ROTATE_LEFT_RIGHT:
      return new_child_first ? SIT_STACK_TRANSITION_TYPE_ROTATE_RIGHT : SIT_STACK_TRANSITION_TYPE_ROTATE_LEFT;
    case SIT_STACK_TRANSITION_TYPE_SLIDE_UP_DOWN:
      return new_child_first ? SIT_STACK_TRANSITION_TYPE_SLIDE_DOWN : SIT_STACK_TRANSITION_TYPE_SLIDE_UP;
    case SIT_STACK_TRANSITION_TYPE_OVER_UP_DOWN:
      return new_child_first ? SIT_STACK_TRANSITION_TYPE_UNDER_DOWN : SIT_STACK_TRANSITION_TYPE_OVER_UP;
    case SIT_STACK_TRANSITION_TYPE_OVER_DOWN_UP:
      return new_child_first ? SIT_STACK_TRANSITION_TYPE_UNDER_UP : SIT_STACK_TRANSITION_TYPE_OVER_DOWN;
    case SIT_STACK_TRANSITION_TYPE_OVER_LEFT_RIGHT:
      return new_child_first ? SIT_STACK_TRANSITION_TYPE_UNDER_RIGHT : SIT_STACK_TRANSITION_TYPE_OVER_LEFT;
    case SIT_STACK_TRANSITION_TYPE_OVER_RIGHT_LEFT:
      return new_child_first ? SIT_STACK_TRANSITION_TYPE_UNDER_LEFT : SIT_STACK_TRANSITION_TYPE_OVER_RIGHT;
    case SIT_STACK_TRANSITION_TYPE_SLIDE_UP:
    case SIT_STACK_TRANSITION_TYPE_SLIDE_DOWN:
    case SIT_STACK_TRANSITION_TYPE_OVER_UP:
    case SIT_STACK_TRANSITION_TYPE_OVER_DOWN:
    case SIT_STACK_TRANSITION_TYPE_UNDER_UP:
    case SIT_STACK_TRANSITION_TYPE_UNDER_DOWN:
    case SIT_STACK_TRANSITION_TYPE_NONE:
    case SIT_STACK_TRANSITION_TYPE_SLIDE_LEFT:
    case SIT_STACK_TRANSITION_TYPE_SLIDE_RIGHT:
    case SIT_STACK_TRANSITION_TYPE_OVER_LEFT:
    case SIT_STACK_TRANSITION_TYPE_OVER_RIGHT:
    case SIT_STACK_TRANSITION_TYPE_UNDER_LEFT:
    case SIT_STACK_TRANSITION_TYPE_UNDER_RIGHT:
    case SIT_STACK_TRANSITION_TYPE_CROSSFADE:
    case SIT_STACK_TRANSITION_TYPE_ROTATE_LEFT:
    case SIT_STACK_TRANSITION_TYPE_ROTATE_RIGHT:
    default:
      return transition_type;
    }
}

static int
get_bin_window_x (SitStack *stack)
{
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);
  int width;
  int x = 0;

  width = sit_widget_get_width (SIT_WIDGET (stack));

  if (sit_progress_tracker_get_state (&priv->tracker) != SIT_PROGRESS_STATE_AFTER)
    {
      if (is_left_transition (priv->active_transition_type))
        x = width * (1 - sit_progress_tracker_get_ease_out_cubic (&priv->tracker, FALSE));
      if (is_right_transition (priv->active_transition_type))
        x = -width * (1 - sit_progress_tracker_get_ease_out_cubic (&priv->tracker, FALSE));
    }

  return x;
}

static int
get_bin_window_y (SitStack *stack)
{
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);
  int height;
  int y = 0;

  height = sit_widget_get_height (SIT_WIDGET (stack));

  if (sit_progress_tracker_get_state (&priv->tracker) != SIT_PROGRESS_STATE_AFTER)
    {
      if (is_up_transition (priv->active_transition_type))
        y = height * (1 - sit_progress_tracker_get_ease_out_cubic (&priv->tracker, FALSE));
      if (is_down_transition(priv->active_transition_type))
        y = -height * (1 - sit_progress_tracker_get_ease_out_cubic (&priv->tracker, FALSE));
    }

  return y;
}

static void
sit_stack_progress_updated (SitStack *stack)
{
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);

  if (!priv->homogeneous[SIT_ORIENTATION_VERTICAL] || !priv->homogeneous[SIT_ORIENTATION_HORIZONTAL])
    sit_widget_queue_resize (SIT_WIDGET (stack));
  else if (is_window_moving_transition (priv->active_transition_type))
    sit_widget_queue_allocate (SIT_WIDGET (stack));
  else
    sit_widget_queue_draw (SIT_WIDGET (stack));

  if (sit_progress_tracker_get_state (&priv->tracker) == SIT_PROGRESS_STATE_AFTER &&
      priv->last_visible_child != NULL)
    {
      sit_widget_set_child_visible (priv->last_visible_child->widget, FALSE);
      priv->last_visible_child = NULL;
    }
}

static gboolean
sit_stack_transition_cb (SitWidget     *widget,
                         SitFrameClock *frame_clock,
                         gpointer       user_data)
{
  SitStack *stack = SIT_STACK (widget);
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);

  if (priv->first_frame_skipped)
    sit_progress_tracker_advance_frame (&priv->tracker,
                                        sit_frame_clock_get_frame_time (frame_clock));
  else
    priv->first_frame_skipped = TRUE;

  /* Finish animation early if not mapped anymore */
  if (!sit_widget_get_mapped (widget))
    sit_progress_tracker_finish (&priv->tracker);

  sit_stack_progress_updated (SIT_STACK (widget));

  if (sit_progress_tracker_get_state (&priv->tracker) == SIT_PROGRESS_STATE_AFTER)
    {
      priv->tick_id = 0;
      g_object_notify_by_pspec (G_OBJECT (stack), stack_props[PROP_TRANSITION_RUNNING]);

      return FALSE;
    }

  return TRUE;
}

static void
sit_stack_schedule_ticks (SitStack *stack)
{
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);

  if (priv->tick_id == 0)
    {
      priv->tick_id =
        sit_widget_add_tick_callback (SIT_WIDGET (stack), sit_stack_transition_cb, stack, NULL);
      g_object_notify_by_pspec (G_OBJECT (stack), stack_props[PROP_TRANSITION_RUNNING]);
    }
}

static void
sit_stack_unschedule_ticks (SitStack *stack)
{
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);

  if (priv->tick_id != 0)
    {
      sit_widget_remove_tick_callback (SIT_WIDGET (stack), priv->tick_id);
      priv->tick_id = 0;
      g_object_notify_by_pspec (G_OBJECT (stack), stack_props[PROP_TRANSITION_RUNNING]);
      sit_widget_set_overflow (SIT_WIDGET (stack), SIT_OVERFLOW_VISIBLE);
    }
}

static SitStackTransitionType
effective_transition_type (SitStack               *stack,
                           SitStackTransitionType  transition_type)
{
  if (_sit_widget_get_direction (SIT_WIDGET (stack)) == SIT_TEXT_DIR_RTL)
    {
      switch (transition_type)
        {
        case SIT_STACK_TRANSITION_TYPE_SLIDE_LEFT:
          return SIT_STACK_TRANSITION_TYPE_SLIDE_RIGHT;
        case SIT_STACK_TRANSITION_TYPE_SLIDE_RIGHT:
          return SIT_STACK_TRANSITION_TYPE_SLIDE_LEFT;
        case SIT_STACK_TRANSITION_TYPE_ROTATE_LEFT:
          return SIT_STACK_TRANSITION_TYPE_ROTATE_RIGHT;
        case SIT_STACK_TRANSITION_TYPE_ROTATE_RIGHT:
          return SIT_STACK_TRANSITION_TYPE_ROTATE_LEFT;
        case SIT_STACK_TRANSITION_TYPE_OVER_LEFT:
          return SIT_STACK_TRANSITION_TYPE_OVER_RIGHT;
        case SIT_STACK_TRANSITION_TYPE_OVER_RIGHT:
          return SIT_STACK_TRANSITION_TYPE_OVER_LEFT;
        case SIT_STACK_TRANSITION_TYPE_UNDER_LEFT:
          return SIT_STACK_TRANSITION_TYPE_UNDER_RIGHT;
        case SIT_STACK_TRANSITION_TYPE_UNDER_RIGHT:
          return SIT_STACK_TRANSITION_TYPE_UNDER_LEFT;
        case SIT_STACK_TRANSITION_TYPE_SLIDE_UP:
        case SIT_STACK_TRANSITION_TYPE_SLIDE_DOWN:
        case SIT_STACK_TRANSITION_TYPE_OVER_UP:
        case SIT_STACK_TRANSITION_TYPE_OVER_DOWN:
        case SIT_STACK_TRANSITION_TYPE_UNDER_UP:
        case SIT_STACK_TRANSITION_TYPE_UNDER_DOWN:
        case SIT_STACK_TRANSITION_TYPE_NONE:
        case SIT_STACK_TRANSITION_TYPE_SLIDE_LEFT_RIGHT:
        case SIT_STACK_TRANSITION_TYPE_SLIDE_UP_DOWN:
        case SIT_STACK_TRANSITION_TYPE_OVER_UP_DOWN:
        case SIT_STACK_TRANSITION_TYPE_OVER_DOWN_UP:
        case SIT_STACK_TRANSITION_TYPE_OVER_LEFT_RIGHT:
        case SIT_STACK_TRANSITION_TYPE_OVER_RIGHT_LEFT:
        case SIT_STACK_TRANSITION_TYPE_CROSSFADE:
        case SIT_STACK_TRANSITION_TYPE_ROTATE_LEFT_RIGHT:
        default:
          return transition_type;
        }
    }
  else
    {
      return transition_type;
    }
}

static void
sit_stack_start_transition (SitStack               *stack,
                            SitStackTransitionType  transition_type,
                            guint                   transition_duration)
{
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);
  SitWidget *widget = SIT_WIDGET (stack);

  if (sit_widget_get_mapped (widget) &&
      sit_settings_get_enable_animations (sit_widget_get_settings (widget)) &&
      transition_type != SIT_STACK_TRANSITION_TYPE_NONE &&
      transition_duration != 0 &&
      priv->last_visible_child != NULL)
    {
      priv->active_transition_type = effective_transition_type (stack, transition_type);
      priv->first_frame_skipped = FALSE;
      sit_stack_schedule_ticks (stack);
      sit_progress_tracker_start (&priv->tracker,
                                  priv->transition_duration * 1000,
                                  0,
                                  1.0);
      /* We set overflow to hidden during transitions to avoid
       * input problems.
       */
      sit_widget_set_overflow (SIT_WIDGET (stack), SIT_OVERFLOW_HIDDEN);
    }
  else
    {
      sit_stack_unschedule_ticks (stack);
      priv->active_transition_type = SIT_STACK_TRANSITION_TYPE_NONE;
      sit_progress_tracker_finish (&priv->tracker);
    }

  sit_stack_progress_updated (SIT_STACK (widget));
}

static void
set_visible_child (SitStack               *stack,
                   SitStackPage      *child_info,
                   SitStackTransitionType  transition_type,
                   guint                   transition_duration)
{
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);
  SitStackPage *info;
  SitWidget *widget = SIT_WIDGET (stack);
  guint idx;
  SitWidget *focus;
  gboolean contains_focus = FALSE;
  guint old_pos = SIT_INVALID_LIST_POSITION;
  guint new_pos = SIT_INVALID_LIST_POSITION;

  /* if we are being destroyed, do not bother with transitions
   * and notifications
   */
  if (sit_widget_in_destruction (widget))
    return;

  /* If none, pick first visible */
  if (child_info == NULL)
    {
      for (idx = 0; idx < priv->children->len; idx++)
        {
          info = g_ptr_array_index (priv->children, idx);
          if (sit_widget_get_visible (info->widget))
            {
              child_info = info;
              break;
            }
        }
    }

  if (child_info == priv->visible_child)
    return;

  if (priv->pages)
    {
      guint position;
      for (idx = 0, position = 0; idx < priv->children->len; idx++, position++)
        {
          info = g_ptr_array_index (priv->children, idx);
          if (info == priv->visible_child)
            old_pos = position;
          else if (info == child_info)
            new_pos = position;
        }
    }

  if (sit_widget_get_root (widget))
    focus = sit_root_get_focus (sit_widget_get_root (widget));
  else
    focus = NULL;
  if (focus &&
      priv->visible_child &&
      priv->visible_child->widget &&
      sit_widget_is_ancestor (focus, priv->visible_child->widget))
    {
      contains_focus = TRUE;

      if (priv->visible_child->last_focus)
        g_object_remove_weak_pointer (G_OBJECT (priv->visible_child->last_focus),
                                      (gpointer *)&priv->visible_child->last_focus);
      priv->visible_child->last_focus = focus;
      g_object_add_weak_pointer (G_OBJECT (priv->visible_child->last_focus),
                                 (gpointer *)&priv->visible_child->last_focus);
    }

  if (priv->last_visible_child)
    {
      sit_widget_set_child_visible (priv->last_visible_child->widget, FALSE);
      sit_accessible_update_state (SIT_ACCESSIBLE (priv->last_visible_child),
                                   SIT_ACCESSIBLE_STATE_HIDDEN, TRUE,
                                   -1);
    }
      priv->last_visible_child = NULL;

  if (priv->visible_child && priv->visible_child->widget)
    {
      if (sit_widget_is_visible (widget))
        {
          priv->last_visible_child = priv->visible_child;
          priv->last_visible_widget_width = sit_widget_get_width (widget);
          priv->last_visible_widget_height = sit_widget_get_height (widget);
        }
      else
        {
          sit_widget_set_child_visible (priv->visible_child->widget, FALSE);
        }
      sit_accessible_update_state (SIT_ACCESSIBLE (priv->visible_child),
                                   SIT_ACCESSIBLE_STATE_HIDDEN, TRUE,
                                   -1);
    }

  priv->visible_child = child_info;

  if (child_info)
    {
      sit_widget_set_child_visible (child_info->widget, TRUE);
      sit_accessible_update_state (SIT_ACCESSIBLE (child_info),
                                   SIT_ACCESSIBLE_STATE_HIDDEN, FALSE,
                                   -1);

      if (contains_focus)
        {
          if (child_info->last_focus)
            sit_widget_grab_focus (child_info->last_focus);
          else
            sit_widget_child_focus (child_info->widget, SIT_DIR_TAB_FORWARD);
        }
    }

  if ((child_info == NULL || priv->last_visible_child == NULL) &&
      is_direction_dependent_transition (transition_type))
    {
      transition_type = SIT_STACK_TRANSITION_TYPE_NONE;
    }
  else if (is_direction_dependent_transition (transition_type))
    {
      gboolean i_first = FALSE;
      for (idx = 0; idx < priv->children->len; idx++)
        {
	  if (child_info == g_ptr_array_index (priv->children, idx))
	    {
	      i_first = TRUE;
	      break;
	    }
	  if (priv->last_visible_child == g_ptr_array_index (priv->children, idx))
	    break;
        }

      transition_type = get_simple_transition_type (i_first, transition_type);
    }

  if (priv->homogeneous[SIT_ORIENTATION_HORIZONTAL] && priv->homogeneous[SIT_ORIENTATION_VERTICAL])
    sit_widget_queue_allocate (widget);
  else
    sit_widget_queue_resize (widget);

  g_object_notify_by_pspec (G_OBJECT (stack), stack_props[PROP_VISIBLE_CHILD]);
  g_object_notify_by_pspec (G_OBJECT (stack),
                            stack_props[PROP_VISIBLE_CHILD_NAME]);

  if (priv->pages)
    {
      if (old_pos == SIT_INVALID_LIST_POSITION && new_pos == SIT_INVALID_LIST_POSITION)
        ; /* nothing to do */
      else if (old_pos == SIT_INVALID_LIST_POSITION)
        sit_selection_model_selection_changed (priv->pages, new_pos, 1);
      else if (new_pos == SIT_INVALID_LIST_POSITION)
        sit_selection_model_selection_changed (priv->pages, old_pos, 1);
      else
        sit_selection_model_selection_changed (priv->pages,
                                               MIN (old_pos, new_pos),
                                               MAX (old_pos, new_pos) - MIN (old_pos, new_pos) + 1);
    }

  sit_stack_start_transition (stack, transition_type, transition_duration);
}

static void
update_child_visible (SitStack     *stack,
                      SitStackPage *child_info)
{
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);
  gboolean visible;

  visible = child_info->visible && sit_widget_get_visible (child_info->widget);

  if (priv->visible_child == NULL && visible)
    set_visible_child (stack, child_info, priv->transition_type, priv->transition_duration);
  else if (priv->visible_child == child_info && !visible)
    set_visible_child (stack, NULL, priv->transition_type, priv->transition_duration);

  if (child_info == priv->last_visible_child)
    {
      sit_widget_set_child_visible (priv->last_visible_child->widget, FALSE);
      priv->last_visible_child = NULL;
    }

  sit_accessible_update_state (SIT_ACCESSIBLE (child_info),
                               SIT_ACCESSIBLE_STATE_HIDDEN, !visible,
                               -1);
}

static void
stack_child_visibility_notify_cb (GObject    *obj,
                                  GParamSpec *pspec,
                                  gpointer    user_data)
{
  SitStack *stack = SIT_STACK (user_data);
  SitStackPage *child_info;

  child_info = find_child_info_for_widget (stack, SIT_WIDGET (obj));
  g_return_if_fail (child_info != NULL);

  update_child_visible (stack, child_info);
}

/**
 * sit_stack_add_titled:
 * @stack: a `SitStack`
 * @child: the widget to add
 * @name: (nullable): the name for @child
 * @title: a human-readable title for @child
 *
 * Adds a child to @stack.
 *
 * The child is identified by the @name. The @title
 * will be used by `SitStackSwitcher` to represent
 * @child in a tab bar, so it should be short.
 *
 * Returns: (transfer none): the `SitStackPage` for @child
 */
SitStackPage *
sit_stack_add_titled (SitStack   *stack,
                      SitWidget  *child,
                      const char *name,
                      const char *title)
{
  g_return_val_if_fail (SIT_IS_STACK (stack), NULL);
  g_return_val_if_fail (SIT_IS_WIDGET (child), NULL);

  return sit_stack_add_internal (stack, child, name, title);
}

/**
 * sit_stack_add_child:
 * @stack: a `SitStack`
 * @child: the widget to add
 *
 * Adds a child to @stack.
 *
 * Returns: (transfer none): the `SitStackPage` for @child
 */
SitStackPage *
sit_stack_add_child (SitStack   *stack,
                     SitWidget  *child)
{
  g_return_val_if_fail (SIT_IS_STACK (stack), NULL);
  g_return_val_if_fail (SIT_IS_WIDGET (child), NULL);

  return sit_stack_add_internal (stack, child, NULL, NULL);
}

/**
 * sit_stack_add_named:
 * @stack: a `SitStack`
 * @child: the widget to add
 * @name: (nullable): the name for @child
 *
 * Adds a child to @stack.
 *
 * The child is identified by the @name.
 *
 * Returns: (transfer none): the `SitStackPage` for @child
 */
SitStackPage *
sit_stack_add_named (SitStack   *stack,
                     SitWidget  *child,
                     const char *name)
{
  g_return_val_if_fail (SIT_IS_STACK (stack), NULL);
  g_return_val_if_fail (SIT_IS_WIDGET (child), NULL);

  return sit_stack_add_internal (stack, child, name, NULL);
}

static SitStackPage *
sit_stack_add_internal (SitStack   *stack,
                        SitWidget  *child,
                        const char *name,
                        const char *title)
{
  SitStackPage *child_info;

  g_return_val_if_fail (child != NULL, NULL);

  child_info = g_object_new (SIT_TYPE_STACK_PAGE,
                             "child", child,
                             "name", name,
                             "title", title,
                             NULL);

  sit_stack_add_page (stack, child_info);

  g_object_unref (child_info);

  return child_info;
}

static void
sit_stack_add_page (SitStack     *stack,
                    SitStackPage *child_info)
{
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);
  guint idx;

  g_return_if_fail (child_info->widget != NULL);

  if (child_info->name)
    {
      for (idx = 0; idx < priv->children->len; idx++)
        {
          SitStackPage *info = g_ptr_array_index (priv->children, idx);
          if (info->name &&
              g_strcmp0 (info->name, child_info->name) == 0)
            {
              g_warning ("While adding page: duplicate child name in SitStack: %s", child_info->name);
              break;
            }
        }
    }


  if (priv->children->len > 0)
    {
      SitStackPage *prev_last = g_ptr_array_index (priv->children, priv->children->len - 1);

      prev_last->next_page = child_info;
    }
  else
    {
      child_info->next_page = NULL;
    }

  g_ptr_array_add (priv->children, g_object_ref (child_info));

  sit_widget_set_child_visible (child_info->widget, FALSE);
  sit_widget_set_parent (child_info->widget, SIT_WIDGET (stack));

  if (priv->pages)
    {
      g_list_model_items_changed (G_LIST_MODEL (priv->pages), priv->children->len - 1, 0, 1);
      g_object_notify_by_pspec (G_OBJECT (priv->pages), pages_properties[PAGES_PROP_N_ITEMS]);
    }

  g_signal_connect (child_info->widget, "notify::visible",
                    G_CALLBACK (stack_child_visibility_notify_cb), stack);

  if (priv->visible_child == NULL &&
      sit_widget_get_visible (child_info->widget))
    set_visible_child (stack, child_info, priv->transition_type, priv->transition_duration);

  if (priv->homogeneous[SIT_ORIENTATION_HORIZONTAL] || priv->homogeneous[SIT_ORIENTATION_VERTICAL] || priv->visible_child == child_info)
    sit_widget_queue_resize (SIT_WIDGET (stack));
}

static void
stack_remove (SitStack  *stack,
              SitWidget *child,
              gboolean   in_dispose)
{
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);
  SitStackPage *child_info;
  gboolean was_visible;

  child_info = find_child_info_for_widget (stack, child);
  if (child_info == NULL)
    return;

  g_signal_handlers_disconnect_by_func (child,
                                        stack_child_visibility_notify_cb,
                                        stack);

  was_visible = sit_widget_get_visible (child);

  if (priv->visible_child == child_info)
    priv->visible_child = NULL;

  if (priv->last_visible_child == child_info)
    priv->last_visible_child = NULL;

  sit_widget_unparent (child);

  g_clear_object (&child_info->widget);

    g_ptr_array_remove (priv->children, child_info);

  for (guint prev_idx = 0; prev_idx < priv->children->len; prev_idx++)
    {
      SitStackPage *prev_page = g_ptr_array_index (priv->children, prev_idx);
      if (prev_page->next_page == child_info)
        {
          prev_page->next_page = child_info->next_page;
          break;
        }
    }

  g_object_unref (child_info);

  if (!in_dispose &&
      (priv->homogeneous[SIT_ORIENTATION_HORIZONTAL] || priv->homogeneous[SIT_ORIENTATION_VERTICAL]) &&
      was_visible)
    sit_widget_queue_resize (SIT_WIDGET (stack));
}

/**
 * sit_stack_remove:
 * @stack: a `SitStack`
 * @child: the child to remove
 *
 * Removes a child widget from @stack.
 */
void
sit_stack_remove (SitStack  *stack,
                  SitWidget *child)
{
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);
  guint position;

  g_return_if_fail (SIT_IS_STACK (stack));
  g_return_if_fail (SIT_IS_WIDGET (child));
  g_return_if_fail (sit_widget_get_parent (child) == SIT_WIDGET (stack));

  for (position = 0; position < priv->children->len; position++)
    {
      SitStackPage *page = g_ptr_array_index (priv->children, position);
      if (page->widget == child)
        break;
    }

  stack_remove (stack, child, FALSE);

  if (priv->pages)
    {
      g_list_model_items_changed (G_LIST_MODEL (priv->pages), position, 1, 0);
      g_object_notify_by_pspec (G_OBJECT (priv->pages), pages_properties[PAGES_PROP_N_ITEMS]);
    }
}

/**
 * sit_stack_get_page:
 * @stack: a `SitStack`
 * @child: a child of @stack
 *
 * Returns the `SitStackPage` object for @child.
 *
 * Returns: (transfer none): the `SitStackPage` for @child
 */
SitStackPage *
sit_stack_get_page (SitStack  *stack,
                    SitWidget *child)
{
  return find_child_info_for_widget (stack, child);
}

/**
 * sit_stack_get_child_by_name:
 * @stack: a `SitStack`
 * @name: the name of the child to find
 *
 * Finds the child with the name given as the argument.
 *
 * Returns %NULL if there is no child with this name.
 *
 * Returns: (transfer none) (nullable): the requested child
 *   of the `SitStack`
 */
SitWidget *
sit_stack_get_child_by_name (SitStack    *stack,
                             const char *name)
{
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);
  SitStackPage *info;
  guint idx;

  g_return_val_if_fail (SIT_IS_STACK (stack), NULL);
  g_return_val_if_fail (name != NULL, NULL);

  for (idx = 0; idx < priv->children->len; idx++)
    {
      info = g_ptr_array_index (priv->children, idx);
      if (info->name && strcmp (info->name, name) == 0)
        return info->widget;
    }

  return NULL;
}

/**
 * sit_stack_page_get_child:
 * @self: a `SitStackPage`
 *
 * Returns the stack child to which @self belongs.
 *
 * Returns: (transfer none): the child to which @self belongs
 */
SitWidget *
sit_stack_page_get_child (SitStackPage *self)
{
  return self->widget;
}

/**
 * sit_stack_set_hhomogeneous:
 * @stack: a `SitStack`
 * @hhomogeneous: %TRUE to make @stack horizontally homogeneous
 *
 * Sets the `SitStack` to be horizontally homogeneous or not.
 *
 * If it is homogeneous, the `SitStack` will request the same
 * width for all its children. If it isn't, the stack
 * may change width when a different child becomes visible.
 */
void
sit_stack_set_hhomogeneous (SitStack *stack,
                            gboolean  hhomogeneous)
{
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);

  g_return_if_fail (SIT_IS_STACK (stack));

  hhomogeneous = !!hhomogeneous;

  if (priv->homogeneous[SIT_ORIENTATION_HORIZONTAL] == hhomogeneous)
    return;

  priv->homogeneous[SIT_ORIENTATION_HORIZONTAL] = hhomogeneous;

  if (sit_widget_get_visible (SIT_WIDGET(stack)))
    sit_widget_queue_resize (SIT_WIDGET (stack));

  g_object_notify_by_pspec (G_OBJECT (stack), stack_props[PROP_HHOMOGENEOUS]);
}

/**
 * sit_stack_get_hhomogeneous:
 * @stack: a `SitStack`
 *
 * Gets whether @stack is horizontally homogeneous.
 *
 * Returns: whether @stack is horizontally homogeneous.
 */
gboolean
sit_stack_get_hhomogeneous (SitStack *stack)
{
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);

  g_return_val_if_fail (SIT_IS_STACK (stack), FALSE);

  return priv->homogeneous[SIT_ORIENTATION_HORIZONTAL];
}

/**
 * sit_stack_set_vhomogeneous:
 * @stack: a `SitStack`
 * @vhomogeneous: %TRUE to make @stack vertically homogeneous
 *
 * Sets the `SitStack` to be vertically homogeneous or not.
 *
 * If it is homogeneous, the `SitStack` will request the same
 * height for all its children. If it isn't, the stack
 * may change height when a different child becomes visible.
 */
void
sit_stack_set_vhomogeneous (SitStack *stack,
                            gboolean  vhomogeneous)
{
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);

  g_return_if_fail (SIT_IS_STACK (stack));

  vhomogeneous = !!vhomogeneous;

  if (priv->homogeneous[SIT_ORIENTATION_VERTICAL] == vhomogeneous)
    return;

  priv->homogeneous[SIT_ORIENTATION_VERTICAL] = vhomogeneous;

  if (sit_widget_get_visible (SIT_WIDGET(stack)))
    sit_widget_queue_resize (SIT_WIDGET (stack));

  g_object_notify_by_pspec (G_OBJECT (stack), stack_props[PROP_VHOMOGENEOUS]);
}

/**
 * sit_stack_get_vhomogeneous:
 * @stack: a `SitStack`
 *
 * Gets whether @stack is vertically homogeneous.
 *
 * Returns: whether @stack is vertically homogeneous.
 */
gboolean
sit_stack_get_vhomogeneous (SitStack *stack)
{
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);

  g_return_val_if_fail (SIT_IS_STACK (stack), FALSE);

  return priv->homogeneous[SIT_ORIENTATION_VERTICAL];
}

/**
 * sit_stack_get_transition_duration:
 * @stack: a `SitStack`
 *
 * Returns the amount of time (in milliseconds) that
 * transitions between pages in @stack will take.
 *
 * Returns: the transition duration
 */
guint
sit_stack_get_transition_duration (SitStack *stack)
{
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);

  g_return_val_if_fail (SIT_IS_STACK (stack), 0);

  return priv->transition_duration;
}

/**
 * sit_stack_set_transition_duration:
 * @stack: a `SitStack`
 * @duration: the new duration, in milliseconds
 *
 * Sets the duration that transitions between pages in @stack
 * will take.
 */
void
sit_stack_set_transition_duration (SitStack *stack,
                                   guint     duration)
{
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);

  g_return_if_fail (SIT_IS_STACK (stack));

  if (priv->transition_duration == duration)
    return;

  priv->transition_duration = duration;
  g_object_notify_by_pspec (G_OBJECT (stack),
                            stack_props[PROP_TRANSITION_DURATION]);
}

/**
 * sit_stack_get_transition_type:
 * @stack: a `SitStack`
 *
 * Gets the type of animation that will be used
 * for transitions between pages in @stack.
 *
 * Returns: the current transition type of @stack
 */
SitStackTransitionType
sit_stack_get_transition_type (SitStack *stack)
{
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);

  g_return_val_if_fail (SIT_IS_STACK (stack), SIT_STACK_TRANSITION_TYPE_NONE);

  return priv->transition_type;
}

/**
 * sit_stack_set_transition_type:
 * @stack: a `SitStack`
 * @transition: the new transition type
 *
 * Sets the type of animation that will be used for
 * transitions between pages in @stack.
 *
 * Available types include various kinds of fades and slides.
 *
 * The transition type can be changed without problems
 * at runtime, so it is possible to change the animation
 * based on the page that is about to become current.
 */
void
sit_stack_set_transition_type (SitStack              *stack,
                              SitStackTransitionType  transition)
{
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);

  g_return_if_fail (SIT_IS_STACK (stack));

  if (priv->transition_type == transition)
    return;

  priv->transition_type = transition;
  g_object_notify_by_pspec (G_OBJECT (stack),
                            stack_props[PROP_TRANSITION_TYPE]);
}

/**
 * sit_stack_get_transition_running:
 * @stack: a `SitStack`
 *
 * Returns whether the @stack is currently in a transition from one page to
 * another.
 *
 * Returns: %TRUE if the transition is currently running, %FALSE otherwise.
 */
gboolean
sit_stack_get_transition_running (SitStack *stack)
{
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);

  g_return_val_if_fail (SIT_IS_STACK (stack), FALSE);

  return (priv->tick_id != 0);
}

/**
 * sit_stack_set_interpolate_size:
 * @stack: A `SitStack`
 * @interpolate_size: the new value
 *
 * Sets whether or not @stack will interpolate its size when
 * changing the visible child.
 *
 * If the [property@Sit.Stack:interpolate-size] property is set
 * to %TRUE, @stack will interpolate its size between the current
 * one and the one it'll take after changing the visible child,
 * according to the set transition duration.
 */
void
sit_stack_set_interpolate_size (SitStack *stack,
                                gboolean  interpolate_size)
{
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);
  g_return_if_fail (SIT_IS_STACK (stack));

  interpolate_size = !!interpolate_size;

  if (priv->interpolate_size == interpolate_size)
    return;

  priv->interpolate_size = interpolate_size;
  g_object_notify_by_pspec (G_OBJECT (stack),
                            stack_props[PROP_INTERPOLATE_SIZE]);
}

/**
 * sit_stack_get_interpolate_size:
 * @stack: A `SitStack`
 *
 * Returns whether the `SitStack` is set up to interpolate between
 * the sizes of children on page switch.
 *
 * Returns: %TRUE if child sizes are interpolated
 */
gboolean
sit_stack_get_interpolate_size (SitStack *stack)
{
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);
  g_return_val_if_fail (SIT_IS_STACK (stack), FALSE);

  return priv->interpolate_size;
}



/**
 * sit_stack_get_visible_child:
 * @stack: a `SitStack`
 *
 * Gets the currently visible child of @stack.
 *
 * Returns %NULL if there are no visible children.
 *
 * Returns: (transfer none) (nullable): the visible child of the `SitStack`
 */
SitWidget *
sit_stack_get_visible_child (SitStack *stack)
{
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);

  g_return_val_if_fail (SIT_IS_STACK (stack), NULL);

  return priv->visible_child ? priv->visible_child->widget : NULL;
}

/**
 * sit_stack_get_visible_child_name:
 * @stack: a `SitStack`
 *
 * Returns the name of the currently visible child of @stack.
 *
 * Returns %NULL if there is no visible child.
 *
 * Returns: (transfer none) (nullable): the name of the visible child
 *   of the `SitStack`
 */
const char *
sit_stack_get_visible_child_name (SitStack *stack)
{
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);

  g_return_val_if_fail (SIT_IS_STACK (stack), NULL);

  if (priv->visible_child)
    return priv->visible_child->name;

  return NULL;
}

/**
 * sit_stack_set_visible_child:
 * @stack: a `SitStack`
 * @child: a child of @stack
 *
 * Makes @child the visible child of @stack.
 *
 * If @child is different from the currently visible child,
 * the transition between the two will be animated with the
 * current transition type of @stack.
 *
 * Note that the @child widget has to be visible itself
 * (see [method@Sit.Widget.show]) in order to become the visible
 * child of @stack.
 */
void
sit_stack_set_visible_child (SitStack  *stack,
                             SitWidget *child)
{
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);
  SitStackPage *child_info;

  g_return_if_fail (SIT_IS_STACK (stack));
  g_return_if_fail (SIT_IS_WIDGET (child));

  child_info = find_child_info_for_widget (stack, child);
  if (child_info == NULL)
    {
      g_warning ("Given child of type '%s' not found in SitStack",
                 G_OBJECT_TYPE_NAME (child));
      return;
    }

  if (sit_widget_get_visible (child_info->widget))
    set_visible_child (stack, child_info,
                       priv->transition_type,
                       priv->transition_duration);
}

/**
 * sit_stack_set_visible_child_name:
 * @stack: a `SitStack`
 * @name: the name of the child to make visible
 *
 * Makes the child with the given name visible.
 *
 * If @child is different from the currently visible child,
 * the transition between the two will be animated with the
 * current transition type of @stack.
 *
 * Note that the child widget has to be visible itself
 * (see [method@Sit.Widget.show]) in order to become the visible
 * child of @stack.
 */
void
sit_stack_set_visible_child_name (SitStack   *stack,
                                 const char *name)
{
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);

  g_return_if_fail (SIT_IS_STACK (stack));

  sit_stack_set_visible_child_full (stack, name, priv->transition_type);
}

/**
 * sit_stack_set_visible_child_full:
 * @stack: a `SitStack`
 * @name: the name of the child to make visible
 * @transition: the transition type to use
 *
 * Makes the child with the given name visible.
 *
 * Note that the child widget has to be visible itself
 * (see [method@Sit.Widget.show]) in order to become the visible
 * child of @stack.
 */
void
sit_stack_set_visible_child_full (SitStack               *stack,
                                  const char             *name,
                                  SitStackTransitionType  transition)
{
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);
  SitStackPage *child_info, *info;
  guint idx;

  g_return_if_fail (SIT_IS_STACK (stack));

  if (name == NULL)
    return;

  child_info = NULL;
  for (idx = 0; idx < priv->children->len; idx++)
    {
      info = g_ptr_array_index (priv->children, idx);
      if (info->name != NULL &&
          strcmp (info->name, name) == 0)
        {
          child_info = info;
          break;
        }
    }

  if (child_info == NULL)
    {
      g_warning ("Child name '%s' not found in SitStack", name);
      return;
    }

  if (sit_widget_get_visible (child_info->widget))
    set_visible_child (stack, child_info, transition, priv->transition_duration);
}

static void
sit_stack_compute_expand (SitWidget *widget,
                          gboolean  *hexpand_p,
                          gboolean  *vexpand_p)
{
  SitStack *stack = SIT_STACK (widget);
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);
  gboolean hexpand, vexpand;
  SitStackPage *child_info;
  SitWidget *child;
  guint idx;

  hexpand = FALSE;
  vexpand = FALSE;
  for (idx = 0; idx < priv->children->len; idx++)
    {
      child_info = g_ptr_array_index (priv->children, idx);
      child = child_info->widget;

      if (!hexpand &&
          sit_widget_compute_expand (child, SIT_ORIENTATION_HORIZONTAL))
        hexpand = TRUE;

      if (!vexpand &&
          sit_widget_compute_expand (child, SIT_ORIENTATION_VERTICAL))
        vexpand = TRUE;

      if (hexpand && vexpand)
        break;
    }

  *hexpand_p = hexpand;
  *vexpand_p = vexpand;
}

static SitSizeRequestMode
sit_stack_get_request_mode (SitWidget *widget)
{
  SitStack *stack = SIT_STACK (widget);
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);
  SitWidget *w;
  int wfh = 0, hfw = 0;

  if (!priv->homogeneous[SIT_ORIENTATION_VERTICAL] &&
      !priv->homogeneous[SIT_ORIENTATION_HORIZONTAL])
    {
      SitSizeRequestMode lv_mode;

      /* Only the visible child, and perhaps the last visible child
       * during a transition, matter.  Attempt to return constant-size
       * when we can.  */
      if (priv->last_visible_child)
        lv_mode = sit_widget_get_request_mode (priv->last_visible_child->widget);
      else
        lv_mode = SIT_SIZE_REQUEST_CONSTANT_SIZE;

      if (lv_mode == SIT_SIZE_REQUEST_CONSTANT_SIZE && priv->visible_child)
        return sit_widget_get_request_mode (priv->visible_child->widget);
      else
        return lv_mode;
    }

  for (w = sit_widget_get_first_child (widget);
       w != NULL;
       w = sit_widget_get_next_sibling (w))
    {
      SitSizeRequestMode mode = sit_widget_get_request_mode (w);

      switch (mode)
        {
        case SIT_SIZE_REQUEST_HEIGHT_FOR_WIDTH:
          hfw ++;
          break;
        case SIT_SIZE_REQUEST_WIDTH_FOR_HEIGHT:
          wfh ++;
          break;
        case SIT_SIZE_REQUEST_CONSTANT_SIZE:
        default:
          break;
        }
    }

  if (hfw == 0 && wfh == 0)
    return SIT_SIZE_REQUEST_CONSTANT_SIZE;
  else
    return wfh > hfw ?
        SIT_SIZE_REQUEST_WIDTH_FOR_HEIGHT :
        SIT_SIZE_REQUEST_HEIGHT_FOR_WIDTH;
}

static void
sit_stack_snapshot_crossfade (SitWidget   *widget,
                              SitSnapshot *snapshot)
{
  SitStack *stack = SIT_STACK (widget);
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);
  double progress = sit_progress_tracker_get_progress (&priv->tracker, FALSE);

  sit_snapshot_push_cross_fade (snapshot, progress);

  if (priv->last_visible_child)
    {
      sit_widget_snapshot_child (widget,
                                 priv->last_visible_child->widget,
                                 snapshot);
    }
  sit_snapshot_pop (snapshot);

  sit_widget_snapshot_child (widget,
                             priv->visible_child->widget,
                             snapshot);
  sit_snapshot_pop (snapshot);
}

static void
sit_stack_snapshot_under (SitWidget   *widget,
                          SitSnapshot *snapshot)
{
  SitStack *stack = SIT_STACK (widget);
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);
  int widget_width, widget_height;
  int x, y, width, height, pos_x, pos_y;


  x = y = 0;
  width = widget_width = sit_widget_get_width (widget);
  height = widget_height = sit_widget_get_height (widget);

  pos_x = pos_y = 0;

  switch ((guint) priv->active_transition_type)
    {
    case SIT_STACK_TRANSITION_TYPE_UNDER_DOWN:
      y = 0;
      height = widget_height * (sit_progress_tracker_get_ease_out_cubic (&priv->tracker, FALSE));
      pos_y = height;
      break;
    case SIT_STACK_TRANSITION_TYPE_UNDER_UP:
      y = widget_height * (1 - sit_progress_tracker_get_ease_out_cubic (&priv->tracker, FALSE));
      height = widget_height - y;
      pos_y = y - widget_height;
      break;
    case SIT_STACK_TRANSITION_TYPE_UNDER_LEFT:
      x = widget_width * (1 - sit_progress_tracker_get_ease_out_cubic (&priv->tracker, FALSE));
      width = widget_width - x;
      pos_x = x - widget_width;
      break;
    case SIT_STACK_TRANSITION_TYPE_UNDER_RIGHT:
      x = 0;
      width = widget_width * (sit_progress_tracker_get_ease_out_cubic (&priv->tracker, FALSE));
      pos_x = width;
      break;
    default:
      g_assert_not_reached ();
    }

  sit_snapshot_push_clip (snapshot, &GRAPHENE_RECT_INIT(x, y, width, height));

  sit_widget_snapshot_child (widget,
                             priv->visible_child->widget,
                             snapshot);

  sit_snapshot_pop (snapshot);

  if (priv->last_visible_child)
    {
      sit_snapshot_save (snapshot);
      sit_snapshot_translate (snapshot, &GRAPHENE_POINT_INIT (pos_x, pos_y));
      sit_widget_snapshot_child (widget, priv->last_visible_child->widget, snapshot);
      sit_snapshot_restore (snapshot);
    }
}

static void
sit_stack_snapshot_cube (SitWidget   *widget,
                         SitSnapshot *snapshot)
{
  SitStack *stack = SIT_STACK (widget);
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);
  double progress = sit_progress_tracker_get_progress (&priv->tracker, FALSE);

  g_assert (priv->active_transition_type == SIT_STACK_TRANSITION_TYPE_ROTATE_RIGHT ||
            priv->active_transition_type == SIT_STACK_TRANSITION_TYPE_ROTATE_LEFT);

  if (priv->active_transition_type == SIT_STACK_TRANSITION_TYPE_ROTATE_RIGHT)
    progress = 1 - progress;

  if (priv->last_visible_child && progress > 0.5)
    {
      sit_snapshot_save (snapshot);
      sit_snapshot_translate_3d (snapshot, &GRAPHENE_POINT3D_INIT (
                                 sit_widget_get_width (widget) / 2.f,
                                 sit_widget_get_height (widget) / 2.f,
                                 0));
      sit_snapshot_perspective (snapshot, 2 * sit_widget_get_width (widget) / 1.f);
      sit_snapshot_translate_3d (snapshot, &GRAPHENE_POINT3D_INIT (
                                 0, 0,
                                 - sit_widget_get_width (widget) / 2.f));
      sit_snapshot_rotate_3d (snapshot, -90 * progress, graphene_vec3_y_axis());
      sit_snapshot_translate_3d (snapshot, &GRAPHENE_POINT3D_INIT (
                                 - sit_widget_get_width (widget) / 2.f,
                                 - sit_widget_get_height (widget) / 2.f,
                                 sit_widget_get_width (widget) / 2.f));
      if (priv->active_transition_type == SIT_STACK_TRANSITION_TYPE_ROTATE_LEFT)
        sit_widget_snapshot_child (widget, priv->last_visible_child->widget, snapshot);
      else
        sit_widget_snapshot_child (widget, priv->visible_child->widget, snapshot);
      sit_snapshot_restore (snapshot);
    }

  sit_snapshot_save (snapshot);
  sit_snapshot_translate_3d (snapshot, &GRAPHENE_POINT3D_INIT (
                             sit_widget_get_width (widget) / 2.f,
                             sit_widget_get_height (widget) / 2.f,
                             0));
  sit_snapshot_perspective (snapshot, 2 * sit_widget_get_width (widget) / 1.f);
  sit_snapshot_translate_3d (snapshot, &GRAPHENE_POINT3D_INIT (
                             0, 0,
                             - sit_widget_get_width (widget) / 2.f));
  sit_snapshot_rotate_3d (snapshot, 90 * (1.0 - progress), graphene_vec3_y_axis());
  sit_snapshot_translate_3d (snapshot, &GRAPHENE_POINT3D_INIT (
                             - sit_widget_get_width (widget) / 2.f,
                             - sit_widget_get_height (widget) / 2.f,
                             sit_widget_get_width (widget) / 2.f));

  if (priv->active_transition_type == SIT_STACK_TRANSITION_TYPE_ROTATE_LEFT)
    sit_widget_snapshot_child (widget, priv->visible_child->widget, snapshot);
  else if (priv->last_visible_child)
    sit_widget_snapshot_child (widget, priv->last_visible_child->widget, snapshot);
  sit_snapshot_restore (snapshot);

  if (priv->last_visible_child && progress <= 0.5)
    {
      sit_snapshot_save (snapshot);
      sit_snapshot_translate_3d (snapshot, &GRAPHENE_POINT3D_INIT (
                                 sit_widget_get_width (widget) / 2.f,
                                 sit_widget_get_height (widget) / 2.f,
                                 0));
      sit_snapshot_perspective (snapshot, 2 * sit_widget_get_width (widget) / 1.f);
      sit_snapshot_translate_3d (snapshot, &GRAPHENE_POINT3D_INIT (
                                 0, 0,
                                 - sit_widget_get_width (widget) / 2.f));
      sit_snapshot_rotate_3d (snapshot, -90 * progress, graphene_vec3_y_axis());
      sit_snapshot_translate_3d (snapshot, &GRAPHENE_POINT3D_INIT (
                                 - sit_widget_get_width (widget) / 2.f,
                                 - sit_widget_get_height (widget) / 2.f,
                                 sit_widget_get_width (widget) / 2.f));
      if (priv->active_transition_type == SIT_STACK_TRANSITION_TYPE_ROTATE_LEFT)
        sit_widget_snapshot_child (widget, priv->last_visible_child->widget, snapshot);
      else
        sit_widget_snapshot_child (widget, priv->visible_child->widget, snapshot);
      sit_snapshot_restore (snapshot);
    }
}

static void
sit_stack_snapshot_slide (SitWidget   *widget,
                          SitSnapshot *snapshot)
{
  SitStack *stack = SIT_STACK (widget);
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);

  if (priv->last_visible_child)
    {
      int x, y;
      int width, height;

      width = sit_widget_get_width (widget);
      height = sit_widget_get_height (widget);

      x = get_bin_window_x (stack);
      y = get_bin_window_y (stack);

      switch ((guint) priv->active_transition_type)
        {
        case SIT_STACK_TRANSITION_TYPE_SLIDE_LEFT:
          x -= width;
          break;
        case SIT_STACK_TRANSITION_TYPE_SLIDE_RIGHT:
          x += width;
          break;
        case SIT_STACK_TRANSITION_TYPE_SLIDE_UP:
          y -= height;
          break;
        case SIT_STACK_TRANSITION_TYPE_SLIDE_DOWN:
          y += height;
          break;
        case SIT_STACK_TRANSITION_TYPE_OVER_UP:
        case SIT_STACK_TRANSITION_TYPE_OVER_DOWN:
          y = 0;
          break;
        case SIT_STACK_TRANSITION_TYPE_OVER_LEFT:
        case SIT_STACK_TRANSITION_TYPE_OVER_RIGHT:
          x = 0;
          break;
        default:
          g_assert_not_reached ();
          break;
        }

      if (priv->last_visible_child != NULL)
        {
          if (sit_widget_get_valign (priv->last_visible_child->widget) == SIT_ALIGN_END &&
              priv->last_visible_widget_height > height)
            y -= priv->last_visible_widget_height - height;
          else if (sit_widget_get_valign (priv->last_visible_child->widget) == SIT_ALIGN_CENTER)
            y -= (priv->last_visible_widget_height - height) / 2;
        }

      sit_snapshot_save (snapshot);
      sit_snapshot_translate (snapshot, &GRAPHENE_POINT_INIT (x, y));
      sit_widget_snapshot_child (widget, priv->last_visible_child->widget, snapshot);
      sit_snapshot_restore (snapshot);
     }

  sit_widget_snapshot_child (widget,
                             priv->visible_child->widget,
                             snapshot);
}

static void
sit_stack_snapshot (SitWidget   *widget,
                    SitSnapshot *snapshot)
{
  SitStack *stack = SIT_STACK (widget);
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);

  if (priv->visible_child)
    {
      if (sit_progress_tracker_get_state (&priv->tracker) != SIT_PROGRESS_STATE_AFTER)
        {
          sit_snapshot_push_clip (snapshot,
                                  &GRAPHENE_RECT_INIT(
                                      0, 0,
                                      sit_widget_get_width (widget),
                                      sit_widget_get_height (widget)
                                  ));

          switch (priv->active_transition_type)
            {
            case SIT_STACK_TRANSITION_TYPE_CROSSFADE:
              sit_stack_snapshot_crossfade (widget, snapshot);
              break;
            case SIT_STACK_TRANSITION_TYPE_SLIDE_LEFT:
            case SIT_STACK_TRANSITION_TYPE_SLIDE_RIGHT:
            case SIT_STACK_TRANSITION_TYPE_SLIDE_UP:
            case SIT_STACK_TRANSITION_TYPE_SLIDE_DOWN:
            case SIT_STACK_TRANSITION_TYPE_OVER_UP:
            case SIT_STACK_TRANSITION_TYPE_OVER_DOWN:
            case SIT_STACK_TRANSITION_TYPE_OVER_LEFT:
            case SIT_STACK_TRANSITION_TYPE_OVER_RIGHT:
              sit_stack_snapshot_slide (widget, snapshot);
              break;
            case SIT_STACK_TRANSITION_TYPE_UNDER_UP:
            case SIT_STACK_TRANSITION_TYPE_UNDER_DOWN:
            case SIT_STACK_TRANSITION_TYPE_UNDER_LEFT:
            case SIT_STACK_TRANSITION_TYPE_UNDER_RIGHT:
              sit_stack_snapshot_under (widget, snapshot);
              break;
            case SIT_STACK_TRANSITION_TYPE_ROTATE_LEFT:
            case SIT_STACK_TRANSITION_TYPE_ROTATE_RIGHT:
              sit_stack_snapshot_cube (widget, snapshot);
              break;
            case SIT_STACK_TRANSITION_TYPE_NONE:
            case SIT_STACK_TRANSITION_TYPE_SLIDE_LEFT_RIGHT:
            case SIT_STACK_TRANSITION_TYPE_SLIDE_UP_DOWN:
            case SIT_STACK_TRANSITION_TYPE_OVER_UP_DOWN:
            case SIT_STACK_TRANSITION_TYPE_OVER_DOWN_UP:
            case SIT_STACK_TRANSITION_TYPE_OVER_LEFT_RIGHT:
            case SIT_STACK_TRANSITION_TYPE_OVER_RIGHT_LEFT:
            case SIT_STACK_TRANSITION_TYPE_ROTATE_LEFT_RIGHT:
            default:
              g_assert_not_reached ();
            }

          sit_snapshot_pop (snapshot);
        }
      else
        sit_widget_snapshot_child (widget,
                                   priv->visible_child->widget,
                                   snapshot);
    }
}

static void
adjust_child_allocation (SitWidget     *child,
                         SitAllocation *allocation)
{
  int min, width, height;
  SitAlign align;

  if (sit_widget_get_request_mode (child) == SIT_SIZE_REQUEST_WIDTH_FOR_HEIGHT)
    {
      sit_widget_measure (child, SIT_ORIENTATION_VERTICAL, -1,
                          &min, NULL, NULL, NULL);
      height = MAX (allocation->height, min);
      sit_widget_measure (child, SIT_ORIENTATION_HORIZONTAL, height,
                          &min, NULL, NULL, NULL);
      width = MAX (allocation->width, min);
    }
  else /* SIT_SIZE_REQUEST_HEIGHT_FOR_WIDTH or CONSTANT_SIZE */
    {
      sit_widget_measure (child, SIT_ORIENTATION_HORIZONTAL, -1,
                          &min, NULL, NULL, NULL);
      width = MAX (allocation->width, min);
      sit_widget_measure (child, SIT_ORIENTATION_VERTICAL, width,
                          &min, NULL, NULL, NULL);
      height = MAX (allocation->height, min);
    }

  if (width > allocation->width)
    {
      SitTextDirection direction = _sit_widget_get_direction (child);
      align = sit_widget_get_halign (child);

      if (align == SIT_ALIGN_CENTER || align == SIT_ALIGN_FILL)
        allocation->x -= (width - allocation->width) / 2;
      else if (align == (direction == SIT_TEXT_DIR_RTL ? SIT_ALIGN_START : SIT_ALIGN_END))
        allocation->x -= (width - allocation->width);

      allocation->width = width;
    }

  if (height > allocation->height)
    {
      align = sit_widget_get_valign (child);

      if (align == SIT_ALIGN_CENTER || align == SIT_ALIGN_FILL)
        allocation->y -= (height - allocation->height) / 2;
      else if (align == SIT_ALIGN_END)
        allocation->y -= (height - allocation->height);

      allocation->height = height;
    }
}

static void
sit_stack_size_allocate (SitWidget *widget,
                         int        width,
                         int        height,
                         int        baseline)
{
  SitStack *stack = SIT_STACK (widget);
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);
  SitAllocation child_allocation;

  if (priv->last_visible_child)
    {
      child_allocation = (SitAllocation) {0, 0, width, height};
      adjust_child_allocation (priv->last_visible_child->widget,
                               &child_allocation);

      sit_widget_size_allocate (priv->last_visible_child->widget,
                                &child_allocation, -1);
    }

  child_allocation.x = get_bin_window_x (stack);
  child_allocation.y = get_bin_window_y (stack);
  child_allocation.width = width;
  child_allocation.height = height;

  if (priv->visible_child)
    {
      adjust_child_allocation (priv->visible_child->widget,
                               &child_allocation);

      sit_widget_size_allocate (priv->visible_child->widget, &child_allocation, -1);
    }
}

static inline double
lerp (int    a,
      int    b,
      double progress)
{
  return a * (1.0 - progress) + b * progress;
}

/*
 * Given lerp (a, b, progress) -> r, find b. In other words: we know what size
 * we're interpolating *from*, the current size, and the current interpolation
 * progress; guess which size we're interpolating *to*.
 */
static inline double
inverse_lerp (int    a,
              int    r,
              double progress)
{
  return (r - a * (1.0 - progress)) / progress;
}

static void
sit_stack_measure (SitWidget      *widget,
                   SitOrientation  orientation,
                   int             for_size,
                   int            *minimum,
                   int            *natural,
                   int            *minimum_baseline,
                   int            *natural_baseline)
{
  SitStack *stack = SIT_STACK (widget);
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);
  SitStackPage *child_info;
  SitWidget *child;
  guint idx;
  int child_min, child_nat, child_for_size;
  int last_size, last_opposite_size;
  double t;

  if (priv->interpolate_size && priv->last_visible_child)
    {
      t = sit_progress_tracker_get_ease_out_cubic (&priv->tracker, FALSE);

      if (orientation == SIT_ORIENTATION_HORIZONTAL)
        {
          last_size = priv->last_visible_widget_width;
          last_opposite_size = priv->last_visible_widget_height;
        }
      else
        {
          last_size = priv->last_visible_widget_height;
          last_opposite_size = priv->last_visible_widget_width;
        }

      /* Work out which for_size we want to pass for measuring our children */
      if (for_size == -1 || for_size == last_opposite_size ||
          priv->homogeneous[OPPOSITE_ORIENTATION(orientation)])
        child_for_size = for_size;
      else if (t <= 0.0)
        /* We're going to return last_size anyway */
        child_for_size = -1;
      else
        {
          double d = inverse_lerp (last_opposite_size, for_size, t);
          /* inverse_lerp is numerically unstable due to its use of floating-
           * point division, potentially by a very small value when progress is
           * close to zero. So we sanity check the return value.
           */
          if (isnan (d) || isinf (d) || d < 0 || d >= G_MAXINT)
            child_for_size = -1;
          else
            child_for_size = floor (d);
        }
    }
  else
    {
      t = 1.0;
      last_size = 0;
      child_for_size = for_size;
    }

  *minimum = 0;
  *natural = 0;

  for (idx = 0; idx < priv->children->len; idx++)
    {
      child_info = g_ptr_array_index (priv->children, idx);
      child = child_info->widget;

      if (!priv->homogeneous[orientation] &&
          priv->visible_child != child_info)
        continue;
      if (!sit_widget_get_visible (child))
        continue;

      if (!priv->homogeneous[OPPOSITE_ORIENTATION(orientation)] && priv->visible_child != child_info)
        {
          int measure_for_size;

          /* Make sure to measure at least for the minimum size */
          if (child_for_size == -1)
            measure_for_size = -1;
          else
            {
              sit_widget_measure (child, OPPOSITE_ORIENTATION (orientation),
                                  -1,
                                  &measure_for_size, NULL,
                                  NULL, NULL);
              measure_for_size = MAX (measure_for_size, child_for_size);
            }

          sit_widget_measure (child, orientation,
                              measure_for_size,
                              &child_min, &child_nat,
                              NULL, NULL);
        }
      else
        sit_widget_measure (child, orientation,
                            child_for_size,
                            &child_min, &child_nat,
                            NULL, NULL);

      *minimum = MAX (*minimum, child_min);
      *natural = MAX (*natural, child_nat);
  }

  if (priv->last_visible_child != NULL &&
      priv->interpolate_size &&
      !priv->homogeneous[orientation])
    {
      *minimum = ceil (lerp (last_size, *minimum, t));
      *natural = ceil (lerp (last_size, *natural, t));
    }
}

static void
sit_stack_init (SitStack *stack)
{
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);

  priv->homogeneous[SIT_ORIENTATION_VERTICAL] = TRUE;
  priv->homogeneous[SIT_ORIENTATION_HORIZONTAL] = TRUE;
  priv->transition_duration = 200;
  priv->transition_type = SIT_STACK_TRANSITION_TYPE_NONE;
  priv->children = g_ptr_array_new();
}

/**
 * sit_stack_get_pages:
 * @stack: a `SitStack`
 *
 * Returns a `GListModel` that contains the pages of the stack.
 *
 * This can be used to keep an up-to-date view. The model also
 * implements [iface@Sit.SelectionModel] and can be used to track
 * and modify the visible page.
 *
 * Returns: (transfer full): a `SitSelectionModel` for the stack's children
 */
SitSelectionModel *
sit_stack_get_pages (SitStack *stack)
{
  SitStackPrivate *priv = sit_stack_get_instance_private (stack);

  g_return_val_if_fail (SIT_IS_STACK (stack), NULL);

  if (priv->pages)
    return g_object_ref (priv->pages);

  priv->pages = SIT_SELECTION_MODEL (sit_stack_pages_new (stack));
  g_object_add_weak_pointer (G_OBJECT (priv->pages), (gpointer *)&priv->pages);

  return priv->pages;
}

/**
 * sit_stack_page_get_visible:
 * @self: a `SitStackPage`
 *
 * Returns whether @page is visible in its `SitStack`.
 *
 * This is independent from the [property@Sit.Widget:visible]
 * property of its widget.
 *
 * Returns: %TRUE if @page is visible
 */
gboolean
sit_stack_page_get_visible (SitStackPage *self)
{
  g_return_val_if_fail (SIT_IS_STACK_PAGE (self), FALSE);

  return self->visible;
}

/**
 * sit_stack_page_set_visible:
 * @self: a `SitStackPage`
 * @visible: The new property value
 *
 * Sets whether @page is visible in its `SitStack`.
 */
void
sit_stack_page_set_visible (SitStackPage *self,
                            gboolean      visible)
{
  g_return_if_fail (SIT_IS_STACK_PAGE (self));

  visible = !!visible;

  if (visible == self->visible)
    return;

  self->visible = visible;

  if (self->widget && sit_widget_get_parent (self->widget))
    update_child_visible (SIT_STACK (sit_widget_get_parent (self->widget)), self);

  g_object_notify_by_pspec (G_OBJECT (self), stack_page_props[CHILD_PROP_VISIBLE]);
}

/**
 * sit_stack_page_get_needs_attention:
 * @self: a `SitStackPage`
 *
 * Returns whether the page is marked as “needs attention”.
 *
 * Returns: The value of the [property@Sit.StackPage:needs-attention]
 *   property.
 */
gboolean
sit_stack_page_get_needs_attention (SitStackPage *self)
{
  return self->needs_attention;
}

/**
 * sit_stack_page_set_needs_attention:
 * @self: a `SitStackPage`
 * @setting: the new value to set
 *
 * Sets whether the page is marked as “needs attention”.
 */
void
sit_stack_page_set_needs_attention (SitStackPage *self,
                                    gboolean      setting)
{
  setting = !!setting;

  if (setting == self->needs_attention)
    return;

  self->needs_attention = setting;
  g_object_notify_by_pspec (G_OBJECT (self), stack_page_props[CHILD_PROP_NEEDS_ATTENTION]);
}

/**
 * sit_stack_page_get_use_underline:
 * @self: a `SitStackPage`
 *
 * Gets whether underlines in the page title indicate mnemonics.
 *
 * Returns: The value of the [property@Sit.StackPage:use-underline] property
 */
gboolean
sit_stack_page_get_use_underline (SitStackPage *self)
{
  return self->use_underline;
}

/**
 * sit_stack_page_set_use_underline:
 * @self: a `SitStackPage`
 * @setting: the new value to set
 *
 * Sets whether underlines in the page title indicate mnemonics.
 */
void
sit_stack_page_set_use_underline (SitStackPage *self,
                                  gboolean      setting)
{
  setting = !!setting;

  if (setting == self->use_underline)
    return;

  self->use_underline = setting;
  g_object_notify_by_pspec (G_OBJECT (self), stack_page_props[CHILD_PROP_USE_UNDERLINE]);
}


/**
 * sit_stack_page_get_name:
 * @self: a `SitStackPage`
 *
 * Returns the name of the page.
 *
 * Returns: (nullable): The value of the [property@Sit.StackPage:name] property
 */
const char *
sit_stack_page_get_name (SitStackPage *self)
{
  g_return_val_if_fail (SIT_IS_STACK_PAGE (self), NULL);

  return self->name;
}

/**
 * sit_stack_page_set_name:
 * @self: a `SitStackPage`
 * @setting: (transfer none): the new value to set
 *
 * Sets the name of the page.
 */
void
sit_stack_page_set_name (SitStackPage *self,
                         const char   *setting)
{
  SitStack *stack = NULL;
  SitStackPrivate *priv = NULL;

  g_return_if_fail (SIT_IS_STACK_PAGE (self));

  if (self->widget &&
      sit_widget_get_parent (self->widget) &&
      SIT_IS_STACK (sit_widget_get_parent (self->widget)))
    {
      guint idx;

      stack = SIT_STACK (sit_widget_get_parent (self->widget));
      priv = sit_stack_get_instance_private (stack);

      for (idx = 0; idx < priv->children->len; idx++)
        {
          SitStackPage *info2 = g_ptr_array_index (priv->children, idx);
          if (self == info2)
            continue;

          if (g_strcmp0 (info2->name, setting) == 0)
            {
              g_warning ("Duplicate child name in SitStack: %s", setting);
              break;
            }
        }
    }

  if (setting == self->name)
    return;

  g_free (self->name);
  self->name = g_strdup (setting);
  g_object_notify_by_pspec (G_OBJECT (self), stack_page_props[CHILD_PROP_NAME]);

  if (priv && priv->visible_child == self)
    g_object_notify_by_pspec (G_OBJECT (stack),
                              stack_props[PROP_VISIBLE_CHILD_NAME]);
}

/**
 * sit_stack_page_get_title:
 * @self: a `SitStackPage`
 *
 * Gets the page title.
 *
 * Returns: (nullable): The value of the [property@Sit.StackPage:title] property
 */
const char *
sit_stack_page_get_title (SitStackPage *self)
{
  g_return_val_if_fail (SIT_IS_STACK_PAGE (self), NULL);

  return self->title;
}

/**
 * sit_stack_page_set_title:
 * @self: a `SitStackPage`
 * @setting: (transfer none): the new value to set
 *
 * Sets the page title.
 */
void
sit_stack_page_set_title (SitStackPage *self,
                          const char   *setting)
{
  g_return_if_fail (SIT_IS_STACK_PAGE (self));

  if (setting == self->title)
    return;

  g_free (self->title);
  self->title = g_strdup (setting);
  g_object_notify_by_pspec (G_OBJECT (self), stack_page_props[CHILD_PROP_TITLE]);

  sit_accessible_update_property (SIT_ACCESSIBLE (self),
                                  SIT_ACCESSIBLE_PROPERTY_LABEL, self->title,
                                  -1);
}

/**
 * sit_stack_page_get_icon_name:
 * @self: a `SitStackPage`
 *
 * Returns the icon name of the page.
 *
 * Returns: (nullable): The value of the [property@Sit.StackPage:icon-name] property
 */
const char *
sit_stack_page_get_icon_name (SitStackPage *self)
{
  g_return_val_if_fail (SIT_IS_STACK_PAGE (self), NULL);

  return self->icon_name;
}

/**
 * sit_stack_page_set_icon_name:
 * @self: a `SitStackPage`
 * @setting: (transfer none): the new value to set
 *
 * Sets the icon name of the page.
 */
void
sit_stack_page_set_icon_name (SitStackPage *self,
                              const char   *setting)
{
  g_return_if_fail (SIT_IS_STACK_PAGE (self));

  if (setting == self->icon_name)
    return;

  g_free (self->icon_name);
  self->icon_name = g_strdup (setting);
  g_object_notify_by_pspec (G_OBJECT (self), stack_page_props[CHILD_PROP_ICON_NAME]);
}
