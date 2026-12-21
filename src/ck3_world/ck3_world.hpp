#ifndef CK3_WORLD_H
#define CK3_WORLD_H

#include <Date.h>

#include "GameVersion.h"
#include "ModLoader/Mod.h"
#include "Parser.h"
#include "armies/armies.hpp"
#include "artifacts/artifacts.hpp"
#include "characters/characters.hpp"
#include "coats_of_arms/coats_of_arms.hpp"
#include "confederations/confederations.hpp"
#include "contracts/vassal_contracts.hpp"
#include "council_manager/councillor_tasks.hpp"
#include "cultures/cultures.hpp"
#include "dynasties/dynasties.hpp"
#include "flags/flags.hpp"
#include "geography/county_details.hpp"
#include "geography/districts.hpp"
#include "geography/province_holdings.hpp"
#include "realms/realms.hpp"
#include "relations/opinions.hpp"
#include "relations/relations.hpp"
#include "religions/religions.hpp"
#include "src/configuration/configuration.hpp"
#include "titles/landed_titles.hpp"
#include "titles/titles.hpp"
#include "wars/wars.hpp"

namespace ck3
{
class CK3World
{
  public:
   explicit CK3World(const configuration::Configuration& configuration,
       const commonItems::ConverterVersion& converter_version);

   [[nodiscard]] const auto& GetCultures() const { return cultures_; }

   [[nodiscard]] const auto& GetConversionDate() const { return end_date_; }
   // Who the player was playing, where the save says.
   [[nodiscard]] const auto& GetPlayerId() const { return player_id_; }
   [[nodiscard]] const auto& GetSaveVersion() const { return ck3_version_; }
   [[nodiscard]] const auto& GetTitles() const { return titles_; }
   [[nodiscard]] const auto& GetCharacters() const { return characters_; }
   [[nodiscard]] const auto& GetDynasties() const { return dynasties_; }
   [[nodiscard]] const auto& GetReligions() const { return religions_; }
   [[nodiscard]] const auto& GetConfederations() const { return confederations_; }
   [[nodiscard]] const auto& GetVassalContracts() const { return vassal_contracts_; }
   [[nodiscard]] const auto& GetRelations() const { return relations_; }
   [[nodiscard]] const auto& GetOpinions() const { return opinions_; }
   [[nodiscard]] const auto& GetArtifacts() const { return artifacts_; }
   [[nodiscard]] const auto& GetWars() const { return wars_; }
   [[nodiscard]] const auto& GetArmies() const { return armies_; }
   [[nodiscard]] const auto& GetProvinceHoldings() const { return province_holdings_; }
   // Trait names, indexed by the IDs characters' traits carry.
   [[nodiscard]] const auto& GetTraitNames() const { return trait_names_; }
   [[nodiscard]] const auto& GetCoatsOfArms() const { return coats_of_arms_; }
   [[nodiscard]] const auto& GetCountyDetails() const { return county_details_; }
   [[nodiscard]] const auto& GetLandedTitles() const { return landed_titles_; }
   [[nodiscard]] const auto& GetRealms() const { return realms_; }
   [[nodiscard]] const auto& GetMetaTitleName() const { return meta_realm_title_; }
   [[nodiscard]] const auto& GetUsedMods() const { return used_mods_; }
   // The save's mods that are installed here, in load order.
   [[nodiscard]] const auto& GetMods() const { return mods_; }

  private:
   void ParseGamestate(std::istream& input_stream, const commonItems::ConverterVersion& converter_version);
   void ParseMeta(std::istream& input_stream);
   void LoadMods(const configuration::Configuration& configuration);
   void LoadLandedTitles(const configuration::Configuration& configuration);
   void LoadHouseDefinitions(const configuration::Configuration& configuration);
   // A CK3 patch that renames what is read here leaves the converter with nothing and no error, so
   // what no save should lack is checked for, and its absence logged.
   void WarnOfMissingData() const;

   // savegame processing

   date end_date_ = date("1444.11.11");
   date start_date_ = date("1.1.1");

   // meta
   std::optional<std::string> meta_realm_title_;
   std::optional<long long> player_id_;
   // The mod descriptors the save lists.
   std::vector<std::string> used_mods_;

   GameVersion ck3_version_;
   Flags flags_;
   std::vector<Mod> mods_;

   // world
   Titles titles_;
   ProvinceHoldings province_holdings_;
   Districts districts_;
   Characters characters_;
   Dynasties dynasties_;
   Religions religions_;
   CountyDetails county_details_;
   Cultures cultures_;
   Confederations confederations_;
   VassalContracts vassal_contracts_;
   Relations relations_;
   Opinions opinions_;
   Artifacts artifacts_;
   Wars wars_;
   Armies armies_;
   std::vector<std::string> trait_names_;
   CoatsOfArms coats_of_arms_;
   CouncillorTasks councillor_tasks_;

   LandedTitles landed_titles_;

   Realms realms_;
};
}  // namespace ck3

#endif  // CK3_WORLD_H
