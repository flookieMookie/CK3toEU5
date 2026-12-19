#include "configuration.hpp"

#include <external/commonItems/ConverterVersion.h>
#include <external/commonItems/GameVersion.h>
#include <external/commonItems/Log.h>
#include <external/commonItems/OSCompatibilityLayer.h>

#include <filesystem>
#include <format>
#include <stdexcept>
#include <string>
#include <utility>



namespace configuration
{

std::filesystem::path Configuration::GetCK3Directory() const
{
   return ck3_directory_;
}
std::filesystem::path Configuration::GetCK3DocDirectory() const
{
   return ck3_doc_directory_;
}
std::filesystem::path Configuration::GetEU5Directory() const
{
   return eu5_directory_;
}
std::filesystem::path Configuration::GetEU5ModPath() const
{
   return eu5_mod_path_;
}
std::filesystem::path Configuration::GetSaveGamePath() const
{
   return save_game_;
}
bool Configuration::GetDebug() const
{
   return debug_;
}
std::string Configuration::GetOutputName() const
{
   return output_name_;
}
std::string Configuration::GetVassals() const
{
   return vassals_;
}
std::set<std::string> Configuration::GetVassalRealms() const
{
   return vassal_realms_;
}

void Configuration::SetCK3Directory(std::filesystem::path ck3_dir)
{
   ck3_directory_ = std::move(ck3_dir);
}
void Configuration::SetCK3DocDirectory(std::filesystem::path ck3_doc_dir)
{
   ck3_doc_directory_ = std::move(ck3_doc_dir);
}
void Configuration::SetEU5Directory(std::filesystem::path eu5_dir)
{
   eu5_directory_ = std::move(eu5_dir);
}
void Configuration::SetEU5ModPath(std::filesystem::path eu5_mod_p)
{
   eu5_mod_path_ = std::move(eu5_mod_p);
}
void Configuration::SetSaveGamePath(std::filesystem::path save_game_p)
{
   save_game_ = std::move(save_game_p);
}
void Configuration::SetDebug(bool debug)
{
   debug_ = debug;
}
void Configuration::SetOutputName(const std::string& name)
{
   output_name_ = name;
}
void Configuration::SetVassals(const std::string& vassals)
{
   // Anything unrecognised keeps the default, so a hand-edited file can't break a conversion.
   if (vassals == "kings" || vassals == "dukes" || vassals == "all")
   {
      vassals_ = vassals;
   }
}
bool Configuration::GetImperialPrinces() const
{
   return imperial_princes_;
}

void Configuration::SetImperialPrinces(const bool imperial_princes)
{
   imperial_princes_ = imperial_princes;
}

void Configuration::SetVassalRealms(std::set<std::string> realms)
{
   vassal_realms_ = std::move(realms);
}

void Configuration::Validate(const commonItems::ConverterVersion& converter_version) const
{
   VerifyCK3Path();
   VerifyCK3Version(converter_version);
   VerifyEU5Path();
   VerifyEU5Version(converter_version);
   VerifyCK3Save();
}

void Configuration::VerifyCK3Path() const
{
   if (!commonItems::DoesFolderExist(ck3_directory_))
   {
      throw std::runtime_error(std::format("Crusader Kings 3 path {} doesn't exist.", ck3_directory_.string()));
   }
   if (!commonItems::DoesFileExist(ck3_directory_ / "binaries/ck3.exe") &&
       !commonItems::DoesFileExist(ck3_directory_ / "CK3game") &&
       !commonItems::DoesFileExist(ck3_directory_ / "binaries/ck3"))
   {
      throw std::runtime_error(std::format("{} does not contain Crusader Kings 3.", ck3_directory_.string()));
   }
}

void Configuration::VerifyEU5Path() const
{
   if (!commonItems::DoesFolderExist(eu5_directory_))
   {
      throw std::runtime_error(std::format("Europa Universalis 5 path {} doesn't exist.", eu5_directory_.string()));
   }
   if (!commonItems::DoesFileExist(eu5_directory_ / "binaries/eu5.exe") &&
       !commonItems::DoesFileExist(eu5_directory_ / "binaries/eu5"))
   {
      throw std::runtime_error(std::format("{} does not contain Europa Universalis 5.", eu5_directory_.string()));
   }
}

void Configuration::VerifyCK3Version(const commonItems::ConverterVersion& converter_version) const
{
   const auto ck3_version = GameVersion::extractVersionFromLauncher(ck3_directory_ / "launcher/launcher-settings.json");
   if (!ck3_version)
   {
      Log(LogLevel::Error) << "CK3 version could not be determined, proceeding blind!";
      return;
   }

   Log(LogLevel::Info) << "CK3 version: " << ck3_version->toShortString();

   // Refusing would shut everyone out with each new patch, and most change nothing the converter reads.
   if (converter_version.getMinSource() > *ck3_version)
   {
      Log(LogLevel::Warning) << "!!! CK3 is " << ck3_version->toShortString()
                             << ", older than the converter was made for, which is from "
                             << converter_version.getMinSource().toShortString() << " on. Some things may go wrong.";
   }
   else if (!converter_version.getMaxSource().isLargerishThan(*ck3_version))
   {
      Log(LogLevel::Warning) << "!!! CK3 is " << ck3_version->toShortString()
                             << ", newer than the converter was made for, which is up to "
                             << converter_version.getMaxSource().toShortString()
                             << ". Some things may go wrong. If so, look for a newer converter.";
   }
}

void Configuration::VerifyEU5Version(  // NOLINT: nothing to verify against
    const commonItems::ConverterVersion& converter_version) const
{
   // EU5 ships no launcher-settings.json and records its version nowhere else in the install, so
   // there is nothing to check. That is expected rather than an error, and reporting it as one put
   // a red line in front of every successful conversion.
   Log(LogLevel::Info) << "EU5 records no version in its install, so it cannot be checked. This converter targets EU5 "
                       << converter_version.getMinTarget().toShortString() << ".";
}

void Configuration::VerifyCK3Save() const
{
   if (save_game_.extension() != ".ck3")
   {
      throw std::invalid_argument(
          "The save is not a Crusader Kings 3 save. Choose a save ending in '.ck3' and convert again.");
   }
}


}  // namespace configuration
