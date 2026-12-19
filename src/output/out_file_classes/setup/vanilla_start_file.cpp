#include "vanilla_start_file.hpp"

#include <external/commonItems/Log.h>

#include <algorithm>
#include <fstream>
#include <iterator>
#include <numeric>
#include <regex>
#include <sstream>
#include <string>
#include <utility>

#include "src/ck3_world/realms/realm.hpp"
#include "src/eu5_world/eu5_country.hpp"
#include "src/eu5_world/eu5_setup_folder.hpp"
#include "src/output/out_file_classes/setup/countries_file.hpp"

namespace
{
const std::regex kTag(R"(\b[A-Z][A-Z0-9]{2}\b)");

std::string WithoutComment(const std::string& line)
{
   const auto comment = line.find('#');
   return comment == std::string::npos ? line : line.substr(0, comment);
}

int DepthChange(const std::string& line)
{
   int change = 0;
   for (const char character: WithoutComment(line))
   {
      change += character == '{' ? 1 : (character == '}' ? -1 : 0);
   }
   return change;
}

// What an entry sets: castle in castle = { tag = SWE level = 1 location = stockholm }.
std::string KeyOf(const std::string& entry)
{
   static const std::regex kKey(R"(\s*([A-Za-z0-9_'-]+)\s*=)");
   std::smatch key;
   return std::regex_search(entry, key, kKey, std::regex_constants::match_continuous) ? key[1].str() : std::string();
}

// What a fort counts towards its country's fort limit; nothing for any other building.
double FortCost(const std::string& building)
{
   static const std::map<std::string, double> kForts = {{"stockade", 0.5},
       {"castle", 1.0},
       {"bastion", 1.0},
       {"star_fort", 1.0},
       {"fortress", 1.0}};
   const auto cost = kForts.find(building);
   return cost == kForts.end() ? 0.0 : cost->second;
}

std::string ValueFor(const std::map<std::string, std::string>& values, const std::string& tag)
{
   const auto value = values.find(tag);
   return value == values.end() ? std::string() : value->second;
}

// The owner and the place an entry of EU5's building_manager names.
const std::regex kBuildingOwner(R"(\btag\s*=\s*([A-Z0-9]{3})\b)");
const std::regex kBuildingLocation(R"(\blocation\s*=\s*([A-Za-z0-9_'-]+))");
}  // namespace

std::string out::TransformEntries(const std::string& contents,
    const int entry_depth,
    const std::function<std::optional<std::string>(const std::string& entry)>& transform)
{
   std::istringstream input(contents);
   std::ostringstream output;
   std::string line;
   int depth = 0;
   while (std::getline(input, line))
   {
      const auto code = WithoutComment(line);
      const bool starts_entry = depth == entry_depth && code.find_first_not_of(" \t\r") != std::string::npos &&
                                code.find_first_not_of(" \t\r}") != std::string::npos;
      if (!starts_entry)
      {
         output << line << "\n";
         depth += DepthChange(line);
         continue;
      }

      // Gather the whole entry: this line, and any lines its braces open.
      std::string entry = line + "\n";
      int entry_depth_change = DepthChange(line);
      while (entry_depth_change > 0 && std::getline(input, line))
      {
         entry += line + "\n";
         entry_depth_change += DepthChange(line);
      }
      if (const auto replacement = transform(entry); replacement.has_value())
      {
         output << *replacement;
      }
   }
   return output.str();
}

std::string out::AddToSection(const std::string& contents, const std::string& section, const std::string& entries)
{
   const std::regex start("\\s*" + section + "\\s*=\\s*\\{");
   const auto is_section = [&start](const std::string& entry) {
      return std::regex_search(entry, start, std::regex_constants::match_continuous);
   };
   int sections_left = 0;
   const auto copy = TransformEntries(contents, 0, [&](const std::string& entry) -> std::optional<std::string> {
      sections_left += is_section(entry) ? 1 : 0;
      return entry;
   });
   if (sections_left == 0)
   {
      return copy + "\n" + section + " = {\n" + entries + "}\n";
   }
   return TransformEntries(copy, 0, [&](const std::string& entry) -> std::optional<std::string> {
      if (!is_section(entry) || --sections_left > 0)
      {
         return entry;
      }
      // The brace that closes it is the last one on its last line.
      const auto line_break = entry.find_last_of('\n', entry.size() - 2);
      const auto last_line = line_break == std::string::npos ? 0 : line_break + 1;
      const auto closing = last_line + WithoutComment(entry.substr(last_line)).rfind('}');
      return entry.substr(0, closing) + entries + entry.substr(closing);
   });
}

std::set<std::string> out::TagsNamedIn(const std::string& text)
{
   std::set<std::string> tags;
   std::istringstream lines(text);
   std::string line;
   while (std::getline(lines, line))
   {
      const auto code = WithoutComment(line);
      for (auto match = std::sregex_iterator(code.begin(), code.end(), kTag); match != std::sregex_iterator(); ++match)
      {
         tags.insert(match->str());
      }
   }
   return tags;
}

std::string out::KeepEntriesAbout(const std::string& contents,
    const int entry_depth,
    const std::set<std::string>& allowed_tags,
    const std::set<std::string>& taken_locations)
{
   return TransformEntries(contents, entry_depth, [&](const std::string& entry) -> std::optional<std::string> {
      if (taken_locations.contains(KeyOf(entry)) ||
          !std::ranges::all_of(TagsNamedIn(entry), [&allowed_tags](const std::string& tag) {
             return allowed_tags.contains(tag);
          }))
      {
         return std::nullopt;
      }
      return entry;
   });
}

std::string out::WithoutMissingCharacters(const std::string& text, const std::set<std::string>& characters)
{
   static const std::regex kCharacter(R"(\b(?:head_)?character\s*=\s*([A-Za-z0-9_]+))");
   static const std::regex kArtist(R"(\bartist\s*=\s*([A-Za-z0-9_]+)\s*)");
   std::istringstream lines(text);
   std::ostringstream kept;
   std::string line;
   while (std::getline(lines, line))
   {
      const auto code = WithoutComment(line);
      if (std::smatch character;
          std::regex_search(code, character, kCharacter) && !characters.contains(character[1].str()))
      {
         continue;
      }
      if (std::smatch artist; std::regex_search(code, artist, kArtist) && !characters.contains(artist[1].str()))
      {
         line = artist.prefix().str() + artist.suffix().str() + line.substr(code.size());
      }
      kept << line << "\n";
   }
   return kept.str();
}

std::set<std::string> out::KeptVanillaCharacters(const eu5::VanillaCharacters& vanilla_characters,
    const std::vector<const eu5::VanillaCountry*>& kept_countries)
{
   std::set<std::string> characters;
   for (const auto& character: vanilla_characters.KeptFor(kept_countries))
   {
      characters.insert(character.id);
   }
   return characters;
}

std::string out::WriteWorksOfArt(const std::vector<eu5::ConvertedWorkOfArt>& works)
{
   std::ostringstream output;
   for (const auto& work: works)
   {
      // Where a work was made isn't recorded in CK3, so it comes from where it is kept.
      output << "\t" << work.type << " = { location = " << work.location << " origin = " << work.location
             << " quality = " << work.quality << " creation_date = " << work.creation_date << " key = " << work.key
             << " }\n";
   }
   return output.str();
}

double out::FortLimitFor(const std::size_t locations, const std::string& rank)
{
   const auto rank_bonus = rank == "rank_empire" ? 2.0 : (rank == "rank_kingdom" ? 1.0 : 0.0);
   return 1.0 + static_cast<double>(locations) / 10.0 + rank_bonus;
}

std::string out::WithinFortLimits(const std::string& contents,
    const std::map<std::string, double>& fort_limits,
    const std::map<std::string, std::string>& capitals)
{
   struct Fort
   {
      std::string owner;
      double cost = 0.0;
      bool in_capital = false;
   };
   // Every fort in the order the file has them, then each country's while it has room for them.
   std::vector<Fort> forts;
   const auto read_fort = [&](const std::string& entry) -> std::optional<Fort> {
      const auto cost = FortCost(KeyOf(entry));
      const auto code = WithoutComment(entry);
      std::smatch owner;
      std::smatch location;
      if (cost == 0.0 || !std::regex_search(code, owner, kBuildingOwner) ||
          !std::regex_search(code, location, kBuildingLocation))
      {
         return std::nullopt;
      }
      return Fort{owner[1].str(), cost, ValueFor(capitals, owner[1].str()) == location[1].str()};
   };
   const auto copy = TransformEntries(contents, 1, [&](const std::string& entry) -> std::optional<std::string> {
      if (const auto fort = read_fort(entry); fort.has_value())
      {
         forts.push_back(*fort);
      }
      return entry;
   });

   std::vector<std::size_t> by_importance(forts.size());
   std::iota(by_importance.begin(), by_importance.end(), std::size_t{0});
   std::ranges::stable_sort(by_importance, [&forts](const std::size_t lhs, const std::size_t rhs) {
      return std::pair(forts[lhs].in_capital, forts[lhs].cost) > std::pair(forts[rhs].in_capital, forts[rhs].cost);
   });
   std::map<std::string, double> used;
   std::set<std::size_t> too_many;
   for (const auto index: by_importance)
   {
      const auto& fort = forts[index];
      const auto limit = fort_limits.find(fort.owner);
      if (limit != fort_limits.end() && used[fort.owner] + fort.cost > limit->second)
      {
         too_many.insert(index);
         continue;
      }
      used[fort.owner] += fort.cost;
   }

   std::size_t next_fort = 0;
   return TransformEntries(copy, 1, [&](const std::string& entry) -> std::optional<std::string> {
      if (read_fort(entry).has_value() && too_many.contains(next_fort++))
      {
         return std::nullopt;
      }
      return entry;
   });
}

std::string out::WriteConvertedBuildings(const std::vector<eu5::ConvertedBuilding>& buildings,
    const std::string& existing,
    const std::map<std::string, double>& fort_limits)
{
   // What EU5's own start already has, where: a second of the same building - or a stockade beside a
   // castle - is one the location can't hold.
   static const std::regex kExisting(R"(\b([a-z_]+)\s*=\s*\{[^}\n]*\blocation\s*=\s*([A-Za-z0-9_']+))");
   std::set<std::pair<std::string, std::string>> present;
   for (auto match = std::sregex_iterator(existing.begin(), existing.end(), kExisting); match != std::sregex_iterator();
       ++match)
   {
      present.emplace((*match)[2].str(), (*match)[1].str());
   }
   // A market village is a village building: EU5 won't have one in a town or city.
   static const std::regex kUrban(R"(\b([A-Za-z0-9_']+)\s*=\s*\{\s*rank\s*=\s*(town|city)\b)");
   std::set<std::string> urban;
   for (auto match = std::sregex_iterator(existing.begin(), existing.end(), kUrban); match != std::sregex_iterator();
       ++match)
   {
      urban.insert((*match)[1].str());
   }
   const auto fits = [&](const eu5::ConvertedBuilding& building) {
      return !present.contains({building.location, building.type}) &&
             !(building.type == "stockade" && present.contains({building.location, "castle"})) &&
             !(building.type == "market_village" && urban.contains(building.location));
   };

   // How much of each country's fort limit EU5's own forts already use, then the converted ones in
   // order of strength while there is room.
   static const std::regex kFort(R"(\b([a-z_]+)\s*=\s*\{[^}\n]*\btag\s*=\s*([A-Z0-9]{3}))");
   std::map<std::string, double> used;
   for (auto match = std::sregex_iterator(existing.begin(), existing.end(), kFort); match != std::sregex_iterator();
       ++match)
   {
      used[(*match)[2].str()] += FortCost((*match)[1].str());
   }
   std::set<const eu5::ConvertedBuilding*> kept;
   for (const auto* type: {"castle", "stockade", "market_village"})
   {
      for (const auto& building: buildings)
      {
         if (building.type != type || !fits(building))
         {
            continue;
         }
         if (building.type != "market_village" && !fort_limits.empty())
         {
            const auto limit = fort_limits.find(building.tag);
            if (limit == fort_limits.end() || used[building.tag] + FortCost(building.type) > limit->second)
            {
               continue;
            }
            used[building.tag] += FortCost(building.type);
         }
         kept.insert(&building);
      }
   }

   std::ostringstream output;
   for (const auto& building: buildings)
   {
      if (kept.contains(&building))
      {
         output << "\t" << building.type << " = { tag = " << building.tag
                << " level = 1 location = " << building.location << " }\n";
      }
   }
   return output.str();
}

std::optional<std::string> out::FitBuilding(const std::string& entry, const BuildingOwnership& ownership)
{
   const auto code = WithoutComment(entry);
   std::smatch tag;
   std::smatch location;
   if (!std::regex_search(code, tag, kBuildingOwner) || !std::regex_search(code, location, kBuildingLocation))
   {
      return entry;
   }
   const auto place = location[1].str();
   const auto type = KeyOf(entry);
   const auto& rules = ownership.building_types.RulesOf(type);
   const auto vanilla_owner = ValueFor(ownership.vanilla_owners, place);

   // Without EU5's definitions to say so, what its owner built in another's land counts as foreign.
   if (rules.foreign || (ownership.building_types.size() == 0 && vanilla_owner != tag[1].str()))
   {
      if (ownership.kept_tags.contains(tag[1].str()) && ownership.kept_tags.contains(vanilla_owner))
      {
         return entry;
      }
      return std::nullopt;
   }

   const auto owner = ValueFor(ownership.current_owners, place);
   if (owner.empty())
   {
      return std::nullopt;
   }
   if (ownership.kept_tags.contains(owner))
   {
      return entry;
   }
   const auto religion = ValueFor(ownership.religions, owner);
   const auto reforms = ownership.reforms.find(owner);
   if ((type == "seat_of_cardinal" && religion != "catholic") ||
       (rules.capital_only && ValueFor(ownership.capitals, owner) != place) ||
       (!rules.governments.empty() && !rules.governments.contains(ValueFor(ownership.governments, owner))) ||
       (!rules.religion.empty() && religion != rules.religion) ||
       (!rules.religion_group.empty() && ValueFor(ownership.religion_groups, owner) != rules.religion_group) ||
       (!rules.reform.empty() && (reforms == ownership.reforms.end() || !reforms->second.contains(rules.reform))))
   {
      return std::nullopt;
   }
   // Only the owner changes; the level, the location and any comment stay as EU5 wrote them.
   return std::regex_replace(entry, kBuildingOwner, "tag = " + owner, std::regex_constants::format_first_only);
}

namespace out
{

VanillaStartFile::VanillaStartFile(const std::string& name,
    FileWriter& file_writer,
    const eu5::EU5World& eu5_world,
    const eu5::VanillaCountries& vanilla_countries,
    std::filesystem::path eu5_directory,
    const int entry_depth,
    std::function<std::string(const std::string& kept)> complete):
    OutputFile(name, file_writer),
    eu5_world_(eu5_world),
    vanilla_countries_(vanilla_countries),
    eu5_directory_(std::move(eu5_directory)),
    entry_depth_(entry_depth),
    complete_(std::move(complete))
{
}

void VanillaStartFile::Create(const std::filesystem::path& folder_path)
{
   Log(LogLevel::Info) << "\tCreating " << GetName();

   std::ifstream vanilla(eu5::StartSetupFolder(eu5_directory_) / GetName());
   if (!vanilla.is_open())
   {
      Log(LogLevel::Warning) << "\t<> EU5's " << GetName() << " not found - skipping, vanilla will apply.";
      return;
   }
   std::string contents((std::istreambuf_iterator<char>(vanilla)), std::istreambuf_iterator<char>());
   if (contents.starts_with("\xEF\xBB\xBF"))
   {
      contents.erase(0, 3);
   }

   const auto converted_locations = eu5_world_.GetConvertedLocations();
   std::set<std::string> kept_tags;
   for (const auto* country: vanilla_countries_.GetUntouched(converted_locations))
   {
      kept_tags.insert(country->tag);
   }
   auto kept = KeepEntriesAbout(contents, entry_depth_, kept_tags, converted_locations);
   if (complete_)
   {
      kept = complete_(kept);
   }
   Log(LogLevel::Info) << "\t<> Kept " << GetName() << " only where it concerns the " << kept_tags.size()
                       << " vanilla countries the conversion keeps.";
   // No byte order mark: EU5 reads its start files with a strict reader that takes one for part of
   // the first key and drops that whole section. Its own start files have none.
   UseFileWriter().CreateEmptyAndWrite(folder_path / GetName(), kept);
}

}  // namespace out

namespace out
{

VanillaLocationsFile::VanillaLocationsFile(const std::string& name,
    FileWriter& file_writer,
    const eu5::EU5World& eu5_world,
    const eu5::VanillaCountries& vanilla_countries,
    const eu5::VanillaCharacters& vanilla_characters,
    std::filesystem::path eu5_directory,
    std::function<std::string(const std::string& fitted)> complete):
    OutputFile(name, file_writer),
    eu5_world_(eu5_world),
    vanilla_countries_(vanilla_countries),
    vanilla_characters_(vanilla_characters),
    complete_(std::move(complete)),
    eu5_directory_(std::move(eu5_directory))
{
}

void VanillaLocationsFile::Create(const std::filesystem::path& folder_path)
{
   Log(LogLevel::Info) << "\tCreating " << GetName();

   std::ifstream vanilla(eu5::StartSetupFolder(eu5_directory_) / GetName());
   if (!vanilla.is_open())
   {
      Log(LogLevel::Warning) << "\t<> EU5's " << GetName() << " not found - skipping, vanilla will apply.";
      return;
   }
   std::string contents((std::istreambuf_iterator<char>(vanilla)), std::istreambuf_iterator<char>());
   if (contents.starts_with("\xEF\xBB\xBF"))
   {
      contents.erase(0, 3);
   }

   BuildingOwnership ownership;
   ownership.building_types = eu5::BuildingTypes(eu5_directory_);
   for (const auto& country: vanilla_countries_.GetCountries())
   {
      for (const auto& location: country.owned)
      {
         ownership.vanilla_owners.emplace(location, country.tag);
      }
   }
   const auto kept_countries = vanilla_countries_.GetUntouched(eu5_world_.GetConvertedLocations());
   for (const auto* country: kept_countries)
   {
      ownership.kept_tags.insert(country->tag);
      for (const auto& location: country->owned)
      {
         ownership.current_owners.emplace(location, country->tag);
      }
   }
   const auto& setup = vanilla_countries_.GetSetup();
   const auto templates = TemplatesOfCountries(eu5_world_, vanilla_countries_);
   for (const auto& country: eu5_world_.GetCountries())
   {
      if (!country->IsWritten())
      {
         continue;
      }
      const auto& tag = country->GetTag();
      for (const auto& location: country->GetLocations())
      {
         ownership.current_owners.insert_or_assign(location, tag);
      }
      ownership.governments.emplace(tag, eu5::GovernmentTypeFor(country->GetSourceRealm()->GetGovernment()));
      ownership.capitals.emplace(tag, country->GetCapitalLocation().value_or(""));
      if (const auto& religion = country->GetReligion(); religion.has_value())
      {
         ownership.religions.emplace(tag, *religion);
         ownership.religion_groups.emplace(tag, setup.GroupOf(eu5_world_.BaseReligionOf(*religion)).value_or(""));
      }
      if (const auto own = templates.find(tag); own != templates.end())
      {
         ownership.reforms.emplace(tag, setup.ReformsOf(own->second));
      }
   }

   int kept = 0;
   int dropped = 0;
   const auto buildings_fitted = TransformEntries(contents, 1, [&](const std::string& entry) {
      auto result = FitBuilding(entry, ownership);
      ++(result.has_value() ? kept : dropped);
      return result;
   });
   auto fitted = WithoutMissingCharacters(buildings_fitted, KeptVanillaCharacters(vanilla_characters_, kept_countries));
   if (complete_)
   {
      fitted = complete_(fitted);
   }
   Log(LogLevel::Info) << "\t<> " << GetName() << ": kept " << kept << " entries fitted to the converted world, "
                       << "dropped " << dropped << ".";
   // No byte order mark: EU5 reads its start files with a strict reader that takes one for part of
   // the first key and drops that whole section. Its own start files have none.
   UseFileWriter().CreateEmptyAndWrite(folder_path / GetName(), fitted);
}

}  // namespace out
