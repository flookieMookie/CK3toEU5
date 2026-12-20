#include "realm.hpp"

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "src/ck3_world/characters/character.hpp"
#include "src/ck3_world/cultures/culture.hpp"
#include "src/ck3_world/geography/county_detail.hpp"
#include "src/ck3_world/geography/county_details.hpp"
#include "src/ck3_world/religions/faith.hpp"

namespace
{
const std::string kUnknownName = "unknown";
}  // namespace

ck3::Realm::Realm(std::shared_ptr<Title> primary_title, std::shared_ptr<Character> holder):
    primary_title_(std::move(primary_title)),
    holder_(std::move(holder))
{
}

void ck3::Realm::FindCapital(const std::map<long long, std::shared_ptr<Title>>& id_title_map,
    const CountyDetails& county_details,
    const bool seat_is_here)
{
   const auto find = [&id_title_map](const std::optional<IdPointerPair<Title>>& title) -> std::shared_ptr<Title> {
      const auto found = title.has_value() ? id_title_map.find(title->GetID()) : id_title_map.end();
      return found == id_title_map.end() ? nullptr : found->second;
   };

   if (seat_is_here && holder_ && holder_->GetCharacterRealm().has_value())
   {
      const auto seat = find(holder_->GetCharacterRealm()->GetRealmCapital());
      const auto county = seat ? find(seat->GetDeJureLiege()) : nullptr;
      if (county && county->GetLevel() == Level::kCounty)
      {
         capital_barony_ = seat;
         capital_county_ = county;
      }
   }
   if (!capital_county_ && primary_title_)
   {
      capital_county_ = find(primary_title_->GetCapitalCounty());
   }
   if (!capital_county_)
   {
      return;
   }
   if (const auto details = county_details.GetCountyDetails().find(capital_county_->GetKey());
       details != county_details.GetCountyDetails().end())
   {
      capital_details_ = details->second;
   }
}

ck3::Level ck3::Realm::GetTier() const
{
   if (!primary_title_)
   {
      return Level::kUnknown;
   }
   return primary_title_->GetLevel();
}

std::string ck3::Realm::GetRealmName() const
{
   if (!primary_title_)
   {
      return kUnknownName;
   }
   // A player renaming a title, or a dynamic title, is the better name when present.
   if (primary_title_->GetCustomName().has_value() && !primary_title_->GetCustomName()->empty())
   {
      return *primary_title_->GetCustomName();
   }
   if (!primary_title_->GetName().empty())
   {
      return primary_title_->GetName();
   }
   return primary_title_->GetKey();
}

std::string ck3::Realm::GetRulerName() const
{
   if (!holder_ || holder_->GetName().empty())
   {
      return kUnknownName;
   }
   return holder_->GetName();
}

namespace
{
std::string NameOf(const std::shared_ptr<ck3::Culture>& culture)
{
   if (!culture || culture->GetName().empty())
   {
      return kUnknownName;
   }
   return culture->GetName();
}

std::string NameOf(const std::shared_ptr<ck3::Faith>& faith)
{
   if (!faith)
   {
      return kUnknownName;
   }
   if (!faith->GetCustomName().empty())
   {
      return faith->GetCustomName();
   }
   return faith->GetTag().empty() ? kUnknownName : faith->GetTag();
}
}  // namespace

std::string ck3::Realm::GetCultureName() const
{
   if (holder_ && holder_->GetCulture().has_value())
   {
      const auto name = NameOf(holder_->GetCulture()->GetPointer().lock());
      if (name != kUnknownName)
      {
         return name;
      }
   }
   // Historical rulers are often stored without a culture of their own - fall back to the capital.
   if (capital_details_)
   {
      return NameOf(capital_details_->GetCulture().GetPointer().lock());
   }
   return kUnknownName;
}

std::string ck3::Realm::GetFaithName() const
{
   if (holder_ && holder_->GetFaith().has_value())
   {
      const auto name = NameOf(holder_->GetFaith()->GetPointer().lock());
      if (name != kUnknownName)
      {
         return name;
      }
   }
   if (capital_details_)
   {
      return NameOf(capital_details_->GetFaith().GetPointer().lock());
   }
   return kUnknownName;
}

std::string ck3::Realm::GetGovernment() const
{
   if (!holder_ || !holder_->GetCharacterRealm().has_value())
   {
      return kUnknownName;
   }
   const auto& government = holder_->GetCharacterRealm()->GetGovernmentType();
   return government.empty() ? kUnknownName : government;
}

std::shared_ptr<ck3::Faith> ck3::Realm::GetFaith() const
{
   if (holder_ && holder_->GetFaith().has_value())
   {
      if (auto faith = holder_->GetFaith()->GetPointer().lock(); faith)
      {
         return faith;
      }
   }
   if (capital_details_)
   {
      return capital_details_->GetFaith().GetPointer().lock();
   }
   return nullptr;
}

std::shared_ptr<ck3::Culture> ck3::Realm::GetCulture() const
{
   if (holder_ && holder_->GetCulture().has_value())
   {
      if (auto culture = holder_->GetCulture()->GetPointer().lock(); culture)
      {
         return culture;
      }
   }
   if (capital_details_)
   {
      return capital_details_->GetCulture().GetPointer().lock();
   }
   return nullptr;
}
