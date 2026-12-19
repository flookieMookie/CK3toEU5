#include "province_holding.hpp"

#include <iostream>
#include <sstream>
#include <string>

#include "CommonRegexes.h"
#include "Parser.h"
#include "ParserHelpers.h"
#include "building.hpp"
#include "districts.hpp"

ck3::ProvinceHolding::ProvinceHolding(std::istream& input_stream)
{
   commonItems::parser parser;
   parser.registerKeyword("holding", [this](const std::string&, std::istream& input_stream) {
      ParseHolding(input_stream);
   });
   parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
   parser.parseStream(input_stream);
   parser.clearRegisteredKeywords();
}

void ck3::ProvinceHolding::ParseHolding(std::istream& input_stream)
{
   commonItems::parser parser;
   parser.registerKeyword("type", [this](const std::string&, std::istream& input_stream) {
      holding_type_ = commonItems::singleString(input_stream).getString();
   });
   parser.registerKeyword("special_building_type", [this](const std::string&, std::istream& input_stream) {
      special_building_ = commonItems::singleString(input_stream).getString();
   });
   parser.registerKeyword("duchy_capital_building", [this](const std::string&, std::istream& input_stream) {
      // The building itself, or since CK3 1.21 the ID of the district it stands in.
      const auto item = commonItems::stringOfItem(input_stream).getString();
      std::stringstream item_stream(item);
      if (item.find('{') != std::string::npos)
      {
         duchy_capital_building_ = Building(item_stream);
      }
      else
      {
         duchy_capital_district_ = commonItems::singleLlong(item_stream).getLlong();
      }
   });
   // The districts of CK3 1.21: those in the holding's slots, and the one that is the holding itself.
   // "oscar_" names are what the bundled rakaly calls keys it was built too early to know.
   parser.registerRegex("oscar_104|districts", [this](const std::string&, std::istream& input_stream) {
      const auto districts = commonItems::getLlongs(input_stream);
      districts_.insert(districts_.end(), districts.begin(), districts.end());
   });
   parser.registerKeyword("oscar_116", [this](const std::string&, std::istream& input_stream) {
      districts_.push_back(commonItems::singleLlong(input_stream).getLlong());
   });
   parser.registerKeyword("buildings", [this](const std::string&, std::istream& input_stream) {
      const auto building_blobs = commonItems::blobList(input_stream).getBlobs();
      for (const auto& blob: building_blobs)
      {
         auto blob_stream = std::stringstream(blob);
         const auto new_building = Building(blob_stream);
         if (!new_building.GetType().empty())
         {
            buildings_.push_back(new_building);
         }
      }
   });
   parser.registerKeyword("income", [this](const std::string&, std::istream& input_stream) {
      income_ = commonItems::singleDouble(input_stream).getDouble();
   });
   parser.registerKeyword("barter_goods", [this](const std::string&, std::istream& input_stream) {
      barter_goods_ = commonItems::singleDouble(input_stream).getDouble();
   });
   parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
   parser.parseStream(input_stream);
   parser.clearRegisteredKeywords();
}

void ck3::ProvinceHolding::LinkDistricts(const Districts& districts)
{
   for (const auto district: districts_)
   {
      const auto built = districts.GetBuildings(district);
      buildings_.insert(buildings_.end(), built.begin(), built.end());
   }
   if (duchy_capital_district_.has_value())
   {
      if (const auto built = districts.GetBuildings(*duchy_capital_district_); !built.empty())
      {
         duchy_capital_building_ = built.front();
      }
   }
}
