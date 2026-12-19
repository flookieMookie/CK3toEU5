#include "land_changes.hpp"

#include <fstream>
#include <stdexcept>
#include <string>
#include <utility>

#include "CommonRegexes.h"
#include "Parser.h"
#include "ParserHelpers.h"

mappers::LandChanges::LandChanges(std::istream& input_stream)
{
   ParseChanges(input_stream);
}

mappers::LandChanges::LandChanges(const std::filesystem::path& file_path)
{
   std::ifstream file_stream(file_path);
   if (!file_stream.is_open())
   {
      throw std::runtime_error("Could not open " + file_path.string() + " for land changes!");
   }
   ParseChanges(file_stream);
}

void mappers::LandChanges::ParseChanges(std::istream& input_stream)
{
   commonItems::parser parser;
   parser.registerRegex(R"(\d+(\.\d+)+)", [this](const std::string& version, std::istream& change_stream) {
      LandChange change;
      change.version = GameVersion(version);
      commonItems::parser change_parser;
      change_parser.registerKeyword("new", [&change](std::istream& entry_stream) {
         NewBarony entry;
         commonItems::parser entry_parser;
         entry_parser.registerKeyword("barony", [&entry](std::istream& value_stream) {
            entry.barony = commonItems::getString(value_stream);
         });
         entry_parser.registerKeyword("eu5", [&entry](std::istream& value_stream) {
            entry.eu5_locations.emplace_back(commonItems::getString(value_stream));
         });
         entry_parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
         entry_parser.parseStream(entry_stream);
         change.new_baronies.emplace_back(std::move(entry));
      });
      change_parser.registerKeyword("former", [&change](std::istream& entry_stream) {
         FormerBarony entry;
         commonItems::parser entry_parser;
         entry_parser.registerKeyword("barony", [&entry](std::istream& value_stream) {
            entry.barony = commonItems::getString(value_stream);
         });
         entry_parser.registerKeyword("ck3", [&entry](std::istream& value_stream) {
            entry.ck3_province = commonItems::getLlong(value_stream);
         });
         entry_parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
         entry_parser.parseStream(entry_stream);
         change.former_baronies.emplace_back(std::move(entry));
      });
      change_parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
      change_parser.parseStream(change_stream);
      changes_.emplace_back(std::move(change));
   });
   parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
   parser.parseStream(input_stream);
   parser.clearRegisteredKeywords();
}
