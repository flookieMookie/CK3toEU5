#ifndef MAPPERS_REGIONAL_CULTURE_MAPPER_H
#define MAPPERS_REGIONAL_CULTURE_MAPPER_H

#include <filesystem>
#include <istream>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace mappers
{

// Where a CK3 culture lives decides which EU5 culture it becomes, for cultures = "regional":
// CK3's Germans in Bavaria are Danube Bavarians, in Brandenburg Brandenburgers. From
// data/configurables/culture_map_regional.txt, first match wins:
//    link = { eu5 = brandenburgish ck3 = german ck3 = saxon region = brandenburg_area }
// region can be any EU5 place a location lies in: itself, its province, area, region, sub-continent
// or continent.
class RegionalCultureMapper
{
  public:
   RegionalCultureMapper() = default;
   explicit RegionalCultureMapper(std::istream& input_stream);
   explicit RegionalCultureMapper(const std::filesystem::path& file_path);

   // The EU5 culture for this CK3 culture in a location that lies in these places, if a rule says.
   [[nodiscard]] std::optional<std::string> Match(const std::string& ck3_culture,
       const std::vector<std::string>& places) const;
   // Drops rules for EU5 cultures the game doesn't have, so a renamed culture can't break the mod.
   void KeepOnly(const std::set<std::string>& eu5_cultures);
   [[nodiscard]] auto size() const { return rules_.size(); }

  private:
   struct Rule
   {
      std::string eu5;
      std::set<std::string> ck3;
      std::set<std::string> places;
   };

   void Parse(std::istream& input_stream);

   std::vector<Rule> rules_;
};

}  // namespace mappers

#endif  // MAPPERS_REGIONAL_CULTURE_MAPPER_H
