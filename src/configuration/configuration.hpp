#ifndef CONFIGURATION_CONFIGURATION_H
#define CONFIGURATION_CONFIGURATION_H



#include <external/commonItems/ConverterVersion.h>
#include <external/commonItems/OSCompatibilityLayer.h>

#include <filesystem>
#include <set>
#include <string>



namespace configuration
{

class Configuration
{
  public:
   [[nodiscard]] std::filesystem::path GetCK3Directory() const;
   [[nodiscard]] std::filesystem::path GetCK3DocDirectory() const;
   [[nodiscard]] std::filesystem::path GetEU5Directory() const;
   [[nodiscard]] std::filesystem::path GetEU5ModPath() const;
   [[nodiscard]] std::filesystem::path GetSaveGamePath() const;
   [[nodiscard]] bool GetDebug() const;
   [[nodiscard]] std::string GetOutputName() const;
   // Which vassals become countries of their own: "kings" (the default), "dukes" or "all".
   [[nodiscard]] std::string GetVassals() const;
   // The realms that choice applies to, by the key of their primary title - e_hre, k_france. Empty
   // means every realm; with some named, the rest keep only their vassal kings.
   [[nodiscard]] std::set<std::string> GetVassalRealms() const;
   // Whether the Holy Roman Empire becomes EU5's, with the emperor's vassals its princes, rather than
   // one country: hre = "princes" (the default) or "country".
   [[nodiscard]] bool GetImperialPrinces() const;
   // Whether countries hold cores on de jure land others hold: dejure = "yes" (the default) or "no".
   [[nodiscard]] bool GetDeJureCores() const { return de_jure_cores_; }
   // Whether tribal confederations stay together: confederations = "yes" (the default) or "no".
   [[nodiscard]] bool GetConfederations() const { return confederations_; }
   // What countries know of the map: discovery = "ck3" (the default), the regions of their land, or
   // "vanilla", what EU5's 1337 countries knew.
   [[nodiscard]] bool GetCK3Discovery() const { return ck3_discovery_; }
   // Whether CK3's development carries over: development = "ck3" (the default) or "vanilla".
   [[nodiscard]] bool GetCK3Development() const { return ck3_development_; }
   // How the people's cultures convert: cultures = "one_to_one" (the default), "regional" (by where
   // they live) or "vanilla" (EU5's own, faiths too; rulers keep CK3's).
   [[nodiscard]] const std::string& GetCultures() const { return cultures_; }

   // The day the converted game starts: start_date = "1337" (the default), "ck3" for the save's own, or
   // a year or date.
   [[nodiscard]] const std::string& GetStartDate() const { return start_date_; }

   void SetCK3Directory(std::filesystem::path ck3_dir);
   void SetCK3DocDirectory(std::filesystem::path ck3_doc_dir);
   void SetEU5Directory(std::filesystem::path eu5_dir);
   void SetEU5ModPath(std::filesystem::path eu5_mod_p);
   void SetSaveGamePath(std::filesystem::path save_game_p);
   void SetDebug(bool debug);
   void SetOutputName(const std::string& name);
   void SetVassals(const std::string& vassals);
   void SetVassalRealms(std::set<std::string> realms);
   void SetImperialPrinces(bool imperial_princes);
   void SetDeJureCores(bool de_jure_cores) { de_jure_cores_ = de_jure_cores; }
   void SetConfederations(bool confederations) { confederations_ = confederations; }
   void SetCK3Discovery(bool ck3_discovery) { ck3_discovery_ = ck3_discovery; }
   void SetCK3Development(bool ck3_development) { ck3_development_ = ck3_development; }
   void SetCultures(const std::string& cultures) { cultures_ = cultures; }
   void SetStartDate(const std::string& start_date) { start_date_ = start_date; }

   void Validate(const commonItems::ConverterVersion& converter_version) const;

  private:
   std::filesystem::path ck3_directory_;
   std::filesystem::path ck3_doc_directory_;
   std::filesystem::path eu5_directory_;
   std::filesystem::path eu5_mod_path_;
   std::filesystem::path save_game_;
   bool debug_ = false;
   std::string output_name_;
   std::string vassals_ = "kings";
   std::set<std::string> vassal_realms_;
   bool imperial_princes_ = true;
   bool de_jure_cores_ = true;
   bool confederations_ = true;
   bool ck3_discovery_ = true;
   bool ck3_development_ = true;
   std::string cultures_ = "one_to_one";
   std::string start_date_ = "1337";



   void VerifyCK3Path() const;

   void VerifyEU5Path() const;

   void VerifyCK3Version(const commonItems::ConverterVersion& converter_version) const;

   void VerifyEU5Version(const commonItems::ConverterVersion& converter_version) const;

   void VerifyCK3Save() const;
};


}  // namespace configuration


#endif  // SRC_CONFIGURATION_CONFIGURATION_H#pragma once
