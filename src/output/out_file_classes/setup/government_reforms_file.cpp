#include "government_reforms_file.hpp"

#include <external/commonItems/Log.h>

#include <algorithm>
#include <map>
#include <system_error>
#include <utility>

namespace out
{

std::optional<std::string> TributeReformFor(const std::optional<std::string>& sub_continent,
    const std::optional<std::string>& religion,
    const std::optional<std::string>& religion_group,
    const std::set<std::string>& reforms)
{
   // EU5's reforms with allow_tributary_subject, and who mandala_system is open to (its potential).
   static const std::set<std::string> kAllowing = {"anatolian_beylik", "malian_tribute_system", "mandala_system"};
   static const std::set<std::string> kMandalaReligions = {"mahayana", "satsana_phi", "theravada"};
   if (std::ranges::any_of(reforms, [](const std::string& reform) {
          return kAllowing.contains(reform);
       }))
   {
      return std::nullopt;
   }
   // It is a major reform, of which a country has only one, so it doesn't go beside others.
   const bool religion_allows =
       religion_group == "dharmic" || (religion.has_value() && kMandalaReligions.contains(*religion));
   if (sub_continent == "south_east_asia" && religion_allows && reforms.empty())
   {
      return "mandala_system";
   }
   return kTributeReform;
}

std::string TributeReformName(const std::string& language)
{
   static const std::map<std::string, std::string> kNames = {{"braz_por", "Sistema de Tributos"},
       {"english", "Tribute System"},
       {"french", "Système tributaire"},
       {"german", "Tributsystem"},
       {"japanese", "朝貢体制"},
       {"korean", "조공 체제"},
       {"polish", "System trybutarny"},
       {"russian", "Система данничества"},
       {"simp_chinese", "朝贡体系"},
       {"spanish", "Sistema de tributos"},
       {"turkish", "Haraç Sistemi"}};
   const auto name = kNames.find(language);
   return name == kNames.end() ? kNames.at("english") : name->second;
}

GovernmentReformsFile::GovernmentReformsFile(const std::string& name, FileWriter& file_writer):
    OutputFile(name, file_writer)
{
}

void GovernmentReformsFile::Create(const std::filesystem::path& folder_path)
{
   Log(LogLevel::Info) << "\tCreating " << GetName();
   // EU5 reads its database files as UTF-8 with a byte order mark, and warns about any without. Only
   // the countries that start with the reform can have it, as with several of EU5's own.
   UseFileWriter().CreateEmptyAndWrite(folder_path / GetName(),
       "\xEF\xBB\xBF# For CK3's overlords of settled tributaries, which EU5 asks a government reform for.\n" +
           kTributeReform + " = {\n\tpotential = {\n\t\thas_reform = government_reform:" + kTributeReform +
           "\n\t}\n\tcountry_modifier = {\n\t\tallow_tributary_subject = yes\n\t}\n}\n");
}

GovernmentReformPicture::GovernmentReformPicture(const std::string& name,
    FileWriter& file_writer,
    std::filesystem::path eu5_directory):
    OutputFile(name, file_writer),
    eu5_directory_(std::move(eu5_directory))
{
}

void GovernmentReformPicture::Create(const std::filesystem::path& folder_path)
{
   const auto picture = eu5_directory_ / "game" / "main_menu" / "gfx" / "interface" / "icons" / "government_reforms" /
                        "illustrations" / "_default.dds";
   std::error_code error;
   std::filesystem::copy_file(picture,
       folder_path / (kTributeReform + ".dds"),
       std::filesystem::copy_options::overwrite_existing,
       error);
   if (error)
   {
      Log(LogLevel::Info) << "\t<> EU5's default picture for government reforms wasn't found, so " << kTributeReform
                          << " has none.";
   }
}

}  // namespace out
