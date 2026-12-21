#ifndef OUT_OUTPUT_MOD_H
#define OUT_OUTPUT_MOD_H

#include <external/commonItems/ConverterVersion.h>
#include <external/commonItems/Localization/LocalizationDatabase.h>
#include <external/commonItems/ModLoader/ModFilesystem.h>

#include <memory>
#include <ostream>
#include <utility>
#include <vector>

#include "Date.h"
#include "out_file_classes/output_folder.hpp"
#include "src/eu5_world/eu5_map_areas.hpp"
#include "src/eu5_world/eu5_vanilla_characters.hpp"
#include "src/eu5_world/eu5_vanilla_countries.hpp"
#include "src/eu5_world/eu5_world.hpp"
#include "utils/file_writer_impl.hpp"
#include "utils/folder_manager_impl.hpp"

namespace out
{

class Output  // class with the structure of the output mod
{
  public:
   Output(std::string name,
       commonItems::ConverterVersion& converter_version,
       const eu5::EU5World& eu5_world,
       const eu5::LocationData& location_data,
       const eu5::VanillaCountries& vanilla_countries,
       const eu5::VanillaCharacters& vanilla_characters,
       const std::filesystem::path& eu5_directory,
       const commonItems::ModFilesystem& ck3_files,
       const commonItems::LocalizationDatabase& ck3_culture_names,
       const commonItems::LocalizationDatabase& ck3_dynasty_names,
       const commonItems::LocalizationDatabase& ck3_nicknames,
       const commonItems::LocalizationDatabase& ck3_religion_names,
       const date& start_date);

   ~Output() = default;

   Output(const Output&) = delete;
   Output& operator=(const Output&) = delete;

   Output(Output&&) noexcept = default;
   Output& operator=(Output&&) noexcept = default;

   void GenerateOutputMod();

  private:
   // Everything is written for EU5's own start. For another, moves the dates of the whole start folder,
   // EU5's files along with the conversion's, and has EU5's bookmark start that day.
   void MoveStartDate() const;

   std::unique_ptr<OutputFolder> root_folder_;
   FolderManagerImpl folder_manager_;
   FileWriterImpl file_writer_;

   std::filesystem::path output_path_;
   std::string mod_name_;
   std::filesystem::path eu5_directory_;
   date start_date_;
   // EU5's map hierarchy, read once for the files that place things in areas and regions.
   std::shared_ptr<const eu5::MapAreas> map_areas_;
   commonItems::ConverterVersion converter_version_;
};

}  // namespace out

#endif  // OUT_OUTPUT_MOD_H