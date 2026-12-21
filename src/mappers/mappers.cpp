#include "mappers.hpp"

#include <filesystem>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <system_error>
#include <vector>

#include "GameVersion.h"
#include "Log.h"
#include "src/ck3_world/cultures/culture.hpp"
#include "src/ck3_world/cultures/cultures.hpp"
#include "src/ck3_world/realms/realms.hpp"
#include "src/ck3_world/titles/landed_titles.hpp"
#include "src/ck3_world/titles/title.hpp"
#include "src/ck3_world/titles/titles.hpp"

namespace
{
// Lists what failed to map without drowning the log on a big save.
constexpr size_t kMaxListed = 25;

// Both sets hold distinct keys, so the counts are comparable. `level` is for how much it matters.
void LogMissing(const LogLevel level,
    const std::string& what,
    const std::set<std::string>& seen,
    const std::set<std::string>& missing)
{
   const auto mapped = seen.size() - missing.size();
   if (missing.empty())
   {
      Log(LogLevel::Info) << "   " << what << ": " << mapped << "/" << seen.size() << " mapped.";
      return;
   }

   Log(level) << "   " << what << ": " << mapped << "/" << seen.size() << " mapped, " << missing.size() << " unmapped:";
   size_t listed = 0;
   for (const auto& entry: missing)
   {
      if (listed == kMaxListed)
      {
         Log(level) << "      ... and " << missing.size() - kMaxListed << " more.";
         break;
      }
      Log(level) << "      " << entry;
      ++listed;
   }
}
}  // namespace

mappers::Mappers::Mappers(const std::filesystem::path& configurables_folder, const std::vector<std::string>& mod_names):
    tag_mapper_(configurables_folder / "tag_mappings.txt"),
    religion_mapper_(configurables_folder / "religion_map.txt"),
    culture_group_mapper_(configurables_folder / "cultureGroups_map.txt"),
    culture_mapper_(configurables_folder / "culture_map.txt"),
    dynasty_mapper_(configurables_folder / "dynasty_map.txt"),
    language_mapper_(configurables_folder / "language_map.txt"),
    province_mapper_(configurables_folder / "province_mappings.txt"),
    land_changes_(configurables_folder / "land_changes.txt")
{
   for (const auto& mod_name: mod_names)
   {
      if (const auto mod_map = FindModMap(configurables_folder, mod_name); mod_map.has_value())
      {
         Log(LogLevel::Info) << "   " << mod_name << " has a map of its own, and so do the province mappings.";
         province_mapper_ = ProvinceMapper(*mod_map);
         // What CK3's updates did to CK3's map says nothing about the mod's.
         land_changes_ = LandChanges();
         break;
      }
   }
}

std::optional<std::filesystem::path> mappers::Mappers::FindModMap(const std::filesystem::path& configurables_folder,
    const std::string& mod_name)
{
   // A mod's name is anything its author typed, so it is compared with the files rather than made one.
   std::error_code error;
   for (const auto& file: std::filesystem::directory_iterator(configurables_folder / "mods", error))
   {
      if (!mod_name.empty() && file.path().stem().string() == mod_name)
      {
         return file.path();
      }
   }
   return std::nullopt;
}

void mappers::Mappers::FitToSave(const GameVersion& save_version,
    const ck3::Titles& titles,
    const ck3::LandedTitles& landed_titles)
{
   // A barony in a county nobody holds would take land from its neighbours and leave it to no one.
   std::set<long long> held_counties;
   for (const auto& [key, county]: titles.GetCounties())
   {
      if (county->GetHolder().has_value())
      {
         held_counties.insert(county->GetID());
      }
   }
   std::set<std::string> baronies;
   for (const auto& [key, barony]: titles.GetBaronies())
   {
      if (barony->GetDeJureLiege().has_value() && held_counties.contains(barony->GetDeJureLiege()->GetID()))
      {
         baronies.insert(key);
      }
   }
   std::map<std::string, long long> provinces;
   for (const auto& [key, landed_title]: landed_titles.GetLandedTitles())
   {
      if (landed_title->GetProvince() >= 0)
      {
         provinces.emplace(key, landed_title->GetProvince());
      }
   }
   province_mapper_.FitToSave(land_changes_, save_version, baronies, provinces);
}

void mappers::Mappers::LogCoverageReport(const ck3::Realms& realms,
    const ck3::Cultures& cultures,
    const ck3::Titles& titles) const
{
   Log(LogLevel::Info) << "-> Mapping coverage for this save:";

   // Only how many, for a title without a tag is no gap: such a realm goes by its capital, or gets a
   // tag of its own. Faiths are reported once converted, for they go by their rites and relatives too.
   std::set<std::string> realm_titles;
   std::set<std::string> titles_with_tag;
   for (const auto& realm: realms.GetRealms())
   {
      if (!realm->GetPrimaryTitle())
      {
         continue;
      }
      const auto& title_key = realm->GetPrimaryTitle()->GetKey();
      realm_titles.insert(title_key);
      if (tag_mapper_.GetEU5Tag(title_key).has_value())
      {
         titles_with_tag.insert(title_key);
      }
   }
   Log(LogLevel::Info) << "   " << titles_with_tag.size() << " of " << realm_titles.size()
                       << " realm titles have an EU5 tag; the other realms go by their capital, or get a new tag.";

   // EU5 has no group for some peoples, such as the Ainu, and their cultures do without.
   std::set<std::string> heritages;
   std::set<std::string> unmapped_heritages;
   std::set<std::string> languages;
   std::set<std::string> unmapped_languages;
   for (const auto& culture: cultures.GetCultures())
   {
      const auto& heritage = culture.second->GetHeritage();
      if (!heritage.empty())
      {
         heritages.insert(heritage);
         if (culture_group_mapper_.GetEU5CultureGroups(heritage).empty())
         {
            unmapped_heritages.insert(heritage);
         }
      }
      const auto& language = culture.second->GetLanguage();
      if (!language.empty())
      {
         languages.insert(language);
         if (!language_mapper_.GetEU5Language(language, culture.second->GetNameLists()).has_value())
         {
            unmapped_languages.insert(language);
         }
      }
   }
   LogMissing(LogLevel::Info, "heritages -> culture groups", heritages, unmapped_heritages);
   LogMissing(LogLevel::Info, "languages -> languages", languages, unmapped_languages);

   std::set<std::string> baronies;
   std::set<std::string> unmapped_baronies;
   for (const auto& [key, barony]: titles.GetBaronies())
   {
      baronies.insert(key);
      if (province_mapper_.GetLocationsOfBarony(key).empty() && !province_mapper_.IsKnownToHaveNoLocation(key))
      {
         unmapped_baronies.insert(key);
      }
   }
   LogMissing(LogLevel::Warning, "CK3 baronies -> EU5 locations", baronies, unmapped_baronies);
}
