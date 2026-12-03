/***************************************************************************
 * mouse.h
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

#ifndef SMC_MOUSE_H
#define SMC_MOUSE_H

#include "../core/global_basic.h"
#include "../objects/movingsprite.h"
#include "../core/math/rect.h"
#include "../core/math/vector.h"

// SDL 1.2 wheel "buttons", kept so Handle_Mouse_Down keeps its wheel cases; SDL 2 delivers the
// wheel as SDL_MOUSEWHEEL, which cMouseCursor::Handle_Event translates into these
#define SDL_BUTTON_WHEELUP 4
#define SDL_BUTTON_WHEELDOWN 5

namespace SMC {

/* *** *** *** *** *** *** cSelectedObject *** *** *** *** *** *** *** *** *** *** *** */

class cSelectedObject {
 public:
  cSelectedObject(void);
  ~cSelectedObject(void);

  // base object
  cSprite_Handle<> m_obj;
  // additional selection mouse position
  int m_mouse_offset_x;
  int m_mouse_offset_y;

  // if user controlled
  bool m_user;
};

using SelectedObjectList = vector<std::unique_ptr<cSelectedObject>>;

/* *** *** *** *** *** *** cCopyObject *** *** *** *** *** *** *** *** *** *** *** */

class cCopyObject {
 public:
  cCopyObject(void);
  ~cCopyObject(void);

  // the copied sprite (owned: a clipboard entry, not in any sprite manager)
  std::unique_ptr<cSprite> m_obj;
};

using CopyObjectList = vector<std::unique_ptr<cCopyObject>>;

/* *** *** *** *** *** *** cMouseCursor *** *** *** *** *** *** *** *** *** *** *** */

class cMouseCursor : public cMovingSprite {
 public:
  cMouseCursor(cSprite_Store* sprite_manager);
  ~cMouseCursor(void) override;

  // un-hide the base's 0-arg Copy(void) const, hidden by this class's
  // Copy(const cSprite*, float, float) const; the two differ by arity, so no ambiguity
  using cMovingSprite::Copy;

  // Set active/visible
  void Set_Active(bool enabled) override;
  // resets editor features
  void Reset(bool clear_copy_buffer = true);
  // only reset buttons
  inline void Reset_Keys(void) {
    m_left = false;
    m_right = false;
    m_middle = false;
  }

  // Handles the Mouse events
  bool Handle_Event(SDL_Event* ev);
  /* GUI handle mouse down function
	 * Returns true if GUI handled the event
	*/
  bool Handle_Mouse_Down(Uint8 button);
  /* GUI handle mouse up function
	 * Returns true if GUI handled the event
	*/
  bool Handle_Mouse_Up(Uint8 button);

  /* Get the first object colliding with the mouse which is valid for the editor
	 * returns the collision if an object was found else NULL
	 * The collision data should be deleted if not used anymore
	*/
  [[nodiscard]] std::unique_ptr<cObjectCollision> Get_First_Editor_Collsion(
      float px = 0.0f,
      float py = 0.0f);
  /* Get the first object colliding with the mouse
	 * returns the collision if an object was found else NULL
	 * The collision data should be deleted if not used anymore
	*/
  [[nodiscard]] std::unique_ptr<cObjectCollision> Get_First_Mouse_Collision(
      const GL_rect& mouse_rect);

  // Update
  void Update(void) override;
  // Draw
  // Intentionally hides cMovingSprite::Draw(cSurface_Request*=nullptr) — this is the convenience
  // form; the base's defaulted argument makes an un-hiding `using` ambiguous, so the hide is
  // deliberate (maintainer, 2026-10-18).
  // clang attributes -Woverloaded-virtual to this derived decl (gcc attributes it to the base, which
  // is suppressed there); this narrowing of cMovingSprite::Draw(cSurface_Request*=nullptr) is
  // intentional (maintainer, 2026-10-18; tasks/smc-overloaded-virtual.md).
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Woverloaded-virtual"
  virtual void Draw(void);
#pragma GCC diagnostic pop

  // Update the Mouse Position
  void Update_Position(void);
  // Update the Double Click event
  void Update_Doubleclick(void);

  // Editor left click
  void Left_Click_Down(void);
  // Editor default double left click
  void Double_Click(bool activate = true);

  // ## Hovered Object
  // Set new hovered object
  void Set_Hovered_Object(cSprite* sprite);
  // update the hovered object position
  void Update_Hovered_Object(void);

  // clear hovered object
  inline void Clear_Hovered_Object(void) { Set_Hovered_Object(nullptr); }

  // ## Copy Objects
  // Add new copy object
  void Add_Copy_Object(cSprite* sprite);
  void Add_Copy_Objects(cSprite_List& spritelist);
  /* Remove a copy_object
	 * returns true if removed
	*/
  bool Remove_Copy_Object(const cSprite* sprite);
  // clear copy object list
  void Clear_Copy_Objects(void);
  /* returns the position of the first top left copy object
	 * if no copy_objects returns 0, 0
	*/
  GL_Vector Get_Copy_Object_Base(float px, float py);
  // paste copy object list
  void Paste_Copy_Objects(float px, float py);

  // ## Selected Objects
  /* Add new selected_object
	 * from_user : if the user selected this object
	 * Returns true if object got added or changed to user object
	*/
  bool Add_Selected_Object(cSprite* sprite, bool from_user = false);
  void Add_Selected_Objects(cSprite_List& spritelist, bool from_user = false);
  /* Remove a selected_object
	 * returns true if found and removed
	*/
  bool Remove_Selected_Object(const cSprite* sprite, bool no_user = false);
  // Returns all selected objects
  cSprite_List Get_Selected_Objects(void);
  /* Gets the area enclosing all selected objects
	 * if no objects are selected the rect is empty
	*/
  GL_rect Get_Selected_Objects_Rect(void);
  // clear selected object list
  void Clear_Selected_Objects(void);
  // updates the selected objects positions
  void Update_Selected_Objects(void);
  // updates the selected object offset to the mouse position
  void Update_Selected_Object_Offset(cSelectedObject* obj);

  /* returns true if the given object is a selected_object
	 * if only_user is given only check user objects
	*/
  bool Is_Selected_Object(const cSprite* sprite, bool only_user = false);
  // deletes the selected objects
  void Delete_Selected_Objects(void);
  // returns the selected objects size
  inline unsigned int Get_Selected_Object_Size(void) const {
    return m_selected_objects.size();
  }

  // ## Snap Object
  /* set new_pos of the nearest object in the snap range using the given object as the source
	 * returns 0 if no object found
	*/
  bool Get_Snap_Pos(GL_point& new_pos, int snap, cSelectedObject* src_obj);
  // update the snap position
  void Update_Snap_Pos(void);
  // Toggle Snap mode
  void Toggle_Snap_Mode(void);

  // ## Active Object
  // Set new active object
  void Set_Active_Object(cSprite* sprite);
  // clear active object
  void Clear_Active_Object(void);

  /* Copies the given object to the given position
	 * object is automatically added to the object manager
	 * returns the new object
	*/
  cSprite* Copy(const cSprite* copy_object, float px, float py) const;
  // Deletes the given Object
  void Delete(cSprite* sprite);
  // Set the mouse position to the given object
  void Set_Object_Position(cSelectedObject* sel_obj);

  // Draws a rect around the m_hovering_object and selected objects
  void Draw_Object_Rects(void);

  // Start selection mode
  void Start_Selection(void);
  // End selection mode
  void End_Selection(void);
  // update selection mode
  void Update_Selection(void);

  // Toggle Mover mode
  void Toggle_Mover_Mode(void);
  // Updates the Mover Mode
  void Mover_Update(Sint16 move_x, Sint16 move_y);
  // Updates the editor Mouse
  void Editor_Update(void);

  // current internal mouse position
  int m_x;
  int m_y;

  // if object selection mode is active
  bool m_selection_mode;
  // selection rect
  GL_rect m_selection_rect;

  // if activated the mouse cursor movement moves the screen
  bool m_mover_mode;
  // fast copy mode
  bool m_fastcopy_mode;

  // if activated the selected object(s) snap to the nearest object
  bool m_snap_to_object_mode;
  // if a snap position was found
  bool m_snap_pos_available;
  // position that is currently being snapped to
  GL_point m_snap_pos;

  /* selected objects
	 * the mouse object is also always a selected object
	*/
  SelectedObjectList m_selected_objects;
  // currently colliding object with the mouse
  cSelectedObject m_hovering_object;
  // objects selected for copying
  CopyObjectList m_copy_objects;
  // settings activated object
  cSprite_Handle<> m_active_object;

  // buttons pressed state
  bool m_left;
  bool m_right;
  bool m_middle;

  // last clicked object
  cSprite_Handle<> m_last_clicked_object;
  // counter for catching double-clicks
  float m_click_counter;
};

/* *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** */

// The Mouse
extern cMouseCursor* pMouseCursor;

/* *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** */

}  // namespace SMC

#endif
