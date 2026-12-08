/* List Box/Complex
 *
 * SitListBox allows lists with complicated layouts, using
 * regular widgets supporting sorting and filtering.
 */

#include <sit/sit.h>
#include <stdlib.h>
#include <string.h>

static SitTexture *avatar_texture_other;
static SitWidget *window = NULL;

#define SIT_TYPE_MESSAGE		  (sit_message_get_type ())
#define SIT_MESSAGE(message)		  (G_TYPE_CHECK_INSTANCE_CAST ((message), SIT_TYPE_MESSAGE, SitMessage))
#define SIT_MESSAGE_CLASS(klass)		  (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_MESSAGE, SitMessageClass))
#define SIT_IS_MESSAGE(message)		  (G_TYPE_CHECK_INSTANCE_TYPE ((message), SIT_TYPE_MESSAGE))
#define SIT_IS_MESSAGE_CLASS(klass)	  (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_MESSAGE))
#define SIT_MESSAGE_GET_CLASS(obj)         (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_MESSAGE, SitMessageClass))

#define SIT_TYPE_MESSAGE_ROW		  (sit_message_row_get_type ())
#define SIT_MESSAGE_ROW(message_row)		  (G_TYPE_CHECK_INSTANCE_CAST ((message_row), SIT_TYPE_MESSAGE_ROW, SitMessageRow))
#define SIT_MESSAGE_ROW_CLASS(klass)		  (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_MESSAGE_ROW, SitMessageRowClass))
#define SIT_IS_MESSAGE_ROW(message_row)		  (G_TYPE_CHECK_INSTANCE_TYPE ((message_row), SIT_TYPE_MESSAGE_ROW))
#define SIT_IS_MESSAGE_ROW_CLASS(klass)	  (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_MESSAGE_ROW))
#define SIT_MESSAGE_ROW_GET_CLASS(obj)         (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_MESSAGE_ROW, SitMessageRowClass))

typedef struct _SitMessage   SitMessage;
typedef struct _SitMessageClass  SitMessageClass;
typedef struct _SitMessageRow   SitMessageRow;
typedef struct _SitMessageRowClass  SitMessageRowClass;
typedef struct _SitMessageRowPrivate  SitMessageRowPrivate;


struct _SitMessage
{
  GObject parent;

  guint id;
  char *sender_name;
  char *sender_nick;
  char *message;
  gint64 time;
  guint reply_to;
  char *resent_by;
  int n_favorites;
  int n_reshares;
};

struct _SitMessageClass
{
  GObjectClass parent_class;
};

struct _SitMessageRow
{
  SitListBoxRow parent;

  SitMessageRowPrivate *priv;
};

struct _SitMessageRowClass
{
  SitListBoxRowClass parent_class;
};

struct _SitMessageRowPrivate
{
  SitMessage *message;
  SitRevealer *details_revealer;
  SitImage *avatar_image;
  SitWidget *extra_buttons_box;
  SitLabel *content_label;
  SitLabel *source_name;
  SitLabel *source_nick;
  SitLabel *short_time_label;
  SitLabel *detailed_time_label;
  SitBox *resent_box;
  SitLinkButton *resent_by_button;
  SitLabel *n_favorites_label;
  SitLabel *n_reshares_label;
  SitButton *expand_button;
};

GType      sit_message_get_type  (void) G_GNUC_CONST;
GType      sit_message_row_get_type  (void) G_GNUC_CONST;

G_DEFINE_TYPE (SitMessage, sit_message, G_TYPE_OBJECT);

static void
sit_message_finalize (GObject *obj)
{
  SitMessage *msg = SIT_MESSAGE (obj);

  g_free (msg->sender_name);
  g_free (msg->sender_nick);
  g_free (msg->message);
  g_free (msg->resent_by);

  G_OBJECT_CLASS (sit_message_parent_class)->finalize (obj);
}
static void
sit_message_class_init (SitMessageClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  object_class->finalize = sit_message_finalize;
}

static void
sit_message_init (SitMessage *msg)
{
}

static void
sit_message_parse (SitMessage *msg, const char *str)
{
  char **strv;
  int i;

  strv = g_strsplit (str, "|", 0);

  i = 0;
  msg->id = strtol (strv[i++], NULL, 10);
  msg->sender_name = g_strdup (strv[i++]);
  msg->sender_nick = g_strdup (strv[i++]);
  msg->message = g_strdup (strv[i++]);
  msg->time = strtol (strv[i++], NULL, 10);
  if (strv[i])
    {
      msg->reply_to = strtol (strv[i++], NULL, 10);
      if (strv[i])
        {
          if (*strv[i])
            msg->resent_by = g_strdup (strv[i]);
          i++;
          if (strv[i])
            {
              msg->n_favorites = strtol (strv[i++], NULL, 10);
              if (strv[i])
                {
                  msg->n_reshares = strtol (strv[i++], NULL, 10);
                }

            }
        }
    }

  g_strfreev (strv);
}

static SitMessage *
sit_message_new (const char *str)
{
  SitMessage *msg;
  msg = g_object_new (sit_message_get_type (), NULL);
  sit_message_parse (msg, str);
  return msg;
}

G_DEFINE_TYPE_WITH_PRIVATE (SitMessageRow, sit_message_row, SIT_TYPE_LIST_BOX_ROW);


static void
sit_message_row_update (SitMessageRow *row)
{
  SitMessageRowPrivate *priv = row->priv;
  GDateTime *t;
  char *s;

  sit_label_set_text (priv->source_name, priv->message->sender_name);
  sit_label_set_text (priv->source_nick, priv->message->sender_nick);
  sit_label_set_text (priv->content_label, priv->message->message);
  t = g_date_time_new_from_unix_utc (priv->message->time);
  s = g_date_time_format (t, "%e %b %y");
  sit_label_set_text (priv->short_time_label, s);
  g_free (s);
  s = g_date_time_format (t, "%X - %e %b %Y");
  sit_label_set_text (priv->detailed_time_label, s);
  g_free (s);
  g_date_time_unref (t);

  sit_widget_set_visible (SIT_WIDGET(priv->n_favorites_label),
                          priv->message->n_favorites != 0);
  s = g_strdup_printf ("<b>%d</b>\nFavorites", priv->message->n_favorites);
  sit_label_set_markup (priv->n_favorites_label, s);
  g_free (s);

  sit_widget_set_visible (SIT_WIDGET(priv->n_reshares_label),
                          priv->message->n_reshares != 0);
  s = g_strdup_printf ("<b>%d</b>\nReshares", priv->message->n_reshares);
  sit_label_set_markup (priv->n_reshares_label, s);
  g_free (s);

  sit_widget_set_visible (SIT_WIDGET (priv->resent_box), priv->message->resent_by != NULL);
  if (priv->message->resent_by)
    sit_button_set_label (SIT_BUTTON (priv->resent_by_button), priv->message->resent_by);

  if (strcmp (priv->message->sender_nick, "SITtoolkit") == 0)
    sit_image_set_from_icon_name (priv->avatar_image, "org.sinty.sit.Demo4");
  else
    sit_image_set_from_paintable (priv->avatar_image, SIT_PAINTABLE (avatar_texture_other));

}

static void
sit_message_row_expand (SitMessageRow *row)
{
  SitMessageRowPrivate *priv = row->priv;
  gboolean expand;

  expand = !sit_revealer_get_reveal_child (priv->details_revealer);

  sit_revealer_set_reveal_child (priv->details_revealer, expand);
  if (expand)
    sit_button_set_label (priv->expand_button, "Hide");
  else
    sit_button_set_label (priv->expand_button, "Expand");
}

static void
expand_clicked (SitMessageRow *row,
                SitButton *button)
{
  sit_message_row_expand (row);
}

static void
reshare_clicked (SitMessageRow *row,
                 SitButton *button)
{
  SitMessageRowPrivate *priv = row->priv;

  priv->message->n_reshares++;
  sit_message_row_update (row);
}

static void
favorite_clicked (SitMessageRow *row,
                  SitButton *button)
{
  SitMessageRowPrivate *priv = row->priv;

  priv->message->n_favorites++;
  sit_message_row_update (row);
}

static void
sit_message_row_state_flags_changed (SitWidget    *widget,
                                     SitStateFlags previous_state_flags)
{
  SitMessageRowPrivate *priv = SIT_MESSAGE_ROW (widget)->priv;
  SitStateFlags flags;
  gboolean visible;

  flags = sit_widget_get_state_flags (widget);

  visible = flags & (SIT_STATE_FLAG_PRELIGHT | SIT_STATE_FLAG_SELECTED) ? TRUE : FALSE;
  sit_widget_set_visible (priv->extra_buttons_box, visible);

  SIT_WIDGET_CLASS (sit_message_row_parent_class)->state_flags_changed (widget, previous_state_flags);
}

static void
sit_message_row_dispose (GObject *obj)
{
  sit_widget_dispose_template (SIT_WIDGET (obj), SIT_TYPE_MESSAGE_ROW);
  G_OBJECT_CLASS (sit_message_row_parent_class)->dispose (obj);
}

static void
sit_message_row_finalize (GObject *obj)
{
  SitMessageRowPrivate *priv = SIT_MESSAGE_ROW (obj)->priv;
  g_object_unref (priv->message);
  G_OBJECT_CLASS (sit_message_row_parent_class)->finalize (obj);
}

static void
sit_message_row_class_init (SitMessageRowClass *klass)
{
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->dispose = sit_message_row_dispose;
  object_class->finalize = sit_message_row_finalize;

  sit_widget_class_set_template_from_resource (widget_class, "/listbox/listbox.ui");
  sit_widget_class_bind_template_child_private (widget_class, SitMessageRow, content_label);
  sit_widget_class_bind_template_child_private (widget_class, SitMessageRow, source_name);
  sit_widget_class_bind_template_child_private (widget_class, SitMessageRow, source_nick);
  sit_widget_class_bind_template_child_private (widget_class, SitMessageRow, short_time_label);
  sit_widget_class_bind_template_child_private (widget_class, SitMessageRow, detailed_time_label);
  sit_widget_class_bind_template_child_private (widget_class, SitMessageRow, extra_buttons_box);
  sit_widget_class_bind_template_child_private (widget_class, SitMessageRow, details_revealer);
  sit_widget_class_bind_template_child_private (widget_class, SitMessageRow, avatar_image);
  sit_widget_class_bind_template_child_private (widget_class, SitMessageRow, resent_box);
  sit_widget_class_bind_template_child_private (widget_class, SitMessageRow, resent_by_button);
  sit_widget_class_bind_template_child_private (widget_class, SitMessageRow, n_reshares_label);
  sit_widget_class_bind_template_child_private (widget_class, SitMessageRow, n_favorites_label);
  sit_widget_class_bind_template_child_private (widget_class, SitMessageRow, expand_button);
  sit_widget_class_bind_template_callback (widget_class, expand_clicked);
  sit_widget_class_bind_template_callback (widget_class, reshare_clicked);
  sit_widget_class_bind_template_callback (widget_class, favorite_clicked);

  widget_class->state_flags_changed = sit_message_row_state_flags_changed;
}

static void
sit_message_row_init (SitMessageRow *row)
{
  row->priv = sit_message_row_get_instance_private (row);

  sit_widget_init_template (SIT_WIDGET (row));
}

static SitMessageRow *
sit_message_row_new (SitMessage *message)
{
  SitMessageRow *row;

  row = g_object_new (sit_message_row_get_type (), NULL);
  row->priv->message = message;
  sit_message_row_update (row);

  return row;
}

static int
sit_message_row_sort (SitMessageRow *a, SitMessageRow *b, gpointer data)
{
  return b->priv->message->time - a->priv->message->time;
}

static void
row_activated (SitListBox *listbox, SitListBoxRow *row)
{
  sit_message_row_expand (SIT_MESSAGE_ROW (row));
}

SitWidget *
do_listbox (SitWidget *do_widget)
{
  SitWidget *scrolled, *listbox, *vbox, *label;
  SitMessage *message;
  SitMessageRow *row;
  GBytes *data;
  char **lines;
  int i;

  if (!window)
    {
      avatar_texture_other = sit_texture_new_from_resource ("/listbox/apple-red.png");

      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      sit_window_set_title (SIT_WINDOW (window), "List Box — Complex");
      sit_window_set_default_size (SIT_WINDOW (window), 400, 600);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 12);
      sit_window_set_child (SIT_WINDOW (window), vbox);
      label = sit_label_new ("Messages from SIT and friends");
      sit_box_append (SIT_BOX (vbox), label);
      scrolled = sit_scrolled_window_new ();
      sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (scrolled), SIT_POLICY_NEVER, SIT_POLICY_AUTOMATIC);
      sit_widget_set_vexpand (scrolled, TRUE);
      sit_box_append (SIT_BOX (vbox), scrolled);
      listbox = sit_list_box_new ();
      sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (scrolled), listbox);

      sit_list_box_set_sort_func (SIT_LIST_BOX (listbox), (SitListBoxSortFunc)sit_message_row_sort, listbox, NULL);
      sit_list_box_set_activate_on_single_click (SIT_LIST_BOX (listbox), FALSE);
      g_signal_connect (listbox, "row-activated", G_CALLBACK (row_activated), NULL);

      data = g_resources_lookup_data ("/listbox/messages.txt", 0, NULL);
      lines = g_strsplit (g_bytes_get_data (data, NULL), "\n", 0);

      for (i = 0; lines[i] != NULL && *lines[i]; i++)
        {
          message = sit_message_new (lines[i]);
          row = sit_message_row_new (message);
          sit_list_box_insert (SIT_LIST_BOX (listbox), SIT_WIDGET (row), -1);
        }

      g_strfreev (lines);
      g_bytes_unref (data);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
