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

#include "sitbuilderscopeprivate.h"

#include "sitbuilder.h"
#include "sittestutils.h"

/**
 * SitBuilderScope:
 *
 * Provides language binding support to `SitBuilder`.
 *
 * The goal of `SitBuilderScope` is to look up programming-language-specific
 * values for strings that are given in a `SitBuilder` UI file.
 *
 * The primary intended audience is bindings that want to provide deeper
 * integration of `SitBuilder` into the language.
 *
 * A `SitBuilderScope` instance may be used with multiple `SitBuilder` objects,
 * even at once.
 *
 * By default, SIT will use its own implementation of `SitBuilderScope`
 * for the C language which can be created via [ctor@Sit.BuilderCScope.new].
 *
 * If you implement `SitBuilderScope` for a language binding, you
 * may want to (partially) derive from or fall back to a [class@Sit.BuilderCScope],
 * as that class implements support for automatic lookups from C symbols.
 */

/**
 * SitBuilderCScope:
 *
 * A `SitBuilderScope` implementation for the C language.
 *
 * `SitBuilderCScope` instances use symbols explicitly added to @builder
 * with prior calls to [method@Sit.BuilderCScope.add_callback_symbol].
 * If developers want to do that, they are encouraged to create their
 * own scopes for that purpose.
 *
 * In the case that symbols are not explicitly added; SIT will uses
 * `GModule`’s introspective features (by opening the module %NULL) to
 * look at the application’s symbol table. From here it tries to match
 * the signal function names given in the interface description with
 * symbols in the application.
 *
 * Note that unless [method@Sit.BuilderCScope.add_callback_symbol] is
 * called for all signal callbacks which are referenced by the loaded XML,
 * this functionality will require that `GModule` be supported on the platform.
 */


G_DEFINE_INTERFACE (SitBuilderScope, sit_builder_scope, G_TYPE_OBJECT)

GType
_sit_builder_type_from_name (const char *type_name)
{
  GType type;
  char *alias;

  type = g_type_from_name (type_name);
  if (type != G_TYPE_INVALID || !g_str_has_prefix (type_name, "Sit"))
    return type;

  alias = g_strconcat ("Sit", type_name + 3, NULL);
  type = g_type_from_name (alias);
  g_free (alias);

  return type;
}


static GType
sit_builder_scope_default_get_type_from_name (SitBuilderScope *self,
                                              SitBuilder      *builder,
                                              const char      *type_name)
{
  GType type;

  type = _sit_builder_type_from_name (type_name);
  if (type != G_TYPE_INVALID)
    return type;

  sit_test_register_all_types ();
  return _sit_builder_type_from_name (type_name);
}

static GType
sit_builder_scope_default_get_type_from_function (SitBuilderScope *self,
                                                  SitBuilder      *builder,
                                                  const char      *type_name)
{
  return G_TYPE_INVALID;
}

static GClosure *
sit_builder_scope_default_create_closure (SitBuilderScope        *self,
                                          SitBuilder             *builder,
                                          const char             *function_name,
                                          SitBuilderClosureFlags  flags,
                                          GObject                *object,
                                          GError                **error)
{
  g_set_error (error,
               SIT_BUILDER_ERROR,
               SIT_BUILDER_ERROR_INVALID_FUNCTION,
               "Creating closures is not supported by %s",
               G_OBJECT_TYPE_NAME (self));
  return NULL;
}

static void
sit_builder_scope_default_init (SitBuilderScopeInterface *iface)
{
  iface->get_type_from_name = sit_builder_scope_default_get_type_from_name;
  iface->get_type_from_function = sit_builder_scope_default_get_type_from_function;
  iface->create_closure = sit_builder_scope_default_create_closure;
}

GType
sit_builder_scope_get_type_from_name (SitBuilderScope *self,
                                      SitBuilder      *builder,
                                      const char      *type_name)
{
  g_return_val_if_fail (SIT_IS_BUILDER_SCOPE (self), G_TYPE_INVALID);
  g_return_val_if_fail (SIT_IS_BUILDER (builder), G_TYPE_INVALID);
  g_return_val_if_fail (type_name != NULL, G_TYPE_INVALID);

  return SIT_BUILDER_SCOPE_GET_IFACE (self)->get_type_from_name (self, builder, type_name);
}

GType
sit_builder_scope_get_type_from_function (SitBuilderScope *self,
                                          SitBuilder      *builder,
                                          const char      *function_name)
{
  g_return_val_if_fail (SIT_IS_BUILDER_SCOPE (self), G_TYPE_INVALID);
  g_return_val_if_fail (SIT_IS_BUILDER (builder), G_TYPE_INVALID);
  g_return_val_if_fail (function_name != NULL, G_TYPE_INVALID);

  return SIT_BUILDER_SCOPE_GET_IFACE (self)->get_type_from_function (self, builder, function_name);
}

GClosure *
sit_builder_scope_create_closure (SitBuilderScope        *self,
                                  SitBuilder             *builder,
                                  const char             *function_name,
                                  SitBuilderClosureFlags  flags,
                                  GObject                *object,
                                  GError                **error)
{
  g_return_val_if_fail (SIT_IS_BUILDER_SCOPE (self), NULL);
  g_return_val_if_fail (SIT_IS_BUILDER (builder), NULL);
  g_return_val_if_fail (function_name != NULL, NULL);
  g_return_val_if_fail (object == NULL || G_IS_OBJECT (object), NULL);
  g_return_val_if_fail (error == NULL || *error == NULL, NULL);

  return SIT_BUILDER_SCOPE_GET_IFACE (self)->create_closure (self, builder, function_name, flags, object, error);
}

/*** SIT_BUILDER_CSCOPE ***/

typedef struct _SitBuilderCScopePrivate SitBuilderCScopePrivate;

struct _SitBuilderCScopePrivate
{
  GModule *module;
  GHashTable *callbacks;
};

static void sit_builder_cscope_scope_init (SitBuilderScopeInterface *iface);

G_DEFINE_TYPE_WITH_CODE (SitBuilderCScope, sit_builder_cscope, G_TYPE_OBJECT,
                         G_ADD_PRIVATE(SitBuilderCScope)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDER_SCOPE,
                                                sit_builder_cscope_scope_init))

static GModule *
sit_builder_cscope_get_module (SitBuilderCScope *self)
{
  SitBuilderCScopePrivate *priv = sit_builder_cscope_get_instance_private (self);

  if (priv->module == NULL)
    {
      if (!g_module_supported ())
        return NULL;

      priv->module = g_module_open (NULL, G_MODULE_BIND_LAZY);
    }

  return priv->module;
}

/*
 * Try to map a type name to a _get_type function
 * and call it, eg:
 *
 * SitWindow -> sit_window_get_type
 * SitHBox -> sit_hbox_get_type
 * SitUIManager -> sit_ui_manager_get_type
 * GWeatherLocation -> gweather_location_get_type (split_first_cap == FALSE)
 * GThemedIcon -> g_themed_icon_get_type (slit_first_cap == TRUE)
 *
 * Keep in sync with testsuite/sit/typename.c !
 */
static char *
type_name_mangle (const char *name,
                  gboolean     split_first_cap)
{
  GString *symbol_name = g_string_new ("");
  int i;

  for (i = 0; name[i] != '\0'; i++)
    {
      /* skip if uppercase, first or previous is uppercase */
      if ((name[i] == g_ascii_toupper (name[i]) &&
             ((i > 0 && name[i-1] != g_ascii_toupper (name[i-1])) ||
              (i == 1 && name[0] == g_ascii_toupper (name[0]) && split_first_cap))) ||
           (i > 2 && name[i]  == g_ascii_toupper (name[i]) &&
           name[i-1] == g_ascii_toupper (name[i-1]) &&
           name[i-2] == g_ascii_toupper (name[i-2])))
        g_string_append_c (symbol_name, '_');
      g_string_append_c (symbol_name, g_ascii_tolower (name[i]));
    }
  g_string_append (symbol_name, "_get_type");

  return g_string_free (symbol_name, FALSE);
}

static GType
sit_builder_cscope_resolve_type_lazily (SitBuilderCScope *self,
                                        const char       *name)
{
  GModule *module;
  GType (*func) (void);
  char *symbol;
  GType gtype = G_TYPE_INVALID;

  module = sit_builder_cscope_get_module (self);
  if (!module)
    return G_TYPE_INVALID;

  symbol = type_name_mangle (name, TRUE);

  if (g_module_symbol (module, symbol, (gpointer)&func))
    gtype = func ();

  g_free (symbol);

  symbol = type_name_mangle (name, FALSE);

  if (g_module_symbol (module, symbol, (gpointer)&func))
    gtype = func ();

  g_free (symbol);

  return gtype;
}

static GType
sit_builder_cscope_get_type_from_name (SitBuilderScope *scope,
                                       SitBuilder      *builder,
                                       const char      *type_name)
{
  SitBuilderCScope *self = SIT_BUILDER_CSCOPE (scope);
  GType type;

  type = _sit_builder_type_from_name (type_name);
  if (type != G_TYPE_INVALID)
    return type;

  type = sit_builder_cscope_resolve_type_lazily (self, type_name);
  if (type != G_TYPE_INVALID)
    return type;

  sit_test_register_all_types ();
  type = _sit_builder_type_from_name (type_name);

  return type;
}

static GCallback
sit_builder_cscope_get_callback (SitBuilderCScope  *self,
                                 const char        *function_name,
                                 GError           **error)
{
  GModule *module;
  GCallback func;

  func = sit_builder_cscope_lookup_callback_symbol (self, function_name);
  if (func)
    return func;

  module = sit_builder_cscope_get_module (self);
  if (module == NULL)
    {
      g_set_error (error,
                   SIT_BUILDER_ERROR,
                   SIT_BUILDER_ERROR_INVALID_FUNCTION,
                   "Could not look up function `%s`: GModule is not supported.",
                   function_name);
      return NULL;
    }

  if (!g_module_symbol (module, function_name, (gpointer)&func))
    {
      g_set_error (error,
                   SIT_BUILDER_ERROR,
                   SIT_BUILDER_ERROR_INVALID_FUNCTION,
                   "No function named `%s`.",
                   function_name);
      return NULL;
    }

  return func;
}

static GType
sit_builder_cscope_get_type_from_function (SitBuilderScope *scope,
                                           SitBuilder      *builder,
                                           const char      *function_name)
{
  SitBuilderCScope *self = SIT_BUILDER_CSCOPE (scope);
  GType (* type_func) (void); 
  
  type_func = (GType (*) (void)) sit_builder_cscope_get_callback (self, function_name, NULL);
  if (!type_func)
    return G_TYPE_INVALID;

  return type_func();
}

static GClosure *
sit_builder_cscope_create_closure_for_funcptr (SitBuilderCScope *self,
                                               SitBuilder       *builder,
                                               GCallback         callback,
                                               gboolean          swapped,
                                               GObject          *object)
{
  GClosure *closure;

  if (object == NULL)
    object = sit_builder_get_current_object (builder);

  if (object)
    {
      if (swapped)
        closure = g_cclosure_new_object_swap (callback, object);
      else
        closure = g_cclosure_new_object (callback, object);
    }
  else
    {
      if (swapped)
        closure = g_cclosure_new_swap (callback, NULL, NULL);
      else
        closure = g_cclosure_new (callback, NULL, NULL);
    }

  return closure;
}

static GClosure *
sit_builder_cscope_create_closure (SitBuilderScope        *scope,
                                   SitBuilder             *builder,
                                   const char             *function_name,
                                   SitBuilderClosureFlags  flags,
                                   GObject                *object,
                                   GError                **error)
{
  SitBuilderCScope *self = SIT_BUILDER_CSCOPE (scope);
  GCallback func;
  gboolean swapped;

  swapped = flags & SIT_BUILDER_CLOSURE_SWAPPED;

  func = sit_builder_cscope_get_callback (self, function_name, error);
  if (!func)
      return NULL;

  return sit_builder_cscope_create_closure_for_funcptr (self, builder, func, swapped, object);
}

static void
sit_builder_cscope_scope_init (SitBuilderScopeInterface *iface)
{
  iface->get_type_from_name = sit_builder_cscope_get_type_from_name;
  iface->get_type_from_function = sit_builder_cscope_get_type_from_function;
  iface->create_closure = sit_builder_cscope_create_closure;
}

static void
sit_builder_cscope_finalize (GObject *object)
{
  SitBuilderCScope *self = SIT_BUILDER_CSCOPE (object);
  SitBuilderCScopePrivate *priv = sit_builder_cscope_get_instance_private (self);

  g_clear_pointer (&priv->callbacks, g_hash_table_destroy);
  g_clear_pointer (&priv->module, g_module_close);

  G_OBJECT_CLASS (sit_builder_cscope_parent_class)->finalize (object);
}
  
static void
sit_builder_cscope_class_init (SitBuilderCScopeClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->finalize = sit_builder_cscope_finalize;
}

static void
sit_builder_cscope_init (SitBuilderCScope *self)
{
}

/**
 * sit_builder_cscope_new:
 *
 * Creates a new `SitBuilderCScope` object to use with future
 * `SitBuilder` instances.
 *
 * Calling this function is only necessary if you want to add
 * custom callbacks via [method@Sit.BuilderCScope.add_callback_symbol].
 *
 * Returns: (transfer full) (type SitBuilderCScope): a new `SitBuilderCScope`
 */
SitBuilderScope *
sit_builder_cscope_new (void)
{
  return g_object_new (SIT_TYPE_BUILDER_CSCOPE, NULL);
}

/**
 * sit_builder_cscope_add_callback:
 * @scope: a `SitBuilderCScope`
 * @callback: (scope async): The callback pointer
 *
 * Adds the @callback to the scope of @builder under its own name.
 *
 * This is a convenience wrapper of [method@Sit.BuilderCScope.add_callback_symbol].
 *
 * Since: 4.8
 */

/**
 * sit_builder_cscope_add_callback_symbol:
 * @self: a `SitBuilderCScope`
 * @callback_name: The name of the callback, as expected in the XML
 * @callback_symbol: (scope async): The callback pointer
 *
 * Adds the @callback_symbol to the scope of @builder under the
 * given @callback_name.
 *
 * Using this function overrides the behavior of
 * [method@Sit.Builder.create_closure] for any callback symbols that
 * are added. Using this method allows for better encapsulation as it
 * does not require that callback symbols be declared in the global
 * namespace.
 */
void
sit_builder_cscope_add_callback_symbol (SitBuilderCScope *self,
                                        const char       *callback_name,
                                        GCallback         callback_symbol)
{
  SitBuilderCScopePrivate *priv = sit_builder_cscope_get_instance_private (self);

  g_return_if_fail (SIT_IS_BUILDER_CSCOPE (self));
  g_return_if_fail (callback_name && callback_name[0]);
  g_return_if_fail (callback_symbol != NULL);

  if (!priv->callbacks)
    priv->callbacks = g_hash_table_new_full (g_str_hash, g_str_equal,
                                             g_free, NULL);

  g_hash_table_insert (priv->callbacks, g_strdup (callback_name), callback_symbol);
}

/**
 * sit_builder_cscope_add_callback_symbols: (skip)
 * @self: a `SitBuilderCScope`
 * @first_callback_name: The name of the callback, as expected in the XML
 * @first_callback_symbol: (scope async): The callback pointer
 * @...: A list of callback name and callback symbol pairs terminated with %NULL
 *
 * A convenience function to add many callbacks.
 *
 * This is equivalent to calling [method@Sit.BuilderCScope.add_callback_symbol]
 * for each symbol.
 */
void
sit_builder_cscope_add_callback_symbols (SitBuilderCScope *self,
                                         const char       *first_callback_name,
                                         GCallback         first_callback_symbol,
                                         ...)
{
  va_list var_args;
  const char *callback_name;
  GCallback callback_symbol;

  g_return_if_fail (SIT_IS_BUILDER_CSCOPE (self));
  g_return_if_fail (first_callback_name && first_callback_name[0]);
  g_return_if_fail (first_callback_symbol != NULL);

  callback_name = first_callback_name;
  callback_symbol = first_callback_symbol;

  va_start (var_args, first_callback_symbol);

  do {

    sit_builder_cscope_add_callback_symbol (self, callback_name, callback_symbol);

    callback_name = va_arg (var_args, const char *);

    if (callback_name)
      callback_symbol = va_arg (var_args, GCallback);

  } while (callback_name != NULL);

  va_end (var_args);
}

/**
 * sit_builder_cscope_lookup_callback_symbol: (skip)
 * @self: a `SitBuilderCScope`
 * @callback_name: The name of the callback
 *
 * Fetches a symbol previously added with
 * sit_builder_cscope_add_callback_symbol().
 *
 * Returns: (nullable) (transfer none): The callback symbol
 *   in @builder for @callback_name
 */
GCallback
sit_builder_cscope_lookup_callback_symbol (SitBuilderCScope *self,
                                           const char       *callback_name)
{
  SitBuilderCScopePrivate *priv = sit_builder_cscope_get_instance_private (self);

  g_return_val_if_fail (SIT_IS_BUILDER_CSCOPE (self), NULL);
  g_return_val_if_fail (callback_name && callback_name[0], NULL);

  if (priv->callbacks == NULL)
    return NULL;

  return g_hash_table_lookup (priv->callbacks, callback_name);
}

