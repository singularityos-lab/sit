#include "config.h"

#include "sitextras.h"
#include "sit/display/sitschedulerprivate.h"

#include <gio/gio.h>
#include <string.h>

G_DEFINE_ENUM_TYPE (SitQos, sit_qos,
  G_DEFINE_ENUM_VALUE (SIT_QOS_INTERACTIVE, "interactive"),
  G_DEFINE_ENUM_VALUE (SIT_QOS_USER, "user"),
  G_DEFINE_ENUM_VALUE (SIT_QOS_UTILITY, "utility"),
  G_DEFINE_ENUM_VALUE (SIT_QOS_BACKGROUND, "background"))

typedef struct
{
  SitJob job;
  GTask *task;
  GCancellable *cancellable;
  SitFuture *future;
  SitTaskFunc func;
  gpointer func_data;
  GDestroyNotify func_data_destroy;
  GDestroyNotify result_destroy;
  gpointer result;
  GError *error;
  gboolean direct;
} TaskSitJob;

typedef void (* CancelFunc) (GTask *task);

typedef struct
{
  SitJob job;
  GTask *task;
  CancelFunc func;
} CancelSitJob;

typedef struct
{
  CancelFunc func;
  GTask *task;
} CancelWatch;

static void
cancel_job_deliver (SitJob *job)
{
  CancelSitJob *self = (CancelSitJob *) job;

  self->func (self->task);
  g_object_unref (self->task);
  g_free (self);
}

static void
cancel_watch_fired (GCancellable *cancellable,
                    gpointer      data)
{
  CancelWatch *watch = data;
  CancelSitJob *job = g_new0 (CancelSitJob, 1);

  job->job.qos = SIT_JOB_INTERACTIVE;
  job->job.deliver = cancel_job_deliver;
  job->task = g_object_ref (watch->task);
  job->func = watch->func;
  sit_scheduler_post (&job->job);
}

static gulong
watch_cancel (GCancellable *cancellable,
              GTask        *task,
              CancelFunc    func)
{
  CancelWatch *watch;

  if (!cancellable)
    return 0;

  sit_scheduler_init ();
  watch = g_new0 (CancelWatch, 1);
  watch->func = func;
  watch->task = task;
  return g_cancellable_connect (cancellable, G_CALLBACK (cancel_watch_fired), watch, g_free);
}

struct _SitScope
{
  GObject parent_instance;
  GCancellable *cancellable;
  SitScope *parent;
  gulong parent_handler;
};

G_DEFINE_FINAL_TYPE (SitScope, sit_scope, G_TYPE_OBJECT)

static void
sit_scope_finalize (GObject *object)
{
  SitScope *self = SIT_SCOPE (object);

  if (self->parent)
    {
      g_cancellable_disconnect (self->parent->cancellable, self->parent_handler);
      g_object_unref (self->parent);
    }
  g_object_unref (self->cancellable);

  G_OBJECT_CLASS (sit_scope_parent_class)->finalize (object);
}

static void
sit_scope_class_init (SitScopeClass *klass)
{
  G_OBJECT_CLASS (klass)->finalize = sit_scope_finalize;
}

static void
sit_scope_init (SitScope *self)
{
  self->cancellable = g_cancellable_new ();
}

static void
parent_cancelled (GCancellable *cancellable,
                  gpointer      data)
{
  g_cancellable_cancel (G_CANCELLABLE (data));
}

/**
 * sit_scope_new: (constructor)
 * @parent: (nullable): a scope whose cancellation also cancels the new one
 *
 * Returns: (transfer full): a scope that groups work cancelled together
 */
SitScope *
sit_scope_new (SitScope *parent)
{
  SitScope *self = g_object_new (SIT_TYPE_SCOPE, NULL);

  g_return_val_if_fail (parent == NULL || SIT_IS_SCOPE (parent), self);

  if (parent)
    {
      self->parent = g_object_ref (parent);
      self->parent_handler = g_cancellable_connect (parent->cancellable,
                                                    G_CALLBACK (parent_cancelled),
                                                    self->cancellable, NULL);
    }

  return self;
}

void
sit_scope_cancel (SitScope *self)
{
  g_return_if_fail (SIT_IS_SCOPE (self));

  g_cancellable_cancel (self->cancellable);
}

gboolean
sit_scope_is_cancelled (SitScope *self)
{
  g_return_val_if_fail (SIT_IS_SCOPE (self), TRUE);

  return g_cancellable_is_cancelled (self->cancellable);
}

/**
 * sit_scope_get_cancellable:
 * @self: a scope
 *
 * Returns: (transfer none): the cancellable cancelled with @self
 */
GCancellable *
sit_scope_get_cancellable (SitScope *self)
{
  g_return_val_if_fail (SIT_IS_SCOPE (self), NULL);

  return self->cancellable;
}

static void
widget_destroyed (SitWidget *widget,
                  SitScope  *scope)
{
  sit_scope_cancel (scope);
}

static void
widget_scope_free (gpointer data)
{
  sit_scope_cancel (data);
  g_object_unref (data);
}

/**
 * sit_widget_get_scope:
 * @widget: a widget
 *
 * The scope is cancelled when @widget is destroyed, so work started in it
 * never delivers results to a disposed widget.
 *
 * Returns: (transfer none): the scope of @widget
 */
SitScope *
sit_widget_get_scope (SitWidget *widget)
{
  static GQuark quark;
  SitScope *scope;

  g_return_val_if_fail (SIT_IS_WIDGET (widget), NULL);

  if (!quark)
    quark = g_quark_from_static_string ("sit-widget-scope");

  scope = g_object_get_qdata (G_OBJECT (widget), quark);
  if (!scope)
    {
      scope = sit_scope_new (NULL);
      g_object_set_qdata_full (G_OBJECT (widget), quark, scope, widget_scope_free);
      g_signal_connect (widget, "destroy", G_CALLBACK (widget_destroyed), scope);
    }

  return scope;
}

typedef struct
{
  GCancellable *cancellable;
  GCancellable *scope;
  GCancellable *caller;
  gulong scope_handler;
  gulong caller_handler;
} Link;

static void
link_fired (GCancellable *cancellable,
            gpointer      data)
{
  g_cancellable_cancel (G_CANCELLABLE (data));
}

static GCancellable *
link_new (Link         *link,
          SitScope     *scope,
          GCancellable *caller)
{
  memset (link, 0, sizeof (Link));
  link->cancellable = g_cancellable_new ();
  if (scope)
    {
      link->scope = g_object_ref (scope->cancellable);
      link->scope_handler = g_cancellable_connect (link->scope, G_CALLBACK (link_fired),
                                                   link->cancellable, NULL);
    }
  if (caller)
    {
      link->caller = g_object_ref (caller);
      link->caller_handler = g_cancellable_connect (link->caller, G_CALLBACK (link_fired),
                                                    link->cancellable, NULL);
    }
  return link->cancellable;
}

static void
link_clear (Link *link)
{
  if (link->scope)
    {
      g_cancellable_disconnect (link->scope, link->scope_handler);
      g_clear_object (&link->scope);
    }
  if (link->caller)
    {
      g_cancellable_disconnect (link->caller, link->caller_handler);
      g_clear_object (&link->caller);
    }
}

typedef struct
{
  TaskSitJob base;
  Link link;
} RunSitJob;

static void
task_job_run (SitJob *job)
{
  TaskSitJob *self = (TaskSitJob *) job;

  if (!g_cancellable_set_error_if_cancelled (self->cancellable, &self->error))
    self->result = self->func (self->cancellable, self->func_data, &self->error);

  if (self->direct)
    job->deliver (job);
  else
    sit_scheduler_post (job);
}

static void
run_job_deliver (SitJob *job)
{
  RunSitJob *self = (RunSitJob *) job;
  TaskSitJob *task = &self->base;

  if (task->error)
    {
      if (task->result && task->result_destroy)
        task->result_destroy (task->result);
      g_task_return_error (task->task, task->error);
    }
  else
    g_task_return_pointer (task->task, task->result, task->result_destroy);

  if (task->func_data_destroy)
    task->func_data_destroy (task->func_data);
  g_object_unref (task->task);
  link_clear (&self->link);
  g_clear_object (&self->link.cancellable);
  g_free (self);
}

/**
 * sit_task_run:
 * @scope: (nullable): the scope that cancels the work
 * @qos: the class of service of the work
 * @result_destroy: (nullable): frees a result that is never consumed
 * @func: (scope notified) (closure func_data) (destroy func_data_destroy): work run on a worker thread
 * @func_data: data for @func
 * @func_data_destroy: (nullable): frees @func_data on the thread that started the work
 * @cancellable: (nullable): a cancellable
 * @callback: (scope async) (closure user_data): called with the result
 * @user_data: data for @callback
 *
 * Runs @func on the worker pool of @qos. Results started from the default
 * main context are delivered in batches after the frame is drawn, interactive
 * results first, within a time budget per main loop iteration.
 */
void
sit_task_run (SitScope            *scope,
              SitQos               qos,
              GDestroyNotify       result_destroy,
              SitTaskFunc          func,
              gpointer             func_data,
              GDestroyNotify       func_data_destroy,
              GCancellable        *cancellable,
              GAsyncReadyCallback  callback,
              gpointer             user_data)
{
  RunSitJob *self;
  GMainContext *context;

  g_return_if_fail (scope == NULL || SIT_IS_SCOPE (scope));
  g_return_if_fail (qos <= SIT_QOS_BACKGROUND);
  g_return_if_fail (func != NULL);

  sit_scheduler_init ();

  self = g_new0 (RunSitJob, 1);
  self->base.job.qos = (SitJobClass) qos;
  self->base.job.run = task_job_run;
  self->base.job.deliver = run_job_deliver;
  self->base.cancellable = link_new (&self->link, scope, cancellable);
  self->base.task = g_task_new (NULL, self->base.cancellable, callback, user_data);
  g_task_set_source_tag (self->base.task, sit_task_run);
  g_task_set_static_name (self->base.task, "sit_task_run");
  self->base.func = func;
  self->base.func_data = func_data;
  self->base.func_data_destroy = func_data_destroy;
  self->base.result_destroy = result_destroy;

  context = g_main_context_ref_thread_default ();
  self->base.direct = context != g_main_context_default ();
  g_main_context_unref (context);

  sit_scheduler_submit (&self->base.job);
}

/**
 * sit_task_run_finish:
 * @result: the result passed to the callback of sit_task_run()
 * @error: return location for an error
 *
 * Returns: (transfer full) (nullable): the value returned by the work
 */
gpointer
sit_task_run_finish (GAsyncResult  *result,
                     GError       **error)
{
  g_return_val_if_fail (g_task_is_valid (result, NULL), NULL);
  g_return_val_if_fail (g_task_get_source_tag (G_TASK (result)) == sit_task_run, NULL);

  return g_task_propagate_pointer (G_TASK (result), error);
}

struct _SitFuture
{
  GObject parent_instance;
  GCancellable *cancellable;
  Link link;
  gboolean done;
  gpointer result;
  GDestroyNotify result_destroy;
  GError *error;
  GList *waiters;
  SitFuture *inner;
  guint timeout_id;
};

G_DEFINE_FINAL_TYPE (SitFuture, sit_future, G_TYPE_OBJECT)

typedef struct
{
  GCancellable *cancellable;
  gulong handler;
} Waiter;

static void
waiter_free (gpointer data)
{
  Waiter *waiter = data;

  if (waiter->cancellable)
    {
      g_cancellable_disconnect (waiter->cancellable, waiter->handler);
      g_object_unref (waiter->cancellable);
    }
  g_free (waiter);
}

static void
waiter_return (SitFuture *self,
               GTask     *task)
{
  if (self->error)
    g_task_return_error (task, g_error_copy (self->error));
  else
    g_task_return_pointer (task, self->result, NULL);
}

static void
future_complete (SitFuture *self,
                 gpointer   result,
                 GError    *error)
{
  GList *waiters;

  g_assert (!self->done);

  self->done = TRUE;
  self->result = result;
  self->error = error;
  g_clear_handle_id (&self->timeout_id, g_source_remove);
  link_clear (&self->link);

  waiters = g_steal_pointer (&self->waiters);
  g_object_ref (self);
  for (GList *l = waiters; l; l = l->next)
    {
      waiter_return (self, l->data);
      g_object_unref (l->data);
    }
  g_list_free (waiters);
  g_object_unref (self);
}

static void
sit_future_dispose (GObject *object)
{
  SitFuture *self = SIT_FUTURE (object);

  g_clear_handle_id (&self->timeout_id, g_source_remove);
  g_clear_object (&self->inner);

  G_OBJECT_CLASS (sit_future_parent_class)->dispose (object);
}

static void
sit_future_finalize (GObject *object)
{
  SitFuture *self = SIT_FUTURE (object);

  link_clear (&self->link);
  g_clear_object (&self->link.cancellable);
  if (self->result && self->result_destroy)
    self->result_destroy (self->result);
  g_clear_error (&self->error);

  G_OBJECT_CLASS (sit_future_parent_class)->finalize (object);
}

static void
sit_future_class_init (SitFutureClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->dispose = sit_future_dispose;
  object_class->finalize = sit_future_finalize;
}

static void
sit_future_init (SitFuture *self)
{
}

static void
future_job_deliver (SitJob *job)
{
  TaskSitJob *self = (TaskSitJob *) job;
  SitFuture *future = self->future;

  if (future->done)
    {
      if (self->result && self->result_destroy)
        self->result_destroy (self->result);
      g_clear_error (&self->error);
    }
  else if (!self->error && g_cancellable_is_cancelled (self->cancellable))
    {
      if (self->result && self->result_destroy)
        self->result_destroy (self->result);
      future_complete (future, NULL,
                       g_error_new_literal (G_IO_ERROR, G_IO_ERROR_CANCELLED, "Operation was cancelled"));
    }
  else if (self->error)
    {
      if (self->result && self->result_destroy)
        self->result_destroy (self->result);
      future_complete (future, NULL, self->error);
    }
  else
    future_complete (future, self->result, NULL);

  if (self->func_data_destroy)
    self->func_data_destroy (self->func_data);
  g_object_unref (self->cancellable);
  g_object_unref (future);
  g_free (self);
}

/**
 * sit_future_spawn:
 * @scope: (nullable): the scope that cancels the work
 * @qos: the class of service of the work
 * @result_destroy: (nullable): frees the result with the future
 * @func: (scope notified) (closure func_data) (destroy func_data_destroy): work run on a worker thread
 * @func_data: data for @func
 * @func_data_destroy: (nullable): frees @func_data on the main thread
 *
 * Starts @func at once. The future completes on the default main context and
 * keeps its result until it is finalized.
 *
 * Returns: (transfer full): the future of the work
 */
SitFuture *
sit_future_spawn (SitScope       *scope,
                  SitQos          qos,
                  GDestroyNotify  result_destroy,
                  SitTaskFunc     func,
                  gpointer        func_data,
                  GDestroyNotify  func_data_destroy)
{
  SitFuture *future;
  TaskSitJob *job;

  g_return_val_if_fail (scope == NULL || SIT_IS_SCOPE (scope), NULL);
  g_return_val_if_fail (qos <= SIT_QOS_BACKGROUND, NULL);
  g_return_val_if_fail (func != NULL, NULL);

  sit_scheduler_init ();

  future = g_object_new (SIT_TYPE_FUTURE, NULL);
  future->cancellable = link_new (&future->link, scope, NULL);
  future->result_destroy = result_destroy;

  job = g_new0 (TaskSitJob, 1);
  job->job.qos = (SitJobClass) qos;
  job->job.run = task_job_run;
  job->job.deliver = future_job_deliver;
  job->cancellable = g_object_ref (future->cancellable);
  job->future = g_object_ref (future);
  job->func = func;
  job->func_data = func_data;
  job->func_data_destroy = func_data_destroy;
  job->result_destroy = result_destroy;

  sit_scheduler_submit (&job->job);

  return future;
}

void
sit_future_cancel (SitFuture *self)
{
  g_return_if_fail (SIT_IS_FUTURE (self));

  if (self->done)
    return;

  if (self->cancellable)
    g_cancellable_cancel (self->cancellable);
  if (self->inner)
    sit_future_cancel (self->inner);
  future_complete (self, NULL,
                   g_error_new_literal (G_IO_ERROR, G_IO_ERROR_CANCELLED, "Operation was cancelled"));
}

gboolean
sit_future_is_done (SitFuture *self)
{
  g_return_val_if_fail (SIT_IS_FUTURE (self), FALSE);

  return self->done;
}

static void
waiter_cancelled (GTask *task)
{
  SitFuture *self = g_task_get_source_object (task);
  GList *link = g_list_find (self->waiters, task);

  if (!link)
    return;

  self->waiters = g_list_delete_link (self->waiters, link);
  g_task_return_new_error_literal (task, G_IO_ERROR, G_IO_ERROR_CANCELLED, "Operation was cancelled");
  g_object_unref (task);
}

/**
 * sit_future_wait:
 * @self: a future
 * @cancellable: (nullable): stops waiting without cancelling the work
 * @callback: (scope async) (closure user_data): called once @self is done
 * @user_data: data for @callback
 */
void
sit_future_wait (SitFuture           *self,
                 GCancellable        *cancellable,
                 GAsyncReadyCallback  callback,
                 gpointer             user_data)
{
  GTask *task;
  Waiter *waiter;

  g_return_if_fail (SIT_IS_FUTURE (self));

  task = g_task_new (self, cancellable, callback, user_data);
  g_task_set_source_tag (task, sit_future_wait);
  g_task_set_check_cancellable (task, FALSE);

  if (self->done)
    {
      waiter_return (self, task);
      g_object_unref (task);
      return;
    }

  waiter = g_new0 (Waiter, 1);
  if (cancellable)
    {
      waiter->cancellable = g_object_ref (cancellable);
      waiter->handler = watch_cancel (cancellable, task, waiter_cancelled);
    }
  g_task_set_task_data (task, waiter, waiter_free);
  self->waiters = g_list_append (self->waiters, task);
}

/**
 * sit_future_wait_finish:
 * @self: a future
 * @result: the result passed to the callback of sit_future_wait()
 * @error: return location for an error
 *
 * Returns: (transfer none) (nullable): the value owned by @self
 */
gpointer
sit_future_wait_finish (SitFuture     *self,
                        GAsyncResult  *result,
                        GError       **error)
{
  g_return_val_if_fail (g_task_is_valid (result, self), NULL);

  return g_task_propagate_pointer (G_TASK (result), error);
}

static gboolean
future_timed_out (gpointer data)
{
  SitFuture *self = data;

  self->timeout_id = 0;
  g_object_ref (self);
  if (!self->done)
    future_complete (self, NULL,
                     g_error_new_literal (G_IO_ERROR, G_IO_ERROR_TIMED_OUT, "Operation timed out"));
  if (self->inner)
    sit_future_cancel (self->inner);
  g_object_unref (self);

  return G_SOURCE_REMOVE;
}

static void
inner_done (GObject      *source,
            GAsyncResult *result,
            gpointer      data)
{
  SitFuture *self = data;
  GError *error = NULL;
  gpointer value = sit_future_wait_finish (SIT_FUTURE (source), result, &error);

  if (!self->done)
    future_complete (self, value, error);
  else
    g_clear_error (&error);
  g_object_unref (self);
}

/**
 * sit_future_timeout:
 * @future: a future
 * @timeout_ms: the time allowed, in milliseconds
 *
 * Returns: (transfer full): a future with the result of @future, or
 *   %G_IO_ERROR_TIMED_OUT after @timeout_ms, which also cancels @future
 */
SitFuture *
sit_future_timeout (SitFuture *future,
                    guint      timeout_ms)
{
  SitFuture *self;

  g_return_val_if_fail (SIT_IS_FUTURE (future), NULL);

  self = g_object_new (SIT_TYPE_FUTURE, NULL);
  self->inner = g_object_ref (future);
  self->timeout_id = g_timeout_add (timeout_ms, future_timed_out, self);
  sit_future_wait (future, NULL, inner_done, g_object_ref (self));

  return self;
}

typedef struct
{
  SitThenFunc func;
  gpointer func_data;
  GDestroyNotify func_data_destroy;
  SitFuture *source;
} ThenData;

typedef struct
{
  SitFuture *self;
  ThenData *data;
  SitQos qos;
} ThenStart;

static void
then_data_free (gpointer data)
{
  ThenData *self = data;

  if (self->func_data_destroy)
    self->func_data_destroy (self->func_data);
  g_object_unref (self->source);
  g_free (self);
}

static gpointer
then_run (GCancellable  *cancellable,
          gpointer       data,
          GError       **error)
{
  ThenData *self = data;

  return self->func (self->source->result, cancellable, self->func_data, error);
}

static void
then_submit (SitFuture *self,
             ThenData  *data,
             SitQos     qos)
{
  TaskSitJob *job = g_new0 (TaskSitJob, 1);

  job->job.qos = (SitJobClass) qos;
  job->job.run = task_job_run;
  job->job.deliver = future_job_deliver;
  job->cancellable = g_object_ref (self->cancellable);
  job->future = g_object_ref (self);
  job->func = then_run;
  job->func_data = data;
  job->func_data_destroy = then_data_free;
  job->result_destroy = self->result_destroy;

  sit_scheduler_submit (&job->job);
}

static void
then_ready (GObject      *source,
            GAsyncResult *result,
            gpointer      data)
{
  ThenStart *start = data;
  SitFuture *self = start->self;
  GError *error = NULL;

  sit_future_wait_finish (SIT_FUTURE (source), result, &error);

  if (self->done)
    {
      g_clear_error (&error);
      then_data_free (start->data);
    }
  else if (error)
    {
      future_complete (self, NULL, error);
      then_data_free (start->data);
    }
  else
    then_submit (self, start->data, start->qos);

  g_object_unref (self);
  g_free (start);
}

/**
 * sit_future_then:
 * @future: a future
 * @qos: the class of service of the continuation
 * @result_destroy: (nullable): frees the result of the continuation
 * @func: (scope notified) (closure func_data) (destroy func_data_destroy): run on a worker thread with the value of @future
 * @func_data: data for @func
 * @func_data_destroy: (nullable): frees @func_data on the main thread
 *
 * Errors of @future are passed on without running @func. Cancelling the
 * returned future also cancels @future.
 *
 * Returns: (transfer full): the future of the continuation
 */
SitFuture *
sit_future_then (SitFuture      *future,
                 SitQos          qos,
                 GDestroyNotify  result_destroy,
                 SitThenFunc     func,
                 gpointer        func_data,
                 GDestroyNotify  func_data_destroy)
{
  SitFuture *self;
  ThenStart *start;

  g_return_val_if_fail (SIT_IS_FUTURE (future), NULL);
  g_return_val_if_fail (qos <= SIT_QOS_BACKGROUND, NULL);
  g_return_val_if_fail (func != NULL, NULL);

  sit_scheduler_init ();

  self = g_object_new (SIT_TYPE_FUTURE, NULL);
  self->cancellable = link_new (&self->link, NULL, NULL);
  self->result_destroy = result_destroy;
  self->inner = g_object_ref (future);

  start = g_new0 (ThenStart, 1);
  start->self = g_object_ref (self);
  start->qos = qos;
  start->data = g_new0 (ThenData, 1);
  start->data->func = func;
  start->data->func_data = func_data;
  start->data->func_data_destroy = func_data_destroy;
  start->data->source = g_object_ref (future);

  sit_future_wait (future, NULL, then_ready, start);

  return self;
}

typedef enum {
  COMBINE_ALL,
  COMBINE_ANY,
  COMBINE_RACE
} CombineMode;

typedef struct
{
  CombineMode mode;
  guint remaining;
  guint failed;
  guint total;
  gboolean finished;
  GCancellable *cancellable;
  gulong handler;
} Combine;

typedef struct
{
  GTask *task;
  guint index;
} CombineSlot;

static void
combine_free (gpointer data)
{
  Combine *self = data;

  if (self->cancellable)
    {
      g_cancellable_disconnect (self->cancellable, self->handler);
      g_object_unref (self->cancellable);
    }
  g_free (self);
}

static void
combine_cancelled (GTask *task)
{
  Combine *self = g_task_get_task_data (task);

  if (self->finished)
    return;

  self->finished = TRUE;
  g_task_return_new_error_literal (task, G_IO_ERROR, G_IO_ERROR_CANCELLED, "Operation was cancelled");
}

static void
combine_one_done (GObject      *source,
                  GAsyncResult *result,
                  gpointer      data)
{
  CombineSlot *slot = data;
  Combine *self = g_task_get_task_data (slot->task);
  GError *error = NULL;

  sit_future_wait_finish (SIT_FUTURE (source), result, &error);
  self->remaining--;

  if (!self->finished)
    {
      switch (self->mode)
        {
        case COMBINE_ALL:
          if (error)
            {
              self->finished = TRUE;
              g_task_return_error (slot->task, g_steal_pointer (&error));
            }
          else if (self->remaining == 0)
            {
              self->finished = TRUE;
              g_task_return_boolean (slot->task, TRUE);
            }
          break;

        case COMBINE_ANY:
          if (!error)
            {
              self->finished = TRUE;
              g_task_return_int (slot->task, slot->index);
            }
          else if (++self->failed == self->total)
            {
              self->finished = TRUE;
              g_task_return_error (slot->task, g_steal_pointer (&error));
            }
          break;

        case COMBINE_RACE:
          self->finished = TRUE;
          g_task_return_int (slot->task, slot->index);
          break;

        default:
          g_assert_not_reached ();
        }
    }

  g_clear_error (&error);
  g_object_unref (slot->task);
  g_free (slot);
}

static void
combine (CombineMode           mode,
         gpointer              tag,
         SitFuture           **futures,
         guint                 n_futures,
         GCancellable         *cancellable,
         GAsyncReadyCallback   callback,
         gpointer              user_data)
{
  GTask *task = g_task_new (NULL, cancellable, callback, user_data);
  Combine *self = g_new0 (Combine, 1);

  g_task_set_source_tag (task, tag);
  g_task_set_check_cancellable (task, FALSE);
  self->mode = mode;
  self->remaining = n_futures;
  self->total = n_futures;
  g_task_set_task_data (task, self, combine_free);

  if (n_futures == 0)
    {
      self->finished = TRUE;
      if (mode == COMBINE_ALL)
        g_task_return_boolean (task, TRUE);
      else
        g_task_return_new_error_literal (task, G_IO_ERROR, G_IO_ERROR_INVALID_ARGUMENT, "No futures");
      g_object_unref (task);
      return;
    }

  if (cancellable)
    {
      self->cancellable = g_object_ref (cancellable);
      self->handler = watch_cancel (cancellable, task, combine_cancelled);
    }

  for (guint i = 0; i < n_futures; i++)
    {
      CombineSlot *slot = g_new0 (CombineSlot, 1);

      slot->task = g_object_ref (task);
      slot->index = i;
      sit_future_wait (futures[i], NULL, combine_one_done, slot);
    }
  g_object_unref (task);
}

/**
 * sit_future_all:
 * @futures: (array length=n_futures): the futures
 * @n_futures: the number of @futures
 * @cancellable: (nullable): stops waiting
 * @callback: (scope async) (closure user_data): called when every future succeeded or one failed
 * @user_data: data for @callback
 */
void
sit_future_all (SitFuture           **futures,
                guint                 n_futures,
                GCancellable         *cancellable,
                GAsyncReadyCallback   callback,
                gpointer              user_data)
{
  combine (COMBINE_ALL, sit_future_all, futures, n_futures, cancellable, callback, user_data);
}

gboolean
sit_future_all_finish (GAsyncResult  *result,
                       GError       **error)
{
  g_return_val_if_fail (g_task_is_valid (result, NULL), FALSE);

  return g_task_propagate_boolean (G_TASK (result), error);
}

/**
 * sit_future_any:
 * @futures: (array length=n_futures): the futures
 * @n_futures: the number of @futures
 * @cancellable: (nullable): stops waiting
 * @callback: (scope async) (closure user_data): called with the first success, or when all failed
 * @user_data: data for @callback
 */
void
sit_future_any (SitFuture           **futures,
                guint                 n_futures,
                GCancellable         *cancellable,
                GAsyncReadyCallback   callback,
                gpointer              user_data)
{
  combine (COMBINE_ANY, sit_future_any, futures, n_futures, cancellable, callback, user_data);
}

/**
 * sit_future_any_finish:
 * @result: the result passed to the callback of sit_future_any()
 * @error: return location for the last error when every future failed
 *
 * Returns: the index of the first future that succeeded, or -1
 */
int
sit_future_any_finish (GAsyncResult  *result,
                       GError       **error)
{
  g_return_val_if_fail (g_task_is_valid (result, NULL), -1);

  return g_task_propagate_int (G_TASK (result), error);
}

/**
 * sit_future_race:
 * @futures: (array length=n_futures): the futures
 * @n_futures: the number of @futures
 * @cancellable: (nullable): stops waiting
 * @callback: (scope async) (closure user_data): called when the first future is done
 * @user_data: data for @callback
 */
void
sit_future_race (SitFuture           **futures,
                 guint                 n_futures,
                 GCancellable         *cancellable,
                 GAsyncReadyCallback   callback,
                 gpointer              user_data)
{
  combine (COMBINE_RACE, sit_future_race, futures, n_futures, cancellable, callback, user_data);
}

/**
 * sit_future_race_finish:
 * @result: the result passed to the callback of sit_future_race()
 * @error: return location for an error
 *
 * Returns: the index of the first future that is done, or -1
 */
int
sit_future_race_finish (GAsyncResult  *result,
                        GError       **error)
{
  g_return_val_if_fail (g_task_is_valid (result, NULL), -1);

  return g_task_propagate_int (G_TASK (result), error);
}

struct _SitStream
{
  GObject parent_instance;
  GMutex lock;
  GPtrArray *items;
  gboolean closed;
  GError *error;
  GTask *waiter;
  gboolean posted;
  GCancellable *cancellable;
  Link link;
};

G_DEFINE_FINAL_TYPE (SitStream, sit_stream, G_TYPE_OBJECT)

typedef struct
{
  SitJob job;
  SitStream *stream;
} StreamSitJob;

static void stream_job_deliver (SitJob *job);

static void
stream_post_locked (SitStream *self)
{
  StreamSitJob *job;

  if (!self->waiter || self->posted || (self->items->len == 0 && !self->closed))
    return;

  self->posted = TRUE;
  job = g_new0 (StreamSitJob, 1);
  job->job.qos = SIT_JOB_USER;
  job->job.deliver = stream_job_deliver;
  job->stream = g_object_ref (self);
  sit_scheduler_post (&job->job);
}

static void
stream_job_deliver (SitJob *job)
{
  StreamSitJob *self = (StreamSitJob *) job;
  SitStream *stream = self->stream;
  GTask *task = NULL;
  GPtrArray *batch = NULL;
  GError *error = NULL;

  g_mutex_lock (&stream->lock);
  stream->posted = FALSE;
  if (stream->waiter && (stream->items->len > 0 || stream->closed))
    {
      task = g_steal_pointer (&stream->waiter);
      if (stream->items->len > 0)
        {
          batch = g_steal_pointer (&stream->items);
          stream->items = g_ptr_array_new_with_free_func (g_object_unref);
        }
      else if (stream->error)
        error = g_error_copy (stream->error);
    }
  g_mutex_unlock (&stream->lock);

  if (task)
    {
      if (error)
        g_task_return_error (task, error);
      else
        g_task_return_pointer (task, batch, (GDestroyNotify) g_ptr_array_unref);
      g_object_unref (task);
    }

  g_object_unref (stream);
  g_free (self);
}

static void
sit_stream_finalize (GObject *object)
{
  SitStream *self = SIT_STREAM (object);

  link_clear (&self->link);
  g_clear_object (&self->link.cancellable);
  g_ptr_array_unref (self->items);
  g_clear_error (&self->error);
  g_mutex_clear (&self->lock);

  G_OBJECT_CLASS (sit_stream_parent_class)->finalize (object);
}

static void
sit_stream_class_init (SitStreamClass *klass)
{
  G_OBJECT_CLASS (klass)->finalize = sit_stream_finalize;
}

static void
sit_stream_init (SitStream *self)
{
  g_mutex_init (&self->lock);
}

/**
 * sit_stream_new:
 *
 * A stream carries items pushed from any thread to the main thread, which
 * receives everything pushed since its last read in one batch.
 *
 * Returns: (transfer full): an open stream
 */
SitStream *
sit_stream_new (void)
{
  SitStream *self = g_object_new (SIT_TYPE_STREAM, NULL);

  sit_scheduler_init ();
  self->items = g_ptr_array_new_with_free_func (g_object_unref);

  return self;
}

/**
 * sit_stream_push:
 * @self: a stream
 * @item: (transfer full): the item
 *
 * Can be called from any thread. Items pushed after the stream is closed are freed.
 */
void
sit_stream_push (SitStream *self,
                 GObject   *item)
{
  g_return_if_fail (SIT_IS_STREAM (self));
  g_return_if_fail (G_IS_OBJECT (item));

  g_mutex_lock (&self->lock);
  if (self->closed)
    {
      g_mutex_unlock (&self->lock);
      g_object_unref (item);
      return;
    }
  g_ptr_array_add (self->items, item);
  stream_post_locked (self);
  g_mutex_unlock (&self->lock);
}

/**
 * sit_stream_close:
 * @self: a stream
 * @error: (nullable): why the stream ended early
 *
 * Can be called from any thread. Readers get the remaining items, then
 * @error or the end of the stream.
 */
void
sit_stream_close (SitStream    *self,
                  const GError *error)
{
  g_return_if_fail (SIT_IS_STREAM (self));

  g_mutex_lock (&self->lock);
  if (!self->closed)
    {
      self->closed = TRUE;
      if (error)
        self->error = g_error_copy (error);
      stream_post_locked (self);
    }
  g_mutex_unlock (&self->lock);
}

static void
stream_waiter_cancelled (GTask *task)
{
  SitStream *self = g_task_get_source_object (task);
  gboolean mine;

  g_mutex_lock (&self->lock);
  mine = self->waiter == task;
  if (mine)
    self->waiter = NULL;
  g_mutex_unlock (&self->lock);

  if (mine)
    {
      g_task_return_new_error_literal (task, G_IO_ERROR, G_IO_ERROR_CANCELLED, "Operation was cancelled");
      g_object_unref (task);
    }
}

/**
 * sit_stream_next:
 * @self: a stream
 * @cancellable: (nullable): stops waiting
 * @callback: (scope async) (closure user_data): called with the next batch
 * @user_data: data for @callback
 *
 * Only one read can be pending at a time.
 */
void
sit_stream_next (SitStream           *self,
                 GCancellable        *cancellable,
                 GAsyncReadyCallback  callback,
                 gpointer             user_data)
{
  GTask *task;
  Waiter *waiter;

  g_return_if_fail (SIT_IS_STREAM (self));

  task = g_task_new (self, cancellable, callback, user_data);
  g_task_set_source_tag (task, sit_stream_next);
  g_task_set_check_cancellable (task, FALSE);

  waiter = g_new0 (Waiter, 1);
  if (cancellable)
    {
      waiter->cancellable = g_object_ref (cancellable);
      waiter->handler = watch_cancel (cancellable, task, stream_waiter_cancelled);
    }
  g_task_set_task_data (task, waiter, waiter_free);

  g_mutex_lock (&self->lock);
  if (self->waiter)
    {
      g_mutex_unlock (&self->lock);
      g_task_return_new_error_literal (task, G_IO_ERROR, G_IO_ERROR_PENDING, "A read is already pending");
      g_object_unref (task);
      return;
    }
  self->waiter = task;
  stream_post_locked (self);
  g_mutex_unlock (&self->lock);
}

/**
 * sit_stream_next_finish:
 * @self: a stream
 * @result: the result passed to the callback of sit_stream_next()
 * @error: return location for an error
 *
 * Returns: (element-type GObject) (transfer full) (nullable): the items in
 *   push order, or %NULL without an error at the end of the stream
 */
GPtrArray *
sit_stream_next_finish (SitStream     *self,
                        GAsyncResult  *result,
                        GError       **error)
{
  g_return_val_if_fail (g_task_is_valid (result, self), NULL);

  return g_task_propagate_pointer (G_TASK (result), error);
}

typedef struct
{
  SitJob job;
  SitStream *stream;
  SitStreamFunc func;
  gpointer func_data;
  GDestroyNotify func_data_destroy;
} ProducerSitJob;

static void
producer_job_deliver (SitJob *job)
{
  ProducerSitJob *self = (ProducerSitJob *) job;

  if (self->func_data_destroy)
    self->func_data_destroy (self->func_data);
  g_object_unref (self->stream);
  g_free (self);
}

static void
producer_job_run (SitJob *job)
{
  ProducerSitJob *self = (ProducerSitJob *) job;
  GError *error = NULL;

  if (!g_cancellable_set_error_if_cancelled (self->stream->cancellable, &error))
    self->func (self->stream, self->stream->cancellable, self->func_data, &error);
  if (!error)
    g_cancellable_set_error_if_cancelled (self->stream->cancellable, &error);
  sit_stream_close (self->stream, error);
  g_clear_error (&error);

  sit_scheduler_post (job);
}

/**
 * sit_stream_spawn:
 * @scope: (nullable): the scope that cancels the producer
 * @qos: the class of service of the producer
 * @func: (scope notified) (closure func_data) (destroy func_data_destroy): pushes items on a worker thread
 * @func_data: data for @func
 * @func_data_destroy: (nullable): frees @func_data on the main thread
 *
 * The stream closes when @func returns, with its error if it failed.
 *
 * Returns: (transfer full): the stream fed by @func
 */
SitStream *
sit_stream_spawn (SitScope       *scope,
                  SitQos          qos,
                  SitStreamFunc   func,
                  gpointer        func_data,
                  GDestroyNotify  func_data_destroy)
{
  SitStream *self;
  ProducerSitJob *job;

  g_return_val_if_fail (scope == NULL || SIT_IS_SCOPE (scope), NULL);
  g_return_val_if_fail (qos <= SIT_QOS_BACKGROUND, NULL);
  g_return_val_if_fail (func != NULL, NULL);

  self = sit_stream_new ();
  self->cancellable = link_new (&self->link, scope, NULL);

  job = g_new0 (ProducerSitJob, 1);
  job->job.qos = (SitJobClass) qos;
  job->job.run = producer_job_run;
  job->job.deliver = producer_job_deliver;
  job->stream = g_object_ref (self);
  job->func = func;
  job->func_data = func_data;
  job->func_data_destroy = func_data_destroy;

  sit_scheduler_submit (&job->job);

  return self;
}

/**
 * sit_async_flush:
 *
 * Delivers every result that is already complete, without a time budget.
 * Must be called on the thread that runs the default main context.
 */
void
sit_async_flush (void)
{
  sit_scheduler_settle ();
}

struct _SitChannel
{
  GObject parent_instance;
  GMutex lock;
  GCond changed;
  GQueue items;
  GQueue receivers;
  guint capacity;
  gboolean closed;
  GDestroyNotify item_destroy;
};

G_DEFINE_FINAL_TYPE (SitChannel, sit_channel, G_TYPE_OBJECT)

typedef struct
{
  SitJob job;
  GTask *task;
  gpointer item;
} ChannelSitJob;

static void
channel_job_deliver (SitJob *job)
{
  ChannelSitJob *self = (ChannelSitJob *) job;
  SitChannel *channel = g_task_get_source_object (self->task);

  g_task_return_pointer (self->task, self->item, channel->item_destroy);
  g_object_unref (self->task);
  g_free (self);
}

static void
channel_hand_over (GTask    *task,
                   gpointer  item)
{
  ChannelSitJob *job = g_new0 (ChannelSitJob, 1);

  job->job.qos = SIT_JOB_USER;
  job->job.deliver = channel_job_deliver;
  job->task = task;
  job->item = item;
  sit_scheduler_post (&job->job);
}

static void
channel_wake (GCancellable *cancellable,
              gpointer      data)
{
  SitChannel *self = data;

  g_mutex_lock (&self->lock);
  g_cond_broadcast (&self->changed);
  g_mutex_unlock (&self->lock);
}

static void
sit_channel_finalize (GObject *object)
{
  SitChannel *self = SIT_CHANNEL (object);

  g_queue_clear_full (&self->items, self->item_destroy);
  g_mutex_clear (&self->lock);
  g_cond_clear (&self->changed);

  G_OBJECT_CLASS (sit_channel_parent_class)->finalize (object);
}

static void
sit_channel_class_init (SitChannelClass *klass)
{
  G_OBJECT_CLASS (klass)->finalize = sit_channel_finalize;
}

static void
sit_channel_init (SitChannel *self)
{
  g_mutex_init (&self->lock);
  g_cond_init (&self->changed);
  g_queue_init (&self->items);
  g_queue_init (&self->receivers);
}

/**
 * sit_channel_new:
 * @capacity: how many items can wait before senders block, or 0 for no limit
 * @item_destroy: (nullable): frees items nobody received
 *
 * A channel moves items between any threads in the order they were sent.
 * Worker threads use the blocking calls; the main thread uses
 * sit_channel_try_send() and sit_channel_receive_async().
 *
 * Returns: (transfer full): an open channel
 */
SitChannel *
sit_channel_new (guint          capacity,
                 GDestroyNotify item_destroy)
{
  SitChannel *self = g_object_new (SIT_TYPE_CHANNEL, NULL);

  sit_scheduler_init ();
  self->capacity = capacity;
  self->item_destroy = item_destroy;

  return self;
}

static gboolean
channel_offer_locked (SitChannel *self,
                      gpointer    item)
{
  if (!g_queue_is_empty (&self->receivers))
    {
      channel_hand_over (g_queue_pop_head (&self->receivers), item);
      return TRUE;
    }
  if (self->capacity == 0 || self->items.length < self->capacity)
    {
      g_queue_push_tail (&self->items, item);
      g_cond_broadcast (&self->changed);
      return TRUE;
    }
  return FALSE;
}

/**
 * sit_channel_try_send:
 * @self: a channel
 * @item: the item, owned by the channel only when %TRUE is returned
 *
 * Never blocks.
 *
 * Returns: %FALSE if the channel is full or closed
 */
gboolean
sit_channel_try_send (SitChannel *self,
                      gpointer    item)
{
  gboolean sent;

  g_return_val_if_fail (SIT_IS_CHANNEL (self), FALSE);

  g_mutex_lock (&self->lock);
  sent = !self->closed && channel_offer_locked (self, item);
  g_mutex_unlock (&self->lock);

  return sent;
}

/**
 * sit_channel_send:
 * @self: a channel
 * @item: (transfer full): the item
 * @cancellable: (nullable): stops waiting for room
 *
 * Blocks while the channel is full, so it must not be called on the main
 * thread. The item is freed when it cannot be sent.
 *
 * Returns: %FALSE if the channel was closed or @cancellable was cancelled
 */
gboolean
sit_channel_send (SitChannel   *self,
                  gpointer      item,
                  GCancellable *cancellable)
{
  gboolean sent = FALSE;
  gulong handler = 0;

  g_return_val_if_fail (SIT_IS_CHANNEL (self), FALSE);
  g_return_val_if_fail (!g_main_context_is_owner (g_main_context_default ()), FALSE);

  if (cancellable)
    handler = g_cancellable_connect (cancellable, G_CALLBACK (channel_wake), self, NULL);

  g_mutex_lock (&self->lock);
  while (!self->closed && !g_cancellable_is_cancelled (cancellable))
    {
      sent = channel_offer_locked (self, item);
      if (sent)
        break;
      g_cond_wait (&self->changed, &self->lock);
    }
  g_mutex_unlock (&self->lock);

  if (cancellable)
    g_cancellable_disconnect (cancellable, handler);
  if (!sent && self->item_destroy)
    self->item_destroy (item);

  return sent;
}

/**
 * sit_channel_receive:
 * @self: a channel
 * @cancellable: (nullable): stops waiting
 * @error: return location for an error
 *
 * Blocks until an item arrives, so it must not be called on the main thread.
 *
 * Returns: (transfer full) (nullable): the next item, or %NULL without an
 *   error once the channel is closed and empty
 */
gpointer
sit_channel_receive (SitChannel    *self,
                     GCancellable  *cancellable,
                     GError       **error)
{
  gpointer item = NULL;
  gulong handler = 0;

  g_return_val_if_fail (SIT_IS_CHANNEL (self), NULL);
  g_return_val_if_fail (!g_main_context_is_owner (g_main_context_default ()), NULL);

  if (cancellable)
    handler = g_cancellable_connect (cancellable, G_CALLBACK (channel_wake), self, NULL);

  g_mutex_lock (&self->lock);
  while (g_queue_is_empty (&self->items) && !self->closed &&
         !g_cancellable_is_cancelled (cancellable))
    g_cond_wait (&self->changed, &self->lock);
  if (!g_queue_is_empty (&self->items))
    {
      item = g_queue_pop_head (&self->items);
      g_cond_broadcast (&self->changed);
    }
  g_mutex_unlock (&self->lock);

  if (cancellable)
    g_cancellable_disconnect (cancellable, handler);
  if (!item && !self->closed)
    g_cancellable_set_error_if_cancelled (cancellable, error);

  return item;
}

static void
channel_receiver_cancelled (GTask *task)
{
  SitChannel *self = g_task_get_source_object (task);
  gboolean mine;

  g_mutex_lock (&self->lock);
  mine = g_queue_remove (&self->receivers, task);
  g_mutex_unlock (&self->lock);

  if (mine)
    {
      g_task_return_new_error_literal (task, G_IO_ERROR, G_IO_ERROR_CANCELLED, "Operation was cancelled");
      g_object_unref (task);
    }
}

/**
 * sit_channel_receive_async:
 * @self: a channel
 * @cancellable: (nullable): stops waiting
 * @callback: (scope async) (closure user_data): called with the next item
 * @user_data: data for @callback
 */
void
sit_channel_receive_async (SitChannel          *self,
                           GCancellable        *cancellable,
                           GAsyncReadyCallback  callback,
                           gpointer             user_data)
{
  GTask *task;
  Waiter *waiter;
  gboolean queued = FALSE;
  gpointer item = NULL;

  g_return_if_fail (SIT_IS_CHANNEL (self));

  task = g_task_new (self, cancellable, callback, user_data);
  g_task_set_source_tag (task, sit_channel_receive_async);
  g_task_set_check_cancellable (task, FALSE);

  waiter = g_new0 (Waiter, 1);
  if (cancellable)
    {
      waiter->cancellable = g_object_ref (cancellable);
      waiter->handler = watch_cancel (cancellable, task, channel_receiver_cancelled);
    }
  g_task_set_task_data (task, waiter, waiter_free);

  g_mutex_lock (&self->lock);
  if (!g_queue_is_empty (&self->items))
    {
      item = g_queue_pop_head (&self->items);
      g_cond_broadcast (&self->changed);
    }
  else if (!self->closed)
    {
      g_queue_push_tail (&self->receivers, task);
      queued = TRUE;
    }
  g_mutex_unlock (&self->lock);

  if (!queued)
    channel_hand_over (task, item);
}

/**
 * sit_channel_receive_finish:
 * @self: a channel
 * @result: the result passed to the callback of sit_channel_receive_async()
 * @error: return location for an error
 *
 * Returns: (transfer full) (nullable): the next item, or %NULL without an
 *   error once the channel is closed and empty
 */
gpointer
sit_channel_receive_finish (SitChannel    *self,
                            GAsyncResult  *result,
                            GError       **error)
{
  g_return_val_if_fail (g_task_is_valid (result, self), NULL);

  return g_task_propagate_pointer (G_TASK (result), error);
}

/**
 * sit_channel_close:
 * @self: a channel
 *
 * Can be called from any thread. Receivers get the items already sent, then
 * the end of the channel; later sends fail.
 */
void
sit_channel_close (SitChannel *self)
{
  GQueue receivers = G_QUEUE_INIT;

  g_return_if_fail (SIT_IS_CHANNEL (self));

  g_mutex_lock (&self->lock);
  self->closed = TRUE;
  receivers = self->receivers;
  g_queue_init (&self->receivers);
  g_cond_broadcast (&self->changed);
  g_mutex_unlock (&self->lock);

  for (GList *l = receivers.head; l; l = l->next)
    channel_hand_over (l->data, NULL);
  g_queue_clear (&receivers);
}

guint
sit_channel_get_length (SitChannel *self)
{
  guint length;

  g_return_val_if_fail (SIT_IS_CHANNEL (self), 0);

  g_mutex_lock (&self->lock);
  length = self->items.length;
  g_mutex_unlock (&self->lock);

  return length;
}
