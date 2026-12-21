#include "dynasty_mapper.hpp"

#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "CommonRegexes.h"
#include "Log.h"
#include "Parser.h"
#include "ParserHelpers.h"

mappers::DynastyMapper::DynastyMapper(std::istream& input_stream)
{
   ParseMappings(input_stream);
}

mappers::DynastyMapper::DynastyMapper(const std::filesystem::path& file_path)
{
   std::ifstream file_stream(file_path);
   if (!file_stream.is_open())
   {
      throw std::runtime_error("Could not open " + file_path.string() + " for dynasty mappings!");
   }
   ParseMappings(file_stream);
   Log(LogLevel::Info) << "<> Loaded " << ck3_to_eu5_.size() << " dynasty mappings.";
}

void mappers::DynastyMapper::ParseMappings(std::istream& input_stream)
{
   commonItems::parser parser;
   parser.registerKeyword("link", [this](std::istream& input_stream) {
      std::string eu5_dynasty;
      std::vector<std::string> ck3_names;
      commonItems::parser link_parser;
      link_parser.registerKeyword("eu5", [&eu5_dynasty](std::istream& input_stream) {
         eu5_dynasty = commonItems::getString(input_stream);
      });
      link_parser.registerKeyword("ck3", [&ck3_names](std::istream& input_stream) {
         ck3_names.emplace_back(commonItems::getString(input_stream));
      });
      link_parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
      link_parser.parseStream(input_stream);
      if (eu5_dynasty.empty())
      {
         return;
      }
      for (const auto& ck3_name: ck3_names)
      {
         ck3_to_eu5_.emplace(ck3_name, eu5_dynasty);
      }
   });
   parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
   parser.parseStream(input_stream);
}

std::optional<std::string> mappers::DynastyMapper::GetEU5Dynasty(const std::string& house_key,
    const std::string& dynasty_name) const
{
   for (const auto& name: {house_key, dynasty_name})
   {
      if (const auto mapping = ck3_to_eu5_.find(name); !name.empty() && mapping != ck3_to_eu5_.end())
      {
         return mapping->second;
      }
   }
   return std::nullopt;
}
