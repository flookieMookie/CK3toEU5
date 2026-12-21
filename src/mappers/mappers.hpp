#ifndef MAPPERS_MAPPERS_H
#define MAPPERS_MAPPERS_H

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "culture_group_mapper/culture_group_mapper.hpp"
#include "culture_mapper/culture_mapper.hpp"
#include "dynasty_mapper/dynasty_mapper.hpp"
#include "language_mapper/language_mapper.hpp"
#include "province_mapper/land_changes.hpp"
#include "province_mapper/province_mapper.hpp"
#include "religion_mapper/religion_mapper.hpp"
#include "tag_mapper/tag_mapper.hpp"

class GameVersion;

namespace ck3
{
class Cultures;
class LandedTitles;
class Realms;
class Titles;
}  // namespace ck3

namespace mappers
{

// Every CK3 -> EU5 mapping loaded from data/configurables, kept together so the converter has one
// place to ask.
class Mappers
{
  public:
   Mappers() = default;
   // With the names of the save's mods, in case one changes CK3's map and has province mappings of its own.
   explicit Mappers(const std::filesystem::path& configurables_folder, const std::vector<std::string>& mod_names = {});

   // The province mappings for a mod's own map - configurables/mods/The Fallen Eagle.txt - if there are any.
   [[nodiscard]] static std::optional<std::filesystem::path> FindModMap(
       const std::filesystem::path& configurables_folder,
       const std::string& mod_name);

   [[nodiscard]] const auto& GetTagMapper() const { return tag_mapper_; }
   [[nodiscard]] const auto& GetReligionMapper() const { return religion_mapper_; }
   [[nodiscard]] const auto& GetCultureGroupMapper() const { return culture_group_mapper_; }
   [[nodiscard]] const auto& GetCultureMapper() const { return culture_mapper_; }
   [[nodiscard]] const auto& GetDynastyMapper() const { return dynasty_mapper_; }
   [[nodiscard]] const auto& GetLanguageMapper() const { return language_mapper_; }
   [[nodiscard]] const auto& GetProvinceMapper() const { return province_mapper_; }

   // Fits the province links to the save, whose CK3 version decides which baronies there are.
   void FitToSave(const GameVersion& save_version, const ck3::Titles& titles, const ck3::LandedTitles& landed_titles);
   // Reports what in this particular save fails to map, so the gaps can be filled in by hand.
   void LogCoverageReport(const ck3::Realms& realms, const ck3::Cultures& cultures, const ck3::Titles& titles) const;

  private:
   TagMapper tag_mapper_;
   ReligionMapper religion_mapper_;
   CultureGroupMapper culture_group_mapper_;
   CultureMapper culture_mapper_;
   DynastyMapper dynasty_mapper_;
   LanguageMapper language_mapper_;
   ProvinceMapper province_mapper_;
   LandChanges land_changes_;
};

}  // namespace mappers

#endif  // MAPPERS_MAPPERS_H
