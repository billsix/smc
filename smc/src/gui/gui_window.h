/***************************************************************************
 * gui_window.h
 *
 * Copyright (C) 2026 the smc maintainers
 ***************************************************************************/
/*
   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; either version 3 of the License, or
   (at your option) any later version.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#ifndef SMC_GUI_WINDOW_H
#define SMC_GUI_WINDOW_H

#include "CEGUI/CEGUI.h"

namespace SMC {

/* Window lookup by name, over every window CEGUI has created.
 *
 * The game names its windows uniquely ("editor_menu", "box_text_window") and
 * finds them by that name wherever they sit in the window tree, including
 * windows not attached to the root yet. CEGUI 0.8 only looks up paths below a
 * given parent, so these search CEGUI's window registry instead.
 */

// The window with this name; throws CEGUI::UnknownObjectException if none
CEGUI::Window* Gui_Window(const CEGUI::String& name);
// Whether a window with this name exists
bool Gui_Window_Exists(const CEGUI::String& name);

}  // namespace SMC

#endif
