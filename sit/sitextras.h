#pragma once

#include <sit/sit.h>

#ifdef SIT_WINDOWING_WAYLAND
#include <sit/display/wayland/sitwayland.h>
#endif

G_BEGIN_DECLS

SIT_AVAILABLE_IN_ALL
gboolean sit_widget_set_visual_opacity (SitWidget *widget,
                                        double     opacity);

SIT_AVAILABLE_IN_ALL
gboolean sit_widget_set_visual_clip (SitWidget            *widget,
                                     const SitRoundedRect *clip);


SIT_AVAILABLE_IN_ALL
gboolean sit_widget_set_visual_transform (SitWidget    *widget,
                                          SitTransform *transform);

SIT_AVAILABLE_IN_ALL
SitTransform *sit_widget_get_visual_transform (SitWidget *widget);


SIT_AVAILABLE_IN_ALL
gboolean sit_window_set_border_widget (SitWindow *window,
                                       SitWidget *widget);

SIT_AVAILABLE_IN_ALL
void sit_widget_get_border_box (SitWidget      *widget,
                                SitRoundedRect *box);

SIT_AVAILABLE_IN_ALL
cairo_region_t *sit_widget_create_border_region (SitWidget    *widget,
                                                 SitWidget    *transform_widget,
                                                 SitTransform *transform);

typedef struct _SitGlass SitGlass;

struct _SitGlass
{
  float blur;
  float refraction;
  float bezel;
  float zoom;
  float saturation;
  float opacity;
};

SIT_AVAILABLE_IN_ALL
void sit_snapshot_append_glass (SitSnapshot          *snapshot,
                                const SitRoundedRect *shape,
                                const SitGlass       *glass);

SIT_AVAILABLE_IN_ALL
gboolean sit_widget_set_glass (SitWidget      *widget,
                               const SitGlass *glass);

SIT_AVAILABLE_IN_ALL
gboolean sit_widget_get_glass_accelerated (SitWidget *widget);

typedef enum {
  SIT_QOS_INTERACTIVE,
  SIT_QOS_USER,
  SIT_QOS_UTILITY,
  SIT_QOS_BACKGROUND
} SitQos;

#define SIT_TYPE_QOS (sit_qos_get_type ())
SIT_AVAILABLE_IN_ALL
GType sit_qos_get_type (void) G_GNUC_CONST;

#define SIT_TYPE_SCOPE (sit_scope_get_type ())
SIT_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitScope, sit_scope, SIT, SCOPE, GObject)

SIT_AVAILABLE_IN_ALL
SitScope *sit_scope_new (SitScope *parent);

SIT_AVAILABLE_IN_ALL
void sit_scope_cancel (SitScope *self);

SIT_AVAILABLE_IN_ALL
gboolean sit_scope_is_cancelled (SitScope *self);

SIT_AVAILABLE_IN_ALL
GCancellable *sit_scope_get_cancellable (SitScope *self);

SIT_AVAILABLE_IN_ALL
SitScope *sit_widget_get_scope (SitWidget *widget);

typedef gpointer (* SitTaskFunc) (GCancellable  *cancellable,
                                  gpointer       user_data,
                                  GError       **error);

SIT_AVAILABLE_IN_ALL
void sit_task_run (SitScope            *scope,
                   SitQos               qos,
                   GDestroyNotify       result_destroy,
                   SitTaskFunc          func,
                   gpointer             func_data,
                   GDestroyNotify       func_data_destroy,
                   GCancellable        *cancellable,
                   GAsyncReadyCallback  callback,
                   gpointer             user_data);

SIT_AVAILABLE_IN_ALL
gpointer sit_task_run_finish (GAsyncResult  *result,
                              GError       **error);

#define SIT_TYPE_FUTURE (sit_future_get_type ())
SIT_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitFuture, sit_future, SIT, FUTURE, GObject)

SIT_AVAILABLE_IN_ALL
SitFuture *sit_future_spawn (SitScope       *scope,
                             SitQos          qos,
                             GDestroyNotify  result_destroy,
                             SitTaskFunc     func,
                             gpointer        func_data,
                             GDestroyNotify  func_data_destroy);

SIT_AVAILABLE_IN_ALL
SitFuture *sit_future_timeout (SitFuture *future,
                               guint      timeout_ms);

SIT_AVAILABLE_IN_ALL
void sit_future_cancel (SitFuture *self);

SIT_AVAILABLE_IN_ALL
gboolean sit_future_is_done (SitFuture *self);

SIT_AVAILABLE_IN_ALL
void sit_future_wait (SitFuture           *self,
                      GCancellable        *cancellable,
                      GAsyncReadyCallback  callback,
                      gpointer             user_data);

SIT_AVAILABLE_IN_ALL
gpointer sit_future_wait_finish (SitFuture     *self,
                                 GAsyncResult  *result,
                                 GError       **error);

SIT_AVAILABLE_IN_ALL
void sit_future_all (SitFuture           **futures,
                     guint                 n_futures,
                     GCancellable         *cancellable,
                     GAsyncReadyCallback   callback,
                     gpointer              user_data);

SIT_AVAILABLE_IN_ALL
gboolean sit_future_all_finish (GAsyncResult  *result,
                                GError       **error);

SIT_AVAILABLE_IN_ALL
void sit_future_any (SitFuture           **futures,
                     guint                 n_futures,
                     GCancellable         *cancellable,
                     GAsyncReadyCallback   callback,
                     gpointer              user_data);

SIT_AVAILABLE_IN_ALL
int sit_future_any_finish (GAsyncResult  *result,
                           GError       **error);

SIT_AVAILABLE_IN_ALL
void sit_future_race (SitFuture           **futures,
                      guint                 n_futures,
                      GCancellable         *cancellable,
                      GAsyncReadyCallback   callback,
                      gpointer              user_data);

SIT_AVAILABLE_IN_ALL
int sit_future_race_finish (GAsyncResult  *result,
                            GError       **error);

typedef gpointer (* SitThenFunc) (gpointer       value,
                                  GCancellable  *cancellable,
                                  gpointer       user_data,
                                  GError       **error);

SIT_AVAILABLE_IN_ALL
SitFuture *sit_future_then (SitFuture      *future,
                            SitQos          qos,
                            GDestroyNotify  result_destroy,
                            SitThenFunc     func,
                            gpointer        func_data,
                            GDestroyNotify  func_data_destroy);

#define SIT_TYPE_STREAM (sit_stream_get_type ())
SIT_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitStream, sit_stream, SIT, STREAM, GObject)

typedef gboolean (* SitStreamFunc) (SitStream     *stream,
                                    GCancellable  *cancellable,
                                    gpointer       user_data,
                                    GError       **error);

SIT_AVAILABLE_IN_ALL
SitStream *sit_stream_new (void);

SIT_AVAILABLE_IN_ALL
SitStream *sit_stream_spawn (SitScope       *scope,
                             SitQos          qos,
                             SitStreamFunc   func,
                             gpointer        func_data,
                             GDestroyNotify  func_data_destroy);

SIT_AVAILABLE_IN_ALL
void sit_stream_push (SitStream *self,
                      GObject   *item);

SIT_AVAILABLE_IN_ALL
void sit_stream_close (SitStream    *self,
                       const GError *error);

SIT_AVAILABLE_IN_ALL
void sit_stream_next (SitStream           *self,
                      GCancellable        *cancellable,
                      GAsyncReadyCallback  callback,
                      gpointer             user_data);

SIT_AVAILABLE_IN_ALL
GPtrArray *sit_stream_next_finish (SitStream     *self,
                                   GAsyncResult  *result,
                                   GError       **error);

#define SIT_TYPE_CHANNEL (sit_channel_get_type ())
SIT_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitChannel, sit_channel, SIT, CHANNEL, GObject)

SIT_AVAILABLE_IN_ALL
SitChannel *sit_channel_new (guint          capacity,
                             GDestroyNotify item_destroy);

SIT_AVAILABLE_IN_ALL
gboolean sit_channel_send (SitChannel    *self,
                           gpointer       item,
                           GCancellable  *cancellable);

SIT_AVAILABLE_IN_ALL
gboolean sit_channel_try_send (SitChannel *self,
                               gpointer    item);

SIT_AVAILABLE_IN_ALL
gpointer sit_channel_receive (SitChannel    *self,
                              GCancellable  *cancellable,
                              GError       **error);

SIT_AVAILABLE_IN_ALL
void sit_channel_receive_async (SitChannel          *self,
                                GCancellable        *cancellable,
                                GAsyncReadyCallback  callback,
                                gpointer             user_data);

SIT_AVAILABLE_IN_ALL
gpointer sit_channel_receive_finish (SitChannel    *self,
                                     GAsyncResult  *result,
                                     GError       **error);

SIT_AVAILABLE_IN_ALL
void sit_channel_close (SitChannel *self);

SIT_AVAILABLE_IN_ALL
guint sit_channel_get_length (SitChannel *self);

SIT_AVAILABLE_IN_ALL
void sit_file_load_async (GFile               *file,
                          SitQos               qos,
                          GCancellable        *cancellable,
                          GAsyncReadyCallback  callback,
                          gpointer             user_data);

SIT_AVAILABLE_IN_ALL
GBytes *sit_file_load_finish (GFile         *file,
                              GAsyncResult  *result,
                              GError       **error);

SIT_AVAILABLE_IN_ALL
void sit_async_flush (void);

SIT_AVAILABLE_IN_ALL
GVariant *sit_text_buffer_save_history (SitTextBuffer *buffer);

SIT_AVAILABLE_IN_ALL
gboolean sit_text_buffer_restore_history (SitTextBuffer *buffer,
                                          GVariant      *history);

SIT_AVAILABLE_IN_ALL
GVariant *sit_text_save_history (SitText *self);

SIT_AVAILABLE_IN_ALL
gboolean sit_text_restore_history (SitText  *self,
                                   GVariant *history);

G_END_DECLS
