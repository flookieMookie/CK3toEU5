#include "county_detail.hpp"

#include <iostream>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

#include "CommonRegexes.h"
#include "Log.h"
#include "Parser.h"
#include "ParserHelpers.h"
#include "src/ck3_world/cultures/culture.hpp"
#include "src/ck3_world/id_pointer_pair.hpp"
#include "src/ck3_world/religions/faith.hpp"


ck3::CountyDetail::CountyDetail(std::istream& input_stream, std::string county_key): county_key_(std::move(county_key))
{
   ParseCountyDetails(input_stream);
}

void ck3::CountyDetail::ParseCountyDetails(std::istream& input_stream)
{
   commonItems::parser parser;
   // CK3 1.21 renamed development to prosperity, on the same scale. "axel_30" is what the bundled
   // rakaly, older than that version, calls it.
   parser.registerRegex("development|prosperity|axel_30", [this](const std::string&, std::istream& input_stream) {
      development_ = commonItems::singleInt(input_stream).getInt();
   });
   parser.registerKeyword("culture", [this](const std::string&, std::istream& input_stream) {
      culture_ = IdPointerPair<Culture>(commonItems::singleLlong(input_stream).getLlong());
   });
   parser.registerKeyword("faith", [this](const std::string&, std::istream& input_stream) {
      faith_ = IdPointerPair<Faith>(commonItems::singleLlong(input_stream).getLlong());
   });
   parser.registerKeyword("rite", [this](const std::string&, std::istream& input_stream) {
      faith_ = IdPointerPair<Faith>(commonItems::singleLlong(input_stream).getLlong());
      by_rite_ = true;
   });
   parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
   parser.parseStream(input_stream);
   parser.clearRegisteredKeywords();
}

void ck3::CountyDetail::LinkCulture(const std::map<long long, std::shared_ptr<Culture>>& cultures_map)
{
   if (cultures_map.contains(culture_.GetID()))
   {
      culture_.SetPointer(cultures_map.at(culture_.GetID()));
   }
   else
   {
      // The link is left empty rather than aborting the conversion; everything reading it checks.
      Log(LogLevel::Warning) << "County details " << county_key_ << " has culture " << culture_.GetID()
                             << " which has no definition, ignoring it.";
   }
}
void ck3::CountyDetail::LinkFaith(const std::map<long long, std::shared_ptr<Faith>>& faiths_map,
    const std::map<long long, std::shared_ptr<Faith>>& rites_map)
{
   const auto& map = by_rite_ ? rites_map : faiths_map;
   if (map.contains(faith_.GetID()))
   {
      faith_.SetPointer(map.at(faith_.GetID()));
   }
   else
   {
      Log(LogLevel::Warning) << "County details " << county_key_ << " has " << (by_rite_ ? "rite " : "faith ")
                             << faith_.GetID() << " which has no definition, ignoring it.";
   }
}
