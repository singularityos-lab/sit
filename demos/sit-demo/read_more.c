/* Read More
 * #Keywords: SitInscription
 *
 * A simple implementation of a widget that can either
 * display a lot of text or just the first few lines with a
 * "Read More" button.
 */

#include <sit/sit.h>

#define READ_TYPE_MORE (read_more_get_type ())
G_DECLARE_FINAL_TYPE(ReadMore, read_more, READ, MORE, SitWidget)

struct _ReadMore {
  SitWidget parent_instance;
 
  SitWidget *label;
  SitWidget *inscription;
  SitWidget *box;
  gboolean show_more;
};

G_DEFINE_TYPE (ReadMore, read_more, SIT_TYPE_WIDGET)

static SitSizeRequestMode
read_more_get_request_mode (SitWidget *widget)
{
  return SIT_SIZE_REQUEST_HEIGHT_FOR_WIDTH;
}

static void
read_more_measure (SitWidget      *widget,
                   SitOrientation  orientation,
                   int             for_size,
                   int            *minimum,
                   int            *natural,
                   int            *minimum_baseline,
                   int            *natural_baseline)
{
  ReadMore *self = READ_MORE (widget);
  int label_min, label_nat, label_min_baseline, label_nat_baseline;
  int box_min, box_nat, box_min_baseline, box_nat_baseline;
  int min_check;

  if (self->show_more)
    min_check = G_MAXINT;
  else if (for_size >= 0)
    sit_widget_measure (self->box, 1 - orientation, -1, &min_check, NULL, NULL, NULL);
  else
    min_check = -1;

  if (min_check > for_size)
    {
      sit_widget_measure (self->label,
                          orientation,
                          for_size,
                          minimum, natural,
                          minimum_baseline, natural_baseline);
      return;
    }

  else if (for_size >= 0)
    sit_widget_measure (self->label, 1 - orientation, -1, &min_check, NULL, NULL, NULL);
  else
    min_check = -1;

  if (min_check > for_size)
    {
      sit_widget_measure (self->box,
                          orientation,
                          for_size,
                          minimum, natural,
                          minimum_baseline, natural_baseline);
      return;
    }

  sit_widget_measure (self->label,
                      orientation,
                      for_size,
                      &label_min, &label_nat,
                      &label_min_baseline, &label_nat_baseline);
  sit_widget_measure (self->box,
                      orientation,
                      for_size,
                      &box_min, &box_nat,
                      &box_min_baseline, &box_nat_baseline);

  *minimum = MIN (label_min, box_min);
  *natural = MIN (label_nat, box_nat);

  /* FIXME: Figure out baselines! */
}

static void
read_more_allocate (SitWidget *widget,
                    int        width,
                    int        height,
                    int        baseline)
{
  ReadMore *self = READ_MORE (widget);
  gboolean show_more;

  if (self->show_more)
    {
      show_more = TRUE;
    }
  else
    {
      int needed;

      /* check to see if we have enough space to show all text */
      sit_widget_measure (self->label,
                          SIT_ORIENTATION_VERTICAL,
                          width,
                          &needed, NULL, NULL, NULL);

      show_more = needed <= height;
    }

  sit_widget_set_child_visible (self->label, show_more);
  sit_widget_set_child_visible (self->box, !show_more);

  if (show_more)
    sit_widget_size_allocate (self->label, &(SitAllocation) { 0, 0, width, height }, baseline);
  else
    sit_widget_size_allocate (self->box, &(SitAllocation) { 0, 0, width, height }, baseline);
}

static void
read_more_dispose (GObject *object)
{
  ReadMore *self = READ_MORE (object);

  g_clear_pointer (&self->label, sit_widget_unparent);
  g_clear_pointer (&self->box, sit_widget_unparent);

  G_OBJECT_CLASS (read_more_parent_class)->dispose (object);
}

static void
read_more_class_init (ReadMoreClass *klass)
{
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  widget_class->get_request_mode = read_more_get_request_mode;
  widget_class->measure = read_more_measure;
  widget_class->size_allocate = read_more_allocate;

  object_class->dispose = read_more_dispose;
}

static void
read_more_clicked (SitButton *button,
                   ReadMore  *self)
{
  self->show_more = TRUE;
  sit_widget_queue_resize (SIT_WIDGET (self));
}

static void
read_more_init (ReadMore *self)
{
  SitWidget *button;

  self->label = sit_label_new (NULL);
  sit_label_set_xalign (SIT_LABEL (self->label), 0.0);
  sit_label_set_yalign (SIT_LABEL (self->label), 0.0);
  sit_label_set_wrap (SIT_LABEL (self->label), TRUE);
  sit_label_set_width_chars (SIT_LABEL (self->label), 3);
  sit_label_set_max_width_chars (SIT_LABEL (self->label), 30);
  sit_widget_set_parent (self->label, SIT_WIDGET (self));

  self->box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_widget_set_vexpand (self->box, FALSE);
  sit_widget_set_parent (self->box, SIT_WIDGET (self));

  self->inscription = sit_inscription_new (NULL);
  sit_inscription_set_xalign (SIT_INSCRIPTION (self->inscription), 0.0);
  sit_inscription_set_yalign (SIT_INSCRIPTION (self->inscription), 0.0);
  sit_inscription_set_min_lines (SIT_INSCRIPTION (self->inscription), 3);
  sit_inscription_set_nat_chars (SIT_INSCRIPTION (self->inscription), 30);
  sit_widget_set_vexpand (self->inscription, TRUE);
  sit_box_append (SIT_BOX (self->box), self->inscription);
  
  button = sit_button_new_with_label ("Read More");
  g_signal_connect (button, "clicked", G_CALLBACK (read_more_clicked), self);
  sit_box_append (SIT_BOX (self->box), button);
}

static void
read_more_set_text (ReadMore   *self,
                    const char *text)
{
  sit_label_set_label (SIT_LABEL (self->label), text);
  sit_inscription_set_text (SIT_INSCRIPTION (self->inscription), text);
}

static SitWidget *
read_more_new (const char *text)
{
  ReadMore *self = g_object_new (READ_TYPE_MORE, NULL);

  read_more_set_text (self, text);

  return SIT_WIDGET (self);
}

SitWidget *
do_read_more (SitWidget *do_widget)
{
  static SitWidget *window = NULL;

  if (!window)
    {
      SitWidget *readmore;

      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      sit_window_set_title (SIT_WINDOW (window), "Read More");
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      readmore = read_more_new (
"I'd just like to interject for a moment. What you're referring to as Linux, is in fact, GNU/Linux, or as I've recently taken to calling it, GNU plus Linux. Linux is not an operating system unto itself, but rather another free component of a fully functioning GNU system made useful by the GNU corelibs, shell utilities and vital system components comprising a full OS as defined by POSIX.\n"
"\n"
"Many computer users run a modified version of the GNU system every day, without realizing it. Through a peculiar turn of events, the version of GNU which is widely used today is often called \"Linux\", and many of its users are not aware that it is basically the GNU system, developed by the GNU Project.\n"
"\n"
"There really is a Linux, and these people are using it, but it is just a part of the system they use. Linux is the kernel: the program in the system that allocates the machine's resources to the other programs that you run. The kernel is an essential part of an operating system, but useless by itself; it can only function in the context of a complete operating system. Linux is normally used in combination with the GNU operating system: the whole system is basically GNU with Linux added, or GNU/Linux. All the so-called \"Linux\" distributions are really distributions of GNU/Linux.");
      sit_window_set_child (SIT_WINDOW (window), readmore);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
