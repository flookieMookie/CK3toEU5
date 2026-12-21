#include "ck3_to_eu5_converter.hpp"

#include <external/commonItems/ConverterVersion.h>
#include <external/commonItems/Log.h>

#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "ck3_world/ck3_world.hpp"
#include "ck3_world/cultures/culture_localization.hpp"
#include "ck3_world/mods/ck3_mods.hpp"
#include "configuration/configuration.hpp"
#include "configuration/configuration_loader.hpp"
#include "eu5_world/eu5_map_areas.hpp"
#include "eu5_world/eu5_start_date.hpp"
#include "eu5_world/eu5_vanilla_countries.hpp"
#include "eu5_world/eu5_world.hpp"
#include "mappers/mappers.hpp"
#include "mappers/regional_culture_mapper/regional_culture_mapper.hpp"
#include "output/output.hpp"


namespace ck3_to_eu5
{

Converter::Converter(configuration::Configuration configuration, commonItems::ConverterVersion converter_version):
    configuration_(std::move(configuration)),
    converter_version_(std::move(converter_version))
{
}

void Converter::ListRealms()
{
   static const std::map<ck3::Level, std::string> kRanks = {{ck3::Level::kCounty, "County"},
       {ck3::Level::kDuchy, "Duchy"},
       {ck3::Level::kKingdom, "Kingdom"},
       {ck3::Level::kEmpire, "Empire"},
       {ck3::Level::kHegemony, "Hegemony"}};
   const ck3::CK3World ck3_world(configuration_, converter_version_);
   for (const auto& realm: eu5::EU5World::SummariseRealms(ck3_world))
   {
      const auto rank = kRanks.find(realm.tier);
      Log(LogLevel::Notice) << "Realm:\t" << realm.key << "\t" << realm.name << "\t"
                            << (rank == kRanks.end() ? "" : rank->second) << "\t" << realm.counties << "\t"
                            << realm.kings << "\t" << realm.dukes << "\t" << realm.counts;
   }
}

void Converter::Convert()
{
   Log(LogLevel::Progress) << "5%";
   const ck3::CK3World ck3_world(configuration_, converter_version_);

   Log(LogLevel::Progress) << "50%";

   Log(LogLevel::Info) << "-> Loading mappings.";
   std::vector<std::string> mod_names;
   for (const auto& mod: ck3_world.GetMods())
   {
      mod_names.emplace_back(mod.name);
   }
   mappers::Mappers mappers(std::filesystem::path("configurables"), mod_names);
   mappers.FitToSave(ck3_world.GetSaveVersion(), ck3_world.GetTitles(), ck3_world.GetLandedTitles());
   mappers.LogCoverageReport(ck3_world.GetRealms(), ck3_world.GetCultures(), ck3_world.GetTitles());

   Log(LogLevel::Info) << "-> Building EU5 countries.";
   const eu5::GameDefinitions game_definitions(configuration_.GetEU5Directory());
   const eu5::LocationData location_data(configuration_.GetEU5Directory());
   const eu5::VanillaCountries vanilla_countries(configuration_.GetEU5Directory());
   // Which vassals stay countries of their own is the player's choice.
   eu5::VassalOptions vassal_options;
   vassal_options.smallest = configuration_.GetVassals() == "all"
                                 ? ck3::Level::kCounty
                                 : (configuration_.GetVassals() == "dukes" ? ck3::Level::kDuchy : ck3::Level::kKingdom);
   vassal_options.realms = configuration_.GetVassalRealms();
   vassal_options.imperial_princes = configuration_.GetImperialPrinces();
   vassal_options.imperial_title = configuration_.GetImperialTitle();
   vassal_options.shatter_all_empires = configuration_.GetShatterEmpires() == "all";
   if (configuration_.GetShatterEmpires() != "all" && configuration_.GetShatterEmpires() != "none")
   {
      vassal_options.shattered_empires = configuration::SplitKeys(configuration_.GetShatterEmpires());
   }
   vassal_options.shatter_to_dukes = configuration_.GetShatterToDukes();
   vassal_options.celestial = configuration_.GetCelestial();
   vassal_options.de_jure_cores = configuration_.GetDeJureCores();
   vassal_options.confederations = configuration_.GetConfederations();
   vassal_options.ck3_discovery = configuration_.GetCK3Discovery();
   vassal_options.ck3_development = configuration_.GetCK3Development();
   vassal_options.vanilla_cultures = configuration_.GetCultures() == "vanilla";
   std::optional<mappers::RegionalCultureMapper> regional_cultures;
   const eu5::MapAreas map_areas(configuration_.GetEU5Directory());
   vassal_options.map_areas = &map_areas;
   if (configuration_.GetCultures() == "regional")
   {
      regional_cultures.emplace(std::filesystem::path("configurables") / "culture_map_regional.txt");
      regional_cultures->KeepOnly(game_definitions.GetCultures());
      vassal_options.regional_cultures = &*regional_cultures;
   }
   eu5::EU5World eu5_world(ck3_world, mappers, game_definitions, location_data, vassal_options);
   eu5_world.InheritLandLeftBehind(vanilla_countries);
   eu5_world.LogReport();

   Log(LogLevel::Progress) << "80%";


   Log(LogLevel::Info) << "Outputting mod";
   const eu5::VanillaCharacters vanilla_characters(configuration_.GetEU5Directory());
   const auto ck3_culture_names = ck3::LoadCultureLocalization(configuration_.GetCK3Directory(), ck3_world.GetMods());
   const auto ck3_dynasty_names = ck3::LoadDynastyLocalization(configuration_.GetCK3Directory(), ck3_world.GetMods());
   const auto ck3_nicknames = ck3::LoadNicknameLocalization(configuration_.GetCK3Directory(), ck3_world.GetMods());
   const auto ck3_religion_names = ck3::LoadReligionLocalization(configuration_.GetCK3Directory(), ck3_world.GetMods());
   out::Output output = out::Output(configuration_.GetOutputName(),
       converter_version_,
       eu5_world,
       location_data,
       vanilla_countries,
       vanilla_characters,
       configuration_.GetEU5Directory(),
       ck3::CK3Files(configuration_.GetCK3Directory(), ck3_world.GetMods()),
       ck3_culture_names,
       ck3_dynasty_names,
       ck3_nicknames,
       ck3_religion_names,
       eu5::ChooseStartDate(configuration_.GetStartDate(), ck3_world.GetConversionDate()));
   output.GenerateOutputMod();

   Log(LogLevel::Progress) << "85%";
}

}  // namespace ck3_to_eu5