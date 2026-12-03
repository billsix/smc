/***************************************************************************
 * level_manager.h
 *
 * Copyright (C) 2007 - 2011 Florian Richter
 ***************************************************************************/
/*
   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; either version 3 of the License, or
   (at your option) any later version.
   
   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#ifndef SMC_LEVEL_MANAGER_H
#define SMC_LEVEL_MANAGER_H

#include "../core/global_basic.h"
#include "../core/owning_vector.h"
#include "../core/camera.h"
#include "../level/level.h"

namespace SMC {

// default files for levels
#define LEVEL_DEFAULT_MUSIC "land/land_5.ogg"
#define LEVEL_DEFAULT_BACKGROUND "game/background/green_junglehills.png"

/* *** *** *** *** *** cLevel_Manager  *** *** *** *** *** *** *** *** *** *** *** *** */

class cLevel_Manager {
 public:
  // The owned objects, borrowed (cLevel* each), for range-for
  auto Objects(void) const { return Borrowed(m_objects); }
  // Take ownership of the given object; returns the borrowed pointer
  cLevel* Add(std::unique_ptr<cLevel> obj);
  // Delete all objects
  void Delete_All(void);
  size_t size(void) const { return m_objects.size(); }

  cLevel_Manager(void);
  ~cLevel_Manager(void);

  // Load level descriptions
  void Init(void);
  // Unload
  void Unload(void);

  /* Create a level and returns it if doesn't already exists
	 * The new level is not set active.
	*/
  cLevel* New(std::string filename);
  /* Load level and returns it if successful
	 * If the level is already loaded it is returned but not reloaded.
	 * The loaded level is not set active.
	*/
  cLevel* Load(std::string filename);
  // Set active level
  bool Set_Active(cLevel* level);
  // Get level pointer
  cLevel* Get(const std::string& str);
  /* Return the level path if level is valid else empty
	* check_only_user_dir : only check user directory for the level
	*/
  bool Get_Path(std::string& filename, bool check_only_user_dir = false) const;
  // update
  void Update(void);
  // draw
  void Draw(void);

  /* Exits the level and
	* - walks to the next Overworld waypoint if a world level
	* - enters the menu if a custom level
	* win_music : play the level finished music
	*/
  void Finish_Level(bool win_music = false);
  /* Enters the given level on the entry
	* move_camera: set how to move the camera to the new position
	* path_identifier: set the identifier of the path to move the camera along
	*/
  void Goto_Sub_Level(std::string str_level,
                      const std::string& str_entry,
                      Camera_movement move_camera = CAMERA_MOVE_FLY,
                      const std::string& path_identifier = "");

  // level camera (owned value)
  cCamera m_camera;

 private:
  Owning_Vector<cLevel> m_objects;
};

/* *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** */

// The Level Manager
extern cLevel_Manager* pLevel_Manager;

/* *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** */

}  // namespace SMC

#endif
