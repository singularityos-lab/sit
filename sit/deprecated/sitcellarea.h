/* sitcellarea.h
 *
 * Copyright (C) 2010 Openismus GmbH
 *
 * Authors:
 *      Tristan Van Berkom <tristanvb@openismus.com>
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

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>
#include <sit/deprecated/sitcellrenderer.h>
#include <sit/deprecated/sittreemodel.h>

G_BEGIN_DECLS

#define SIT_TYPE_CELL_AREA                (sit_cell_area_get_type ())
#define SIT_CELL_AREA(obj)                (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_CELL_AREA, SitCellArea))
#define SIT_CELL_AREA_CLASS(klass)        (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_CELL_AREA, SitCellAreaClass))
#define SIT_IS_CELL_AREA(obj)     (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_CELL_AREA))
#define SIT_IS_CELL_AREA_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_CELL_AREA))
#define SIT_CELL_AREA_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_CELL_AREA, SitCellAreaClass))

typedef struct _SitCellArea              SitCellArea;
typedef struct _SitCellAreaClass         SitCellAreaClass;
typedef struct _SitCellAreaContext       SitCellAreaContext;

/**
 * SIT_CELL_AREA_WARN_INVALID_CELL_PROPERTY_ID:
 * @object: the `GObject` on which set_cell_property() or get_cell_property()
 *   was called
 * @property_id: the numeric id of the property
 * @pspec: the `GParamSpec` of the property
 *
 * This macro should be used to emit a standard warning about unexpected
 * properties in set_cell_property() and get_cell_property() implementations.
 *
 * Deprecated: 4.20: There is no replacement
 */
#define SIT_CELL_AREA_WARN_INVALID_CELL_PROPERTY_ID(object, property_id, pspec) \
  G_OBJECT_WARN_INVALID_PSPEC ((object), "cell property id", (property_id), (pspec))

/**
 * SitCellCallback:
 * @renderer: the cell renderer to operate on
 * @data: (closure): user-supplied data
 *
 * The type of the callback functions used for iterating over
 * the cell renderers of a `SitCellArea`, see sit_cell_area_foreach().
 *
 * Returns: %TRUE to stop iterating over cells.
 *
 * Deprecated: 4.20: There is no replacement
 */
typedef gboolean    (*SitCellCallback) (SitCellRenderer  *renderer,
                                        gpointer          data);

/**
 * SitCellAllocCallback:
 * @renderer: the cell renderer to operate on
 * @cell_area: the area allocated to @renderer inside the rectangle
 *   provided to sit_cell_area_foreach_alloc().
 * @cell_background: the background area for @renderer inside the
 *   background area provided to sit_cell_area_foreach_alloc().
 * @data: (closure): user-supplied data
 *
 * The type of the callback functions used for iterating over the
 * cell renderers and their allocated areas inside a `SitCellArea`,
 * see sit_cell_area_foreach_alloc().
 *
 * Returns: %TRUE to stop iterating over cells.
 *
 * Deprecated: 4.20: There is no replacement
 */
typedef gboolean    (*SitCellAllocCallback) (SitCellRenderer    *renderer,
                                             const SitRectangle *cell_area,
                                             const SitRectangle *cell_background,
                                             gpointer            data);


struct _SitCellArea
{
  /*< private >*/
  GInitiallyUnowned parent_instance;
};


/**
 * SitCellAreaClass:
 * @add: adds a `SitCellRenderer` to the area.
 * @remove: removes a `SitCellRenderer` from the area.
 * @foreach: calls the `SitCellCallback` function on every `SitCellRenderer` in
 *   the area with the provided user data until the callback returns %TRUE.
 * @foreach_alloc: Calls the `SitCellAllocCallback` function on every
 *   `SitCellRenderer` in the area with the allocated area for the cell
 *   and the provided user data until the callback returns %TRUE.
 * @event: Handle an event in the area, this is generally used to activate
 *   a cell at the event location for button events but can also be used
 *   to generically pass events to `SitWidget`s drawn onto the area.
 * @snapshot: Actually snapshot the area’s cells to the specified rectangle,
 *   @background_area should be correctly distributed to the cells
 *   corresponding background areas.
 * @apply_attributes: Apply the cell attributes to the cells. This is
 *   implemented as a signal and generally `SitCellArea` subclasses don't
 *   need to implement it since it is handled by the base class.
 * @create_context: Creates and returns a class specific `SitCellAreaContext`
 *   to store cell alignment and allocation details for a said `SitCellArea`
 *   class.
 * @copy_context: Creates a new `SitCellAreaContext` in the same state as
 *   the passed @context with any cell alignment data and allocations intact.
 * @get_request_mode: This allows an area to tell its layouting widget whether
 *   it prefers to be allocated in %SIT_SIZE_REQUEST_HEIGHT_FOR_WIDTH or
 *   %SIT_SIZE_REQUEST_WIDTH_FOR_HEIGHT mode.
 * @get_preferred_width: Calculates the minimum and natural width of the
 *   areas cells with the current attributes applied while considering
 *   the particular layouting details of the said `SitCellArea`. While
 *   requests are performed over a series of rows, alignments and overall
 *   minimum and natural sizes should be stored in the corresponding
 *   `SitCellAreaContext`.
 * @get_preferred_height_for_width: Calculates the minimum and natural height
 *   for the area if the passed @context would be allocated the given width.
 *   When implementing this virtual method it is safe to assume that @context
 *   has already stored the aligned cell widths for every `SitTreeModel` row
 *   that @context will be allocated for since this information was stored
 *   at `SitCellAreaClass.get_preferred_width()` time. This virtual method
 *   should also store any necessary alignments of cell heights for the
 *   case that the context is allocated a height.
 * @get_preferred_height: Calculates the minimum and natural height of the
 *   areas cells with the current attributes applied. Essentially this is
 *   the same as `SitCellAreaClass.get_preferred_width()` only for areas
 *   that are being requested as %SIT_SIZE_REQUEST_WIDTH_FOR_HEIGHT.
 * @get_preferred_width_for_height: Calculates the minimum and natural width
 *   for the area if the passed @context would be allocated the given
 *   height. The same as `SitCellAreaClass.get_preferred_height_for_width()`
 *   only for handling requests in the %SIT_SIZE_REQUEST_WIDTH_FOR_HEIGHT
 *   mode.
 * @set_cell_property: This should be implemented to handle changes in child
 *   cell properties for a given `SitCellRenderer` that were previously
 *   installed on the `SitCellAreaClass` with sit_cell_area_class_install_cell_property().
 * @get_cell_property: This should be implemented to report the values of
 *   child cell properties for a given child `SitCellRenderer`.
 * @focus: This virtual method should be implemented to navigate focus from
 *   cell to cell inside the `SitCellArea`. The `SitCellArea` should move
 *   focus from cell to cell inside the area and return %FALSE if focus
 *   logically leaves the area with the following exceptions: When the
 *   area contains no activatable cells, the entire area receives focus.
 *   Focus should not be given to cells that are actually “focus siblings”
 *   of other sibling cells (see sit_cell_area_get_focus_from_sibling()).
 *   Focus is set by calling sit_cell_area_set_focus_cell().
 * @is_activatable: Returns whether the `SitCellArea` can respond to
 *   `SitCellAreaClass.activate()`, usually this does not need to be
 *   implemented since the base class takes care of this however it can
 *   be enhanced if the `SitCellArea` subclass can handle activation in
 *   other ways than activating its `SitCellRenderers`.
 * @activate: This is called when the layouting widget rendering the
 *   `SitCellArea` activates the focus cell (see sit_cell_area_get_focus_cell()).
 */
struct _SitCellAreaClass
{
  /*< private >*/
  GInitiallyUnownedClass parent_class;

  /*< public >*/

  /* Basic methods */
  void               (* add)                             (SitCellArea             *area,
                                                          SitCellRenderer         *renderer);
  void               (* remove)                          (SitCellArea             *area,
                                                          SitCellRenderer         *renderer);
  void               (* foreach)                         (SitCellArea             *area,
                                                          SitCellCallback          callback,
                                                          gpointer                 callback_data);
  void               (* foreach_alloc)                   (SitCellArea             *area,
                                                          SitCellAreaContext      *context,
                                                          SitWidget               *widget,
                                                          const SitRectangle      *cell_area,
                                                          const SitRectangle      *background_area,
                                                          SitCellAllocCallback     callback,
                                                          gpointer                 callback_data);
  int                (* event)                           (SitCellArea             *area,
                                                          SitCellAreaContext      *context,
                                                          SitWidget               *widget,
                                                          SitEvent                *event,
                                                          const SitRectangle      *cell_area,
                                                          SitCellRendererState     flags);
  void               (* snapshot)                        (SitCellArea             *area,
                                                          SitCellAreaContext      *context,
                                                          SitWidget               *widget,
                                                          SitSnapshot             *snapshot,
                                                          const SitRectangle      *background_area,
                                                          const SitRectangle      *cell_area,
                                                          SitCellRendererState     flags,
                                                          gboolean                 paint_focus);
  void               (* apply_attributes)                (SitCellArea             *area,
                                                          SitTreeModel            *tree_model,
                                                          SitTreeIter             *iter,
                                                          gboolean                 is_expander,
                                                          gboolean                 is_expanded);

  /* Geometry */
  SitCellAreaContext *(* create_context)                 (SitCellArea             *area);
  SitCellAreaContext *(* copy_context)                   (SitCellArea             *area,
                                                          SitCellAreaContext      *context);
  SitSizeRequestMode (* get_request_mode)                (SitCellArea             *area);
  void               (* get_preferred_width)             (SitCellArea             *area,
                                                          SitCellAreaContext      *context,
                                                          SitWidget               *widget,
                                                          int                     *minimum_width,
                                                          int                     *natural_width);
  void               (* get_preferred_height_for_width)  (SitCellArea             *area,
                                                          SitCellAreaContext      *context,
                                                          SitWidget               *widget,
                                                          int                      width,
                                                          int                     *minimum_height,
                                                          int                     *natural_height);
  void               (* get_preferred_height)            (SitCellArea             *area,
                                                          SitCellAreaContext      *context,
                                                          SitWidget               *widget,
                                                          int                     *minimum_height,
                                                          int                     *natural_height);
  void               (* get_preferred_width_for_height)  (SitCellArea             *area,
                                                          SitCellAreaContext      *context,
                                                          SitWidget               *widget,
                                                          int                      height,
                                                          int                     *minimum_width,
                                                          int                     *natural_width);

  /* Cell Properties */
  void               (* set_cell_property)               (SitCellArea             *area,
                                                          SitCellRenderer         *renderer,
                                                          guint                    property_id,
                                                          const GValue            *value,
                                                          GParamSpec              *pspec);
  void               (* get_cell_property)               (SitCellArea             *area,
                                                          SitCellRenderer         *renderer,
                                                          guint                    property_id,
                                                          GValue                  *value,
                                                          GParamSpec              *pspec);

  /* Focus */
  gboolean           (* focus)                           (SitCellArea             *area,
                                                          SitDirectionType         direction);
  gboolean           (* is_activatable)                  (SitCellArea             *area);
  gboolean           (* activate)                        (SitCellArea             *area,
                                                          SitCellAreaContext      *context,
                                                          SitWidget               *widget,
                                                          const SitRectangle      *cell_area,
                                                          SitCellRendererState     flags,
                                                          gboolean                 edit_only);

  /*< private >*/

  gpointer padding[8];
};

SIT_AVAILABLE_IN_ALL
GType                 sit_cell_area_get_type                       (void) G_GNUC_CONST;

/* Basic methods */
SIT_DEPRECATED_IN_4_10
void                  sit_cell_area_add                            (SitCellArea          *area,
                                                                    SitCellRenderer      *renderer);
SIT_DEPRECATED_IN_4_10
void                  sit_cell_area_remove                         (SitCellArea          *area,
                                                                    SitCellRenderer      *renderer);
SIT_DEPRECATED_IN_4_10
gboolean              sit_cell_area_has_renderer                   (SitCellArea          *area,
                                                                    SitCellRenderer      *renderer);
SIT_DEPRECATED_IN_4_10
void                  sit_cell_area_foreach                        (SitCellArea          *area,
                                                                    SitCellCallback       callback,
                                                                    gpointer              callback_data);
SIT_DEPRECATED_IN_4_10
void                  sit_cell_area_foreach_alloc                  (SitCellArea          *area,
                                                                    SitCellAreaContext   *context,
                                                                    SitWidget            *widget,
                                                                    const SitRectangle   *cell_area,
                                                                    const SitRectangle   *background_area,
                                                                    SitCellAllocCallback  callback,
                                                                    gpointer              callback_data);
SIT_DEPRECATED_IN_4_10
int                   sit_cell_area_event                          (SitCellArea          *area,
                                                                    SitCellAreaContext   *context,
                                                                    SitWidget            *widget,
                                                                    SitEvent             *event,
                                                                    const SitRectangle   *cell_area,
                                                                    SitCellRendererState  flags);
SIT_DEPRECATED_IN_4_10
void                  sit_cell_area_snapshot                       (SitCellArea          *area,
                                                                    SitCellAreaContext   *context,
                                                                    SitWidget            *widget,
                                                                    SitSnapshot          *snapshot,
                                                                    const SitRectangle   *background_area,
                                                                    const SitRectangle   *cell_area,
                                                                    SitCellRendererState  flags,
                                                                    gboolean              paint_focus);

SIT_DEPRECATED_IN_4_10
void                  sit_cell_area_get_cell_allocation            (SitCellArea          *area,
                                                                    SitCellAreaContext   *context,
                                                                    SitWidget            *widget,
                                                                    SitCellRenderer      *renderer,
                                                                    const SitRectangle   *cell_area,
                                                                    SitRectangle         *allocation);
SIT_DEPRECATED_IN_4_10
SitCellRenderer      *sit_cell_area_get_cell_at_position           (SitCellArea          *area,
                                                                    SitCellAreaContext   *context,
                                                                    SitWidget            *widget,
                                                                    const SitRectangle   *cell_area,
                                                                    int                   x,
                                                                    int                   y,
                                                                    SitRectangle         *alloc_area);

/* Geometry */
SIT_DEPRECATED_IN_4_10
SitCellAreaContext   *sit_cell_area_create_context                 (SitCellArea        *area);
SIT_DEPRECATED_IN_4_10
SitCellAreaContext   *sit_cell_area_copy_context                   (SitCellArea        *area,
                                                                    SitCellAreaContext *context);
SIT_DEPRECATED_IN_4_10
SitSizeRequestMode    sit_cell_area_get_request_mode               (SitCellArea        *area);
SIT_DEPRECATED_IN_4_10
void                  sit_cell_area_get_preferred_width            (SitCellArea        *area,
                                                                    SitCellAreaContext *context,
                                                                    SitWidget          *widget,
                                                                    int                *minimum_width,
                                                                    int                *natural_width);
SIT_DEPRECATED_IN_4_10
void                  sit_cell_area_get_preferred_height_for_width (SitCellArea        *area,
                                                                    SitCellAreaContext *context,
                                                                    SitWidget          *widget,
                                                                    int                 width,
                                                                    int                *minimum_height,
                                                                    int                *natural_height);
SIT_DEPRECATED_IN_4_10
void                  sit_cell_area_get_preferred_height           (SitCellArea        *area,
                                                                    SitCellAreaContext *context,
                                                                    SitWidget          *widget,
                                                                    int                *minimum_height,
                                                                    int                *natural_height);
SIT_DEPRECATED_IN_4_10
void                  sit_cell_area_get_preferred_width_for_height (SitCellArea        *area,
                                                                    SitCellAreaContext *context,
                                                                    SitWidget          *widget,
                                                                    int                 height,
                                                                    int                *minimum_width,
                                                                    int                *natural_width);
SIT_DEPRECATED_IN_4_10
const char *         sit_cell_area_get_current_path_string        (SitCellArea        *area);


/* Attributes */
SIT_DEPRECATED_IN_4_10
void                  sit_cell_area_apply_attributes               (SitCellArea        *area,
                                                                    SitTreeModel       *tree_model,
                                                                    SitTreeIter        *iter,
                                                                    gboolean            is_expander,
                                                                    gboolean            is_expanded);
SIT_DEPRECATED_IN_4_10
void                  sit_cell_area_attribute_connect              (SitCellArea        *area,
                                                                    SitCellRenderer    *renderer,
                                                                    const char         *attribute,
                                                                    int                 column);
SIT_DEPRECATED_IN_4_10
void                  sit_cell_area_attribute_disconnect           (SitCellArea        *area,
                                                                    SitCellRenderer    *renderer,
                                                                    const char         *attribute);
SIT_DEPRECATED_IN_4_10
int                   sit_cell_area_attribute_get_column           (SitCellArea        *area,
                                                                    SitCellRenderer    *renderer,
                                                                    const char         *attribute);


/* Cell Properties */
SIT_DEPRECATED_IN_4_10
void                  sit_cell_area_class_install_cell_property    (SitCellAreaClass   *aclass,
                                                                    guint               property_id,
                                                                    GParamSpec         *pspec);
SIT_DEPRECATED_IN_4_10
GParamSpec*           sit_cell_area_class_find_cell_property       (SitCellAreaClass   *aclass,
                                                                    const char         *property_name);
SIT_DEPRECATED_IN_4_10
GParamSpec**          sit_cell_area_class_list_cell_properties     (SitCellAreaClass   *aclass,
                                                                    guint                   *n_properties);
SIT_DEPRECATED_IN_4_10
void                  sit_cell_area_add_with_properties            (SitCellArea        *area,
                                                                    SitCellRenderer    *renderer,
                                                                    const char      *first_prop_name,
                                                                    ...) G_GNUC_NULL_TERMINATED;
SIT_DEPRECATED_IN_4_10
void                  sit_cell_area_cell_set                       (SitCellArea        *area,
                                                                    SitCellRenderer    *renderer,
                                                                    const char         *first_prop_name,
                                                                    ...) G_GNUC_NULL_TERMINATED;
SIT_DEPRECATED_IN_4_10
void                  sit_cell_area_cell_get                       (SitCellArea        *area,
                                                                    SitCellRenderer    *renderer,
                                                                    const char         *first_prop_name,
                                                                    ...) G_GNUC_NULL_TERMINATED;
SIT_DEPRECATED_IN_4_10
void                  sit_cell_area_cell_set_valist                (SitCellArea        *area,
                                                                    SitCellRenderer    *renderer,
                                                                    const char         *first_property_name,
                                                                    va_list             var_args);
SIT_DEPRECATED_IN_4_10
void                  sit_cell_area_cell_get_valist                (SitCellArea        *area,
                                                                    SitCellRenderer    *renderer,
                                                                    const char         *first_property_name,
                                                                    va_list             var_args);
SIT_DEPRECATED_IN_4_10
void                  sit_cell_area_cell_set_property              (SitCellArea        *area,
                                                                    SitCellRenderer    *renderer,
                                                                    const char         *property_name,
                                                                    const GValue       *value);
SIT_DEPRECATED_IN_4_10
void                  sit_cell_area_cell_get_property              (SitCellArea        *area,
                                                                    SitCellRenderer    *renderer,
                                                                    const char         *property_name,
                                                                    GValue             *value);

/* Focus */
SIT_DEPRECATED_IN_4_10
gboolean              sit_cell_area_is_activatable                 (SitCellArea         *area);
SIT_DEPRECATED_IN_4_10
gboolean              sit_cell_area_activate                       (SitCellArea         *area,
                                                                    SitCellAreaContext  *context,
                                                                    SitWidget           *widget,
                                                                    const SitRectangle  *cell_area,
                                                                    SitCellRendererState flags,
                                                                    gboolean             edit_only);
SIT_DEPRECATED_IN_4_10
gboolean              sit_cell_area_focus                          (SitCellArea         *area,
                                                                    SitDirectionType     direction);
SIT_DEPRECATED_IN_4_10
void                  sit_cell_area_set_focus_cell                 (SitCellArea          *area,
                                                                    SitCellRenderer      *renderer);
SIT_DEPRECATED_IN_4_10
SitCellRenderer      *sit_cell_area_get_focus_cell                 (SitCellArea          *area);


/* Focus siblings */
SIT_DEPRECATED_IN_4_10
void                  sit_cell_area_add_focus_sibling              (SitCellArea          *area,
                                                                    SitCellRenderer      *renderer,
                                                                    SitCellRenderer      *sibling);
SIT_DEPRECATED_IN_4_10
void                  sit_cell_area_remove_focus_sibling           (SitCellArea          *area,
                                                                    SitCellRenderer      *renderer,
                                                                    SitCellRenderer      *sibling);
SIT_DEPRECATED_IN_4_10
gboolean              sit_cell_area_is_focus_sibling               (SitCellArea          *area,
                                                                    SitCellRenderer      *renderer,
                                                                    SitCellRenderer      *sibling);
SIT_DEPRECATED_IN_4_10
const GList *         sit_cell_area_get_focus_siblings             (SitCellArea          *area,
                                                                    SitCellRenderer      *renderer);
SIT_DEPRECATED_IN_4_10
SitCellRenderer      *sit_cell_area_get_focus_from_sibling         (SitCellArea          *area,
                                                                    SitCellRenderer      *renderer);

/* Cell Activation/Editing */
SIT_DEPRECATED_IN_4_10
SitCellRenderer      *sit_cell_area_get_edited_cell                (SitCellArea          *area);
SIT_DEPRECATED_IN_4_10
SitCellEditable      *sit_cell_area_get_edit_widget                (SitCellArea          *area);
SIT_DEPRECATED_IN_4_10
gboolean              sit_cell_area_activate_cell                  (SitCellArea          *area,
                                                                    SitWidget            *widget,
                                                                    SitCellRenderer      *renderer,
                                                                    SitEvent             *event,
                                                                    const SitRectangle   *cell_area,
                                                                    SitCellRendererState  flags);
SIT_DEPRECATED_IN_4_10
void                  sit_cell_area_stop_editing                   (SitCellArea          *area,
                                                                    gboolean              canceled);

/* Functions for area implementations */

/* Distinguish the inner cell area from the whole requested area including margins */
SIT_DEPRECATED_IN_4_10
void                  sit_cell_area_inner_cell_area                (SitCellArea        *area,
                                                                    SitWidget          *widget,
                                                                    const SitRectangle *cell_area,
                                                                    SitRectangle       *inner_area);

/* Request the size of a cell while respecting the cell margins (requests are margin inclusive) */
SIT_DEPRECATED_IN_4_10
void                  sit_cell_area_request_renderer               (SitCellArea        *area,
                                                                    SitCellRenderer    *renderer,
                                                                    SitOrientation      orientation,
                                                                    SitWidget          *widget,
                                                                    int                 for_size,
                                                                    int                *minimum_size,
                                                                    int                *natural_size);

/* For api stability, this is called from sitcelllayout.c in order to ensure the correct
 * object is passed to the user function in sit_cell_layout_set_cell_data_func.
 *
 * This private api takes gpointer & GFunc arguments to circumvent circular header file
 * dependencies.
 */
void                 _sit_cell_area_set_cell_data_func_with_proxy  (SitCellArea           *area,
								    SitCellRenderer       *cell,
								    GFunc                  func,
								    gpointer               func_data,
								    GDestroyNotify         destroy,
								    gpointer               proxy);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitCellArea, g_object_unref)

G_END_DECLS

