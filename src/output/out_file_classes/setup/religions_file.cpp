#include "religions_file.hpp"

#include <external/commonItems/Log.h>

#include <cctype>
#include <cstddef>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace
{
// What only the base religion has: its pope and cardinals, its patriarchs, the country that heads it,
// and the date before which it cannot appear - a converted faith is there already.
const std::set<std::string> kBaseOnlyFields = {"has_religious_head",
    "has_cardinals",
    "important_country",
    "has_patriarchs",
    "has_autocephalous_patriarchates",
    "enable"};

std::string WithoutComment(const std::string& line)
{
   const auto hash = line.find('#');
   return hash == std::string::npos ? line : line.substr(0, hash);
}

// The key a line sets, as in key = value or key = {, or nothing.
std::string KeyOf(const std::string& line)
{
   const auto text = WithoutComment(line);
   const auto equals = text.find('=');
   const auto start = text.find_first_not_of(" \t");
   if (equals == std::string::npos || start == std::string::npos || start >= equals)
   {
      return {};
   }
   auto key = text.substr(start, equals - start);
   key.erase(key.find_last_not_of(" \t") + 1);
   return key;
}

int BraceBalance(const std::string& line)
{
   int balance = 0;
   for (const char character: WithoutComment(line))
   {
      balance += character == '{' ? 1 : (character == '}' ? -1 : 0);
   }
   return balance;
}

// The modifiers a CK3 doctrine of pluralism stands for, at the size EU5's own religions give them.
std::map<std::string, std::string> ToleranceFor(const std::string& pluralism)
{
   if (pluralism == "pluralistic")
   {
      return {{"tolerance_heretic", "1"}, {"tolerance_heathen", "1"}};
   }
   if (pluralism == "fundamentalist")
   {
      return {{"tolerance_own", "1"}, {"tolerance_heretic", "-1"}, {"tolerance_heathen", "-1"}};
   }
   return {};
}

// insular_celtic as "Insular Celtic", for a faith nothing names.
std::string NameFromTag(const std::string& tag)
{
   std::string name;
   bool start = true;
   for (const char character: tag)
   {
      if (character == '_')
      {
         name += ' ';
         start = true;
         continue;
      }
      name += start ? static_cast<char>(std::toupper(static_cast<unsigned char>(character))) : character;
      start = false;
   }
   return name;
}

// CK3 text EU5 can show as it is: not built from other keys, scripted, or coloured.
bool IsPlain(const std::string& text)
{
   return !text.empty() && text.find_first_of("$[#") == std::string::npos;
}
}  // namespace

namespace out
{

std::string CustomReligionBlock(const eu5::CustomReligion& religion)
{
   std::vector<std::string> lines;
   std::istringstream input(religion.base_block);
   for (std::string line; std::getline(input, line);)
   {
      if (!line.empty() && line.back() == '\r')
      {
         line.pop_back();
      }
      lines.push_back(line);
   }

   auto modifiers = ToleranceFor(religion.pluralism);
   if (religion.venerates_saints == true)
   {
      modifiers.emplace("country_allow_canonization", "yes");
   }
   const bool no_saints = religion.venerates_saints == false;
   const auto opinion = "\t\t" + religion.base + " = negative\n";
   const auto remaining_modifiers = [&modifiers](const std::set<std::string>& written, const std::string& indent) {
      std::string text;
      for (const auto& [key, value]: modifiers)
      {
         if (!written.contains(key))
         {
            text += indent + key + " = " + value + "\n";
         }
      }
      return text;
   };

   std::ostringstream output;
   int depth = 0;
   int skip_to_depth = -1;  // while leaving out a field written as a block, the depth it ends at
   std::string section;     // the block being written within the religion: definition_modifier, opinions
   bool has_opinions = false;
   bool has_modifiers = false;
   bool has_canonization = false;
   std::set<std::string> written_modifiers;
   for (std::size_t index = 0; index < lines.size(); ++index)
   {
      const auto& line = lines[index];
      const auto balance = BraceBalance(line);
      const auto key = KeyOf(line);
      if (index == 0)
      {
         // base = { becomes key = {.
         const auto open = line.find('{');
         output << religion.key << " = {" << (open == std::string::npos ? "" : WithoutComment(line.substr(open + 1)))
                << "\n";
         depth += balance;
         continue;
      }
      if (skip_to_depth >= 0)
      {
         depth += balance;
         if (depth <= skip_to_depth)
         {
            skip_to_depth = -1;
         }
         continue;
      }

      if (depth == 1)
      {
         const bool leave_out = kBaseOnlyFields.contains(key) || (no_saints && key == "has_canonization") ||
                                (key == "color" && religion.color.has_value());
         if (key == "color" && religion.color.has_value())
         {
            const auto& [red, green, blue] = *religion.color;
            output << "\tcolor = rgb { " << red << " " << green << " " << blue << " }\n";
         }
         if (leave_out)
         {
            if (balance > 0)
            {
               skip_to_depth = 1;
            }
            depth += balance;
            continue;
         }
         has_canonization = has_canonization || key == "has_canonization";
         if ((key == "opinions" || key == "definition_modifier") && balance > 0)
         {
            section = key;
            output << line << "\n";
            if (key == "opinions")
            {
               has_opinions = true;
               output << opinion;
            }
            else
            {
               has_modifiers = true;
            }
            depth += balance;
            continue;
         }
         if (depth + balance == 0)
         {
            // The religion's last line: what its base never had.
            if (religion.venerates_saints == true && !has_canonization)
            {
               output << "\thas_canonization = yes\n";
            }
            if (!has_modifiers && !modifiers.empty())
            {
               output << "\tdefinition_modifier = {\n" << remaining_modifiers({}, "\t\t") << "\t}\n";
            }
            if (!has_opinions)
            {
               output << "\topinions = {\n" << opinion << "\t}\n";
            }
         }
      }
      else if (depth == 2 && section == "definition_modifier")
      {
         // What is named for the base belongs to it: block_from_change_to_empire_rank_catholic, the
         // Catholic emperor's claim within the Holy Roman Empire.
         if ((no_saints && key == "country_allow_canonization") || key.ends_with("_" + religion.base))
         {
            skip_to_depth = balance > 0 ? 2 : -1;
            depth += balance;
            continue;
         }
         if (const auto modifier = modifiers.find(key); modifier != modifiers.end() && balance == 0)
         {
            output << "\t\t" << key << " = " << modifier->second << "\n";
            written_modifiers.insert(key);
            continue;
         }
         if (depth + balance <= 1)
         {
            output << remaining_modifiers(written_modifiers, "\t\t");
            section.clear();
         }
      }
      else if (depth == 2 && depth + balance <= 1)
      {
         section.clear();
      }
      output << line << "\n";
      depth += balance;
   }
   return output.str();
}

ReligionTexts CustomReligionTexts(const eu5::CustomReligion& religion,
    const commonItems::LocalizationDatabase& ck3_names,
    const std::string& language)
{
   const auto ck3_text = [&ck3_names, &language](const std::string& key) {
      const auto block = ck3_names.GetLocalizationBlock(key);
      const auto text = block.has_value() ? block->GetLocalization(language) : std::string();
      return IsPlain(text) ? text : std::string();
   };

   // CK3's own names serve a faith that kept the name CK3 gave it, in whichever language the game was
   // played: the save holds the name in that language.
   bool kept_ck3s_name = religion.name.empty();
   if (const auto block = ck3_names.GetLocalizationBlock(religion.ck3_tag); block.has_value())
   {
      for (const auto& [block_language, text]: block->GetLocalizations())
      {
         kept_ck3s_name = kept_ck3s_name || text == religion.name;
      }
   }

   ReligionTexts texts;
   if (kept_ck3s_name)
   {
      texts.name = ck3_text(religion.ck3_tag);
      texts.adjective = ck3_text(religion.ck3_tag + "_adj");
      texts.description = ck3_text(religion.ck3_tag + "_desc");
   }
   if (texts.name.empty())
   {
      texts.name = religion.name.empty() ? NameFromTag(religion.ck3_tag) : religion.name;
   }
   if (texts.adjective.empty())
   {
      texts.adjective = IsPlain(religion.adjective) ? religion.adjective : texts.name;
   }
   if (texts.description.empty())
   {
      texts.description = IsPlain(religion.description)
                              ? religion.description
                              : "An offshoot of $" + religion.base + "$, carried over from Crusader Kings III.";
   }
   return texts;
}

ReligionsFile::ReligionsFile(const std::string& name, FileWriter& file_writer, const eu5::EU5World& eu5_world):
    OutputFile(name, file_writer),
    eu5_world_(eu5_world)
{
}

void ReligionsFile::Create(const std::filesystem::path& folder_path)
{
   Log(LogLevel::Info) << "\tCreating " << GetName();

   std::ostringstream output;
   // EU5 reads its database files as UTF-8 with a byte order mark, and warns about any without.
   output << "\xEF\xBB\xBF# CK3 faiths EU5 has no religion for - those the campaign made, and heresies EU5\n";
   output << "# lacks - each made from the EU5 religion it is nearest to.\n";
   for (const auto& [key, religion]: eu5_world_.GetCustomReligions())
   {
      output << "\n" << CustomReligionBlock(religion);
   }

   Log(LogLevel::Info) << "\t<> Wrote " << eu5_world_.GetCustomReligions().size()
                       << " religions of the conversion's own.";
   UseFileWriter().CreateEmptyAndWrite(folder_path / GetName(), output.str());
}

ReligionIcons::ReligionIcons(const std::string& name,
    FileWriter& file_writer,
    const eu5::EU5World& eu5_world,
    std::filesystem::path eu5_directory):
    OutputFile(name, file_writer),
    eu5_world_(eu5_world),
    eu5_directory_(std::move(eu5_directory))
{
}

void ReligionIcons::Create(const std::filesystem::path& folder_path)
{
   const auto icons = eu5_directory_ / "game" / "main_menu" / "gfx" / "interface" / "icons" / "religion";
   int copied = 0;
   std::error_code error;
   for (const auto& [key, religion]: eu5_world_.GetCustomReligions())
   {
      // EU5 looks for gfx/interface/icons/religion/<religion>.dds; the base's icon serves, or the
      // one EU5 keeps for a religion without its own.
      auto source = icons / (religion.base + ".dds");
      if (!std::filesystem::is_regular_file(source, error))
      {
         source = icons / "_default.dds";
      }
      std::filesystem::create_directories(folder_path, error);
      std::filesystem::copy_file(source,
          folder_path / (key + ".dds"),
          std::filesystem::copy_options::overwrite_existing,
          error);
      copied += error ? 0 : 1;
   }
   Log(LogLevel::Info) << "\t<> Gave " << copied << " of them an icon.";
}

}  // namespace out
