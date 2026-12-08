/*
 * Copyright © 2019 Benjamin Otte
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
 * Authors: Benjamin Otte <otte@gnome.org>
 */

#include "config.h"

#include "sitsignallistitemfactory.h"

#include "sitlistitemfactoryprivate.h"
#include "sitlistitem.h"
#include "sitprivate.h"

/**
 * SitSignalListItemFactory:
 *
 * Emits signals to manage listitems.
 *
 * Signals are emitted for every listitem in the same order:
 *
 *  1. [signal@Sit.SignalListItemFactory::setup] is emitted to set up permanent
 *  things on the listitem. This usually means constructing the widgets used in
 *  the row and adding them to the listitem.
 *
 *  2. [signal@Sit.SignalListItemFactory::bind] is emitted to bind the item passed
 *  via [property@Sit.ListItem:item] to the widgets that have been created in
 *  step 1 or to add item-specific widgets. Signals are connected to listen to
 *  changes - both to changes in the item to update the widgets or to changes
 *  in the widgets to update the item. After this signal has been called, the
 *  listitem may be shown in a list widget.
 *
 *  3. [signal@Sit.SignalListItemFactory::unbind] is emitted to undo everything
 *  done in step 2. Usually this means disconnecting signal handlers. Once this
 *  signal has been called, the listitem will no longer be used in a list
 *  widget.
 *
 *  4. [signal@Sit.SignalListItemFactory::bind] and
 *  [signal@Sit.SignalListItemFactory::unbind] may be emitted multiple times
 *  again to bind the listitem for use with new items. By reusing listitems,
 *  potentially costly setup can be avoided. However, it means code needs to
 *  make sure to properly clean up the listitem in step 3 so that no information
 *  from the previous use leaks into the next one.
 *
 *  5. [signal@Sit.SignalListItemFactory::teardown] is emitted to allow undoing
 *  the effects of [signal@Sit.SignalListItemFactory::setup]. After this signal
 *  was emitted on a listitem, the listitem will be destroyed and not be used again.
 *
 * Note that during the signal emissions, changing properties on the listitems
 * passed will not trigger notify signals as the listitem's notifications are
 * frozen. See [method@GObject.Object.freeze_notify] for details.
 *
 * For tracking changes in other properties in the listitem, the
 * ::notify signal is recommended. The signal can be connected in the
 * [signal@Sit.SignalListItemFactory::setup] signal and removed again during
 * [signal@Sit.SignalListItemFactory::teardown].
 */

struct _SitSignalListItemFactory
{
  SitListItemFactory parent_instance;
};

struct _SitSignalListItemFactoryClass
{
  SitListItemFactoryClass parent_class;

  void                  (* setup)                               (SitSignalListItemFactory *self,
                                                                 GObject                  *list_item);
  void                  (* teardown)                            (SitSignalListItemFactory *self,
                                                                 GObject                  *list_item);
  void                  (* bind)                                (SitSignalListItemFactory *self,
                                                                 GObject                  *list_item);
  void                  (* unbind)                              (SitSignalListItemFactory *self,
                                                                 GObject                  *list_item);
};

enum {
  SETUP,
  BIND,
  UNBIND,
  TEARDOWN,

  LAST_SIGNAL
};

G_DEFINE_TYPE (SitSignalListItemFactory, sit_signal_list_item_factory, SIT_TYPE_LIST_ITEM_FACTORY)
static guint signals[LAST_SIGNAL] = { 0 };

static void
sit_signal_list_item_factory_setup (SitListItemFactory *factory,
                                    GObject            *item,
                                    gboolean            bind,
                                    GFunc               func,
                                    gpointer            data)
{
  g_signal_emit (factory, signals[SETUP], 0, item);

  SIT_LIST_ITEM_FACTORY_CLASS (sit_signal_list_item_factory_parent_class)->setup (factory, item, bind, func, data);

  if (bind)
    g_signal_emit (factory, signals[BIND], 0, item);
}

static void
sit_signal_list_item_factory_update (SitListItemFactory *factory,
                                     GObject            *item,
                                     gboolean            unbind,
                                     gboolean            bind,
                                     GFunc               func,
                                     gpointer            data)
{
  if (unbind)
    g_signal_emit (factory, signals[UNBIND], 0, item);

  SIT_LIST_ITEM_FACTORY_CLASS (sit_signal_list_item_factory_parent_class)->update (factory, item, unbind, bind, func, data);

  if (bind)
    g_signal_emit (factory, signals[BIND], 0, item);
}

static void
sit_signal_list_item_factory_teardown (SitListItemFactory *factory,
                                       GObject            *item,
                                       gboolean            unbind,
                                       GFunc               func,
                                       gpointer            data)
{
  if (unbind)
    g_signal_emit (factory, signals[UNBIND], 0, item);

  SIT_LIST_ITEM_FACTORY_CLASS (sit_signal_list_item_factory_parent_class)->teardown (factory, item, unbind, func, data);

  g_signal_emit (factory, signals[TEARDOWN], 0, item);
}

static void
sit_signal_list_item_factory_class_init (SitSignalListItemFactoryClass *klass)
{
  SitListItemFactoryClass *factory_class = SIT_LIST_ITEM_FACTORY_CLASS (klass);

  factory_class->setup = sit_signal_list_item_factory_setup;
  factory_class->teardown = sit_signal_list_item_factory_teardown;
  factory_class->update = sit_signal_list_item_factory_update;

  /**
   * SitSignalListItemFactory::setup:
   * @self: the list item factory
   * @object: the `GObject` to set up
   *
   * Emitted when a newly created listitem needs to be prepared for use.
   *
   * It is the first signal emitted for every listitem.
   *
   * The handler for this signal must call [method@Sit.ListItem.set_child]
   * to populate the listitem with widgets.
   *
   * The [signal@Sit.SignalListItemFactory::teardown] signal is the opposite
   * of this signal and can be used to undo everything done in this signal.
   */
  signals[SETUP] =
    g_signal_new (I_("setup"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_FIRST,
                  G_STRUCT_OFFSET (SitSignalListItemFactoryClass, setup),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__OBJECT,
                  G_TYPE_NONE, 1,
                  G_TYPE_OBJECT);
  g_signal_set_va_marshaller (signals[SETUP],
                              G_TYPE_FROM_CLASS (klass),
                              g_cclosure_marshal_VOID__OBJECTv);

  /**
   * SitSignalListItemFactory::bind:
   * @self: the list item factory
   * @object: The `GObject` to bind
   *
   * Emitted when an object has been bound to an item.
   *
   * The handler for this signal must set
   * to populate the listitem with widgets.
   *
   * After this signal was emitted, the object might be shown in
   * a [class@Sit.ListView] or other widget.
   *
   * The [signal@Sit.SignalListItemFactory::unbind] signal is the
   * opposite of this signal and can be used to undo everything done
   * in this signal.
   */
  signals[BIND] =
    g_signal_new (I_("bind"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_FIRST,
                  G_STRUCT_OFFSET (SitSignalListItemFactoryClass, bind),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__OBJECT,
                  G_TYPE_NONE, 1,
                  G_TYPE_OBJECT);
  g_signal_set_va_marshaller (signals[BIND],
                              G_TYPE_FROM_CLASS (klass),
                              g_cclosure_marshal_VOID__OBJECTv);

  /**
   * SitSignalListItemFactory::unbind:
   * @self: the list item factory
   * @object: The `GObject` to unbind
   *
   * Emitted when an object has been unbound from its item.
   *
   * This happens for example when a listitem was removed from use
   * in a list widget and its [property@Sit.ListItem:item] is about
   * to be unset.
   *
   * This signal is the opposite of the [signal@Sit.SignalListItemFactory::bind]
   * signal and should be used to undo everything done in that signal.
   */
  signals[UNBIND] =
    g_signal_new (I_("unbind"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_FIRST,
                  G_STRUCT_OFFSET (SitSignalListItemFactoryClass, unbind),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__OBJECT,
                  G_TYPE_NONE, 1,
                  G_TYPE_OBJECT);
  g_signal_set_va_marshaller (signals[UNBIND],
                              G_TYPE_FROM_CLASS (klass),
                              g_cclosure_marshal_VOID__OBJECTv);

  /**
   * SitSignalListItemFactory::teardown:
   * @self: The `SitSignalListItemFactory`
   * @object: The `GObject` to tear down
   *
   * Emitted when an object is about to be destroyed.
   *
   * It is the last signal ever emitted for this @object.
   *
   * This signal is the opposite of the [signal@Sit.SignalListItemFactory::setup]
   * signal and should be used to undo everything done in that signal.
   */
  signals[TEARDOWN] =
    g_signal_new (I_("teardown"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_FIRST,
                  G_STRUCT_OFFSET (SitSignalListItemFactoryClass, teardown),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__OBJECT,
                  G_TYPE_NONE, 1,
                  G_TYPE_OBJECT);
  g_signal_set_va_marshaller (signals[TEARDOWN],
                              G_TYPE_FROM_CLASS (klass),
                              g_cclosure_marshal_VOID__OBJECTv);
}

static void
sit_signal_list_item_factory_init (SitSignalListItemFactory *self)
{
}

/**
 * sit_signal_list_item_factory_new:
 *
 * Creates a new `SitSignalListItemFactory`.
 *
 * You need to connect signal handlers before you use it.
 *
 * Returns: a new `SitSignalListItemFactory`
 **/
SitListItemFactory *
sit_signal_list_item_factory_new (void)
{
  return g_object_new (SIT_TYPE_SIGNAL_LIST_ITEM_FACTORY, NULL);
}
