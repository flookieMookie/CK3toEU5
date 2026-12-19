#ifndef EU5_BUILDING_TYPES_H
#define EU5_BUILDING_TYPES_H

#include <filesystem>
#include <map>
#include <set>
#include <string>

namespace eu5
{

// Where EU5 lets a type of building stand, as far as a change of owner can matter to it.
struct BuildingRules
{
   // Built by one country in the land of another, like a trade office or a Hanseatic kontor.
   bool foreign = false;
   // Only in its owner's capital, like a royal court or a republican assembly.
   bool capital_only = false;
   // The governments whose countries may have it; any, when empty.
   std::set<std::string> governments;
   // The religion or the religion group its owner must be of; any, when empty.
   std::string religion;
   std::string religion_group;
   // The government reform its owner must have, as a military order for its headquarters; none, when empty.
   std::string reform;
};

// EU5's building types, from in_game/common/building_types.
class BuildingTypes
{
  public:
   BuildingTypes() = default;
   explicit BuildingTypes(const std::filesystem::path& eu5_directory);

   // Reads the definitions in one of those files' text.
   void Add(const std::string& definitions);

   // The rules of a type of building; none at all for one EU5 doesn't define.
   [[nodiscard]] const BuildingRules& RulesOf(const std::string& type) const;
   [[nodiscard]] auto size() const { return rules_.size(); }

  private:
   std::map<std::string, BuildingRules> rules_;
};

}  // namespace eu5

#endif  // EU5_BUILDING_TYPES_H
