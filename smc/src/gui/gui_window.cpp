/***************************************************************************
 * gui_window.cpp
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

#include "../gui/gui_window.h"

namespace SMC {

namespace {

CEGUI::Window* Find_Window(const CEGUI::String& name) {
  for (CEGUI::WindowManager::WindowIterator window =
           CEGUI::WindowManager::getSingleton().getIterator();
       !window.isAtEnd();
       ++window) {
    if (window.getCurrentValue()->getName() == name) {
      return window.getCurrentValue();
    }
  }
  return nullptr;
}

}  // namespace

CEGUI::Window* Gui_Window(const CEGUI::String& name) {
  CEGUI::Window* const window = Find_Window(name);
  if (window == nullptr) {
    CEGUI_THROW(CEGUI::UnknownObjectException(
        "A Window object with the name '" + name + "' does not exist."));
  }
  return window;
}

bool Gui_Window_Exists(const CEGUI::String& name) {
  return Find_Window(name) != nullptr;
}

}  // namespace SMC
