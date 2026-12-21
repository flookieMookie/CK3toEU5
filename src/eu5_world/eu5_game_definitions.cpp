#include "eu5_game_definitions.hpp"

#include <fstream>
#include <sstream>
#include <string>

#include "CommonRegexes.h"
#include "Log.h"
#include "Parser.h"
#include "ParserHelpers.h"
#include "src/eu5_world/eu5_setup_folder.hpp"

namespace
{
const std::filesystem::path kCountriesFolder = std::filesystem::path("game") / "in_game" / "setup" / "countries";
const std::filesystem::path kCulturesFolder = std::filesystem::path("game") / "in_game" / "common" / "cultures";
const std::filesystem::path kLanguagesFolder = std::filesystem::path("game") / "in_game" / "common" / "languages";
const std::filesystem::path kReligionsFolder = std::filesystem::path("game") / "in_game" / "common" / "religions";

const std::string kTagPattern = R"([A-Z0-9]{3})";
const std::string kKeyPattern = R"([a-z_0-9]+)";
}  // namespace

eu5::GameDefinitions::GameDefinitions(const std::filesystem::path& eu5_directory): text_keys_(eu5_directory)
{
   LoadKeys(eu5_directory / kCountriesFolder, tags_, kTagPattern);
   LoadCultures(eu5_directory / kCulturesFolder);
   LoadDialects(eu5_directory / kLanguagesFolder);
   LoadKeys(eu5_directory / kReligionsFolder, religions_, kKeyPattern);
   LoadReligionBlocks(eu5_directory / kReligionsFolder);
   LoadDynasties(StartSetupFolder(eu5_directory) / "04_dynasties.txt");

   if (!IsLoaded())
   {
      Log(LogLevel::Warning) << "Could not read EU5 definitions from " << eu5_directory.string()
                             << " - converted output cannot be validated against the game.";
      return;
   }
   Log(LogLevel::Info) << "<> EU5 defines " << tags_.size() << " country tags, " << cultures_.size() << " cultures in "
                       << culture_groups_.size() << " groups speaking " << languages_.size() << " languages, and "
                       << religions_.size() << " religions, and has " << text_keys_.size() << " texts.";
}

std::string eu5::GameDefinitions::GetReligionBlock(const std::string& religion) const
{
   const auto block = religion_blocks_.find(religion);
   return block == religion_blocks_.end() ? std::string() : block->second;
}

std::vector<std::string> eu5::GameDefinitions::GetDialects(const std::string& language) const
{
   const auto dialects = dialects_.find(language);
   return dialects == dialects_.end() ? std::vector<std::string>() : dialects->second;
}

bool eu5::GameDefinitions::ReligionHasSchools(const std::string& religion) const
{
   return GetReligionBlock(religion).find("religious_school") != std::string::npos;
}

void eu5::GameDefinitions::LoadReligionBlocks(const std::filesystem::path& folder)
{
   std::error_code error;
   if (!std::filesystem::is_directory(folder, error))
   {
      return;
   }
   for (const auto& entry: std::filesystem::directory_iterator(folder, error))
   {
      if (!entry.is_regular_file() || entry.path().extension() != ".txt")
      {
         continue;
      }
      std::ifstream file(entry.path());
      std::stringstream contents;
      contents << file.rdbuf();
      auto text = contents.str();
      if (text.starts_with("\xEF\xBB\xBF"))
      {
         text.erase(0, 3);
      }
      // Each religion is a key = { at the start of a line; its block runs to the matching brace.
      std::size_t position = 0;
      while (position < text.size())
      {
         const auto line_end = text.find('\n', position);
         const auto line =
             text.substr(position, line_end == std::string::npos ? std::string::npos : line_end - position);
         const auto equals = line.find('=');
         const auto open = line.find('{');
         const bool starts_block = !line.empty() && line.front() != '#' && line.front() != ' ' &&
                                   line.front() != '\t' && equals != std::string::npos && open != std::string::npos &&
                                   equals < open;
         if (!starts_block)
         {
            if (line_end == std::string::npos)
            {
               break;
            }
            position = line_end + 1;
            continue;
         }
         auto key = line.substr(0, equals);
         key.erase(key.find_last_not_of(" \t") + 1);
         int depth = 0;
         std::size_t end = position + open;
         for (; end < text.size(); ++end)
         {
            if (text[end] == '#')
            {
               end = text.find('\n', end);
               if (end == std::string::npos)
               {
                  break;
               }
            }
            else if (text[end] == '{')
            {
               ++depth;
            }
            else if (text[end] == '}' && --depth == 0)
            {
               break;
            }
         }
         if (end == std::string::npos || end >= text.size())
         {
            break;
         }
         religion_blocks_.emplace(key, text.substr(position, end + 1 - position));
         position = end + 1;
      }
   }
}

void eu5::GameDefinitions::LoadDynasties(const std::filesystem::path& file_path)
{
   std::error_code error;
   if (!std::filesystem::is_regular_file(file_path, error))
   {
      return;
   }
   commonItems::parser manager_parser;
   manager_parser.registerRegex(commonItems::catchallRegex, [this](const std::string& key, std::istream& input_stream) {
      dynasties_.insert(key);
      commonItems::ignoreItem(key, input_stream);
   });
   commonItems::parser parser;
   parser.registerKeyword("dynasty_manager", [&manager_parser](std::istream& input_stream) {
      manager_parser.parseStream(input_stream);
   });
   parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
   parser.parseFile(file_path);
}

const eu5::CultureDefinition* eu5::GameDefinitions::GetCultureDefinition(const std::string& culture) const
{
   const auto definition = culture_definitions_.find(culture);
   if (definition == culture_definitions_.end())
   {
      return nullptr;
   }
   return &definition->second;
}

void eu5::GameDefinitions::LoadKeys(const std::filesystem::path& folder,
    std::set<std::string>& target,
    const std::string& pattern)
{
   if (!std::filesystem::exists(folder))
   {
      return;
   }
   for (const auto& entry: std::filesystem::directory_iterator(folder))
   {
      if (!entry.is_regular_file() || entry.path().extension() != ".txt")
      {
         continue;
      }
      commonItems::parser parser;
      parser.registerRegex(pattern, [&target](const std::string& key, std::istream& input_stream) {
         target.insert(key);
         commonItems::ignoreItem(key, input_stream);
      });
      parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
      parser.parseFile(entry.path());
      parser.clearRegisteredKeywords();
   }
}

void eu5::GameDefinitions::LoadCultures(const std::filesystem::path& folder)
{
   if (!std::filesystem::exists(folder))
   {
      return;
   }

   commonItems::parser culture_parser;
   CultureDefinition* current = nullptr;
   culture_parser.registerKeyword("language", [&current](std::istream& input_stream) {
      const auto language = commonItems::getString(input_stream);
      if (current != nullptr)
      {
         current->language = language;
      }
   });
   culture_parser.registerKeyword("culture_groups", [&current](std::istream& input_stream) {
      const auto groups = commonItems::getStrings(input_stream);
      if (current != nullptr)
      {
         current->groups = groups;
      }
   });
   culture_parser.registerKeyword("tags", [&current](std::istream& input_stream) {
      const auto tags = commonItems::getStrings(input_stream);
      if (current != nullptr)
      {
         for (const auto& tag: tags)
         {
            if (tag.ends_with("_gfx"))
            {
               current->gfx_tags.push_back(tag);
            }
         }
      }
   });
   culture_parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

   for (const auto& entry: std::filesystem::directory_iterator(folder))
   {
      if (!entry.is_regular_file() || entry.path().extension() != ".txt")
      {
         continue;
      }
      commonItems::parser parser;
      // EU5 is inconsistent about the suffix - english and dakelh_culture are both top level
      // culture keys - so the key itself cannot be used to tell a culture from anything else.
      parser.registerRegex(kKeyPattern,
          [this, &culture_parser, &current](const std::string& key, std::istream& input_stream) {
             cultures_.insert(key);
             current = &culture_definitions_[key];
             culture_parser.parseStream(input_stream);
             current = nullptr;
          });
      parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
      parser.parseFile(entry.path());
      parser.clearRegisteredKeywords();
   }

   for (const auto& [name, definition]: culture_definitions_)
   {
      if (!definition.language.empty())
      {
         languages_.insert(definition.language);
      }
      culture_groups_.insert(definition.groups.begin(), definition.groups.end());
   }
}

void eu5::GameDefinitions::LoadDialects(const std::filesystem::path& folder)
{
   if (!std::filesystem::exists(folder))
   {
      return;
   }

   // east_slavic_language = { dialects = { russian_dialect = { default = yes } novgorodian_dialect = { } } }
   std::string language;
   bool is_default = false;
   commonItems::parser dialect_parser;
   dialect_parser.registerKeyword("default", [&is_default](std::istream& input_stream) {
      is_default = commonItems::getString(input_stream) == "yes";
   });
   dialect_parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

   commonItems::parser dialects_parser;
   dialects_parser.registerRegex(kKeyPattern,
       [this, &language, &is_default, &dialect_parser](const std::string& dialect, std::istream& input_stream) {
          is_default = false;
          dialect_parser.parseStream(input_stream);
          auto& dialects = dialects_[language];
          dialects.insert(is_default ? dialects.begin() : dialects.end(), dialect);
          if (is_default)
          {
             languages_with_default_dialect_.insert(language);
          }
       });
   dialects_parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

   commonItems::parser language_parser;
   language_parser.registerKeyword("dialects", [&dialects_parser](std::istream& input_stream) {
      dialects_parser.parseStream(input_stream);
   });
   language_parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

   for (const auto& entry: std::filesystem::directory_iterator(folder))
   {
      if (!entry.is_regular_file() || entry.path().extension() != ".txt")
      {
         continue;
      }
      commonItems::parser parser;
      parser.registerRegex(kKeyPattern,
          [&language, &language_parser](const std::string& key, std::istream& input_stream) {
             language = key;
             language_parser.parseStream(input_stream);
          });
      parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
      parser.parseFile(entry.path());
      parser.clearRegisteredKeywords();
   }
}
