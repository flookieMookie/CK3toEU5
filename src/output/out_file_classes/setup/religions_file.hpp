#ifndef OUT_RELIGIONS_FILE_H
#define OUT_RELIGIONS_FILE_H

#include <external/commonItems/Localization/LocalizationDatabase.h>

#include <filesystem>
#include <string>

#include "src/eu5_world/eu5_world.hpp"
#include "src/output/out_file_classes/output_file.hpp"

namespace out
{

// A religion of the conversion's own, as EU5 defines one: its base religion's definition under its own
// key and colour, without the pope, cardinals and patriarchs that only the base has, wary of the base,
// and with the tolerance and saints its CK3 doctrines and tenets give it. A pluralistic faith is more
// tolerant of heretics and heathens, a fundamentalist one more of its own and less of the rest; one
// that permits the veneration of saints can canonise, one that only knows of it or prohibits it cannot.
[[nodiscard]] std::string CustomReligionBlock(const eu5::CustomReligion& religion);

struct ReligionTexts
{
   std::string name;
   std::string adjective;
   std::string description;
};

// What a religion of the conversion's own is called in one language: CK3's own name for a faith it
// ships, in every language CK3 has, unless the campaign renamed it; a name of the campaign's own as
// the player gave it.
[[nodiscard]] ReligionTexts CustomReligionTexts(const eu5::CustomReligion& religion,
    const commonItems::LocalizationDatabase& ck3_names,
    const std::string& language);

// Writes in_game/common/religions definitions for the CK3 faiths EU5 has no religion for.
class ReligionsFile: public OutputFile
{
  public:
   ReligionsFile(const std::string& name, FileWriter& file_writer, const eu5::EU5World& eu5_world);

   void Create(const std::filesystem::path& folder_path) override;

  private:
   const eu5::EU5World& eu5_world_;
};

// Gives each of them its base religion's icon, which EU5 finds by the religion's own key.
class ReligionIcons: public OutputFile
{
  public:
   ReligionIcons(const std::string& name,
       FileWriter& file_writer,
       const eu5::EU5World& eu5_world,
       std::filesystem::path eu5_directory);

   void Create(const std::filesystem::path& folder_path) override;

  private:
   const eu5::EU5World& eu5_world_;
   std::filesystem::path eu5_directory_;
};

}  // namespace out

#endif  // OUT_RELIGIONS_FILE_H
