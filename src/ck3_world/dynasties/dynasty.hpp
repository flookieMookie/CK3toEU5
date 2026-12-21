#ifndef CK3_DYNASTY_H
#define CK3_DYNASTY_H
#include <optional>

#include "Parser.h"
#include "src/ck3_world/id_pointer_pair.hpp"

namespace ck3
{

class Character;
class Dynasty: commonItems::parser
{
  public:
   Dynasty() = default;
   Dynasty(std::istream& input_stream, long long savegame_dynasty_id);

   [[nodiscard]] auto GetSavegameDynastyID() const { return savegame_dynasty_id_; }
   [[nodiscard]] auto IsAppropriateRealmName() const { return appropriate_realm_name_; }
   [[nodiscard]] const auto& GetDynastyID() const { return dynasty_id_; }
   [[nodiscard]] auto GetDynastyHead() const { return dynasty_head_; }
   // The coat of arms it bears in the save's coat of arms database, where it has one of its own.
   [[nodiscard]] const auto& GetCoatOfArmsId() const { return coat_of_arms_id_; }
   // The name CK3's own definition gives it, dynn_Piast; empty for a dynasty founded in the campaign.
   // The save doesn't carry it, and its first house may have been renamed since.
   [[nodiscard]] const auto& GetDefinedName() const { return defined_name_; }
   void SetDefinedName(const std::string& name) { defined_name_ = name; }
   //[[nodiscard]] const auto& getCoA() const { return coa; }

   void LinkCharacters(const std::map<long long, std::shared_ptr<Character>>& characters_map);

  private:
   void ParseDynasty(std::istream& input_stream);

   std::string dynasty_id_;  // this is actual key, looks like an int but is actually string.
   std::string defined_name_;
   long long savegame_dynasty_id_ = 0;  // this is savegame key
   bool appropriate_realm_name_ = false;
   std::optional<IdPointerPair<Character>> dynasty_head_;
   std::optional<long long> coat_of_arms_id_;
};
}  // namespace ck3

#endif  // CK3_DYNASTY_H
