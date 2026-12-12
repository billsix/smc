/***************************************************************************
 * collison.cpp  -  internal collision functions
 *
 * Copyright (C) 2005 - 2011 Florian Richter
 * Copyright (C) 2005        Amir Taaki
 ***************************************************************************/
/*
   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; either version 3 of the License, or
   (at your option) any later version.
   
   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#include "../core/collision.h"
#include "../core/game_core.h"
#include "../level/level.h"
#include "../level/level_player.h"
#include "../video/gl_surface.h"
#include "../core/sprite_manager.h"
// for binary_function and bind2nd
#include <functional>

namespace SMC {

using enum Col_Valid_Type;
using enum ArrayType;

/* *** *** *** *** *** *** *** cObjectCollisionType *** *** *** *** *** *** *** *** *** *** */

cObjectCollisionType::cObjectCollisionType(void) {}

cObjectCollisionType::~cObjectCollisionType(void) = default;

cObjectCollision* cObjectCollisionType::Add(
    std::unique_ptr<cObjectCollision> obj) {
  if (!obj) {
    return nullptr;
  }

  return m_objects.emplace_back(std::move(obj)).get();
}

// The elements are owned unique_ptrs now, so these predicates take a unique_ptr ref; this also
// retires the std::binary_function / std::bind2nd functors (both removed in C++17).
bool cObjectCollisionType::Is_Included(const cSprite* obj) {
  return std::find_if(m_objects.begin(),
                      m_objects.end(),
                      [obj](const std::unique_ptr<cObjectCollision>& col) {
                        return col->m_obj == obj;
                      }) != m_objects.end();
}

bool cObjectCollisionType::Is_Included(const ArrayType type) {
  return std::find_if(m_objects.begin(),
                      m_objects.end(),
                      [type](const std::unique_ptr<cObjectCollision>& col) {
                        return col->m_obj->m_sprite_array == type;
                      }) != m_objects.end();
}

bool cObjectCollisionType::Is_Included(const SpriteType type) {
  return std::find_if(m_objects.begin(),
                      m_objects.end(),
                      [type](const std::unique_ptr<cObjectCollision>& col) {
                        return col->m_obj->m_type == type;
                      }) != m_objects.end();
}

bool cObjectCollisionType::Is_Included(const Col_Valid_Type type) {
  return std::find_if(m_objects.begin(),
                      m_objects.end(),
                      [type](const std::unique_ptr<cObjectCollision>& col) {
                        return col->m_valid_type == type;
                      }) != m_objects.end();
}

cObjectCollision* cObjectCollisionType::Find_First(const ArrayType type) {
  return std::find_if(m_objects.begin(),
                      m_objects.end(),
                      [type](const std::unique_ptr<cObjectCollision>& col) {
                        return col->m_obj->m_sprite_array == type;
                      })
      ->get();
}

cObjectCollision* cObjectCollisionType::Find_First(const SpriteType type) {
  return std::find_if(m_objects.begin(),
                      m_objects.end(),
                      [type](const std::unique_ptr<cObjectCollision>& col) {
                        return col->m_obj->m_type == type;
                      })
      ->get();
}

/* *** *** *** *** *** *** *** cObjectCollision *** *** *** *** *** *** *** *** *** *** */

cObjectCollision::cObjectCollision(void) {
  m_valid_type = COL_VTYPE_NOT_VALID;
  m_received = false;
  m_obj = nullptr;
  m_number = 0;
  m_direction = DIR_UNDEFINED;
  m_array = ARRAY_UNDEFINED;
}

cObjectCollision::~cObjectCollision(void) {
  //
}

void cObjectCollision::Set_Direction(const cSprite* base, const cSprite* col) {
  m_direction = Get_Collision_Direction(base, col);
}

/* *** *** *** *** *** *** *** functions *** *** *** *** *** *** *** *** *** *** */

ObjectDirection Get_Collision_Direction(const cSprite* base,
                                        const cSprite* col) {
  // if valid moving sprite try the velocity based detection
  if (base->m_sprite_array == ARRAY_ENEMY ||
      base->m_sprite_array == ARRAY_ACTIVE ||
      base->m_sprite_array == ARRAY_PLAYER) {
    const cMovingSprite* moving_base = static_cast<const cMovingSprite*>(base);

    // top
    if (moving_base->m_vely < 0.0f) {
      if (Is_Collision_Top(base->m_col_rect, col->m_col_rect)) {
        return DIR_TOP;
      }

      if (moving_base->m_velx < 0.0f) {
        return DIR_LEFT;
      }
      if (moving_base->m_velx > 0.0f) {
        return DIR_RIGHT;
      }
    }
    // bottom
    else if (moving_base->m_vely > 0.0f) {
      if (Is_Collision_Bottom(base->m_col_rect, col->m_col_rect)) {
        return DIR_BOTTOM;
      }

      if (moving_base->m_velx < 0.0f) {
        return DIR_LEFT;
      }
      if (moving_base->m_velx > 0.0f) {
        return DIR_RIGHT;
      }
    }
    // left
    if (moving_base->m_velx < 0.0f) {
      if (Is_Collision_Left(base->m_col_rect, col->m_col_rect)) {
        return DIR_LEFT;
      }

      if (moving_base->m_vely < 0.0f) {
        return DIR_TOP;
      }
      if (moving_base->m_vely > 0.0f) {
        return DIR_BOTTOM;
      }
    }
    // right
    else if (moving_base->m_velx > 0.0f) {
      if (Is_Collision_Right(base->m_col_rect, col->m_col_rect)) {
        return DIR_RIGHT;
      }

      if (moving_base->m_vely < 0.0f) {
        return DIR_TOP;
      }
      if (moving_base->m_vely > 0.0f) {
        return DIR_BOTTOM;
      }
    }
  }

  // ## detection without velocity

  // top
  if (Is_Collision_Top(base->m_col_rect, col->m_col_rect)) {
    return DIR_TOP;
  }
  // bottom
  if (Is_Collision_Bottom(base->m_col_rect, col->m_col_rect)) {
    return DIR_BOTTOM;
  }
  // left
  if (Is_Collision_Left(base->m_col_rect, col->m_col_rect)) {
    return DIR_LEFT;
  }
  // right
  if (Is_Collision_Right(base->m_col_rect, col->m_col_rect)) {
    return DIR_RIGHT;
  }

  // ## advanced detection ( if base object is partly inside col object )

  // get the middle point
  GL_point const point_base = base->m_col_rect.Get_pos_middle();
  GL_point const point_col = col->m_col_rect.Get_pos_middle();

  // difference between points
  float const diff_x = point_col.m_x - point_base.m_x;
  float const diff_y = point_col.m_y - point_base.m_y;

  // more horizontal
  if ((diff_x > 0.0f && (diff_x > diff_y)) ||
      (diff_x < 0.0f && (diff_x < diff_y))) {
    // if col object point left
    if (diff_x > 0.0f) {
      return DIR_RIGHT;
    }
    // if col object point is right
    else {
      return DIR_LEFT;
    }
  }
  // more vertical
  else {
    // if col object point is on top
    if (diff_y > 0.0f) {
      return DIR_DOWN;
    }
    // if col object point is below
    else {
      return DIR_UP;
    }
  }
}

// from SDL_collide ( Copyright (C) 2005 Amir Taaki ) - MIT License
bool Col_Circle(float x1,
                float y1,
                float r1,
                float x2,
                float y2,
                float r2,
                int offset) {
  float const xdiff = x2 - x1;  // x plane difference
  float const ydiff = y2 - y1;  // y plane difference

  /* distance between the circles centres squared */
  float const dcentre_sq = (ydiff * ydiff) + (xdiff * xdiff);

  /* calculate sum of radiuses squared */
  float r_sum_sq = r1 + r2;  // square on seperate line, so
  r_sum_sq *= r_sum_sq;      // dont recompute r1 + r2

  return (dcentre_sq - r_sum_sq <= (offset * offset));
}

// from SDL_collide ( Copyright (C) 2005 Amir Taaki ) - MIT License
bool Col_Circle(cGL_Surface* a,
                float x1,
                float y1,
                cGL_Surface* b,
                float x2,
                float y2,
                int offset) {
  /* if radius is not specified
	we approximate them using SDL_Surface's
	width and height average and divide by 2*/
  float const r1 = ((a->m_w + a->m_h) / 4);  // same as / 2) / 2;
  float const r2 = ((b->m_w + b->m_h) / 4);

  x1 += a->m_w / 2;  // offset x and y
  y1 += a->m_h / 2;  // co-ordinates into
                     // centre of image
  x2 += b->m_w / 2;
  y2 += b->m_h / 2;

  return Col_Circle(x1, y1, r1, x2, y2, r2, offset);
}

/* *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** */

}  // namespace SMC
