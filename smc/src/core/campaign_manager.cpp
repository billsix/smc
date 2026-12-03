/***************************************************************************
 * campaign_manager.cpp  -  class for handling campaigns
 *
 * copyright (C) 2010 - 2011 Florian Richter
 ***************************************************************************/
/*
   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; either version 3 of the License, or
   (at your option) any later version.
   
   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#include "../core/campaign_manager.h"
#include "../gui/hud.h"
#include "../core/game_core.h"
#include "../core/filesystem/filesystem.h"
#include "../core/filesystem/resource_manager.h"
#include "../core/i18n.h"
// CEGUI
#include "CEGUIXMLParser.h"
#include "CEGUIExceptions.h"

namespace SMC {

/* *** *** *** *** *** *** *** cCampaign *** *** *** *** *** *** *** *** *** *** */

cCampaign::cCampaign(void) {
  m_is_target_level = false;
  m_user = 0;
}

cCampaign::~cCampaign(void) = default;

/* *** *** *** *** *** *** *** cCampaign_Manager *** *** *** *** *** *** *** *** *** *** */

cCampaign_Manager::cCampaign_Manager(void) { Load(); }

cCampaign_Manager::~cCampaign_Manager(void) = default;

void cCampaign_Manager::Load(void) {
  std::string const user_dir =
      pResource_Manager->user_data_dir + USER_CAMPAIGN_DIR;
  std::string const game_dir = DATA_DIR "/" GAME_CAMPAIGN_DIR;

  vector<std::string> const user_files =
      Get_Directory_Files(pResource_Manager->user_data_dir + USER_CAMPAIGN_DIR,
                          "smccpn",
                          false,
                          false);
  vector<std::string> game_files =
      Get_Directory_Files(DATA_DIR "/" GAME_CAMPAIGN_DIR,
                          "smccpn",
                          false,
                          false);

  // get directory length for erasing
  int const user_dir_length = user_dir.length() + 1;
  int const game_dir_length = game_dir.length() + 1;

  for (const auto& user_file : user_files) {
    std::string user_name = user_file;
    std::unique_ptr<cCampaign> loaded = Load_Campaign(user_name);

    // remove base directory
    user_name.erase(0, static_cast<size_t>(user_dir_length));

    if (loaded) {
      cCampaign* campaign = Add(std::move(loaded));
      campaign->m_user = 1;

      // remove name from game files
      for (auto game_itr = game_files.begin(); game_itr != game_files.end();
           ++game_itr) {
        std::string game_name = (*game_itr);
        // remove base directory
        game_name.erase(0, static_cast<size_t>(game_dir_length));

        if (user_name.compare(game_name) == 0) {
          campaign->m_user = 2;
          game_files.erase(game_itr);
          break;
        }
      }
    }
  }

  for (const auto& game_file : game_files) {
    std::string const name = game_file;

    std::unique_ptr<cCampaign> campaign = Load_Campaign(name);

    if (campaign) {
      Add(std::move(campaign));
    }
  }
}

std::unique_ptr<cCampaign> cCampaign_Manager::Load_Campaign(
    const std::string& filename) {
  if (!File_Exists(filename)) {
    printf("Error : Campaign loading failed : %s\n", filename.c_str());
    return nullptr;
  }

  // the parser builds the campaign; take it over when parsing is done
  cCampaign_XML_Handler loader(filename);
  return std::move(loader.m_campaign);
}

cCampaign* cCampaign_Manager::Get_from_Name(const std::string& name) {
  for (const auto& campaign : m_objects) {
    if (campaign->m_name.compare(name) == 0) {
      return campaign.get();
    }
  }

  return nullptr;
}

/* *** *** *** *** *** *** *** cCampaign_XML_Handler *** *** *** *** *** *** *** *** *** *** */

cCampaign_XML_Handler::cCampaign_XML_Handler(const CEGUI::String& filename) {
  m_campaign = std::make_unique<cCampaign>();

  try {
// fixme : Workaround for std::string to CEGUI::String utf8 conversion. Check again if CEGUI 0.8 works with std::string utf8
#ifdef _WIN32
    CEGUI::System::getSingleton().getXMLParser()->parseXMLFile(
        *this,
        (const CEGUI::utf8*)filename.c_str(),
        DATA_DIR "/" GAME_SCHEMA_DIR
                 "/"
                 "Campaign.xsd",
        "");
#else
    CEGUI::System::getSingleton().getXMLParser()->parseXMLFile(
        *this,
        filename.c_str(),
        DATA_DIR "/" GAME_SCHEMA_DIR
                 "/"
                 "Campaign.xsd",
        "");
#endif
  }
  // catch CEGUI Exceptions
  catch (CEGUI::Exception& ex) {
    printf("Loading Campaign %s CEGUI Exception %s\n",
           filename.c_str(),
           ex.getMessage().c_str());
    pHud_Debug->Set_Text(_("Campaign Loading failed : ") +
                         (const std::string)ex.getMessage().c_str());
  }
}

cCampaign_XML_Handler::~cCampaign_XML_Handler(void) = default;

void cCampaign_XML_Handler::elementStart(
    const CEGUI::String& element,
    const CEGUI::XMLAttributes& attributes) {
  if (element == "property") {
    m_xml_attributes.add(attributes.getValueAsString("name"),
                         attributes.getValueAsString("value"));
  }
}

void cCampaign_XML_Handler::elementEnd(const CEGUI::String& element) {
  if (element == "property") {
    return;
  }

  if (element == "information") {
    m_campaign->m_name = m_xml_attributes.getValueAsString("name").c_str();
    m_campaign->m_description =
        m_xml_attributes.getValueAsString("description").c_str();
    m_campaign->m_last_saved = static_cast<time_t>(string_to_int64(
        m_xml_attributes.getValueAsString("save_time").c_str()));
  } else if (element == "target") {
    m_campaign->m_target = m_xml_attributes.getValueAsString("name").c_str();
    m_campaign->m_is_target_level = m_xml_attributes.getValueAsBool("is_level");
  } else if (element == "campaign") {
    // ignore
  } else if (element.length()) {
    printf("Warning : Campaign Unknown Element : %s\n", element.c_str());
  }

  // clear
  m_xml_attributes = CEGUI::XMLAttributes();
}

/* *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** */

cCampaign_Manager* pCampaign_Manager = nullptr;

/* *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** *** */

}  // namespace SMC
