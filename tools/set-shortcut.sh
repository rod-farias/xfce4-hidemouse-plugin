#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
# Register an Xfce keyboard shortcut that toggles the cursor.
# Usage: tools/set-shortcut.sh ['<Super>h']
set -e
accel="${1:-<Super>h}"
prop="/commands/custom/$accel"

existing=$(xfconf-query -c xfce4-keyboard-shortcuts -p "$prop" 2>/dev/null || true)
if [ -n "$existing" ] && [ "$existing" != "hidemouse-toggle" ]; then
  echo "Shortcut $accel is already assigned to: $existing" >&2
  echo "Choose another one, for example: $0 '<Primary><Alt>h'" >&2
  exit 1
fi

xfconf-query -c xfce4-keyboard-shortcuts -p "$prop" -n -t string -s "hidemouse-toggle"
echo "Shortcut $accel -> hidemouse-toggle"
