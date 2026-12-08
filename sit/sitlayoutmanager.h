/* sitlayoutmanager.h: Layout manager base class
 * Copyright 2019  The GNOME Foundation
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
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Author: Emmanuele Bassi
 */
#pragma once

#include <sit/render.h>
#include <sit/sittypes.h>
#include <sit/sitwidget.h>
#include <sit/sitlayoutchild.h>

G_BEGIN_DECLS

#define SIT_TYPE_LAYOUT_MANAGER (sit_layout_manager_get_type ())

SIT_AVAILABLE_IN_ALL
G_DECLARE_DERIVABLE_TYPE (SitLayoutManager, sit_layout_manager, SIT, LAYOUT_MANAGER, GObject)

/**
 * SitLayoutManagerClass:
 * @get_request_mode: a virtual function, used to return the preferred
 *   request mode for the layout manager; for instance, "width for height"
 *   or "height for width"; see `SitSizeRequestMode`
 * @measure: a virtual function, used to measure the minimum and preferred
 *   sizes of the widget using the layout manager for a given orientation
 * @allocate: a virtual function, used to allocate the size of the widget
 *   using the layout manager
 * @layout_child_type: the type of `SitLayoutChild` used by this layout manager
 * @create_layout_child: a virtual function, used to create a `SitLayoutChild`
 *   meta object for the layout properties
 * @root: a virtual function, called when the widget using the layout
 *   manager is attached to a `SitRoot`
 * @unroot: a virtual function, called when the widget using the layout
 *   manager is detached from a `SitRoot`
 *
 * The `SitLayoutManagerClass` structure contains only private data, and
 * should only be accessed through the provided API, or when subclassing
 * `SitLayoutManager`.
 */
struct _SitLayoutManagerClass
{
  /*< private >*/
  GObjectClass parent_class;

  /*< public >*/
  SitSizeRequestMode (* get_request_mode)    (SitLayoutManager *manager,
                                              SitWidget        *widget);

  void               (* measure)             (SitLayoutManager *manager,
                                              SitWidget        *widget,
                                              SitOrientation    orientation,
                                              int               for_size,
                                              int              *minimum,
                                              int              *natural,
                                              int              *minimum_baseline,
                                              int              *natural_baseline);

  void               (* allocate)            (SitLayoutManager *manager,
                                              SitWidget        *widget,
                                              int               width,
                                              int               height,
                                              int               baseline);

  GType              layout_child_type;

  /**
   * SitLayoutManagerClass::create_layout_child:
   * @manager: the `SitLayoutManager`
   * @widget: the widget using the @manager
   * @for_child: the child of @widget
   *
   * Create a `SitLayoutChild` instance for the given @for_child widget.
   *
   * Returns: (transfer full): a `SitLayoutChild`
   */
  SitLayoutChild *   (* create_layout_child) (SitLayoutManager *manager,
                                              SitWidget        *widget,
                                              SitWidget        *for_child);

  void               (* root)                (SitLayoutManager *manager);
  void               (* unroot)              (SitLayoutManager *manager);

  /*< private >*/
  gpointer _padding[16];
};

SIT_AVAILABLE_IN_ALL
void                    sit_layout_manager_measure              (SitLayoutManager *manager,
                                                                 SitWidget        *widget,
                                                                 SitOrientation    orientation,
                                                                 int               for_size,
                                                                 int              *minimum,
                                                                 int              *natural,
                                                                 int              *minimum_baseline,
                                                                 int              *natural_baseline);
SIT_AVAILABLE_IN_ALL
void                    sit_layout_manager_allocate             (SitLayoutManager *manager,
                                                                 SitWidget        *widget,
                                                                 int               width,
                                                                 int               height,
                                                                 int               baseline);
SIT_AVAILABLE_IN_ALL
SitSizeRequestMode      sit_layout_manager_get_request_mode     (SitLayoutManager *manager);

SIT_AVAILABLE_IN_ALL
SitWidget *             sit_layout_manager_get_widget           (SitLayoutManager *manager);

SIT_AVAILABLE_IN_ALL
void                    sit_layout_manager_layout_changed       (SitLayoutManager *manager);

SIT_AVAILABLE_IN_ALL
SitLayoutChild *        sit_layout_manager_get_layout_child     (SitLayoutManager *manager,
                                                                 SitWidget        *child);

G_END_DECLS
