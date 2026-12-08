#include "config.h"

#include "sitlayershell.h"

#include "sitnative.h"
#include "sitwidget.h"

#ifdef SIT_WINDOWING_WAYLAND
#include "wayland/sitwayland.h"
#include "wayland/sitdisplay-wayland.h"
#include "wayland/sittoplevel-wayland-private.h"
#endif

#include <string.h>

#define SIT_LAYER_SHELL_N_EDGES 4

typedef struct
{
  SitLayerShellLayer layer;
  gboolean anchor[SIT_LAYER_SHELL_N_EDGES];
  int margin[SIT_LAYER_SHELL_N_EDGES];
  int exclusive_zone;
  gboolean auto_exclusive_zone;
  SitLayerShellKeyboardMode keyboard_mode;
  char *name_space;
  SitMonitor *monitor;
  gboolean respect_close;
} SitLayerState;

static GQuark
sit_layer_state_quark (void)
{
  return g_quark_from_static_string ("sit-layer-shell-state");
}

static void
layer_state_free (gpointer data)
{
  SitLayerState *state = data;

  g_free (state->name_space);
  g_clear_object (&state->monitor);
  g_free (state);
}

static SitLayerState *
layer_state (SitWindow *window)
{
  return g_object_get_qdata (G_OBJECT (window), sit_layer_state_quark ());
}

static gboolean
valid_edge (SitLayerShellEdge edge)
{
  return edge >= SIT_LAYER_SHELL_EDGE_LEFT && edge <= SIT_LAYER_SHELL_EDGE_BOTTOM;
}

#ifdef SIT_WINDOWING_WAYLAND
static void
layer_closed (SitToplevel *toplevel,
              gpointer     data)
{
  SitWindow *window = data;
  SitLayerState *state = layer_state (window);

  if (state && state->respect_close)
    {
      sit_window_close (window);
      return;
    }

  sit_widget_set_visible (SIT_WIDGET (window), FALSE);
}
#endif

static void
layer_push (SitWindow *window)
{
#ifdef SIT_WINDOWING_WAYLAND
  SitLayerState *state = layer_state (window);
  SitWaylandLayerConfig config;
  SitSurface *surface;

  if (!state || !sit_widget_get_realized (SIT_WIDGET (window)))
    return;

  surface = sit_native_get_surface (SIT_NATIVE (window));
  if (!SIT_IS_WAYLAND_TOPLEVEL (surface))
    return;

  config.layer = state->layer;
  memcpy (config.anchor, state->anchor, sizeof (config.anchor));
  memcpy (config.margin, state->margin, sizeof (config.margin));
  config.exclusive_zone = state->exclusive_zone;
  config.auto_exclusive_zone = state->auto_exclusive_zone;
  config.keyboard_mode = state->keyboard_mode;
  config.name_space = state->name_space;
  config.monitor = state->monitor;

  sit_wayland_toplevel_set_layer_closed_func (SIT_TOPLEVEL (surface), G_CALLBACK (layer_closed), window);

  if (!sit_wayland_toplevel_set_layer_config (SIT_TOPLEVEL (surface), &config))
    return;

  if (!sit_widget_get_visible (SIT_WIDGET (window)))
    return;

  sit_widget_set_visible (SIT_WIDGET (window), FALSE);
  sit_widget_set_visible (SIT_WIDGET (window), TRUE);
#endif
}

static void
layer_realized (SitWidget *widget)
{
  layer_push (SIT_WINDOW (widget));
}

gboolean
sit_layer_is_supported (void)
{
#ifdef SIT_WINDOWING_WAYLAND
  SitDisplay *display = sit_display_get_default ();

  return display && sit_wayland_display_has_layer_shell (display);
#else
  return FALSE;
#endif
}

guint
sit_layer_get_protocol_version (void)
{
#ifdef SIT_WINDOWING_WAYLAND
  SitDisplay *display = sit_display_get_default ();

  if (!display)
    return 0;

  return sit_wayland_display_get_layer_shell_version (display);
#else
  return 0;
#endif
}

void
sit_layer_init_for_window (SitWindow *window)
{
  SitLayerState *state;

  g_return_if_fail (SIT_IS_WINDOW (window));

  if (layer_state (window))
    return;

  state = g_new0 (SitLayerState, 1);
  state->layer = SIT_LAYER_SHELL_LAYER_TOP;
  state->keyboard_mode = SIT_LAYER_SHELL_KEYBOARD_MODE_NONE;
  g_object_set_qdata_full (G_OBJECT (window), sit_layer_state_quark (), state, layer_state_free);

  g_signal_connect_after (window, "realize", G_CALLBACK (layer_realized), NULL);

  layer_push (window);
}

gboolean
sit_layer_is_layer_window (SitWindow *window)
{
  g_return_val_if_fail (SIT_IS_WINDOW (window), FALSE);

  return layer_state (window) != NULL;
}

void
sit_layer_set_namespace (SitWindow  *window,
                         const char *name_space)
{
  SitLayerState *state;

  g_return_if_fail (SIT_IS_WINDOW (window));

  state = layer_state (window);
  if (!state || g_strcmp0 (state->name_space, name_space) == 0)
    return;

  g_free (state->name_space);
  state->name_space = g_strdup (name_space);
  layer_push (window);
}

const char *
sit_layer_get_namespace (SitWindow *window)
{
  SitLayerState *state;

  g_return_val_if_fail (SIT_IS_WINDOW (window), NULL);

  state = layer_state (window);
  if (!state || !state->name_space)
    return "sit";

  return state->name_space;
}

void
sit_layer_set_layer (SitWindow          *window,
                     SitLayerShellLayer  layer)
{
  SitLayerState *state;

  g_return_if_fail (SIT_IS_WINDOW (window));
  g_return_if_fail (layer <= SIT_LAYER_SHELL_LAYER_OVERLAY);

  state = layer_state (window);
  if (!state || state->layer == layer)
    return;

  state->layer = layer;
  layer_push (window);
}

SitLayerShellLayer
sit_layer_get_layer (SitWindow *window)
{
  SitLayerState *state;

  g_return_val_if_fail (SIT_IS_WINDOW (window), SIT_LAYER_SHELL_LAYER_TOP);

  state = layer_state (window);
  if (!state)
    return SIT_LAYER_SHELL_LAYER_TOP;

  return state->layer;
}

void
sit_layer_set_monitor (SitWindow  *window,
                       SitMonitor *monitor)
{
  SitLayerState *state;

  g_return_if_fail (SIT_IS_WINDOW (window));
  g_return_if_fail (monitor == NULL || SIT_IS_MONITOR (monitor));

  state = layer_state (window);
  if (!state || state->monitor == monitor)
    return;

  g_set_object (&state->monitor, monitor);
  layer_push (window);
}

/**
 * sit_layer_get_monitor:
 * @window: a layer window
 *
 * Returns: (transfer none) (nullable): the monitor the layer is placed on
 */
SitMonitor *
sit_layer_get_monitor (SitWindow *window)
{
  SitLayerState *state;

  g_return_val_if_fail (SIT_IS_WINDOW (window), NULL);

  state = layer_state (window);
  if (!state)
    return NULL;

  return state->monitor;
}

void
sit_layer_set_anchor (SitWindow         *window,
                      SitLayerShellEdge  edge,
                      gboolean           anchor_to_edge)
{
  SitLayerState *state;

  g_return_if_fail (SIT_IS_WINDOW (window));
  g_return_if_fail (valid_edge (edge));

  state = layer_state (window);
  if (!state || state->anchor[edge] == !!anchor_to_edge)
    return;

  state->anchor[edge] = !!anchor_to_edge;
  layer_push (window);
}

gboolean
sit_layer_get_anchor (SitWindow         *window,
                      SitLayerShellEdge  edge)
{
  SitLayerState *state;

  g_return_val_if_fail (SIT_IS_WINDOW (window), FALSE);
  g_return_val_if_fail (valid_edge (edge), FALSE);

  state = layer_state (window);
  if (!state)
    return FALSE;

  return state->anchor[edge];
}

void
sit_layer_set_margin (SitWindow         *window,
                      SitLayerShellEdge  edge,
                      int                margin_size)
{
  SitLayerState *state;

  g_return_if_fail (SIT_IS_WINDOW (window));
  g_return_if_fail (valid_edge (edge));

  state = layer_state (window);
  if (!state || state->margin[edge] == margin_size)
    return;

  state->margin[edge] = margin_size;
  layer_push (window);
}

int
sit_layer_get_margin (SitWindow         *window,
                      SitLayerShellEdge  edge)
{
  SitLayerState *state;

  g_return_val_if_fail (SIT_IS_WINDOW (window), 0);
  g_return_val_if_fail (valid_edge (edge), 0);

  state = layer_state (window);
  if (!state)
    return 0;

  return state->margin[edge];
}

void
sit_layer_set_exclusive_zone (SitWindow *window,
                              int        exclusive_zone)
{
  SitLayerState *state;

  g_return_if_fail (SIT_IS_WINDOW (window));

  state = layer_state (window);
  if (!state)
    return;

  exclusive_zone = MAX (exclusive_zone, -1);
  if (!state->auto_exclusive_zone && state->exclusive_zone == exclusive_zone)
    return;

  state->auto_exclusive_zone = FALSE;
  state->exclusive_zone = exclusive_zone;
  layer_push (window);
}

int
sit_layer_get_exclusive_zone (SitWindow *window)
{
  SitLayerState *state;

  g_return_val_if_fail (SIT_IS_WINDOW (window), 0);

  state = layer_state (window);
  if (!state)
    return 0;

#ifdef SIT_WINDOWING_WAYLAND
  if (state->auto_exclusive_zone && sit_widget_get_realized (SIT_WIDGET (window)))
    {
      SitSurface *surface = sit_native_get_surface (SIT_NATIVE (window));

      if (SIT_IS_WAYLAND_TOPLEVEL (surface))
        return sit_wayland_toplevel_get_layer_exclusive_zone (SIT_TOPLEVEL (surface));
    }
#endif

  return state->exclusive_zone;
}

void
sit_layer_auto_exclusive_zone_enable (SitWindow *window)
{
  SitLayerState *state;

  g_return_if_fail (SIT_IS_WINDOW (window));

  state = layer_state (window);
  if (!state || state->auto_exclusive_zone)
    return;

  state->auto_exclusive_zone = TRUE;
  layer_push (window);
}

gboolean
sit_layer_auto_exclusive_zone_is_enabled (SitWindow *window)
{
  SitLayerState *state;

  g_return_val_if_fail (SIT_IS_WINDOW (window), FALSE);

  state = layer_state (window);
  if (!state)
    return FALSE;

  return state->auto_exclusive_zone;
}

void
sit_layer_set_keyboard_mode (SitWindow                 *window,
                             SitLayerShellKeyboardMode  mode)
{
  SitLayerState *state;

  g_return_if_fail (SIT_IS_WINDOW (window));
  g_return_if_fail (mode <= SIT_LAYER_SHELL_KEYBOARD_MODE_ON_DEMAND);

  state = layer_state (window);
  if (!state || state->keyboard_mode == mode)
    return;

  state->keyboard_mode = mode;
  layer_push (window);
}

SitLayerShellKeyboardMode
sit_layer_get_keyboard_mode (SitWindow *window)
{
  SitLayerState *state;

  g_return_val_if_fail (SIT_IS_WINDOW (window), SIT_LAYER_SHELL_KEYBOARD_MODE_NONE);

  state = layer_state (window);
  if (!state)
    return SIT_LAYER_SHELL_KEYBOARD_MODE_NONE;

  return state->keyboard_mode;
}

void
sit_layer_set_respect_close (SitWindow *window,
                             gboolean   respect_close)
{
  SitLayerState *state;

  g_return_if_fail (SIT_IS_WINDOW (window));

  state = layer_state (window);
  if (!state)
    return;

  state->respect_close = !!respect_close;
}

gboolean
sit_layer_get_respect_close (SitWindow *window)
{
  SitLayerState *state;

  g_return_val_if_fail (SIT_IS_WINDOW (window), FALSE);

  state = layer_state (window);
  if (!state)
    return FALSE;

  return state->respect_close;
}
