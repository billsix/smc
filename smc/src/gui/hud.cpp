/***************************************************************************
 * hud.cpp  -  heads-up display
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

#include "../gui/hud.h"
#include "../core/game_core.h"
#include "../level/level_player.h"
#include "../audio/audio.h"
#include "../video/font.h"
#include "../core/framerate.h"
#include "../level/level.h"
#include "../core/sprite_manager.h"
#include "../objects/bonusbox.h"
#include "../video/renderer.h"
#include "../core/i18n.h"
#include "../core/filesystem/filesystem.h"
// CEGUI
#include "CEGUIWindowManager.h"
#include "CEGUIFontManager.h"

namespace SMC {

using enum GameMode;
using enum ColCheckType;
using enum ArrayType;
using enum MassiveType;

/* *** *** *** *** *** *** *** cHudSprite *** *** *** *** *** *** *** *** *** *** */

cHudSprite::cHudSprite(cSprite_Store* sprite_manager)
    : cSprite(sprite_manager) {
  m_camera_range = 0;
  m_pos_z = 0.13f;

  Set_Ignore_Camera(true);
}

cHudSprite::~cHudSprite(void) = default;

std::unique_ptr<cSprite> cHudSprite::Copy(void) const {
  auto hud_sprite = std::make_unique<cHudSprite>(m_sprite_manager);
  hud_sprite->Set_Image(m_start_image);
  hud_sprite->Set_Pos(m_start_pos_x, m_start_pos_y, true);
  hud_sprite->m_type = m_type;
  hud_sprite->m_sprite_array = m_sprite_array;
  hud_sprite->m_massive_type = m_massive_type;
  hud_sprite->Set_Ignore_Camera(m_no_camera);
  hud_sprite->Set_Shadow_Pos(m_shadow_pos);
  hud_sprite->Set_Shadow_Color(m_shadow_color);
  return hud_sprite;
}

/* *** *** *** *** *** *** *** cHud_Manager *** *** *** *** *** *** *** *** *** *** */

cHud_Manager::cHud_Manager(cSprite_Store* sprite_manager) {
  m_sprite_manager = sprite_manager;
  m_loaded = false;
}

cHud_Manager::~cHud_Manager(void) { Unload(); }

void cHud_Manager::Load(void) {
  if (!m_loaded && !m_objects.empty()) {
    Unload();
  } else if (m_loaded) {
    Update_Text();
    return;
  }

  // The HUD manager owns every display; the pHud_* globals are borrowed aliases into it
  // Menu Background ( Maryo head and the Goldpiece image )
  Add(std::make_unique<cMenuBackground>(m_sprite_manager));
  // Point Display
  auto points = std::make_unique<cPlayerPoints>(m_sprite_manager);
  pHud_Points = points.get();
  Add(std::move(points));
  // Time Display
  auto time_display = std::make_unique<cTimeDisplay>(m_sprite_manager);
  pHud_Time = time_display.get();
  Add(std::move(time_display));
  // Live Display
  auto lives = std::make_unique<cLiveDisplay>(m_sprite_manager);
  pHud_Lives = lives.get();
  Add(std::move(lives));
  // Gold Display
  auto goldpieces = std::make_unique<cGoldDisplay>(m_sprite_manager);
  pHud_Goldpieces = goldpieces.get();
  Add(std::move(goldpieces));
  // Itembox
  auto itembox = std::make_unique<cItemBox>(m_sprite_manager);
  pHud_Itembox = itembox.get();
  Add(std::move(itembox));
  // Debug Display
  auto debug_display = std::make_unique<cDebugDisplay>(m_sprite_manager);
  pHud_Debug = debug_display.get();
  Add(std::move(debug_display));

  m_loaded = true;
}

void cHud_Manager::Unload(void) {
  if (m_objects.empty()) {
    return;
  }

  Delete_All();

  pHud_Lives = nullptr;
  pHud_Goldpieces = nullptr;
  pHud_Points = nullptr;
  pHud_Time = nullptr;
  pHud_Debug = nullptr;
  pHud_Itembox = nullptr;

  m_loaded = false;
}

void cHud_Manager::Update_Text(void) {
  // note : update the life display before updating the time display

  if (!m_objects.empty()) {
    cMenuBackground* item = static_cast<cMenuBackground*>(m_objects[0].get());

    if (Game_Mode != MODE_OVERWORLD) {
      // goldpiece
      item->m_rect_goldpiece.m_y = item->m_rect_maryo_head.m_y + 6.0f;
    } else {
      // goldpiece
      item->m_rect_goldpiece.m_y = 7.0f;
    }
  }

  if (pHud_Lives) {
    if (Game_Mode != MODE_OVERWORLD) {
      pHud_Lives->Set_Pos(game_res_w - game_res_w * 0.1f, 18.0f);
    } else {
      pHud_Lives->Set_Pos(game_res_w - game_res_w / 7.5f, 4.0f);
    }

    pHud_Lives->Add_Lives(0);
  }

  if (pHud_Goldpieces) {
    if (Game_Mode != MODE_OVERWORLD) {
      pHud_Goldpieces->Set_Pos(280.0f, 18.0f);
    } else {
      pHud_Goldpieces->Set_Pos(280.0f, 4.0f);
    }

    pHud_Goldpieces->Add_Gold(0);
  }

  if (pHud_Points) {
    if (Game_Mode != MODE_OVERWORLD) {
      pHud_Points->Set_Pos(50.0f, 18.0f);
    } else {
      pHud_Points->Set_Pos(50.0f, 4.0f);
    }

    pHud_Points->Add_Points(0);
  }

  if (pHud_Time) {
    pHud_Time->Set_Pos(game_res_w * 0.70f, 18.0f);
    pHud_Time->Update();
  }

  if (pHud_Debug) {
    pHud_Debug->Set_Pos(game_res_w * 0.45f, 80.0f);
    pHud_Debug->Update();
  }

  if (pHud_Itembox) {
    pHud_Itembox->Set_Pos(game_res_w * 0.49f, 10.0f);
    pHud_Itembox->Update();
  }
}

void cHud_Manager::Update(void) {
  // update HUD objects
  for (const auto& hud_sprite : m_objects) {
    hud_sprite->Update();
  }
}

void cHud_Manager::Draw(void) {
  // draw HUD objects
  for (const auto& hud_sprite : m_objects) {
    hud_sprite->Draw();
  }
}

void cHud_Manager::Set_Sprite_Manager(cSprite_Store* sprite_manager) {
  m_sprite_manager = sprite_manager;

  // update HUD objects
  for (const auto& hud_sprite : m_objects) {
    hud_sprite->Set_Sprite_Manager(m_sprite_manager);
  }
}

/* *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** */

cHud_Manager* pHud_Manager = nullptr;

/* *** *** *** *** *** *** PointsText *** *** *** *** *** *** *** *** *** *** *** */

PointsText::PointsText(cSprite_Store* sprite_manager)
    : cHudSprite(sprite_manager) {
  m_points = 0;
  m_vely = 0.0f;
}

PointsText::~PointsText(void) {
  //
}

/* *** *** *** *** *** *** cMenuBackground *** *** *** *** *** *** *** *** *** *** *** */

cMenuBackground::cMenuBackground(cSprite_Store* sprite_manager)
    : cHudSprite(sprite_manager) {
  m_type = TYPE_HUD_BACKGROUND;
  m_sprite_array = ARRAY_HUD;
  m_name = "HUD Menu Background";

  m_maryo_head = pVideo->Get_Surface("game/maryo_l.png");
  m_goldpiece = pVideo->Get_Surface("game/gold_m.png");

  if (!m_maryo_head || !m_goldpiece) {
    printf("Error : MenuBackground images loading failed\n");
    return;
  }

  // maryo head
  m_rect_maryo_head.m_x = game_res_w * 0.933f;
  m_rect_maryo_head.m_y = 15.0f;
  // goldpiece
  m_rect_goldpiece.m_x = 250.0f;
  m_rect_goldpiece.m_y = 0.0f;
}

cMenuBackground::~cMenuBackground(void) {
  //
}

void cMenuBackground::Draw(cSurface_Request* request /* = nullptr */) {
  if (editor_enabled || Game_Mode == MODE_MENU) {
    return;
  }

  // maryo head
  if (Game_Mode != MODE_OVERWORLD) {
    m_maryo_head->Blit(m_rect_maryo_head.m_x, m_rect_maryo_head.m_y, m_pos_z);
  }

  // goldpiece
  m_goldpiece->Blit(m_rect_goldpiece.m_x, m_rect_goldpiece.m_y, m_pos_z);
}

/* *** *** *** *** *** *** cStatusText *** *** *** *** *** *** *** *** *** *** *** */

cStatusText::cStatusText(cSprite_Store* sprite_manager)
    : cHudSprite(sprite_manager) {
  m_sprite_array = ARRAY_HUD;
  Set_Shadow(black, 1.5f);
}

cStatusText::~cStatusText(void) {
  //
}

void cStatusText::Draw(cSurface_Request* request /* = nullptr */) {
  if (Game_Mode == MODE_MENU) {
    return;
  }

  cHudSprite::Draw();
}

/* *** *** *** *** *** *** cPlayerPoints *** *** *** *** *** *** *** *** *** *** *** */

cPlayerPoints::cPlayerPoints(cSprite_Store* sprite_manager)
    : cStatusText(sprite_manager) {
  m_type = TYPE_HUD_POINTS;
  m_name = "HUD Player points";

  Set_Points(pLevel_Player->m_points);

  m_points_objects.reserve(50);
}

cPlayerPoints::~cPlayerPoints(void) { Clear(); }

void cPlayerPoints::Draw(cSurface_Request* request /* = nullptr */) {
  if (editor_enabled || Game_Mode == MODE_MENU) {
    return;
  }

  cHudSprite::Draw(request);

  // draw small points
  for (auto itr = m_points_objects.begin(); itr != m_points_objects.end();) {
    // get object pointer
    PointsText* obj = itr->get();

    // if finished
    if (!obj->m_image) {
      itr = m_points_objects.erase(itr);
    }
    // active
    else {
      obj->m_vely -= obj->m_vely * 0.01f * pFramerate->m_speed_factor;
      obj->m_pos_y += obj->m_vely * pFramerate->m_speed_factor;

      // disable
      if (obj->m_vely > -1.0f) {
        obj->Set_Image(nullptr);
        continue;
      }
      // fade out
      else if (obj->m_vely > -1.2f) {
        obj->m_color.alpha =
            static_cast<Uint8>(255 * -(obj->m_vely + 1.0f) * 5);
      }

      float x = obj->m_pos_x - pActive_Camera->m_x;
      float y = obj->m_pos_y - pActive_Camera->m_y;

      // out in left
      if (x < 0.0f) {
        x = 3.0f;
      }
      // out in right
      else if (x > game_res_w) {
        x = game_res_w - obj->m_col_rect.m_w - 3.0f;
      }

      // out on top
      if (y < 0.0f) {
        y = 3.0f;
      }
      // out on bottom
      else if (y > game_res_h) {
        y = game_res_h - obj->m_col_rect.m_h - 3.0f;
      }

      // create request
      auto points_request = std::make_unique<cSurface_Request>();
      obj->m_image->Blit(x, y, m_pos_z, points_request.get());

      // shadow
      points_request->m_shadow_color = black;
      points_request->m_shadow_color.alpha = obj->m_color.alpha;
      points_request->m_shadow_pos = 1;

      // color
      points_request->m_color =
          Color(static_cast<Uint8>(255 - (obj->m_points / 150)),
                static_cast<Uint8>(255 - (obj->m_points / 150)),
                static_cast<Uint8>(255 - (obj->m_points / 30)),
                obj->m_color.alpha);

      // add request
      pRenderer->Add(std::move(points_request));

      ++itr;
    }
  }
}

void cPlayerPoints::Set_Points(long points) {
  pLevel_Player->m_points = points;

  char text[70];
  snprintf(text,
           sizeof(text),
           _("Points %08d"),
           static_cast<int>(pLevel_Player->m_points));
  Set_Image(pFont->Render_Text(pFont->m_font_normal, text, white), false);
}

void cPlayerPoints::Add_Points(
    unsigned int points,
    float x /* = 0.0f */,
    float y /* = 0.0f */,
    std::string strtext /* = "" */,
    const Color& color /* = static_cast<Uint8>(255) */,
    bool allow_multiplier /* = 0 */) {
  if (allow_multiplier) {
    points = static_cast<unsigned int>(pLevel_Player->m_kill_multiplier *
                                       static_cast<float>(points));
  }

  Set_Points(pLevel_Player->m_points + points);

  if (Is_Float_Equal(x, 0.0f) || Is_Float_Equal(y, 0.0f) ||
      m_points_objects.size() > 50) {
    return;
  }

  // if empty set the points as text
  if (strtext.empty()) {
    strtext = std::to_string(static_cast<int>(points));
  }

  auto new_obj = std::make_unique<PointsText>(m_sprite_manager);
  new_obj->Set_Image(pFont->Render_Text(pFont->m_font_small, strtext, color),
                     true);

  new_obj->Set_Pos(x, y);
  new_obj->m_vely = -1.4f;
  new_obj->m_points = points;

  // check if it collides with an already active points text
  for (const auto& points_text : m_points_objects) {
    // get object pointer
    if (new_obj->m_rect.Intersects(points_text->m_col_rect)) {
      new_obj->Move(points_text->m_col_rect.m_w + 5, 0, true);
    }
  }

  m_points_objects.push_back(std::move(new_obj));
}

void cPlayerPoints::Clear(void) { m_points_objects.clear(); }

/* *** *** *** *** *** cGoldDisplay *** *** *** *** *** *** *** *** *** *** *** *** */

cGoldDisplay::cGoldDisplay(cSprite_Store* sprite_manager)
    : cStatusText(sprite_manager) {
  m_type = TYPE_HUD_GOLD;
  m_name = "HUD Goldpieces";

  Set_Gold(static_cast<int>(pLevel_Player->m_goldpieces));
}

cGoldDisplay::~cGoldDisplay(void) {
  //
}

void cGoldDisplay::Draw(cSurface_Request* request /* = nullptr */) {
  if (editor_enabled || Game_Mode == MODE_MENU) {
    return;
  }

  cHudSprite::Draw();
}

void cGoldDisplay::Set_Gold(int gold) {
  if (gold >= 100) {
    gold -= 100;
    pAudio->Play_Sound("item/live_up_2.ogg", RID_1UP_MUSHROOM);
    pHud_Lives->Add_Lives(1);

    pHud_Points->Add_Points(
        0,
        pLevel_Player->m_pos_x + pLevel_Player->m_image->m_w / 3,
        pLevel_Player->m_pos_y + 5,
        "1UP",
        lightred);
  }

  pLevel_Player->m_goldpieces = static_cast<unsigned int>(gold);
  std::string const text =
      std::to_string(static_cast<int>(pLevel_Player->m_goldpieces));

  Color const color = Color(static_cast<Uint8>(255), 255, 255 - (gold * 2));

  Set_Image(pFont->Render_Text(pFont->m_font_normal, text, color), false);
}

void cGoldDisplay::Add_Gold(int gold) {
  Set_Gold(static_cast<int>(pLevel_Player->m_goldpieces +
                            static_cast<unsigned int>(gold)));
}

/* *** *** *** *** *** cLiveDisplay *** *** *** *** *** *** *** *** *** *** *** *** */

cLiveDisplay::cLiveDisplay(cSprite_Store* sprite_manager)
    : cStatusText(sprite_manager) {
  m_type = TYPE_HUD_LIFE;
  m_name = "HUD Lives";

  Set_Lives(pLevel_Player->m_lives);

  Set_Image(nullptr);
}

cLiveDisplay::~cLiveDisplay(void) {
  //
}

void cLiveDisplay::Draw(cSurface_Request* request /* = nullptr */) {
  if (editor_enabled || Game_Mode == MODE_MENU) {
    return;
  }

  cHudSprite::Draw();
}

void cLiveDisplay::Set_Lives(int lives) {
  pLevel_Player->m_lives = lives;

  if (lives < 0) {
    return;
  }

  std::string text;

  // if not in Overworld
  if (Game_Mode != MODE_OVERWORLD) {
    text = std::to_string(pLevel_Player->m_lives) + "x";
  } else {
    text = _("Lives : ") + std::to_string(pLevel_Player->m_lives);
  }

  Set_Image(pFont->Render_Text(pFont->m_font_normal, text, green), false);

  // set position
  int w, h;

  if (TTF_SizeText(pFont->m_font_normal, text.c_str(), &w, &h) == 0) {
    Set_Pos_X((game_res_w * 0.94f) - w);
  }
}

void cLiveDisplay::Add_Lives(int lives) {
  Set_Lives(pLevel_Player->m_lives + lives);
}

/* *** *** *** *** *** *** *** cTimeDisplay *** *** *** *** *** *** *** *** *** *** */

cTimeDisplay::cTimeDisplay(cSprite_Store* sprite_manager)
    : cStatusText(sprite_manager) {
  m_type = TYPE_HUD_TIME;
  m_name = "HUD Time";

  Reset();
}

cTimeDisplay::~cTimeDisplay(void) {
  //
}

void cTimeDisplay::Update(void) {
  if (editor_enabled || Game_Mode == MODE_OVERWORLD || Game_Mode == MODE_MENU) {
    return;
  }

  m_milliseconds += pFramerate->m_elapsed_ticks;

  // not valid
  if (m_milliseconds == 0) {
    return;
  }

  const Uint32 seconds = m_milliseconds / 1000;

  // update is not needed
  if (seconds == m_last_update_seconds) {
    return;
  }

  m_last_update_seconds = seconds;

  const Uint32 minutes = seconds / 60;

  // Set new time
  snprintf(m_text,
           sizeof(m_text),
           _("Time %02d:%02d"),
           minutes,
           seconds - (minutes * 60));
  Set_Image(pFont->Render_Text(pFont->m_font_normal, m_text, white), false);
}

void cTimeDisplay::Draw(cSurface_Request* request /* = nullptr */) {
  if (editor_enabled || Game_Mode == MODE_OVERWORLD || Game_Mode == MODE_MENU) {
    return;
  }

  cHudSprite::Draw();
}

void cTimeDisplay::Reset(void) {
  snprintf(m_text, sizeof(m_text), "Time");
  m_last_update_seconds = 1000;
  m_milliseconds = 0;
}

void cTimeDisplay::Set_Time(Uint32 milliseconds) {
  m_milliseconds = milliseconds;
  Update();
}

/* *** *** *** *** *** *** *** cItemBox *** *** *** *** *** *** *** *** *** *** */

cItemBox::cItemBox(cSprite_Store* sprite_manager)
    : cStatusText(sprite_manager), m_item(sprite_manager) {
  m_type = TYPE_HUD_ITEMBOX;
  m_name = "HUD Itembox";

  Set_Image(pVideo->Get_Surface("game/itembox.png"));
  // disable shadow
  Set_Shadow_Pos(0);

  m_box_color = white;

  m_item_counter = 0;
  m_item_counter_mod = false;
  m_item_id = TYPE_UNDEFINED;

  m_item.Set_Ignore_Camera(true);
  m_item.m_camera_range = 0;
  m_item.Set_Massive_Type(MASS_MASSIVE);
  m_item.m_pos_z = 0.1299f;
}

cItemBox::~cItemBox(void) = default;

void cItemBox::Set_Sprite_Manager(cSprite_Store* sprite_manager) {
  cStatusText::Set_Sprite_Manager(sprite_manager);
  m_item.Set_Sprite_Manager(sprite_manager);
}

void cItemBox::Update(void) {
  if (!m_item_counter) {
    return;
  }

  m_item.Move(0.0f, 4.0f);

  if (m_item_counter_mod) {
    m_item_counter += pFramerate->m_speed_factor * 10.0f;

    if (m_item_counter >= 90.0f) {
      m_item_counter_mod = false;
      m_item_counter = 90.0f;
    }
  } else {
    m_item_counter -= pFramerate->m_speed_factor * 10.0f;

    if (m_item_counter <= 0.0f) {
      m_item_counter_mod = true;
      m_item_counter = 1.0f;
    }
  }

  if (m_item.m_pos_y > pLevel_Manager->m_camera.m_limit_rect.m_y) {
    Reset();
  }

  std::unique_ptr<cObjectCollisionType> col_list =
      m_item.Collision_Check(&m_item.m_col_rect, COLLIDE_ONLY_BLOCKING);

  // if colliding with the player
  if (col_list->Is_Included(TYPE_PLAYER)) {
    // player can send an item back
    SpriteType const item_id_temp = m_item_id;
    Reset();
    pLevel_Player->Get_Item(item_id_temp, true);
  }
}

void cItemBox::Draw(cSurface_Request* request /* = nullptr */) {
  if (editor_enabled || Game_Mode == MODE_OVERWORLD || Game_Mode == MODE_MENU) {
    return;
  }

  if (m_item_id && m_item.m_image) {
    // with alpha
    if (m_item_counter) {
      m_item.Set_Color(255, 255, 255, 100 + static_cast<Uint8>(m_item_counter));
    }

    m_item.Draw();
  }

  Set_Color(m_box_color.red, m_box_color.green, m_box_color.blue);
  cHudSprite::Draw();
}

void cItemBox::Set_Item(SpriteType item_type, bool sound /* = 1 */) {
  // play sound
  if (sound) {
    pAudio->Play_Sound("itembox_set.ogg");
  }
  // reset data
  Reset();

  // reset startposition
  m_item.Set_Pos(0.0f, 0.0f, true);
  // reset color
  m_item.Set_Color(white);

  if (item_type == TYPE_MUSHROOM_DEFAULT) {
    m_box_color = Color(static_cast<Uint8>(250), 50, 50);
    m_item.Set_Image(pVideo->Get_Surface("game/items/mushroom_red.png"));
  } else if (item_type == TYPE_FIREPLANT) {
    m_box_color = Color(static_cast<Uint8>(250), 200, 150);
    m_item.Set_Image(pVideo->Get_Surface("game/items/fireplant.png"));
  } else if (item_type == TYPE_MUSHROOM_BLUE) {
    m_box_color = Color(static_cast<Uint8>(100), 100, 250);
    m_item.Set_Image(pVideo->Get_Surface("game/items/mushroom_blue.png"));
  }

  if (m_item.m_image) {
    m_item.Set_Pos(m_pos_x - ((m_item.m_image->m_w - m_rect.m_w) / 2),
                   m_pos_y - ((m_item.m_image->m_h - m_rect.m_h) / 2));
  }

  m_item_id = item_type;
}

void cItemBox::Request_Item(void) {
  if (!m_item_id || m_item_counter) {
    return;
  }

  pAudio->Play_Sound("itembox_get.ogg");

  m_item_counter = 255.0f;
  // draw item with camera
  m_item.Set_Ignore_Camera(false);
  m_item.Set_Pos(m_item.m_pos_x + pActive_Camera->m_x,
                 m_item.m_pos_y + pActive_Camera->m_y);
}

void cItemBox::Push_back(void) {
  m_item_counter = 0.0f;
  m_item_counter_mod = false;

  // draw item without camera
  m_item.Set_Ignore_Camera(true);
  m_item.Set_Pos(m_item.m_start_pos_x, m_item.m_start_pos_y);
  m_item.Set_Color(white);
}

void cItemBox::Reset(void) {
  m_item.Set_Ignore_Camera(true);
  m_item_id = TYPE_UNDEFINED;
  m_item_counter = 0.0f;
  m_item_counter_mod = false;
  m_box_color = white;
}

/* *** *** *** *** *** *** cDebugDisplay *** *** *** *** *** *** *** *** *** *** *** */

cDebugDisplay::cDebugDisplay(cSprite_Store* sprite_manager)
    : cStatusText(sprite_manager) {
  m_type = TYPE_HUD_DEBUG;
  m_name = "HUD Debug";

  m_text.clear();
  m_text_old.clear();

  // debug box text data
  m_game_mode_last = MODE_NOTHING;
  m_level_old = ".";
  m_obj_counter = -1;
  m_pass_counter = -1;
  m_mass_counter = -1;
  m_enemy_counter = -1;
  m_active_counter = -1;

  // debug text window
  m_window_debug_text =
      CEGUI::WindowManager::getSingleton().loadWindowLayout("debugtext.layout");
  pGuiSystem->getGUISheet()->addChildWindow(m_window_debug_text);
  // debug text
  m_text_debug_text = static_cast<CEGUI::Window*>(
      CEGUI::WindowManager::getSingleton().getWindow("text_debugmessage"));
  // hide
  m_text_debug_text->setVisible(false);

  // debug box positions
  float const tempx = static_cast<float>(game_res_w) - 200.0f;
  float tempy = (static_cast<float>(game_res_h) / 2) - 250.0f;

  for (unsigned int i = 0; i < 23; i++) {
    auto hud_sprite = std::make_unique<cHudSprite>(m_sprite_manager);
    hud_sprite->Set_Pos(tempx, tempy);
    m_sprites.push_back(std::move(hud_sprite));
    m_sprites[i]->Set_Shadow(black, 1);
    m_sprites[i]->m_pos_z = m_pos_z;

    // not the framerate text
    if (i > 2) {
      tempy += 19.0f;
    }

    // active box
    if (i > 10 && i < 16) {
      m_sprites[i]->Set_Pos_X(m_sprites[i]->m_start_pos_x + 5.0f, true);
    }
  }

  // fps display position
  m_sprites[0]->Set_Pos(15.0f, 5.0f, true);
  // average
  m_sprites[1]->Set_Pos(290.0f, 5.0f, true);
  // speed factor
  m_sprites[2]->Set_Pos(480.0f, 5.0f, true);

  // Debug type text
  m_sprites[4]->Set_Image(
      pFont->Render_Text(pFont->m_font_small, _("Level"), lightblue),
      false);
  m_sprites[16]->Set_Image(
      pFont->Render_Text(pFont->m_font_small, _("Player"), lightblue),
      false);

  m_counter = 0.0f;
}

cDebugDisplay::~cDebugDisplay(void) {
  pGuiSystem->getGUISheet()->removeChildWindow(m_window_debug_text);
  CEGUI::WindowManager::getSingleton().destroyWindow(m_window_debug_text);

  m_sprites.clear();
}

void cDebugDisplay::Update(void) {
  // no text to display
  if (m_text.empty()) {
    return;
  }

  // if display time passed hide the text display
  if (m_counter <= 0) {
    m_text.clear();
    m_text_old.clear();

    m_text_debug_text->setVisible(false);
    return;
  }

  // update counter
  m_counter -= pFramerate->m_speed_factor;

  // set new text
  if (m_text.compare(m_text_old) != 0) {
    m_text_old = m_text;
    CEGUI::String const gui_text =
        reinterpret_cast<const CEGUI::utf8*>(m_text.c_str());

    // display the new text
    m_text_debug_text->setText(gui_text);
    m_text_debug_text->setVisible(true);

    // update position
    CEGUI::Font const* font =
        &CEGUI::FontManager::getSingleton().get("bluebold_medium");
    float text_width = font->getTextExtent(gui_text) * global_downscalex;
    float text_height = font->getLineSpacing() * global_downscaley;

    // fixme : works only correctly for one too long line
    if (text_width > 800.0f) {
      // add wrapped newlines
      text_height *= 1 + static_cast<int>(text_width / 800.0f);
      text_width = 800.0f;
    }

    // add newlines
    text_height *= 1 + std::count(m_text.begin(), m_text.end(), '\n');

    m_text_debug_text->setSize(
        CEGUI::UVector2(CEGUI::UDim(0, (text_width + 15) * global_upscalex),
                        CEGUI::UDim(0, (text_height + 15) * global_upscaley)));
    m_text_debug_text->setXPosition(CEGUI::UDim(
        0,
        ((game_res_w * 0.5f) - text_width * 0.5f) * global_upscalex));
  }
}

void cDebugDisplay::Draw(cSurface_Request* request /* = nullptr */) {
  // debug mod info
  Draw_Debug_Mode();
  Draw_Performance_Debug_Mode();
}

void cDebugDisplay::Set_Text(
    const std::string& ntext,
    float display_time /* = speedfactor_fps * 2.0f */) {
  m_text = ntext;

  if (m_text.empty()) {
    m_text = m_text_old;
    m_text_old.clear();  // was m_text_old.empty() (a no-op query)

    m_counter = 0;
    return;
  }

  m_counter = display_time;
}

void cDebugDisplay::Draw_fps(void) {
  // ### Frames per Second
  m_sprites[0]->Set_Image(
      pFont->Render_Text(
          pFont->m_font_very_small,
          _("FPS : best ") +
              std::to_string(static_cast<int>(pFramerate->m_fps_best)) +
              _(", worst ") +
              std::to_string(static_cast<int>(pFramerate->m_fps_worst)) +
              _(", current ") +
              std::to_string(static_cast<int>(pFramerate->m_fps)),
          white),
      false);
  // average
  m_sprites[1]->Set_Image(
      pFont->Render_Text(pFont->m_font_very_small,
                         _("average ") + std::to_string(static_cast<int>(
                                             pFramerate->m_fps_average)),
                         white),
      false);
  // speed factor
  m_sprites[2]->Set_Image(
      pFont->Render_Text(
          pFont->m_font_very_small,
          _("Speed factor ") + float_to_string(pFramerate->m_speed_factor, 4),
          white),
      false);
}

void cDebugDisplay::Draw_Debug_Mode(void) {
  if (!game_debug ||
      (Game_Mode == MODE_LEVEL && pLevel_Player->m_maryo_type == MARYO_DEAD)) {
    return;
  }

  /* ### Extend
	- Ground Object name, position and velocity
	*/

  // black background
  Color const color = blackalpha128;
  pVideo->Draw_Rect(static_cast<float>(game_res_w) - 205,
                    static_cast<float>(game_res_h) * 0.08f,
                    190,
                    390,
                    m_pos_z - 0.00001f,
                    &color);

  // Active objects rect
  auto request = std::make_unique<cRect_Request>();
  pVideo->Draw_Rect(m_sprites[11]->m_pos_x - 4,
                    m_sprites[11]->m_pos_y - 4,
                    135,
                    95,
                    m_pos_z,
                    &white,
                    request.get());
  request->m_filled = false;
  pRenderer->Add(std::move(request));

  // fps
  Draw_fps();

  std::string temp_text;

  // Camera position
  temp_text = _("Camera : X ") +
              std::to_string(static_cast<int>(pActive_Camera->m_x)) + ", Y " +
              std::to_string(static_cast<int>(pActive_Camera->m_y));
  m_sprites[3]->Set_Image(
      pFont->Render_Text(pFont->m_font_very_small, temp_text, white),
      false);

  // Level information
  if (pActive_Level->m_level_filename.compare(m_level_old) != 0) {
    std::string const lvl_text =
        _("Name : ") +
        Trim_Filename(pActive_Level->m_level_filename, false, false);
    m_level_old = pActive_Level->m_level_filename;

    m_sprites[5]->Set_Image(
        pFont->Render_Text(pFont->m_font_very_small, lvl_text, white),
        false);
  }

  // Level objects
  if (m_obj_counter != static_cast<int>(m_sprite_manager->size())) {
    m_obj_counter = m_sprite_manager->size();

    temp_text = _("Objects : ") + std::to_string(m_obj_counter);
    m_sprites[6]->Set_Image(
        pFont->Render_Text(pFont->m_font_very_small, temp_text, white),
        false);
  }
  // Passive
  if (m_pass_counter !=
      static_cast<int>(m_sprite_manager->Get_Size_Array(ARRAY_PASSIVE))) {
    m_pass_counter =
        static_cast<int>(m_sprite_manager->Get_Size_Array(ARRAY_PASSIVE));

    temp_text = _("Passive : ") + std::to_string(m_pass_counter);
    m_sprites[7]->Set_Image(
        pFont->Render_Text(pFont->m_font_very_small, temp_text, white),
        false);
  }
  // Massive
  if (m_mass_counter !=
      static_cast<int>(m_sprite_manager->Get_Size_Array(ARRAY_MASSIVE))) {
    m_mass_counter =
        static_cast<int>(m_sprite_manager->Get_Size_Array(ARRAY_MASSIVE));

    temp_text = _("Massive : ") + std::to_string(m_mass_counter);
    m_sprites[8]->Set_Image(
        pFont->Render_Text(pFont->m_font_very_small, temp_text, white),
        false);
  }
  // Enemy
  if (m_enemy_counter !=
      static_cast<int>(m_sprite_manager->Get_Size_Array(ARRAY_ENEMY))) {
    m_enemy_counter =
        static_cast<int>(m_sprite_manager->Get_Size_Array(ARRAY_ENEMY));

    temp_text = _("Enemy : ") + std::to_string(m_enemy_counter);
    m_sprites[9]->Set_Image(
        pFont->Render_Text(pFont->m_font_very_small, temp_text, white),
        false);
  }
  // Active
  if (m_active_counter !=
      static_cast<int>(m_sprite_manager->Get_Size_Array(ARRAY_ACTIVE))) {
    m_active_counter =
        static_cast<int>(m_sprite_manager->Get_Size_Array(ARRAY_ACTIVE));

    temp_text = _("Active : ") + std::to_string(m_active_counter);
    m_sprites[10]->Set_Image(
        pFont->Render_Text(pFont->m_font_very_small, temp_text, white),
        false);

    // Halfmassive
    unsigned int halfmassive = 0;

    for (auto* sprite : m_sprite_manager->Objects()) {
      // get object pointer
      if (sprite->m_type == TYPE_HALFMASSIVE) {
        halfmassive++;
      }
    }

    temp_text =
        _("Halfmassive : ") + std::to_string(static_cast<int>(halfmassive));
    m_sprites[11]->Set_Image(
        pFont->Render_Text(pFont->m_font_very_small, temp_text, white),
        false);

    // Moving Platform
    unsigned int moving_platform = 0;

    for (auto* sprite : m_sprite_manager->Objects()) {
      // get object pointer
      if (sprite->m_type == TYPE_MOVING_PLATFORM) {
        moving_platform++;
      }
    }

    temp_text = _("Moving Platform : ") +
                std::to_string(static_cast<int>(moving_platform));
    m_sprites[12]->Set_Image(
        pFont->Render_Text(pFont->m_font_very_small, temp_text, white),
        false);

    // Goldbox
    unsigned int goldbox = 0;

    for (auto* sprite : m_sprite_manager->Objects()) {
      // get object pointer
      if (sprite->m_type == TYPE_BONUS_BOX) {
        const cBonusBox* bonusbox = static_cast<const cBonusBox*>(sprite);

        if (bonusbox->box_type == TYPE_GOLDPIECE) {
          goldbox++;
        }
      }
    }

    temp_text = _("Goldbox : ") + std::to_string(static_cast<int>(goldbox));
    m_sprites[13]->Set_Image(
        pFont->Render_Text(pFont->m_font_very_small, temp_text, white),
        false);

    // Bonusbox
    unsigned int bonusbox_count = 0;

    for (auto* sprite : m_sprite_manager->Objects()) {
      // get object pointer
      if (sprite->m_type == TYPE_BONUS_BOX) {
        const cBonusBox* bonusbox = static_cast<const cBonusBox*>(sprite);

        if (bonusbox->box_type != TYPE_GOLDPIECE) {
          bonusbox_count++;
        }
      }
    }

    temp_text =
        _("Bonusbox : ") + std::to_string(static_cast<int>(bonusbox_count));
    m_sprites[14]->Set_Image(
        pFont->Render_Text(pFont->m_font_very_small, temp_text, white),
        false);

    // Other
    unsigned int const active_other =
        static_cast<unsigned int>(m_active_counter) - halfmassive -
        moving_platform - goldbox - bonusbox_count;

    temp_text = _("Other : ") + std::to_string(static_cast<int>(active_other));
    m_sprites[15]->Set_Image(
        pFont->Render_Text(pFont->m_font_very_small, temp_text, white),
        false);
  }

  // Player information
  // position x
  temp_text = "X1 " + float_to_string(pActive_Player->m_pos_x, 4) + "  X2 " +
              float_to_string(
                  pLevel_Player->m_col_rect.m_x + pLevel_Player->m_col_rect.m_w,
                  4);
  m_sprites[17]->Set_Image(
      pFont->Render_Text(pFont->m_font_very_small, temp_text, white),
      false);
  // position y
  temp_text = "Y1 " + float_to_string(pActive_Player->m_pos_y, 4) + "  Y2 " +
              float_to_string(
                  pLevel_Player->m_col_rect.m_y + pLevel_Player->m_col_rect.m_h,
                  4);
  m_sprites[18]->Set_Image(
      pFont->Render_Text(pFont->m_font_very_small, temp_text, white),
      false);
  // velocity
  temp_text = _("Velocity X ") + float_to_string(pLevel_Player->m_velx, 2) +
              " ,Y " + float_to_string(pLevel_Player->m_vely, 2);
  m_sprites[19]->Set_Image(
      pFont->Render_Text(pFont->m_font_very_small, temp_text, white),
      false);
  // moving state
  temp_text = _("Moving State ") +
              std::to_string(static_cast<int>(pLevel_Player->m_state));
  m_sprites[20]->Set_Image(
      pFont->Render_Text(pFont->m_font_very_small, temp_text, white),
      false);
  // ground type
  std::string ground_type;
  if (pLevel_Player->m_ground_object) {
    ground_type =
        int_to_string(pLevel_Player->m_ground_object->m_massive_type) + " (" +
        Get_Massive_Type_Name(pLevel_Player->m_ground_object->m_massive_type) +
        ")";
  }
  temp_text = _("Ground ") + ground_type;
  m_sprites[21]->Set_Image(
      pFont->Render_Text(pFont->m_font_very_small, temp_text, white),
      false);
  // game mode
  if (Game_Mode != m_game_mode_last) {
    m_sprites[22]->Set_Image(
        pFont->Render_Text(pFont->m_font_very_small,
                           _("Game Mode : ") + int_to_string(Game_Mode),
                           white),
        false);
  }

  // draw text
  for (const auto& sprite : m_sprites) {
    sprite->Draw();
  }
}

void cDebugDisplay::Draw_Performance_Debug_Mode(void) {
  if (!game_debug_performance) {
    return;
  }

  std::string const temp_text;
  float ypos = game_res_h * 0.08f;

  // black background
  Color const color = blackalpha128;
  pVideo->Draw_Rect(15, ypos, 190, 390, m_pos_z - 0.00001f, &color);

  // don't draw it twice
  if (!game_debug) {
    // fps
    Draw_fps();
    m_sprites[0]->Draw();
    m_sprites[1]->Draw();
    m_sprites[2]->Draw();
  }

  vector<std::string> text_strings;
  // draw
  text_strings.emplace_back(_("Draw"));
  // overworld
  if (Game_Mode == MODE_OVERWORLD) {
    text_strings.push_back(
        _("World : ") + std::to_string(static_cast<int>(
                            pFramerate->m_perf_timer[PERF_DRAW_OVERWORLD].ms)));
    text_strings.emplace_back("- ");
    text_strings.emplace_back("- ");
    text_strings.emplace_back("- ");
    text_strings.emplace_back("- ");
  }
  // menu
  else if (Game_Mode == MODE_MENU) {
    text_strings.push_back(_("Menu : ") +
                           std::to_string(static_cast<int>(
                               pFramerate->m_perf_timer[PERF_DRAW_MENU].ms)));
    text_strings.emplace_back("- ");
    text_strings.emplace_back("- ");
    text_strings.emplace_back("- ");
    text_strings.emplace_back("- ");
  }
  // level settings
  else if (Game_Mode == MODE_LEVEL_SETTINGS) {
    text_strings.push_back(
        _("Level Settings : ") +
        std::to_string(static_cast<int>(
            pFramerate->m_perf_timer[PERF_DRAW_LEVEL_SETTINGS].ms)));
    text_strings.emplace_back("- ");
    text_strings.emplace_back("- ");
    text_strings.emplace_back("- ");
    text_strings.emplace_back("- ");
  }
  // level (default)
  else {
    text_strings.push_back(
        _("Level Layer 1 : ") +
        std::to_string(static_cast<int>(
            pFramerate->m_perf_timer[PERF_DRAW_LEVEL_LAYER1].ms)));
    text_strings.push_back(
        _("Level Player : ") +
        std::to_string(static_cast<int>(
            pFramerate->m_perf_timer[PERF_DRAW_LEVEL_PLAYER].ms)));
    text_strings.push_back(
        _("Level Layer 2 : ") +
        std::to_string(static_cast<int>(
            pFramerate->m_perf_timer[PERF_DRAW_LEVEL_LAYER2].ms)));
    text_strings.push_back(
        _("Level Hud : ") +
        std::to_string(static_cast<int>(
            pFramerate->m_perf_timer[PERF_DRAW_LEVEL_HUD].ms)));
    text_strings.push_back(
        _("Level Editor : ") +
        std::to_string(static_cast<int>(
            pFramerate->m_perf_timer[PERF_DRAW_LEVEL_EDITOR].ms)));
  }
  text_strings.push_back(_("Mouse : ") +
                         std::to_string(static_cast<int>(
                             pFramerate->m_perf_timer[PERF_DRAW_MOUSE].ms)));
  // update
  text_strings.emplace_back(_("Update"));
  // overworld
  if (Game_Mode == MODE_OVERWORLD) {
    text_strings.push_back(
        _("World : ") +
        std::to_string(static_cast<int>(
            pFramerate->m_perf_timer[PERF_UPDATE_OVERWORLD].ms)));
    text_strings.emplace_back("- ");
    text_strings.emplace_back("- ");
    text_strings.emplace_back("- ");
    text_strings.emplace_back("- ");
    text_strings.emplace_back("- ");
    text_strings.emplace_back("- ");
    text_strings.emplace_back("- ");
    text_strings.emplace_back("- ");
  }
  // menu
  else if (Game_Mode == MODE_MENU) {
    text_strings.push_back(_("Menu : ") +
                           std::to_string(static_cast<int>(
                               pFramerate->m_perf_timer[PERF_UPDATE_MENU].ms)));
    text_strings.emplace_back("- ");
    text_strings.emplace_back("- ");
    text_strings.emplace_back("- ");
    text_strings.emplace_back("- ");
    text_strings.emplace_back("- ");
    text_strings.emplace_back("- ");
    text_strings.emplace_back("- ");
    text_strings.emplace_back("- ");
  }
  // level settings
  else if (Game_Mode == MODE_LEVEL_SETTINGS) {
    text_strings.push_back(
        _("Level Settings : ") +
        std::to_string(static_cast<int>(
            pFramerate->m_perf_timer[PERF_UPDATE_LEVEL_SETTINGS].ms)));
    text_strings.emplace_back("- ");
    text_strings.emplace_back("- ");
    text_strings.emplace_back("- ");
    text_strings.emplace_back("- ");
    text_strings.emplace_back("- ");
    text_strings.emplace_back("- ");
    text_strings.emplace_back("- ");
    text_strings.emplace_back("- ");
  }
  // level (default)
  else {
    text_strings.push_back(
        _("process input : ") +
        std::to_string(static_cast<int>(
            pFramerate->m_perf_timer[PERF_UPDATE_PROCESS_INPUT].ms)));
    text_strings.push_back(
        _("level : ") + std::to_string(static_cast<int>(
                            pFramerate->m_perf_timer[PERF_UPDATE_LEVEL].ms)));
    text_strings.push_back(
        _("level editor : ") +
        std::to_string(static_cast<int>(
            pFramerate->m_perf_timer[PERF_UPDATE_LEVEL_EDITOR].ms)));
    text_strings.push_back(_("hud : ") +
                           std::to_string(static_cast<int>(
                               pFramerate->m_perf_timer[PERF_UPDATE_HUD].ms)));
    text_strings.push_back(
        _("player : ") + std::to_string(static_cast<int>(
                             pFramerate->m_perf_timer[PERF_UPDATE_PLAYER].ms)));
    text_strings.push_back(
        _("player collisions : ") +
        std::to_string(static_cast<int>(
            pFramerate->m_perf_timer[PERF_UPDATE_PLAYER_COLLISIONS].ms)));
    text_strings.push_back(
        _("level late : ") +
        std::to_string(static_cast<int>(
            pFramerate->m_perf_timer[PERF_UPDATE_LATE_LEVEL].ms)));
    text_strings.push_back(
        _("level collisions : ") +
        std::to_string(static_cast<int>(
            pFramerate->m_perf_timer[PERF_UPDATE_LEVEL_COLLISIONS].ms)));
    text_strings.push_back(
        _("camera : ") + std::to_string(static_cast<int>(
                             pFramerate->m_perf_timer[PERF_UPDATE_CAMERA].ms)));
  }

  // render
  text_strings.emplace_back(_("Render"));
  text_strings.push_back(_("Game : ") +
                         std::to_string(static_cast<int>(
                             pFramerate->m_perf_timer[PERF_RENDER_GAME].ms)));
  text_strings.push_back(_("Gui : ") +
                         std::to_string(static_cast<int>(
                             pFramerate->m_perf_timer[PERF_RENDER_GUI].ms)));
  text_strings.push_back(_("Buffer : ") +
                         std::to_string(static_cast<int>(
                             pFramerate->m_perf_timer[PERF_RENDER_BUFFER].ms)));

  unsigned int pos = 0;

  for (const auto& text_string : text_strings) {
    // sections
    float xpos = 20;
    ypos += 12;

    // move non header a bit to the right right
    if (pos != 0 && pos != 7 && pos != 17) {
      xpos += 10;
    }
    // if new group starts move a bit more down
    if (pos == 7 || pos == 17) {
      ypos += 10;
    }

    const std::string current_text = text_string;

    std::unique_ptr<cGL_Surface> surface_temp =
        pFont->Render_Text(pFont->m_font_small, current_text, white);

    // create request
    auto request = std::make_unique<cSurface_Request>();
    surface_temp->Blit(xpos, ypos, m_pos_z, request.get());
    request->m_delete_texture = true;

    // shadow
    request->m_shadow_pos = 1;
    request->m_shadow_color = black;

    // add request
    pRenderer->Add(std::move(request));

    surface_temp->m_auto_del_img = false;

    pos++;
  }
}

/* *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** */

cPlayerPoints* pHud_Points = nullptr;
cDebugDisplay* pHud_Debug = nullptr;
cGoldDisplay* pHud_Goldpieces = nullptr;
cLiveDisplay* pHud_Lives = nullptr;
cTimeDisplay* pHud_Time = nullptr;
cItemBox* pHud_Itembox = nullptr;

/* *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** */

}  // namespace SMC
