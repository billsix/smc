/***************************************************************************
 * size.h
 *
 * Copyright (C) 2008 - 2011 Florian Richter
 ***************************************************************************/
/*
   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; either version 3 of the License, or
   (at your option) any later version.
   
   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#ifndef SMC_SIZE_H
#define SMC_SIZE_H

#include "../../core/global_game.h"

namespace SMC {

/* *** *** *** *** *** *** *** cSize_Int *** *** *** *** *** *** *** *** *** *** */

// class for width and height in int
class cSize_Int {
 public:
  cSize_Int(void) {
    m_width = 0;
    m_height = 0;
  }

  cSize_Int(int width, int height) : m_width(width), m_height(height) {}

  inline bool operator==(const cSize_Int& other) const {
    return (m_width == other.m_width) && (m_height == other.m_height);
  }

  inline bool operator!=(const cSize_Int& other) const {
    return (m_width != other.m_width) || (m_height != other.m_height);
  }

  int m_width, m_height;
};

/* *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** */

}  // namespace SMC

#endif
