/* SIT - The GIMP Drawing Kit
 *
 * Copyright (C) 2017 Benjamin Otte <otte@gnome.org>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#include "config.h"

#include "sitpipeiostreamprivate.h"

#include <string.h>

/* PIPE */

typedef enum {
  SIT_IO_PIPE_EMPTY,
  SIT_IO_PIPE_INPUT_BUFFER,
  SIT_IO_PIPE_OUTPUT_BUFFER
} SitIOPipeState;

typedef struct _SitIOPipe SitIOPipe;

struct _SitIOPipe
{
  int ref_count;

  GMutex mutex;
  GCond cond;
  guchar *buffer;
  gsize size;
  guint state : 2; /* SitIOPipeState */
  guint input_closed : 1;
  guint output_closed : 1;
};

static SitIOPipe *
sit_io_pipe_new (void)
{
  SitIOPipe *pipe;

  pipe = g_new0 (SitIOPipe, 1);
  pipe->ref_count = 1;

  g_mutex_init (&pipe->mutex);
  g_cond_init (&pipe->cond);

  return pipe;
}

static SitIOPipe *
sit_io_pipe_ref (SitIOPipe *pipe)
{
  g_atomic_int_inc (&pipe->ref_count);

  return pipe;
}

static void
sit_io_pipe_unref (SitIOPipe *pipe)
{
  if (!g_atomic_int_dec_and_test (&pipe->ref_count))
    return;

  g_cond_clear (&pipe->cond);
  g_mutex_clear (&pipe->mutex);

  g_free (pipe);
}

static void
sit_io_pipe_lock (SitIOPipe *pipe)
{
  g_mutex_lock (&pipe->mutex);
}

static void
sit_io_pipe_unlock (SitIOPipe *pipe)
{
  g_mutex_unlock (&pipe->mutex);
}

/* INPUT STREAM */

#define SIT_TYPE_PIPE_INPUT_STREAM            (sit_pipe_input_stream_get_type ())
#define SIT_PIPE_INPUT_STREAM(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_PIPE_INPUT_STREAM, SitPipeInputStream))
#define SIT_IS_PIPE_INPUT_STREAM(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_PIPE_INPUT_STREAM))
#define SIT_PIPE_INPUT_STREAM_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_PIPE_INPUT_STREAM, SitPipeInputStreamClass))
#define SIT_IS_PIPE_INPUT_STREAM_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_PIPE_INPUT_STREAM))
#define SIT_PIPE_INPUT_STREAM_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_PIPE_INPUT_STREAM, SitPipeInputStreamClass))

typedef struct _SitPipeInputStream SitPipeInputStream;
typedef struct _SitPipeInputStreamClass SitPipeInputStreamClass;

struct _SitPipeInputStream
{
  GInputStream parent;

  SitIOPipe *pipe;
};

struct _SitPipeInputStreamClass
{
  GInputStreamClass parent_class;
};

GType sit_pipe_input_stream_get_type (void) G_GNUC_CONST;

G_DEFINE_TYPE (SitPipeInputStream, sit_pipe_input_stream, G_TYPE_INPUT_STREAM)

static void
sit_pipe_input_stream_finalize (GObject *object)
{
  SitPipeInputStream *pipe = SIT_PIPE_INPUT_STREAM (object);

  g_clear_pointer (&pipe->pipe, sit_io_pipe_unref);

  G_OBJECT_CLASS (sit_pipe_input_stream_parent_class)->finalize (object);
}

static gssize
sit_pipe_input_stream_read (GInputStream  *stream,
                            void          *buffer,
                            gsize          count,
                            GCancellable  *cancellable,
                            GError       **error)
{
  SitPipeInputStream *pipe_stream = SIT_PIPE_INPUT_STREAM (stream);
  SitIOPipe *pipe = pipe_stream->pipe;
  gsize amount;

  sit_io_pipe_lock (pipe);

  switch (pipe->state)
  {
    case SIT_IO_PIPE_EMPTY:
      if (pipe->output_closed)
        {
          amount = 0;
          break;
        }
      pipe->buffer = buffer;
      pipe->size = count;
      pipe->state = SIT_IO_PIPE_INPUT_BUFFER;
      do
        g_cond_wait (&pipe->cond, &pipe->mutex);
      while (pipe->size == count && 
             pipe->state == SIT_IO_PIPE_INPUT_BUFFER &&
             !pipe->output_closed);
      if (pipe->state == SIT_IO_PIPE_INPUT_BUFFER)
        {
          amount = count - pipe->size;
          pipe->state = SIT_IO_PIPE_EMPTY;
          pipe->size = 0;
        }
      else
        {
          amount = count;
        }
      break;

    case SIT_IO_PIPE_OUTPUT_BUFFER:
      amount = MIN (count, pipe->size);
      
      memcpy (buffer, pipe->buffer, amount);
      pipe->size -= amount;

      if (pipe->size == 0)
        pipe->state = SIT_IO_PIPE_EMPTY;
      else
        pipe->buffer += amount;
      break;

    case SIT_IO_PIPE_INPUT_BUFFER:
    default:
      g_assert_not_reached ();
      amount = 0;
      break;
  }
    
  g_cond_broadcast (&pipe->cond);
  sit_io_pipe_unlock (pipe);

  return amount;
}

static gboolean
sit_pipe_input_stream_close (GInputStream  *stream,
                             GCancellable  *cancellable,
                             GError       **error)
{
  SitPipeInputStream *pipe_stream = SIT_PIPE_INPUT_STREAM (stream);
  SitIOPipe *pipe = pipe_stream->pipe;

  sit_io_pipe_lock (pipe);

  pipe->input_closed = TRUE;
  g_cond_broadcast (&pipe->cond);
    
  sit_io_pipe_unlock (pipe);

  return TRUE;
}

static void
sit_pipe_input_stream_class_init (SitPipeInputStreamClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  GInputStreamClass *input_stream_class = G_INPUT_STREAM_CLASS (class);

  object_class->finalize = sit_pipe_input_stream_finalize;

  input_stream_class->read_fn = sit_pipe_input_stream_read;
  input_stream_class->close_fn = sit_pipe_input_stream_close;
}

static void
sit_pipe_input_stream_init (SitPipeInputStream *pipe)
{
}

/* OUTPUT STREAM */

#define SIT_TYPE_PIPE_OUTPUT_STREAM            (sit_pipe_output_stream_get_type ())
#define SIT_PIPE_OUTPUT_STREAM(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_PIPE_OUTPUT_STREAM, SitPipeOutputStream))
#define SIT_IS_PIPE_OUTPUT_STREAM(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_PIPE_OUTPUT_STREAM))
#define SIT_PIPE_OUTPUT_STREAM_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_PIPE_OUTPUT_STREAM, SitPipeOutputStreamClass))
#define SIT_IS_PIPE_OUTPUT_STREAM_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_PIPE_OUTPUT_STREAM))
#define SIT_PIPE_OUTPUT_STREAM_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_PIPE_OUTPUT_STREAM, SitPipeOutputStreamClass))

typedef struct _SitPipeOutputStream SitPipeOutputStream;
typedef struct _SitPipeOutputStreamClass SitPipeOutputStreamClass;

struct _SitPipeOutputStream
{
  GOutputStream parent;

  SitIOPipe *pipe;
};

struct _SitPipeOutputStreamClass
{
  GOutputStreamClass parent_class;
};

GType sit_pipe_output_stream_get_type (void) G_GNUC_CONST;

G_DEFINE_TYPE (SitPipeOutputStream, sit_pipe_output_stream, G_TYPE_OUTPUT_STREAM)

static void
sit_pipe_output_stream_finalize (GObject *object)
{
  SitPipeOutputStream *pipe = SIT_PIPE_OUTPUT_STREAM (object);

  g_clear_pointer (&pipe->pipe, sit_io_pipe_unref);

  G_OBJECT_CLASS (sit_pipe_output_stream_parent_class)->finalize (object);
}

static gssize
sit_pipe_output_stream_write (GOutputStream  *stream,
                              const void     *buffer,
                              gsize           count,
                              GCancellable   *cancellable,
                              GError        **error)
{
  SitPipeOutputStream *pipe_stream = SIT_PIPE_OUTPUT_STREAM (stream);
  SitIOPipe *pipe = pipe_stream->pipe;
  gsize amount;

  sit_io_pipe_lock (pipe);

  switch (pipe->state)
  {
    case SIT_IO_PIPE_EMPTY:
      pipe->buffer = (void *) buffer;
      pipe->size = count;
      pipe->state = SIT_IO_PIPE_OUTPUT_BUFFER;
      while (pipe->size == count && 
             pipe->state == SIT_IO_PIPE_OUTPUT_BUFFER &&
             !pipe->input_closed)
        g_cond_wait (&pipe->cond, &pipe->mutex);
      if (pipe->state == SIT_IO_PIPE_OUTPUT_BUFFER)
        {
          amount = count - pipe->size;
          pipe->state = SIT_IO_PIPE_EMPTY;
          pipe->size = 0;
          if (pipe->input_closed && amount == 0)
            amount = count;
        }
      else
        {
          amount = count;
        }
      break;

    case SIT_IO_PIPE_INPUT_BUFFER:
      amount = MIN (count, pipe->size);
      
      memcpy (pipe->buffer, buffer, amount);
      pipe->size -= amount;

      if (pipe->size == 0)
        pipe->state = SIT_IO_PIPE_EMPTY;
      else
        pipe->buffer += amount;
      break;

    case SIT_IO_PIPE_OUTPUT_BUFFER:
    default:
      g_assert_not_reached ();
      amount = 0;
      break;
  }
    
  g_cond_broadcast (&pipe->cond);
  sit_io_pipe_unlock (pipe);

  return amount;
}

static gboolean
sit_pipe_output_stream_close (GOutputStream  *stream,
                              GCancellable  *cancellable,
                              GError       **error)
{
  SitPipeOutputStream *pipe_stream = SIT_PIPE_OUTPUT_STREAM (stream);
  SitIOPipe *pipe = pipe_stream->pipe;

  sit_io_pipe_lock (pipe);

  pipe->output_closed = TRUE;
    
  g_cond_broadcast (&pipe->cond);
  sit_io_pipe_unlock (pipe);

  return TRUE;
}

static void
sit_pipe_output_stream_class_init (SitPipeOutputStreamClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  GOutputStreamClass *output_stream_class = G_OUTPUT_STREAM_CLASS (class);

  object_class->finalize = sit_pipe_output_stream_finalize;

  output_stream_class->write_fn = sit_pipe_output_stream_write;
  output_stream_class->close_fn = sit_pipe_output_stream_close;
}

static void
sit_pipe_output_stream_init (SitPipeOutputStream *pipe)
{
}

/* IOSTREAM */

#define SIT_TYPE_PIPE_IO_STREAM            (sit_pipe_io_stream_get_type ())
#define SIT_PIPE_IO_STREAM(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_PIPE_IO_STREAM, SitPipeIOStream))
#define SIT_IS_PIPE_IO_STREAM(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_PIPE_IO_STREAM))
#define SIT_PIPE_IO_STREAM_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_PIPE_IO_STREAM, SitPipeIOStreamClass))
#define SIT_IS_PIPE_IO_STREAM_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_PIPE_IO_STREAM))
#define SIT_PIPE_IO_STREAM_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_PIPE_IO_STREAM, SitPipeIOStreamClass))

typedef struct _SitPipeIOStream SitPipeIOStream;
typedef struct _SitPipeIOStreamClass SitPipeIOStreamClass;

struct _SitPipeIOStream
{
  GIOStream parent;

  GInputStream *input_stream;
  GOutputStream *output_stream;
  SitIOPipe *pipe;
};

struct _SitPipeIOStreamClass
{
  GIOStreamClass parent_class;
};

GType sit_pipe_io_stream_get_type (void) G_GNUC_CONST;

G_DEFINE_TYPE (SitPipeIOStream, sit_pipe_io_stream, G_TYPE_IO_STREAM)

static void
sit_pipe_io_stream_finalize (GObject *object)
{
  SitPipeIOStream *pipe = SIT_PIPE_IO_STREAM (object);

  g_clear_object (&pipe->input_stream);
  g_clear_object (&pipe->output_stream);
  g_clear_pointer (&pipe->pipe, sit_io_pipe_unref);

  G_OBJECT_CLASS (sit_pipe_io_stream_parent_class)->finalize (object);
}

static GInputStream *
sit_pipe_io_stream_get_input_stream (GIOStream *stream)
{
  SitPipeIOStream *pipe = SIT_PIPE_IO_STREAM (stream);

  return pipe->input_stream;
}

static GOutputStream *
sit_pipe_io_stream_get_output_stream (GIOStream *stream)
{
  SitPipeIOStream *pipe = SIT_PIPE_IO_STREAM (stream);

  return pipe->output_stream;
}

static gboolean
sit_pipe_io_stream_close (GIOStream     *stream,
                          GCancellable  *cancellable,
                          GError       **error)
{
  /* overwrite so we don't close the 2 streams */
  return TRUE;
}

static void
sit_pipe_io_stream_class_init (SitPipeIOStreamClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  GIOStreamClass *io_class = G_IO_STREAM_CLASS (class);

  object_class->finalize = sit_pipe_io_stream_finalize;

  io_class->get_input_stream = sit_pipe_io_stream_get_input_stream;
  io_class->get_output_stream = sit_pipe_io_stream_get_output_stream;
  io_class->close_fn = sit_pipe_io_stream_close;
}

static void
sit_pipe_io_stream_init (SitPipeIOStream *pipe)
{
  pipe->pipe = sit_io_pipe_new ();

  pipe->input_stream = g_object_new (SIT_TYPE_PIPE_INPUT_STREAM, NULL);
  SIT_PIPE_INPUT_STREAM (pipe->input_stream)->pipe = sit_io_pipe_ref (pipe->pipe);

  pipe->output_stream = g_object_new (SIT_TYPE_PIPE_OUTPUT_STREAM, NULL);
  SIT_PIPE_OUTPUT_STREAM (pipe->output_stream)->pipe = sit_io_pipe_ref (pipe->pipe);
}

/**
 * sit_pipe_io_stream_new:
 *
 * Creates a `GIOStream` whose input- and output-stream behave like a pipe.
 *
 * Data written into the output stream becomes available for reading on
 * the input stream.
 *
 * Note that this is data transfer in the opposite direction to
 * g_output_stream_splice().
 *
 * Returns: a new `GIOStream`
 */
GIOStream *
sit_pipe_io_stream_new (void)
{
  return g_object_new (SIT_TYPE_PIPE_IO_STREAM, NULL);
}
