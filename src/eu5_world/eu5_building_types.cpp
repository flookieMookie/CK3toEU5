#include "eu5_building_types.hpp"

#include <fstream>
#include <iterator>
#include <regex>
#include <system_error>
#include <utility>
#include <vector>

#include "Log.h"

namespace
{

std::string WithoutComments(const std::string& text)
{
   std::string code;
   code.reserve(text.size());
   bool in_comment = false;
   for (const char character: text)
   {
      if (character == '\n')
      {
         in_comment = false;
      }
      else if (character == '#')
      {
         in_comment = true;
      }
      if (!in_comment)
      {
         code += character;
      }
   }
   return code;
}

// The blocks directly inside some text, key = { contents }, by key, in order.
std::vector<std::pair<std::string, std::string>> BlocksIn(const std::string& text)
{
   static const std::regex kKeyBeforeBrace(R"(([A-Za-z0-9_]+)\s*\??=\s*$)");
   std::vector<std::pair<std::string, std::string>> blocks;
   int depth = 0;
   std::size_t block_start = 0;
   std::size_t between_start = 0;
   std::string key;
   for (std::size_t position = 0; position < text.size(); ++position)
   {
      if (text[position] == '{')
      {
         if (depth++ == 0)
         {
            const auto before = text.substr(between_start, position - between_start);
            std::smatch match;
            key = std::regex_search(before, match, kKeyBeforeBrace) ? match[1].str() : std::string();
            block_start = position + 1;
         }
      }
      else if (text[position] == '}' && depth > 0 && --depth == 0)
      {
         blocks.emplace_back(key, text.substr(block_start, position - block_start));
         between_start = position + 1;
      }
   }
   return blocks;
}

// Some text without what is inside its blocks: only what it says itself holds in every case, where a
// block may be one choice of several, or the opposite.
std::string OutsideBlocks(const std::string& text)
{
   std::string outside;
   int depth = 0;
   for (const char character: text)
   {
      if (character == '{')
      {
         ++depth;
      }
      else if (character == '}')
      {
         --depth;
      }
      else if (depth == 0)
      {
         outside += character;
      }
   }
   return outside;
}

eu5::BuildingRules ReadRules(const std::string& definition)
{
   static const std::regex kForeign(R"(\bis_foreign\s*=\s*yes\b)");
   static const std::regex kCapital(R"(\b(counts_as_capital|is_capital)\s*=\s*yes\b)");
   static const std::regex kGovernment(R"(\bgovernment_type\s*\??=\s*government_type:(\w+))");
   static const std::regex kReligion(R"(\breligion\s*\??=\s*religion:(\w+))");
   static const std::regex kReligionGroup(R"(\breligion\.group\s*\??=\s*religion_group:(\w+))");
   static const std::regex kGroupOfReligion(R"(\bgroup\s*\??=\s*religion_group:(\w+))");
   static const std::regex kReform(R"(\bhas_reform\s*\??=\s*government_reform:(\w+))");

   eu5::BuildingRules rules;
   rules.foreign = std::regex_search(OutsideBlocks(definition), kForeign);
   for (const auto& [key, contents]: BlocksIn(definition))
   {
      const auto required = OutsideBlocks(contents);
      if (key == "location_potential")
      {
         rules.capital_only = std::regex_search(required, kCapital);
      }
      else if (key == "country_potential")
      {
         std::smatch match;
         if (std::regex_search(required, match, kReform))
         {
            rules.reform = match[1].str();
         }
         if (std::regex_search(required, match, kGovernment))
         {
            rules.governments.insert(match[1].str());
         }
         if (std::regex_search(required, match, kReligion))
         {
            rules.religion = match[1].str();
         }
         if (std::regex_search(required, match, kReligionGroup))
         {
            rules.religion_group = match[1].str();
         }
         for (const auto& [inner_key, inner]: BlocksIn(contents))
         {
            // religion ?= { group = religion_group:muslim } says the same as religion.group.
            if (inner_key == "religion" && std::regex_search(inner, match, kGroupOfReligion))
            {
               rules.religion_group = match[1].str();
            }
            // A choice of governments and nothing else, as a chancery has.
            if (inner_key == "OR" &&
                std::regex_replace(inner, kGovernment, "").find_first_not_of(" \t\r\n") == std::string::npos)
            {
               for (auto government = std::sregex_iterator(inner.begin(), inner.end(), kGovernment);
                   government != std::sregex_iterator();
                   ++government)
               {
                  rules.governments.insert((*government)[1].str());
               }
            }
         }
      }
   }
   return rules;
}
}  // namespace

eu5::BuildingTypes::BuildingTypes(const std::filesystem::path& eu5_directory)
{
   const auto folder = eu5_directory / "game" / "in_game" / "common" / "building_types";
   std::error_code error;
   for (const auto& entry: std::filesystem::directory_iterator(folder, error))
   {
      if (!entry.is_regular_file() || entry.path().extension() != ".txt" || entry.path().filename() == "readme.txt")
      {
         continue;
      }
      std::ifstream file(entry.path());
      std::string contents((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
      if (contents.starts_with("\xEF\xBB\xBF"))
      {
         contents.erase(0, 3);
      }
      Add(contents);
   }
   if (rules_.empty())
   {
      Log(LogLevel::Warning) << "EU5's building types not found in " << folder.string()
                             << " - some of its buildings may end up with countries that can't have them.";
   }
}

void eu5::BuildingTypes::Add(const std::string& definitions)
{
   for (const auto& [type, definition]: BlocksIn(WithoutComments(definitions)))
   {
      rules_.insert_or_assign(type, ReadRules(definition));
   }
}

const eu5::BuildingRules& eu5::BuildingTypes::RulesOf(const std::string& type) const
{
   static const BuildingRules kNone;
   const auto rules = rules_.find(type);
   return rules == rules_.end() ? kNone : rules->second;
}
