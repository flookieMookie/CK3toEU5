#ifndef OUT_GOVERNMENT_REFORMS_FILE_H
#define OUT_GOVERNMENT_REFORMS_FILE_H

#include <filesystem>
#include <optional>
#include <set>
#include <string>

#include "src/output/out_file_classes/output_file.hpp"

namespace out
{

// The conversion's own government reform, which lets a country take tribute from settled ones.
inline const std::string kTributeReform = "ck3_tribute_system";

// The reform a country takes tribute from settled countries by, given where its capital lies, its
// religion and the reforms it starts with anyway: EU5's own mandala system in Southeast Asia, where
// its religion allows it, and the conversion's elsewhere. None where it starts with one that will do.
[[nodiscard]] std::optional<std::string> TributeReformFor(const std::optional<std::string>& sub_continent,
    const std::optional<std::string>& religion,
    const std::optional<std::string>& religion_group,
    const std::set<std::string>& reforms);

// What the conversion's reform is called in one of EU5's languages.
[[nodiscard]] std::string TributeReformName(const std::string& language);

// Writes in_game/common/government_reforms with the conversion's own reform.
class GovernmentReformsFile: public OutputFile
{
  public:
   GovernmentReformsFile(const std::string& name, FileWriter& file_writer);

   void Create(const std::filesystem::path& folder_path) override;
};

// Gives it EU5's default picture, a sealed charter, under its own key.
class GovernmentReformPicture: public OutputFile
{
  public:
   GovernmentReformPicture(const std::string& name, FileWriter& file_writer, std::filesystem::path eu5_directory);

   void Create(const std::filesystem::path& folder_path) override;

  private:
   std::filesystem::path eu5_directory_;
};

}  // namespace out

#endif  // OUT_GOVERNMENT_REFORMS_FILE_H
