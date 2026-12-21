#include "eu5_empire.hpp"

#include <algorithm>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace
{
using TitlePtr = std::shared_ptr<ck3::Title>;
using IdTitleMap = std::map<long long, TitlePtr>;

constexpr std::size_t kMostElectors = 4;
constexpr std::size_t kMostArchbishopElectors = 3;

// A county and everything it lies in de jure: c_worms, d_west_franconia, k_east_francia, e_germany.
std::set<long long> DeJureChainOf(const ck3::Title& county, const IdTitleMap& id_title_map)
{
   std::set<long long> chain{county.GetID()};
   auto liege = county.GetDeJureLiege();
   while (liege.has_value() && chain.insert(liege->GetID()).second)
   {
      const auto title = id_title_map.find(liege->GetID());
      if (title == id_title_map.end())
      {
         break;
      }
      liege = title->second->GetDeJureLiege();
   }
   return chain;
}

int CountDeJureCounties(const TitlePtr& top_title, const IdTitleMap& id_title_map)
{
   int counties = 0;
   std::set<long long> visited;
   std::vector<TitlePtr> to_visit{top_title};
   while (!to_visit.empty())
   {
      const auto title = to_visit.back();
      to_visit.pop_back();
      if (!visited.insert(title->GetID()).second)
      {
         continue;
      }
      if (title->GetLevel() == ck3::Level::kCounty)
      {
         ++counties;
         continue;
      }
      for (const auto& vassal: title->GetDeJureVassals())
      {
         if (const auto found = id_title_map.find(vassal.GetID()); found != id_title_map.end())
         {
            to_visit.emplace_back(found->second);
         }
      }
   }
   return counties;
}
}  // namespace

std::map<long long, std::vector<TitlePtr>> eu5::TakePrinces(const std::vector<TitlePtr>& emperors_titles,
    const long long emperor,
    std::map<long long, std::vector<TitlePtr>>& de_facto_children)
{
   std::map<long long, std::vector<TitlePtr>> princes;
   std::set<long long> visited;
   std::vector<TitlePtr> to_visit = emperors_titles;
   while (!to_visit.empty())
   {
      const auto title = to_visit.back();
      to_visit.pop_back();
      if (!title || !visited.insert(title->GetID()).second)
      {
         continue;
      }
      const auto children = de_facto_children.find(title->GetID());
      if (children == de_facto_children.end())
      {
         continue;
      }
      std::vector<TitlePtr> staying;
      for (const auto& child: children->second)
      {
         const auto& holder = child->GetHolder();
         if (!holder.has_value() || holder->GetID() == emperor)
         {
            // His own, or nobody's, and what answers to it answers to him.
            staying.emplace_back(child);
            to_visit.emplace_back(child);
         }
         else if (child->GetLevel() > ck3::Level::kCounty ||
                  (child->GetLevel() == ck3::Level::kCounty && !child->IsLandless()))
         {
            // A bishop's title is landless to CK3 too, but his counties answer to it.
            princes[holder->GetID()].emplace_back(child);
         }
         else
         {
            // A baron or a company of merchants makes no country.
            staying.emplace_back(child);
         }
      }
      children->second = std::move(staying);
   }
   return princes;
}

std::shared_ptr<ck3::Title> eu5::EmperorsOwnTitle(const std::vector<TitlePtr>& domain,
    const TitlePtr& capital_county,
    const IdTitleMap& id_title_map,
    const std::string& crown)
{
   std::vector<TitlePtr> counties;
   std::map<long long, int> own_counties;
   for (const auto& title: domain)
   {
      if (title && title->GetLevel() == ck3::Level::kCounty && !title->IsLandless())
      {
         counties.emplace_back(title);
         for (const auto above: DeJureChainOf(*title, id_title_map))
         {
            ++own_counties[above];
         }
      }
   }
   const auto with_capital = capital_county ? DeJureChainOf(*capital_county, id_title_map) : std::set<long long>{};
   const auto standing = [&own_counties, &with_capital](const ck3::Title& title) {
      return std::tuple(title.GetLevel(),
          with_capital.contains(title.GetID()),
          own_counties.at(title.GetID()),
          -title.GetID());
   };

   TitlePtr highest;
   for (const auto& title: domain)
   {
      if (!title || title->GetLevel() < ck3::Level::kDuchy || title->GetKey() == crown)
      {
         continue;
      }
      const auto own = own_counties.find(title->GetID());
      if (own == own_counties.end() ||
          (title->GetLevel() > ck3::Level::kDuchy && own->second * 2 < CountDeJureCounties(title, id_title_map)))
      {
         continue;
      }
      if (!highest || standing(*highest) < standing(*title))
      {
         highest = title;
      }
   }
   if (highest)
   {
      return highest;
   }
   if (capital_county && std::ranges::find(counties, capital_county) != counties.end())
   {
      return capital_county;
   }
   return counties.empty() ? nullptr : counties.front();
}

eu5::HolyRomanEmpire eu5::ArrangeEmpire(const std::string& emperor, std::vector<ImperialCountry> countries)
{
   HolyRomanEmpire empire;
   empire.emperor = emperor;
   if (const auto crowned = std::ranges::find(countries, emperor, &ImperialCountry::tag); crowned != countries.end())
   {
      empire.religion = crowned->religion;
   }

   std::ranges::sort(countries, [](const ImperialCountry& lhs, const ImperialCountry& rhs) {
      return std::tie(rhs.is_elector, rhs.tier, rhs.locations, lhs.tag) <
             std::tie(lhs.is_elector, lhs.tier, lhs.locations, rhs.tag);
   });
   std::set<std::string> electors;
   for (const auto& country: countries)
   {
      if (country.tag == emperor || country.is_subject || country.religion != empire.religion)
      {
         continue;
      }
      if (country.government == "monarchy" && empire.electors.size() < kMostElectors)
      {
         empire.electors.emplace_back(country.tag);
         electors.insert(country.tag);
      }
      else if (country.government == "theocracy" && empire.archbishop_electors.size() < kMostArchbishopElectors)
      {
         empire.archbishop_electors.emplace_back(country.tag);
         electors.insert(country.tag);
      }
   }

   std::ranges::sort(countries, [&emperor](const ImperialCountry& lhs, const ImperialCountry& rhs) {
      const bool lhs_is_prince = lhs.tag != emperor;
      const bool rhs_is_prince = rhs.tag != emperor;
      return std::tie(lhs_is_prince, rhs.locations, lhs.tag) < std::tie(rhs_is_prince, lhs.locations, rhs.tag);
   });
   for (const auto& country: countries)
   {
      empire.members.emplace_back(country.tag);
      if (country.tag == emperor || electors.contains(country.tag))
      {
         continue;
      }
      if (country.government == "theocracy")
      {
         empire.prelates.emplace_back(country.tag);
      }
      else if (country.government == "monarchy" || country.government == "republic")
      {
         empire.princes.emplace_back(country.tag);
      }
   }
   return empire;
}
