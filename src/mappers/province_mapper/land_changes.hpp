#ifndef MAPPERS_LAND_CHANGES_H
#define MAPPERS_LAND_CHANGES_H

#include <filesystem>
#include <istream>
#include <string>
#include <vector>

#include "GameVersion.h"

namespace mappers
{

// A barony a CK3 version added or moved, and the EU5 locations it stands for. None when it is too
// small for one of its own, so that its land goes with its neighbours'.
struct NewBarony
{
   std::string barony;
   std::vector<std::string> eu5_locations;
};

// A barony a CK3 version renamed or moved, and the province it stood on until then.
struct FormerBarony
{
   std::string barony;
   long long ck3_province = -1;
};

struct LandChange
{
   GameVersion version;
   std::vector<NewBarony> new_baronies;
   std::vector<FormerBarony> former_baronies;
};

// Where CK3's own map changed after province_mappings.txt was made, from land_changes.txt. The links
// are to provinces, and it is the installed game that says which barony stands on which, so a save
// from before a change and one from after it each need their own reading of them.
class LandChanges
{
  public:
   LandChanges() = default;
   explicit LandChanges(std::istream& input_stream);
   explicit LandChanges(const std::filesystem::path& file_path);

   [[nodiscard]] const auto& GetChanges() const { return changes_; }

  private:
   void ParseChanges(std::istream& input_stream);

   std::vector<LandChange> changes_;
};

}  // namespace mappers

#endif  // MAPPERS_LAND_CHANGES_H
