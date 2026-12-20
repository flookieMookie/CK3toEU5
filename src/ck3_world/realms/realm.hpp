#ifndef CK3_REALM_H
#define CK3_REALM_H

#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "src/ck3_world/titles/title.hpp"

namespace ck3
{
class Character;
class Culture;
class Faith;
class CountyDetail;
class CountyDetails;

// An independent CK3 realm: a ruler, the top level titles they hold, and every county under them
// de facto - their own and their vassals'. This is the unit that becomes an EU5 country.
class Realm
{
  public:
   Realm(std::shared_ptr<Title> primary_title, std::shared_ptr<Character> holder);

   [[nodiscard]] const auto& GetPrimaryTitle() const { return primary_title_; }
   [[nodiscard]] const auto& GetHolder() const { return holder_; }
   [[nodiscard]] const auto& GetCapitalCounty() const { return capital_county_; }
   // The barony in it the ruler sits in. Null when the save doesn't say.
   [[nodiscard]] const auto& GetCapitalBarony() const { return capital_barony_; }
   [[nodiscard]] const auto& GetHeldTitles() const { return held_titles_; }
   [[nodiscard]] const auto& GetCounties() const { return counties_; }

   [[nodiscard]] Level GetTier() const;
   [[nodiscard]] std::string GetRealmName() const;
   [[nodiscard]] std::string GetRulerName() const;
   [[nodiscard]] std::string GetCultureName() const;
   [[nodiscard]] std::string GetFaithName() const;
   // The faith itself, with the same fallback to the capital. Null when neither has one.
   [[nodiscard]] std::shared_ptr<Faith> GetFaith() const;
   // And the culture itself.
   [[nodiscard]] std::shared_ptr<Culture> GetCulture() const;
   [[nodiscard]] std::string GetGovernment() const;

   // Finds the ruler's seat, which CK3 saves with the ruler. The capital their title names is only its
   // de jure one, often another ruler's, so it just stands in where the save has no seat.
   // A crown held in personal union has its own capital, not the seat of the ruler's other realm.
   void FindCapital(const std::map<long long, std::shared_ptr<Title>>& id_title_map,
       const CountyDetails& county_details,
       bool seat_is_here = true);
   void AddHeldTitle(std::shared_ptr<Title> title) { held_titles_.emplace_back(std::move(title)); }
   void AddCounty(std::shared_ptr<Title> county) { counties_.emplace_back(std::move(county)); }

  private:
   std::shared_ptr<Title> primary_title_;
   std::shared_ptr<Character> holder_;
   std::shared_ptr<Title> capital_county_;
   std::shared_ptr<Title> capital_barony_;

   // Historical rulers often carry no culture or faith of their own in the save, so the realm
   // capital's county data stands in for them.
   std::shared_ptr<CountyDetail> capital_details_;

   // Independent top level titles this ruler holds. Usually one, but a ruler can hold several.
   std::vector<std::shared_ptr<Title>> held_titles_;
   std::vector<std::shared_ptr<Title>> counties_;
};
}  // namespace ck3

#endif  // CK3_REALM_H
