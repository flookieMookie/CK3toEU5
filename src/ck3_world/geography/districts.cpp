#include "districts.hpp"

#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "CommonRegexes.h"
#include "Parser.h"
#include "ParserHelpers.h"
#include "building.hpp"

namespace
{
// Both are written as database={ 1={ ... } 2=none 3={ ... } }.
void ParseDatabase(std::istream& input_stream, const std::function<void(long long, std::istream&)>& read_entry)
{
   commonItems::parser parser;
   parser.registerKeyword("database", [&read_entry](std::istream& input_stream) {
      commonItems::parser entries;
      entries.registerRegex(R"(\d+)", [&read_entry](const std::string& id, std::istream& input_stream) {
         const auto entry = commonItems::stringOfItem(input_stream).getString();
         if (entry.find('{') != std::string::npos)
         {
            std::stringstream entry_stream(entry);
            read_entry(std::stoll(id), entry_stream);
         }
      });
      entries.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
      entries.parseStream(input_stream);
      entries.clearRegisteredKeywords();
   });
   parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
   parser.parseStream(input_stream);
   parser.clearRegisteredKeywords();
}
}  // namespace

void ck3::Districts::ParseDistricts(std::istream& input_stream)
{
   ParseDatabase(input_stream, [this](const long long id, std::istream& entry) {
      std::vector<long long> buildings;
      commonItems::parser parser;
      parser.registerKeyword("buildings", [&buildings](std::istream& input_stream) {
         buildings = commonItems::getLlongs(input_stream);
      });
      parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
      parser.parseStream(entry);
      parser.clearRegisteredKeywords();
      building_ids_.insert_or_assign(id, std::move(buildings));
   });
}

void ck3::Districts::ParseBuildings(std::istream& input_stream)
{
   ParseDatabase(input_stream, [this](const long long id, std::istream& entry) {
      buildings_.insert_or_assign(id, Building(entry));
   });
}

std::vector<ck3::Building> ck3::Districts::GetBuildings(const long long district_id) const
{
   std::vector<Building> built;
   const auto district = building_ids_.find(district_id);
   if (district == building_ids_.end())
   {
      return built;
   }
   for (const auto building_id: district->second)
   {
      if (const auto building = buildings_.find(building_id); building != buildings_.end())
      {
         built.push_back(building->second);
      }
   }
   return built;
}
