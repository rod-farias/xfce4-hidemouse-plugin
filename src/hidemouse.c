/*
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 Rodrigo Farías
 *
 * hidemouse - Xfce panel plugin to hide and show the mouse cursor.
 *
 * It calls XFixesHideCursor on the root window, which hides the cursor on the
 * whole screen for as long as the X connection that requested it stays open.
 * Since the plugin lives inside the panel process, the X server automatically
 * shows the cursor again if the panel exits or crashes.
 *
 * Remote control (for keyboard shortcuts):
 *   xfce4-panel --plugin-event=hidemouse:toggle:bool:true
 *   xfce4-panel --plugin-event=hidemouse:hide:bool:true
 *   xfce4-panel --plugin-event=hidemouse:show:bool:true
 */

#include <glib/gi18n-lib.h>
#include <gtk/gtk.h>
#include <gdk/gdkx.h>
#include <libxfce4panel/libxfce4panel.h>
#include <X11/extensions/Xfixes.h>

#define ICON_VISIBLE "hidemouse-visible-symbolic"
#define ICON_HIDDEN  "hidemouse-hidden-symbolic"

typedef struct
{
  XfcePanelPlugin *plugin;
  GtkWidget       *button;
  GtkWidget       *image;
  Display         *xdisplay;
  Window           root;
  gboolean         available;
  gboolean         hidden;
} HideMouse;

static void
hidemouse_update_ui (HideMouse *hm)
{
  gtk_image_set_from_icon_name (GTK_IMAGE (hm->image),
                                hm->hidden ? ICON_HIDDEN : ICON_VISIBLE,
                                GTK_ICON_SIZE_BUTTON);
  gtk_image_set_pixel_size (GTK_IMAGE (hm->image),
                            xfce_panel_plugin_get_icon_size (hm->plugin));

  if (!hm->available)
    gtk_widget_set_tooltip_text (hm->button,
                                 _("Unavailable: requires X11 with XFixes 4 or later"));
  else if (hm->hidden)
    gtk_widget_set_tooltip_text (hm->button, _("Cursor hidden\nClick or tap to show it"));
  else
    gtk_widget_set_tooltip_text (hm->button, _("Cursor visible\nClick or tap to hide it"));

  g_object_set_data (G_OBJECT (hm->button), "hidemouse-syncing", GINT_TO_POINTER (TRUE));
  gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (hm->button), hm->hidden);
  g_object_set_data (G_OBJECT (hm->button), "hidemouse-syncing", NULL);
}

static void
hidemouse_set_hidden (HideMouse *hm,
                      gboolean   hidden)
{
  if (!hm->available || hm->hidden == hidden)
    {
      hidemouse_update_ui (hm);
      return;
    }

  /* XFixes keeps a per-client counter: every Hide must be paired with a Show. */
  if (hidden)
    XFixesHideCursor (hm->xdisplay, hm->root);
  else
    XFixesShowCursor (hm->xdisplay, hm->root);
  XFlush (hm->xdisplay);

  hm->hidden = hidden;
  hidemouse_update_ui (hm);
}

static void
hidemouse_toggled (GtkToggleButton *button,
                   HideMouse       *hm)
{
  if (g_object_get_data (G_OBJECT (button), "hidemouse-syncing") != NULL)
    return;

  hidemouse_set_hidden (hm, gtk_toggle_button_get_active (button));
}

static gboolean
hidemouse_remote_event (XfcePanelPlugin *plugin,
                        const gchar     *name,
                        const GValue    *value,
                        HideMouse       *hm)
{
  if (g_strcmp0 (name, "toggle") == 0)
    hidemouse_set_hidden (hm, !hm->hidden);
  else if (g_strcmp0 (name, "hide") == 0)
    hidemouse_set_hidden (hm, TRUE);
  else if (g_strcmp0 (name, "show") == 0)
    hidemouse_set_hidden (hm, FALSE);
  else
    return FALSE;

  return TRUE;
}

static gboolean
hidemouse_size_changed (XfcePanelPlugin *plugin,
                        gint             size,
                        HideMouse       *hm)
{
  size /= xfce_panel_plugin_get_nrows (plugin);
  gtk_widget_set_size_request (hm->button, size, size);
  gtk_image_set_pixel_size (GTK_IMAGE (hm->image),
                            xfce_panel_plugin_get_icon_size (plugin));
  return TRUE;
}

static void
hidemouse_open_shortcuts (GtkMenuItem *item,
                          HideMouse   *hm)
{
  GError *error = NULL;

  if (!g_spawn_command_line_async ("xfce4-keyboard-settings", &error))
    {
      g_warning ("hidemouse: could not open xfce4-keyboard-settings: %s", error->message);
      g_error_free (error);
    }
}

static void
hidemouse_free (XfcePanelPlugin *plugin,
                HideMouse       *hm)
{
  if (hm->hidden)
    {
      XFixesShowCursor (hm->xdisplay, hm->root);
      XFlush (hm->xdisplay);
    }

  g_free (hm);
}

static gboolean
hidemouse_init_xfixes (HideMouse *hm)
{
  GdkDisplay *display = gtk_widget_get_display (GTK_WIDGET (hm->plugin));
  int         event_base, error_base, major = 0, minor = 0;

  if (!GDK_IS_X11_DISPLAY (display))
    return FALSE;

  hm->xdisplay = gdk_x11_display_get_xdisplay (display);
  hm->root = DefaultRootWindow (hm->xdisplay);

  if (!XFixesQueryExtension (hm->xdisplay, &event_base, &error_base))
    return FALSE;

  XFixesQueryVersion (hm->xdisplay, &major, &minor);
  return major >= 4;
}

static void
hidemouse_construct (XfcePanelPlugin *plugin)
{
  HideMouse *hm = g_new0 (HideMouse, 1);
  GtkWidget *item;

  bindtextdomain (GETTEXT_PACKAGE, LOCALEDIR);
  bind_textdomain_codeset (GETTEXT_PACKAGE, "UTF-8");

  hm->plugin = plugin;
  hm->available = hidemouse_init_xfixes (hm);

  hm->button = xfce_panel_create_toggle_button ();
  hm->image = gtk_image_new ();
  gtk_container_add (GTK_CONTAINER (hm->button), hm->image);
  gtk_container_add (GTK_CONTAINER (plugin), hm->button);
  xfce_panel_plugin_add_action_widget (plugin, hm->button);
  xfce_panel_plugin_set_small (plugin, TRUE);
  gtk_widget_set_sensitive (hm->button, hm->available);

  item = gtk_menu_item_new_with_mnemonic (_("Configure _keyboard shortcut…"));
  g_signal_connect (item, "activate", G_CALLBACK (hidemouse_open_shortcuts), hm);
  xfce_panel_plugin_menu_insert_item (plugin, GTK_MENU_ITEM (item));
  gtk_widget_show (item);

  g_signal_connect (hm->button, "toggled", G_CALLBACK (hidemouse_toggled), hm);
  g_signal_connect (plugin, "remote-event", G_CALLBACK (hidemouse_remote_event), hm);
  g_signal_connect (plugin, "size-changed", G_CALLBACK (hidemouse_size_changed), hm);
  g_signal_connect (plugin, "free-data", G_CALLBACK (hidemouse_free), hm);

  hidemouse_update_ui (hm);
  gtk_widget_show_all (hm->button);
}

XFCE_PANEL_PLUGIN_REGISTER (hidemouse_construct);
