#include "config.h"

#include "sitglbufferprivate.h"

/* {{{ SitGLBuffer */

struct _SitGLBuffer
{
  SitGpuBuffer parent_instance;

  GLenum target;
  GLuint buffer_id;
  guchar *data;
};

G_DEFINE_TYPE (SitGLBuffer, sit_gl_buffer, SIT_TYPE_GPU_BUFFER)

static void
sit_gl_buffer_finalize (GObject *object)
{
  SitGLBuffer *self = SIT_GL_BUFFER (object);

  glDeleteBuffers (1, &self->buffer_id);

  G_OBJECT_CLASS (sit_gl_buffer_parent_class)->finalize (object);
}

static guchar *
sit_gl_buffer_map (SitGpuBuffer *buffer)
{
  SitGLBuffer *self = SIT_GL_BUFFER (buffer);

  return self->data;
}

static void
sit_gl_buffer_unmap (SitGpuBuffer *buffer,
                     gsize         used)
{
}

static void
sit_gl_buffer_class_init (SitGLBufferClass *klass)
{
  SitGpuBufferClass *buffer_class = SIT_GPU_BUFFER_CLASS (klass);
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  buffer_class->map = sit_gl_buffer_map;
  buffer_class->unmap = sit_gl_buffer_unmap;

  gobject_class->finalize = sit_gl_buffer_finalize;
}

static void
sit_gl_buffer_init (SitGLBuffer *self)
{
}

void
sit_gl_buffer_bind (SitGLBuffer *self)
{
  glBindBuffer (self->target, self->buffer_id);
}

void
sit_gl_buffer_bind_range (SitGLBuffer *self,
                          GLuint       index,
                          GLintptr     offset,
                          GLsizeiptr   size)
{
  glBindBufferRange (self->target,
                     index,
                     self->buffer_id,
                     offset,
                     size);
}

static void
sit_gl_buffer_setup (SitGLBuffer *self,
                     GLenum       target,
                     gsize        size)
{
  sit_gpu_buffer_setup (SIT_GPU_BUFFER (self), size);

  self->target = target;

  glGenBuffers (1, &self->buffer_id);
}

/* }}} */
/* {{{ SitGLMappedBuffer */

struct _SitGLMappedBuffer
{
  SitGLBuffer parent_instance;
};

G_DEFINE_TYPE (SitGLMappedBuffer, sit_gl_mapped_buffer, SIT_TYPE_GL_BUFFER)

static void
sit_gl_mapped_buffer_finalize (GObject *object)
{
  SitGLBuffer *self = SIT_GL_BUFFER (object);

  sit_gl_buffer_bind (self);
  glUnmapBuffer (self->target);

  G_OBJECT_CLASS (sit_gl_mapped_buffer_parent_class)->finalize (object);
}

static void
sit_gl_mapped_buffer_class_init (SitGLMappedBufferClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  gobject_class->finalize = sit_gl_mapped_buffer_finalize;
}

static void
sit_gl_mapped_buffer_init (SitGLMappedBuffer *self)
{
}

SitGpuBuffer *
sit_gl_mapped_buffer_new (GLenum target,
                          gsize  size)
{
  SitGLBuffer *self;

  self = g_object_new (SIT_TYPE_GL_MAPPED_BUFFER, NULL);

  sit_gl_buffer_setup (self, target, size);
  sit_gl_buffer_bind (self);

  glBufferStorage (target,
                   size,
                   NULL,
                   GL_MAP_READ_BIT | GL_MAP_WRITE_BIT | GL_MAP_PERSISTENT_BIT | GL_MAP_COHERENT_BIT);
  self->data = glMapBufferRange (target,
                                 0,
                                 size,
                                 GL_MAP_READ_BIT | GL_MAP_WRITE_BIT | GL_MAP_PERSISTENT_BIT | GL_MAP_COHERENT_BIT);

  return SIT_GPU_BUFFER (self);
}

/* }}} */
/* {{{ SitGLCopiedBuffer */

struct _SitGLCopiedBuffer
{
  SitGLBuffer parent_instance;
};

G_DEFINE_TYPE (SitGLCopiedBuffer, sit_gl_copied_buffer, SIT_TYPE_GL_BUFFER)

static void
sit_gl_copied_buffer_finalize (GObject *object)
{
  SitGLBuffer *self = SIT_GL_BUFFER (object);

  g_free (self->data);

  G_OBJECT_CLASS (sit_gl_copied_buffer_parent_class)->finalize (object);
}

static void
sit_gl_copied_buffer_unmap (SitGpuBuffer *buffer,
                            gsize         used)
{
  SitGLBuffer *self = SIT_GL_BUFFER (buffer);

  if (used == 0)
    return;

  sit_gl_buffer_bind (self);

  glBufferSubData (self->target, 0, used, self->data);
}

static void
sit_gl_copied_buffer_class_init (SitGLCopiedBufferClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);
  SitGpuBufferClass *buffer_class = SIT_GPU_BUFFER_CLASS (klass);

  gobject_class->finalize = sit_gl_copied_buffer_finalize;

  buffer_class->unmap = sit_gl_copied_buffer_unmap;
}

static void
sit_gl_copied_buffer_init (SitGLCopiedBuffer *self)
{
}

SitGpuBuffer *
sit_gl_copied_buffer_new (GLenum target,
                          gsize  size)
{
  SitGLBuffer *self;

  self = g_object_new (SIT_TYPE_GL_COPIED_BUFFER, NULL);

  sit_gl_buffer_setup (self, target, size);
  sit_gl_buffer_bind (self);

  glBufferData (target, size, NULL, GL_STATIC_DRAW);
  self->data = malloc (size);

  return SIT_GPU_BUFFER (self);
}

/* }}} */
