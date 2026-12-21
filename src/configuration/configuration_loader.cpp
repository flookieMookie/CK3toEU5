#include "src/configuration/configuration_loader.hpp"

#include <external/commonItems/CommonFunctions.h>
#include <external/commonItems/Log.h>
#include <external/commonItems/Parser.h>
#include <external/commonItems/ParserHelpers.h>

#include <filesystem>
#include <iostream>
#include <set>
#include <sstream>
#include <string>

#include "configuration.hpp"


using std::filesystem::path;



namespace
{

std::string DetermineOutputName(const path& save_path)
{
   return save_path.stem().string();
}

std::string EnsureOutputNameNotEmpty(const std::string& output_name, const path& save_path)
{
   if (output_name.empty())
   {
      Log(LogLevel::Info) << "\tOutput name in config empty, using save name instead.";
      return DetermineOutputName(save_path);
   }
   return output_name;
}

}  // namespace


configuration::Configuration configuration::LoadConfiguration(const path& configuration_file)
{
   commonItems::parser configuration_parser;
   Configuration configuration;

   configuration_parser.registerKeyword("CK3DocDirectory", [&configuration](std::istream& stream) {
      configuration.SetCK3DocDirectory(commonItems::getString(stream));
      Log(LogLevel::Info) << "\tCrusader Kings 3 documents directory is " << configuration.GetCK3DocDirectory();
   });
   configuration_parser.registerKeyword("CK3directory", [&configuration](std::istream& stream) {
      configuration.SetCK3Directory(commonItems::getString(stream));
      Log(LogLevel::Info) << "\tCrusader Kings 3 install path is " << configuration.GetCK3Directory();
   });
   configuration_parser.registerKeyword("EU5directory", [&configuration](std::istream& stream) {
      configuration.SetEU5Directory(commonItems::getString(stream));
      Log(LogLevel::Info) << "\tEuropa Universalis 5 install path is " << configuration.GetEU5Directory();
   });
   configuration_parser.registerKeyword("targetGameModPath", [&configuration](std::istream& stream) {
      configuration.SetEU5ModPath(commonItems::getString(stream));
      Log(LogLevel::Info) << "\tEuropa Universalis 5 mod path is " << configuration.GetEU5ModPath();
   });
   configuration_parser.registerKeyword("SaveGame", [&configuration](std::istream& stream) {
      configuration.SetSaveGamePath(commonItems::getString(stream));
      Log(LogLevel::Info) << "\tSave game is " << configuration.GetSaveGamePath();
   });
   configuration_parser.registerKeyword("debug", [&configuration](std::istream& stream) {
      configuration.SetDebug(commonItems::getString(stream) == "yes");
      if (configuration.GetDebug())
      {
         Log(LogLevel::Info) << "\tDebug is active";
      }
   });
   configuration_parser.registerKeyword("output_name", [&configuration](std::istream& stream) {
      configuration.SetOutputName(commonItems::getString(stream));
      Log(LogLevel::Info) << "\tOutput name given in config is " << configuration.GetOutputName();
   });

   configuration_parser.registerKeyword("vassals", [&configuration](std::istream& stream) {
      configuration.SetVassals(commonItems::getString(stream));
      Log(LogLevel::Info) << "\tVassals that become countries: " << configuration.GetVassals();
   });
   configuration_parser.registerKeyword("hre", [&configuration](std::istream& stream) {
      configuration.SetImperialPrinces(commonItems::getString(stream) != "country");
      Log(LogLevel::Info) << "\tThe Holy Roman Empire becomes "
                          << (configuration.GetImperialPrinces() ? "EU5's, with its princes" : "one country");
   });
   configuration_parser.registerKeyword("dejure", [&configuration](std::istream& stream) {
      configuration.SetDeJureCores(commonItems::getString(stream) != "no");
      Log(LogLevel::Info) << "\tCores on de jure land others hold: " << (configuration.GetDeJureCores() ? "yes" : "no");
   });
   configuration_parser.registerKeyword("confederations", [&configuration](std::istream& stream) {
      configuration.SetConfederations(commonItems::getString(stream) != "no");
      Log(LogLevel::Info) << "\tTribal confederations stay together: "
                          << (configuration.GetConfederations() ? "yes" : "no");
   });
   configuration_parser.registerKeyword("discovery", [&configuration](std::istream& stream) {
      configuration.SetCK3Discovery(commonItems::getString(stream) != "vanilla");
      Log(LogLevel::Info) << "\tCountries know the map of: " << (configuration.GetCK3Discovery() ? "CK3" : "EU5");
   });
   configuration_parser.registerKeyword("development", [&configuration](std::istream& stream) {
      configuration.SetCK3Development(commonItems::getString(stream) != "vanilla");
      Log(LogLevel::Info) << "\tDevelopment comes from: " << (configuration.GetCK3Development() ? "CK3" : "EU5");
   });
   configuration_parser.registerKeyword("cultures", [&configuration](std::istream& stream) {
      const auto cultures = commonItems::getString(stream);
      configuration.SetCultures(cultures == "regional" || cultures == "vanilla" ? cultures : "one_to_one");
      Log(LogLevel::Info) << "\tCultures convert: " << configuration.GetCultures();
   });
   configuration_parser.registerKeyword("start_date", [&configuration](std::istream& stream) {
      configuration.SetStartDate(commonItems::getString(stream));
      Log(LogLevel::Info) << "\tEU5 starts in: " << configuration.GetStartDate();
   });
   // A comma separated list of primary title keys: "e_hre,k_france".
   configuration_parser.registerKeyword("vassal_realms", [&configuration](std::istream& stream) {
      std::set<std::string> realms;
      std::istringstream keys(commonItems::getString(stream));
      for (std::string key; std::getline(keys, key, ',');)
      {
         if (!key.empty())
         {
            realms.insert(key);
         }
      }
      configuration.SetVassalRealms(std::move(realms));
   });

   configuration_parser.parseFile(configuration_file);

   configuration.SetOutputName(
       normalizeStringPath(EnsureOutputNameNotEmpty(configuration.GetOutputName(), configuration.GetSaveGamePath())));
   Log(LogLevel::Info) << "\tUsing output name " << configuration.GetOutputName();


   return configuration;
}