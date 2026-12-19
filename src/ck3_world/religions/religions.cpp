#include "religions.hpp"

#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <utility>

#include "CommonRegexes.h"
#include "Log.h"
#include "Parser.h"
#include "ParserHelpers.h"
#include "faith.hpp"
#include "religion.hpp"
#include "src/ck3_world/titles/title.hpp"
#include "src/ck3_world/titles/titles.hpp"

ck3::Religions::Religions(std::istream& input_stream)
{
   ParseReligions(input_stream);
}

void ck3::Religions::ParseReligions(std::istream& input_stream)
{
   registerKeyword("religions", [this](const std::string&, std::istream& input_stream) {
      ParseOnlyReligions(input_stream);
   });
   registerKeyword("faiths", [this](const std::string&, std::istream& input_stream) {
      ParseFaiths(input_stream);
   });
   registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
   parseStream(input_stream);
   clearRegisteredKeywords();
}

void ck3::Religions::ParseFaithDatabase(std::istream& input_stream)
{
   commonItems::parser database_parser;
   database_parser.registerKeyword("database", [this](const std::string&, std::istream& input_stream) {
      ParseFaiths(input_stream);
   });
   database_parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
   database_parser.parseStream(input_stream);
   database_parser.clearRegisteredKeywords();
}

void ck3::Religions::ParseRites(std::istream& input_stream)
{
   const auto parse_rite = [this](const std::string& rite_id, std::istream& input_stream) {
      const auto rite_blob = commonItems::stringOfItem(input_stream).getString();
      if (!rite_blob.contains('{'))  // deleted rite, id=none
      {
         return;
      }
      auto rite_stream = std::stringstream(rite_blob);
      std::string tag;
      std::string name;
      std::string source;
      long long faith_id = -1;
      std::unique_ptr<Faith> data;
      commonItems::parser rite_parser;
      rite_parser.registerKeyword("rite_type", [&tag](const std::string&, std::istream& input_stream) {
         tag = commonItems::singleString(input_stream).getString();
      });
      rite_parser.registerKeyword("faith", [&faith_id](const std::string&, std::istream& input_stream) {
         faith_id = commonItems::singleLlong(input_stream).getLlong();
      });
      rite_parser.registerKeyword("source", [&source](const std::string&, std::istream& input_stream) {
         source = commonItems::singleString(input_stream).getString();
      });
      // The rite's own name, doctrines and tenets, written as a faith's are.
      rite_parser.registerKeyword("data", [&data, &rite_id](const std::string&, std::istream& input_stream) {
         data = std::make_unique<Faith>(input_stream, std::stoll(rite_id));
      });
      rite_parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
      rite_parser.parseStream(rite_stream);
      if (data)
      {
         if (tag.empty())
         {
            tag = data->GetTag();
         }
         name = data->GetCustomName();
      }
      // CK3's own rites have their names in its localisation; only a campaign's own needs its name kept.
      const auto id = std::stoll(rite_id);
      const auto rite = std::make_shared<Faith>(id, tag, source == "historical" ? "" : name, faith_id);
      if (data)
      {
         rite->TakeRiteData(*data);
      }
      rites_.emplace(id, rite);
   };
   commonItems::parser database_parser;
   database_parser.registerKeyword("database", [&parse_rite](const std::string&, std::istream& input_stream) {
      commonItems::parser rites_parser;
      rites_parser.registerRegex(R"(\d+)", parse_rite);
      rites_parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
      rites_parser.parseStream(input_stream);
   });
   database_parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
   database_parser.parseStream(input_stream);
   database_parser.clearRegisteredKeywords();
}

void ck3::Religions::ParseOnlyReligions(std::istream& input_stream)
{
   commonItems::parser religions_parser;
   religions_parser.registerRegex(R"(\d+)", [this](const std::string& religion_id, std::istream& input_stream) {
      const auto religion_blob = commonItems::stringOfItem(input_stream).getString();
      if (!religion_blob.contains('{'))  // deleted religion, id=none
      {
         return;
      }
      auto religion_stream = std::stringstream(religion_blob);
      const auto new_religion = std::make_shared<Religion>(religion_stream, std::stoll(religion_id));
      religions_.insert(std::make_pair(new_religion->GetID(), new_religion));
   });
   religions_parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
   religions_parser.parseStream(input_stream);
   religions_parser.clearRegisteredKeywords();
}

void ck3::Religions::ParseFaiths(std::istream& input_stream)
{
   commonItems::parser faiths_parser;
   faiths_parser.registerRegex(R"(\d+)", [this](const std::string& faith_id, std::istream& input_stream) {
      const auto faith_blob = commonItems::stringOfItem(input_stream).getString();
      if (!faith_blob.contains('{'))  // deleted faith, id=none
      {
         return;
      }
      auto faith_stream = std::stringstream(faith_blob);
      const auto new_faith = std::make_shared<Faith>(faith_stream, std::stoll(faith_id));
      faiths_.insert(std::make_pair(new_faith->GetID(), new_faith));
   });
   faiths_parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
   faiths_parser.parseStream(input_stream);
   faiths_parser.clearRegisteredKeywords();
}

void ck3::Religions::LinkTitles(const Titles& titles)
{
   // Titles are keyed by name, and religious heads reference them by ID, so build a cache.
   std::map<long long, std::shared_ptr<Title>> id_title_map;
   for (const auto& title: titles.GetTitles())
   {
      id_title_map.insert(std::pair(title.second->GetID(), title.second));
   }

   for (const auto& faith: faiths_)
   {
      faith.second->LinkReligiousHead(id_title_map);
   }
   Log(LogLevel::Debug) << "Religious heads linked.";
}
void ck3::Religions::LinkReligions()
{
   // A rite's religion is its faith's, so faiths come first.
   for (const auto& faith: faiths_)
   {
      faith.second->LinkReligion(religions_);
   }
   for (const auto& rite: rites_)
   {
      rite.second->LinkParentFaith(faiths_, rite.second);
      rite.second->LinkReligion(religions_);
   }
   for (const auto& religion: religions_)
   {
      religion.second->LinkFaiths(faiths_);
   }
   Log(LogLevel::Debug) << "Religions linked.";
}