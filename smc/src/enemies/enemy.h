/***************************************************************************
 * enemy.h
 *
 * Copyright (C) 2003 - 2011 Florian Richter
 ***************************************************************************/
/*
   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; either version 3 of the License, or
   (at your option) any later version.
   
   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#ifndef SMC_ENEMY_H
#define SMC_ENEMY_H

#include "../objects/animated_sprite.h"
#include "../core/framerate.h"
#include "../audio/audio.h"

namespace SMC {

/* *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** */

class cEnemy : public cAnimated_Sprite {
 public:
  // constructor
  cEnemy(cSprite_Store* sprite_manager);
  // destructor
  ~cEnemy(void) override;

  // load from savegame
  void Load_From_Savegame(cSave_Level_Object* save_object) override;
  // save to savegame
  [[nodiscard]] std::unique_ptr<cSave_Level_Object> Save_To_Savegame(
      void) override;

  // Set Dead
  virtual void Set_Dead(bool enable = true);

  // dying animation update
  virtual void Update_Dying(void) {};
  // handle basic enemy updates
  void Update(void) override;
  /* late update
	 * use if it is needed that other objects are already updated
	*/
  void Update_Late(void) override;
  // update current velocity if needed
  void Update_Velocity(void);
  // update gravity velocity
  virtual void Update_Gravity(void);
  // whether a box hit from below kills this enemy
  virtual bool Is_Killed_By_Box(void) const { return false; }
  // whether gravity still moves this enemy while it is frozen
  virtual bool Falls_While_Frozen(void) const { return false; }

  // Generates the default Hit Animation Particles
  void Generate_Hit_Animation(cParticle_Emitter* anim = nullptr) const;

  // default collision handler
  void Handle_Collision(cObjectCollision* collision) override;
  // handle moved out of Level event
  void Handle_out_of_Level(ObjectDirection dir) override;

  // if dead
  bool m_dead;

  // default counter for animations
  float m_counter;

  // sound filename if got killed
  std::string m_kill_sound;
  // points if enemy got killed
  unsigned int m_kill_points;

  // maximum velocity for the current state
  float m_velx_max;
  // velocity gain speed
  float m_velx_gain;

  // is fire able to kill this enemy
  bool m_fire_resistant;
  // if this can be hit from the top
  //bool m_can_be_hit_from_top;
  // if this can be hit from a shell
  bool m_can_be_hit_from_shell;
  // if this moves into an abyss
  //bool m_moves_into_abyss;
};

/* *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** */

}  // namespace SMC

#endif
