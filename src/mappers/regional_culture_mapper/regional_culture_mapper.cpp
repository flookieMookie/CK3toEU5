#include "regional_culture_mapper.hpp"

#include <algorithm>
#include <fstream>

#include "CommonRegexes.h"
#include "Log.h"
#include "Parser.h"
#include "ParserHelpers.h"

mappers::RegionalCultureMapper::RegionalCultureMapper(std::istream& input_stream)
{
   Parse(input_stream);
}

mappers::RegionalCultureMapper::RegionalCultureMapper(const std::filesystem::path& file_path)
{
   std::ifstream file_stream(file_path);
   if (!file_stream.is_open())
   {
      Log(LogLevel::Warning) << "Could not open " << file_path.string() << " - cultures convert one to one.";
      return;
   }
   Parse(file_stream);
   Log(LogLevel::Info) << "<> Loaded " << rules_.size() << " regional culture rules.";
}

void mappers::RegionalCultureMapper::Parse(std::istream& input_stream)
{
   commonItems::parser parser;
   parser.registerKeyword("link", [this](std::istream& input_stream) {
      Rule rule;
      commonItems::parser link_parser;
      link_parser.registerKeyword("eu5", [&rule](std::istream& input_stream) {
         rule.eu5 = commonItems::getString(input_stream);
      });
      link_parser.registerKeyword("ck3", [&rule](std::istream& input_stream) {
         rule.ck3.insert(commonItems::getString(input_stream));
      });
      link_parser.registerKeyword("region", [&rule](std::istream& input_stream) {
         rule.places.insert(commonItems::getString(input_stream));
      });
      link_parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
      link_parser.parseStream(input_stream);
      // A rule without a place is a one to one mapping, which culture_map.txt already does.
      if (!rule.eu5.empty() && !rule.ck3.empty() && !rule.places.empty())
      {
         rules_.push_back(std::move(rule));
      }
   });
   parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
   parser.parseStream(input_stream);
}

std::optional<std::string> mappers::RegionalCultureMapper::Match(const std::string& ck3_culture,
    const std::vector<std::string>& places) const
{
   for (const auto& rule: rules_)
   {
      if (rule.ck3.contains(ck3_culture) && std::ranges::any_of(places, [&rule](const std::string& place) {
             return rule.places.contains(place);
          }))
      {
         return rule.eu5;
      }
   }
   return std::nullopt;
}

void mappers::RegionalCultureMapper::KeepOnly(const std::set<std::string>& eu5_cultures)
{
   const auto removed = std::erase_if(rules_, [&eu5_cultures](const Rule& rule) {
      return !eu5_cultures.contains(rule.eu5);
   });
   if (removed > 0)
   {
      Log(LogLevel::Warning) << "\t" << removed << " regional culture rules name cultures EU5 doesn't have.";
   }
}
