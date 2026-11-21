#include "faith.hpp"

#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "religion.hpp"
#include "src/ck3_world/id_pointer_pair.hpp"
#include "src/ck3_world/titles/title.hpp"

namespace
{
const long long kNoReligiousHeadId = 4294967295;
}  // namespace

ck3::Faith::Faith(std::istream& input_stream, long long faith_id): faith_id_(faith_id)
{
   ParseFaith(input_stream);
}

ck3::Faith::Faith(const long long rite_id, std::string tag, std::string custom_name, const long long parent_faith_id):
    faith_id_(rite_id),
    tag_(std::move(tag)),
    custom_name_(std::move(custom_name)),
    parent_faith_(IdPointerPair<Faith>(parent_faith_id))
{
}

std::optional<std::string> ck3::Faith::GetTenetStatus(const std::string& tenet) const
{
   if (const auto status = tenet_statuses_.find(tenet); status != tenet_statuses_.end())
   {
      return status->second;
   }
   if (tenets_.contains(tenet))
   {
      return "core";
   }
   return std::nullopt;
}

void ck3::Faith::TakeRiteData(const Faith& data)
{
   doctrines_ = data.doctrines_;
   tenets_ = data.tenets_;
   tenet_statuses_ = data.tenet_statuses_;
   color_ = data.color_;
   is_reformed_ = data.is_reformed_;
   if (!custom_name_.empty())
   {
      custom_adjective_ = data.custom_adjective_;
      description_ = data.description_;
   }
}

std::shared_ptr<ck3::Faith> ck3::Faith::GetParentFaith() const
{
   return parent_faith_.has_value() ? parent_faith_->GetPointer().lock() : nullptr;
}

void ck3::Faith::LinkParentFaith(const std::map<long long, std::shared_ptr<Faith>>& faiths,
    const std::shared_ptr<Faith>& self)
{
   if (!parent_faith_.has_value())
   {
      return;
   }
   const auto parent = faiths.find(parent_faith_->GetID());
   if (parent == faiths.end())
   {
      Log(LogLevel::Warning) << "Rite " << tag_ << " belongs to faith " << parent_faith_->GetID()
                             << " which has no definition, ignoring it.";
      return;
   }
   parent_faith_->SetPointer(parent->second);
   religion_ = IdPointerPair<Religion>(parent->second->GetReligion().GetID());
   auto& rites = parent->second->rites_;
   if (faith_id_ == parent->second->main_rite_id_)
   {
      rites.insert(rites.begin(), self);
   }
   else
   {
      rites.push_back(self);
   }
}

void ck3::Faith::ParseFaith(std::istream& input_stream)
{
   registerKeyword("tag", [this](const std::string&, std::istream& input_stream) {
      tag_ = commonItems::singleString(input_stream).getString();
   });
   registerKeyword("doctrine", [this](const std::string&, std::istream& input_stream) {
      ParseDoctrine(input_stream);
   });
   registerKeyword("religion", [this](const std::string&, std::istream& input_stream) {
      religion_ = IdPointerPair<Religion>(commonItems::singleLlong(input_stream).getLlong());
   });
   registerKeyword("faith_type", [this](const std::string&, std::istream& input_stream) {
      faith_type_ = commonItems::singleString(input_stream).getString();
   });
   // CK3 1.20 names a faith's tenets on their own, and lists each with its standing.
   registerKeyword("tenet", [this](const std::string&, std::istream& input_stream) {
      tenets_.insert(commonItems::singleString(input_stream).getString());
   });
   registerKeyword("tenets", [this](const std::string&, std::istream& input_stream) {
      for (const auto& blob: commonItems::blobList(input_stream).getBlobs())
      {
         auto blob_stream = std::stringstream("{" + blob + "}");
         std::string tenet;
         std::string status;
         commonItems::parser tenet_parser;
         tenet_parser.registerKeyword("tenet", [&tenet](const std::string&, std::istream& stream) {
            tenet = commonItems::singleString(stream).getString();
         });
         tenet_parser.registerKeyword("status", [&status](const std::string&, std::istream& stream) {
            status = commonItems::singleString(stream).getString();
         });
         tenet_parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
         tenet_parser.parseStream(blob_stream);
         if (!tenet.empty())
         {
            tenet_statuses_[tenet] = status;
         }
      }
   });
   registerKeyword("historical", [this](const std::string&, std::istream& input_stream) {
      historical_ = commonItems::singleString(input_stream).getString() == "yes";
   });
   registerKeyword("color", [this](const std::string&, std::istream& input_stream) {
      color_ = commonItems::Color::Factory().getColor(input_stream);
   });
   registerKeyword("main_rite", [this](const std::string&, std::istream& input_stream) {
      main_rite_id_ = commonItems::singleLlong(input_stream).getLlong();
   });
   registerKeyword("name", [this](const std::string&, std::istream& input_stream) {
      custom_name_ = commonItems::singleString(input_stream).getString();
   });
   registerKeyword("adjective", [this](const std::string&, std::istream& input_stream) {
      custom_adjective_ = commonItems::singleString(input_stream).getString();
   });
   registerKeyword("religious_head", [this](const std::string&, std::istream& input_stream) {
      const long long religious_head_id = commonItems::singleLlong(input_stream).getLlong();
      if (religious_head_id == kNoReligiousHeadId)
      {
         religious_head_ = std::nullopt;
      }
      else
      {
         religious_head_ = IdPointerPair<Title>(religious_head_id);
      }
   });
   registerKeyword("desc", [this](const std::string&, std::istream& input_stream) {
      description_ = commonItems::singleString(input_stream).getString();
   });
   registerKeyword("icon", [this](const std::string&, std::istream& input_stream) {
      icon_path_ = commonItems::singleString(input_stream).getString();
   });
   registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
   parseStream(input_stream);
   clearRegisteredKeywords();
}

void ck3::Faith::ParseDoctrine(std::istream& input_stream)
{
   const std::string doctrine = commonItems::singleString(input_stream).getString();
   if (doctrine.starts_with("tenet"))
   {
      tenets_.insert(doctrine);
   }
   else
   {
      doctrines_.insert(doctrine);
   }
   if (doctrine.contains("unreformed"))
   {  // every unreformed faith has a special doctrine differing in name based on region
      is_reformed_ = false;
   }
}

void ck3::Faith::LinkReligiousHead(const std::map<long long, std::shared_ptr<Title>>& title_map)
{
   if (!religious_head_.has_value())
   {
      return;
   }
   const auto& title = title_map.find(religious_head_->GetID());
   if (title != title_map.end())
   {
      religious_head_->SetPointer(title->second);
   }
   else
   {
      // Not fatal: a head of faith title can be destroyed, or come from a mod we haven't loaded.
      Log(LogLevel::Warning) << "Faith " << faith_id_ << " has religious head title " << religious_head_->GetID()
                             << " that doesn't exist in save! Leaving it unlinked.";
   }
}

void ck3::Faith::LinkReligion(const std::map<long long, std::shared_ptr<Religion>>& religion_map)
{
   if (religion_map.contains(religion_.GetID()))
   {
      religion_.SetPointer(religion_map.at(religion_.GetID()));
   }
   else
   {
      // The link is left empty rather than aborting the conversion.
      Log(LogLevel::Warning) << "Faith " << faith_id_ << " belongs to religion " << religion_.GetID()
                             << " which has no definition, ignoring it.";
   }
}