#include "eu5_world.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <iterator>
#include <map>
#include <ranges>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "Log.h"
#include "eu5_map_areas.hpp"
#include "eu5_ruler_traits.hpp"
#include "eu5_vanilla_countries.hpp"
#include "src/ck3_world/characters/characters.hpp"
#include "src/ck3_world/ck3_world.hpp"
#include "src/ck3_world/council_manager/councillor_task.hpp"
#include "src/ck3_world/cultures/culture.hpp"
#include "src/ck3_world/dynasties/house.hpp"
#include "src/ck3_world/geography/county_detail.hpp"
#include "src/ck3_world/geography/county_details.hpp"
#include "src/ck3_world/realms/realm.hpp"
#include "src/ck3_world/realms/realms.hpp"
#include "src/ck3_world/religions/faith.hpp"
#include "src/ck3_world/religions/religion.hpp"
#include "src/ck3_world/titles/landed_title.hpp"
#include "src/ck3_world/titles/landed_titles.hpp"
#include "src/ck3_world/titles/title.hpp"
#include "src/ck3_world/titles/titles.hpp"
#include "src/mappers/mappers.hpp"
#include "src/mappers/regional_culture_mapper/regional_culture_mapper.hpp"

namespace
{
using TitlePtr = std::shared_ptr<ck3::Title>;
using IdTitleMap = std::map<long long, TitlePtr>;

IdTitleMap MapTitlesById(const ck3::Titles& titles)
{
   IdTitleMap id_title_map;
   for (const auto& title: titles.GetTitles())
   {
      id_title_map.insert(std::pair(title.second->GetID(), title.second));
   }
   return id_title_map;
}

std::string JoinNames(const std::set<std::string>& names)
{
   std::string joined;
   for (const auto& name: names)
   {
      joined += name + " ";
   }
   return joined;
}

// The save lists a title's de jure vassals, but leaves the field off entirely for many titles, so fall
// back to the landed_titles hierarchy from the game files, which is always complete.
std::vector<std::string> DeJureVassalKeysOf(const ck3::Title& title,
    const IdTitleMap& id_title_map,
    const ck3::LandedTitles& landed_titles)
{
   std::vector<std::string> keys;
   for (const auto& vassal: title.GetDeJureVassals())
   {
      const auto vassal_title = id_title_map.find(vassal.GetID());
      if (vassal_title != id_title_map.end())
      {
         keys.emplace_back(vassal_title->second->GetKey());
      }
   }
   return keys.empty() ? landed_titles.GetChildren(title.GetKey()) : keys;
}

// Only baronies carry the province ID the province mappings are keyed on.
std::vector<std::string> BaronyKeysOf(const ck3::Title& county,
    const IdTitleMap& id_title_map,
    const ck3::LandedTitles& landed_titles)
{
   auto keys = DeJureVassalKeysOf(county, id_title_map, landed_titles);
   std::erase_if(keys, [](const std::string& key) {
      return !key.starts_with("b_");
   });
   return keys;
}

// Most of a CK3 save has no EU5 counterpart - single county tribal realms across Asia and Africa
// that tag_mappings could never sensibly list. Rather than leave their land unowned, they get a
// generated tag built from the title key, so c_dublin becomes DUB where that is free.
std::string GenerateTag(const std::string& title_key, const std::set<std::string>& used_tags)
{
   const auto underscore = title_key.find('_');
   const auto name = underscore == std::string::npos ? title_key : title_key.substr(underscore + 1);

   std::string core;
   for (const char character: name)
   {
      if (std::isalnum(static_cast<unsigned char>(character)) != 0)
      {
         core += static_cast<char>(std::toupper(static_cast<unsigned char>(character)));
      }
   }

   static const std::string kBase36 = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
   if (core.size() >= 3 && !used_tags.contains(core.substr(0, 3)))
   {
      return core.substr(0, 3);
   }
   // Keep the first two letters recognisable and vary the last.
   if (core.size() >= 2)
   {
      for (const char suffix: kBase36)
      {
         if (const auto candidate = core.substr(0, 2) + suffix; !used_tags.contains(candidate))
         {
            return candidate;
         }
      }
   }
   // Last resort, a purely synthetic tag. EU5 ships none beginning with X0, so those go first; a
   // world with every count a country needs thousands more, and takes any letter after that.
   static const std::string kLeading = "XZQWYJVKUOIEAHFGPBMDCLNRST";
   for (const char leading: kLeading)
   {
      for (const char first: kBase36)
      {
         for (const char second: kBase36)
         {
            if (const auto candidate = std::string(1, leading) + first + second; !used_tags.contains(candidate))
            {
               return candidate;
            }
         }
      }
   }
   return {};
}

// The highest tier of title each character holds.
std::map<long long, ck3::Level> MapHighestTitleOfHolder(const IdTitleMap& id_title_map)
{
   std::map<long long, ck3::Level> highest;
   for (const auto& [id, title]: id_title_map)
   {
      if (!title || !title->GetHolder().has_value())
      {
         continue;
      }
      const auto [held, added] = highest.emplace(title->GetHolder()->GetID(), title->GetLevel());
      if (!added && held->second < title->GetLevel())
      {
         held->second = title->GetLevel();
      }
   }
   return highest;
}

// Walks the de facto tree below a ruler's top titles. Counties reached become their land. A title
// held by a vassal of at least the smallest rank that is promoted stops the walk and is reported
// back as a vassal, so its land goes to that vassal, a subject country of its own. By default only
// kings are: dukes' and counts' land is the liege's, so a great realm is one great country in EU5 -
// Byzantium holds its themes itself rather than ruling a ring of ducal subjects. The player can ask
// for dukes too, or for every vassal down to the counts.
void GatherLandAndVassals(const std::vector<TitlePtr>& top_titles,
    long long holder_id,
    const std::map<long long, std::vector<TitlePtr>>& de_facto_children,
    const std::map<long long, ck3::Level>& highest_title_of_holder,
    const ck3::Level smallest_vassal,
    std::vector<TitlePtr>& counties,
    std::map<long long, std::vector<TitlePtr>>& vassal_titles_by_holder)
{
   std::set<long long> visited;
   std::set<long long> top_title_ids;
   for (const auto& title: top_titles)
   {
      if (title)
      {
         top_title_ids.insert(title->GetID());
      }
   }

   const auto is_promoted = [&highest_title_of_holder, smallest_vassal](const long long vassal_id) {
      const auto highest = highest_title_of_holder.find(vassal_id);
      return highest != highest_title_of_holder.end() && highest->second >= smallest_vassal;
   };
   // A king or duke is found through a duchy or more that he holds; a count only through his county.
   const auto smallest_title = std::min(smallest_vassal, ck3::Level::kDuchy);

   std::vector<TitlePtr> to_visit = top_titles;
   while (!to_visit.empty())
   {
      const auto title = to_visit.back();
      to_visit.pop_back();
      if (!title || !visited.insert(title->GetID()).second)
      {
         continue;
      }
      // A merchant company under a liege has the rank of a county, but no land to give a country.
      if (title->GetLevel() == ck3::Level::kCounty && title->IsLandless())
      {
         continue;
      }

      const bool is_own_top_title = top_title_ids.contains(title->GetID());
      if (!is_own_top_title && title->GetHolder().has_value() && title->GetHolder()->GetID() != holder_id &&
          title->GetLevel() >= smallest_title && is_promoted(title->GetHolder()->GetID()))
      {
         vassal_titles_by_holder[title->GetHolder()->GetID()].emplace_back(title);
         continue;
      }

      if (title->GetLevel() == ck3::Level::kCounty)
      {
         counties.emplace_back(title);
      }
      const auto children = de_facto_children.find(title->GetID());
      if (children != de_facto_children.end())
      {
         to_visit.insert(to_visit.end(), children->second.begin(), children->second.end());
      }
   }
}

// A ruler waiting to become a country. Independent realms seed the list and their vassals are
// appended as the tree is walked, so a vassal's own vassals are handled the same way.
struct PendingRealm
{
   std::shared_ptr<ck3::Realm> realm;
   std::vector<TitlePtr> top_titles;
   long long holder_id = 0;
   std::string liege_tag;  // empty when independent
   // The lowest rank of its vassals that become countries too, which its vassals pass on to theirs.
   ck3::Level smallest_vassal = ck3::Level::kKingdom;
   // A crown held in personal union: its land, already taken from the ruler's other realm, and that realm.
   std::optional<std::vector<TitlePtr>> counties;
   std::shared_ptr<ck3::Realm> union_with;
};

// Whether a title sits de jure anywhere under another.
bool IsDeJureUnder(const ck3::Title& title, const ck3::Title& above, const IdTitleMap& id_title_map)
{
   const ck3::Title* current = &title;
   for (int depth = 0; depth < 8; ++depth)
   {
      const auto& liege = current->GetDeJureLiege();
      const auto found = liege.has_value() ? id_title_map.find(liege->GetID()) : id_title_map.end();
      if (found == id_title_map.end() || !found->second)
      {
         return false;
      }
      if (found->second->GetID() == above.GetID())
      {
         return true;
      }
      current = found->second.get();
   }
   return false;
}

// The kingdoms and empires a ruler holds besides their realm that are no part of it, nor it of them,
// nor home to its capital - Sicily, held by the king of Aragon. EU5 joins only monarchies in personal
// union, so other realms keep theirs as their own land.
std::vector<TitlePtr> ForeignCrownsOf(const ck3::Realm& realm, const IdTitleMap& id_title_map)
{
   std::vector<TitlePtr> crowns;
   const auto& primary = realm.GetPrimaryTitle();
   if (!primary || eu5::GovernmentTypeFor(realm.GetGovernment()) != "monarchy")
   {
      return crowns;
   }
   const auto& capital = realm.GetCapitalCounty();
   for (const auto& crown: realm.GetHeldTitles())
   {
      if (crown && crown->GetID() != primary->GetID() && crown->GetLevel() >= ck3::Level::kKingdom &&
          crown->GetLevel() <= ck3::Level::kEmpire && !IsDeJureUnder(*crown, *primary, id_title_map) &&
          !IsDeJureUnder(*primary, *crown, id_title_map) && !(capital && IsDeJureUnder(*capital, *crown, id_title_map)))
      {
         crowns.push_back(crown);
      }
   }
   return crowns;
}

// Vassals have no ck3::Realm of their own - Realms only builds independent ones - so one is put
// together here from the titles they hold under their liege.
std::shared_ptr<ck3::Realm> MakeVassalRealm(const std::vector<TitlePtr>& titles,
    long long holder_id,
    const ck3::CK3World& ck3_world,
    const IdTitleMap& id_title_map)
{
   const auto& characters = ck3_world.GetCharacters().GetAllCharacters();
   const auto holder = characters.find(holder_id);
   if (holder == characters.end() || titles.empty())
   {
      return nullptr;
   }

   // Their primary title, or if they don't hold that under this liege, the highest of those they do.
   auto primary = std::ranges::max_element(titles, {}, [](const TitlePtr& title) {
      return title->GetLevel();
   });
   if (const auto& realm = holder->second->GetCharacterRealm(); realm.has_value() && !realm->GetDomain().empty())
   {
      const auto own = std::ranges::find(titles, realm->GetDomain().front().GetPointer().lock());
      primary = own == titles.end() ? primary : own;
   }

   auto realm = std::make_shared<ck3::Realm>(*primary, holder->second);
   for (const auto& title: titles)
   {
      realm->AddHeldTitle(title);
   }
   realm->FindCapital(id_title_map, ck3_world.GetCountyDetails());
   return realm;
}

// The save flags the county capital on the barony itself, when it bothers to list the baronies.
std::string CapitalBaronyKey(const ck3::Title& county, const IdTitleMap& id_title_map)
{
   for (const auto& vassal: county.GetDeJureVassals())
   {
      const auto barony = id_title_map.find(vassal.GetID());
      if (barony != id_title_map.end() && barony->second->IsCountyCapital())
      {
         return barony->second->GetKey();
      }
   }
   return {};
}
}  // namespace

namespace
{
// Reverse index of de facto lieges, so a ruler's land can be walked downwards.
std::map<long long, std::vector<TitlePtr>> MapDeFactoChildren(const ck3::Titles& titles)
{
   std::map<long long, std::vector<TitlePtr>> de_facto_children;
   for (const auto& entry: titles.GetTitles())
   {
      if (const auto& liege = entry.second->GetDeFactoLiege(); liege.has_value())
      {
         de_facto_children[liege->GetID()].emplace_back(entry.second);
      }
   }
   return de_facto_children;
}

// Independent realms seed the worklist; their vassals are appended as the land is walked.
std::vector<PendingRealm> SeedPendingRealms(const ck3::Realms& realms, const eu5::VassalOptions& vassal_options)
{
   std::vector<PendingRealm> pending;
   for (const auto& realm: realms.GetRealms())
   {
      if (realm->GetPrimaryTitle() && realm->GetHolder())
      {
         // With realms named, only those keep their lesser vassals; the rest keep their kings.
         const auto chosen =
             vassal_options.realms.empty() || vassal_options.realms.contains(realm->GetPrimaryTitle()->GetKey());
         pending.emplace_back(PendingRealm{realm,
             realm->GetHeldTitles(),
             realm->GetHolder()->GetID(),
             {},
             chosen ? vassal_options.smallest : ck3::Level::kKingdom});
      }
   }
   return pending;
}

// The Holy Roman Empire's rulers, by their CK3 ids, until their countries are made.
struct ImperialRulers
{
   TitlePtr crown;
   long long emperor = 0;
   std::set<long long> princes;
};

// Frees everyone who answers to a ruler directly: each becomes an independent realm beside the others.
// Down to dukes, those of them who are kings lose theirs too. Returns who went free.
std::set<long long> FreeVassals(std::vector<PendingRealm>& pending,
    const std::size_t index,
    const bool to_dukes,
    const ck3::CK3World& ck3_world,
    const IdTitleMap& id_title_map,
    std::map<long long, std::vector<TitlePtr>>& de_facto_children)
{
   const auto smallest_vassal = pending[index].smallest_vassal;
   const auto vassals = eu5::TakePrinces(pending[index].top_titles, pending[index].holder_id, de_facto_children);
   std::set<long long> freed;
   for (const auto& [vassal, titles]: vassals)
   {
      auto realm = MakeVassalRealm(titles, vassal, ck3_world, id_title_map);
      if (!realm)
      {
         continue;
      }
      const auto is_king = realm->GetPrimaryTitle()->GetLevel() >= ck3::Level::kKingdom;
      pending.emplace_back(PendingRealm{std::move(realm), titles, vassal, {}, smallest_vassal});
      freed.insert(vassal);
      if (to_dukes && is_king)
      {
         freed.merge(FreeVassals(pending, pending.size() - 1, to_dukes, ck3_world, id_title_map, de_facto_children));
      }
   }
   return freed;
}

// Divides an empire: everyone under its ruler goes free, and his realm is cut down to his own land and
// named after it. Returns who went free, or nothing if he has no land of his own to be left with.
std::optional<std::set<long long>> DivideRealm(std::vector<PendingRealm>& pending,
    const std::size_t index,
    const bool to_dukes,
    const ck3::CK3World& ck3_world,
    const IdTitleMap& id_title_map,
    std::map<long long, std::vector<TitlePtr>>& de_facto_children)
{
   const auto realm = pending[index].realm;
   const auto holder = realm->GetHolder();
   std::vector<TitlePtr> domain;
   if (holder->GetCharacterRealm().has_value())
   {
      for (const auto& held: holder->GetCharacterRealm()->GetDomain())
      {
         if (auto title = held.GetPointer().lock())
         {
            domain.emplace_back(std::move(title));
         }
      }
   }
   const auto own_title =
       eu5::EmperorsOwnTitle(domain, realm->GetCapitalCounty(), id_title_map, realm->GetPrimaryTitle()->GetKey());
   if (!own_title)
   {
      return std::nullopt;
   }

   auto freed = FreeVassals(pending, index, to_dukes, ck3_world, id_title_map, de_facto_children);
   auto own_realm = std::make_shared<ck3::Realm>(own_title, holder);
   for (const auto& title: pending[index].top_titles)
   {
      own_realm->AddHeldTitle(title);
   }
   own_realm->FindCapital(id_title_map, ck3_world.GetCountyDetails());
   pending[index].realm = std::move(own_realm);
   return freed;
}

// Divides the Holy Roman Empire, or the empire chosen to be it, if the save has one: its princes become
// independent realms beside the others, and the emperor's is cut down to his own land.
std::optional<ImperialRulers> DivideEmpire(std::vector<PendingRealm>& pending,
    const eu5::VassalOptions& vassal_options,
    const ck3::CK3World& ck3_world,
    const IdTitleMap& id_title_map,
    std::map<long long, std::vector<TitlePtr>>& de_facto_children)
{
   const auto empire = std::ranges::find_if(pending, [&vassal_options](const PendingRealm& realm) {
      return realm.realm->GetPrimaryTitle()->GetKey() == vassal_options.imperial_title;
   });
   // EU5 has only monarchs for emperors.
   if (empire == pending.end() || eu5::GovernmentTypeFor(empire->realm->GetGovernment()) != "monarchy")
   {
      return std::nullopt;
   }
   ImperialRulers rulers{empire->realm->GetPrimaryTitle(), empire->holder_id, {}};
   auto princes = DivideRealm(pending,
       static_cast<std::size_t>(std::distance(pending.begin(), empire)),
       vassal_options.shatter_to_dukes,
       ck3_world,
       id_title_map,
       de_facto_children);
   if (!princes.has_value())
   {
      return std::nullopt;
   }
   rulers.princes = std::move(*princes);
   return rulers;
}

// Breaks up the empires the player wants broken up. An empire that goes free from another is appended
// to the list, so it is looked at in its turn.
void ShatterEmpires(std::vector<PendingRealm>& pending,
    const eu5::VassalOptions& vassal_options,
    const ck3::CK3World& ck3_world,
    const IdTitleMap& id_title_map,
    std::map<long long, std::vector<TitlePtr>>& de_facto_children)
{
   int shattered = 0;
   std::size_t freed = 0;
   for (std::size_t index = 0; index < pending.size(); ++index)
   {
      const auto primary = pending[index].realm->GetPrimaryTitle();
      const auto chosen = vassal_options.shattered_empires.contains(primary->GetKey()) ||
                          (vassal_options.shatter_all_empires && primary->GetLevel() >= ck3::Level::kEmpire);
      if (!chosen)
      {
         continue;
      }
      if (const auto vassals =
              DivideRealm(pending, index, vassal_options.shatter_to_dukes, ck3_world, id_title_map, de_facto_children);
          vassals.has_value())
      {
         ++shattered;
         freed += vassals->size();
      }
   }
   if (vassal_options.shatter_all_empires || !vassal_options.shattered_empires.empty())
   {
      Log(LogLevel::Info) << "   " << shattered << " empires broken up, and " << freed << " of their vassals free.";
   }
}
}  // namespace

// What the steps of building countries share while they run.
struct eu5::EU5World::Context
{
   const ck3::CK3World& ck3_world;
   const mappers::Mappers& mappers;
   const GameDefinitions& game_definitions;
   const LocationData& location_data;
   IdTitleMap id_title_map;
   std::map<long long, std::vector<TitlePtr>> de_facto_children;
   // An EU5 location can only belong to one country, so first come first served on overlaps.
   std::set<std::string> claimed_locations;
   // Generated tags must avoid every tag EU5 ships as well as everything handed out so far.
   std::set<std::string> used_tags;
   // Tags actually given to a converted country, which is what makes a mapping a duplicate.
   std::set<std::string> assigned_tags;
};

eu5::EU5World::EU5World(const ck3::CK3World& ck3_world,
    const mappers::Mappers& mappers,
    const GameDefinitions& game_definitions,
    const LocationData& location_data,
    const VassalOptions& vassal_options):
    conversion_date_(ck3_world.GetConversionDate()),
    ck3_trait_names_(ck3_world.GetTraitNames()),
    culture_resolver_(game_definitions,
        mappers.GetCultureGroupMapper(),
        mappers.GetLanguageMapper(),
        &mappers.GetCultureMapper()),
    text_keys_(&game_definitions.GetTextKeys())
{
   ck3_discovery_ = vassal_options.ck3_discovery;
   ck3_development_ = vassal_options.ck3_development;
   vanilla_cultures_ = vassal_options.vanilla_cultures;
   if (vassal_options.regional_cultures != nullptr && vassal_options.map_areas != nullptr)
   {
      regional_culture_mapper_ = vassal_options.regional_cultures;
      map_areas_ = vassal_options.map_areas;
   }
   culture_resolver_.NoteCK3Cultures(ck3_world.GetCultures().GetCultures());
   Context context{ck3_world,
       mappers,
       game_definitions,
       location_data,
       MapTitlesById(ck3_world.GetTitles()),
       MapDeFactoChildren(ck3_world.GetTitles()),
       {},
       game_definitions.GetTags(),
       {}};

   const auto highest_title_of_holder = MapHighestTitleOfHolder(context.id_title_map);

   // Independent realms first; each one's vassal kings get appended as they are found, so the list
   // is walked by index while it grows.
   auto pending = SeedPendingRealms(ck3_world.GetRealms(), vassal_options);
   const auto imperial_rulers =
       vassal_options.imperial_princes
           ? DivideEmpire(pending, vassal_options, ck3_world, context.id_title_map, context.de_facto_children)
           : std::nullopt;
   ShatterEmpires(pending, vassal_options, ck3_world, context.id_title_map, context.de_facto_children);
   for (std::size_t index = 0; index < pending.size(); ++index)
   {
      // A copy, since appending vassals below can reallocate the list.
      const auto current = pending[index];
      const auto& realm = *current.realm;
      if (!realm.GetPrimaryTitle())
      {
         continue;
      }

      // The capital comes first: a capital match beats a title match when picking the tag.
      const auto capital_location = ResolveCapitalLocation(realm, context);
      const auto tag_choice = ChooseTag(realm, capital_location, context);
      if (!tag_choice.has_value())
      {
         continue;
      }

      auto country = std::make_shared<Country>(tag_choice->tag, current.realm);
      if (capital_location.has_value())
      {
         country->SetCapitalLocation(*capital_location);
      }
      MarkForDefinition(*country, *tag_choice, context);
      NameCountry(*country, *realm.GetPrimaryTitle(), *tag_choice, context);
      const auto rulers_religion = AssignCapitalFaithAndCulture(*country, realm, capital_location, context);
      // Only a royal court has a language of its own in CK3.
      if (const auto& holder = realm.GetHolder(); holder && holder->GetCharacterRealm())
      {
         if (const auto language = culture_resolver_.GetSpokenLanguage(holder->GetCharacterRealm()->GetCourtLanguage(),
                 realm.GetCulture().get());
             language.has_value() && context.game_definitions.HasLanguage(*language))
         {
            country->SetCourtLanguage(*language);
         }
      }

      // Land is gathered here rather than taken from the realm, because a duchy or higher vassal
      // keeps its own and becomes a country in its own right.
      std::vector<TitlePtr> counties;
      std::map<long long, std::vector<TitlePtr>> vassal_titles_by_holder;
      if (current.counties.has_value())
      {
         counties = *current.counties;
         country->SetUnionWith(current.union_with);
      }
      else
      {
         GatherLandAndVassals(current.top_titles,
             current.holder_id,
             context.de_facto_children,
             highest_title_of_holder,
             current.smallest_vassal,
             counties,
             vassal_titles_by_holder);
      }
      // A foreign crown takes the land under it and becomes a country of its own, sharing the ruler.
      if (current.liege_tag.empty() && !current.counties.has_value())
      {
         for (const auto& crown: ForeignCrownsOf(realm, context.id_title_map))
         {
            std::vector<TitlePtr> crown_land;
            std::erase_if(counties, [&](const TitlePtr& county) {
               const auto under_crown =
                   (!realm.GetCapitalCounty() || county->GetID() != realm.GetCapitalCounty()->GetID()) &&
                   IsDeJureUnder(*county, *crown, context.id_title_map);
               if (under_crown)
               {
                  crown_land.push_back(county);
               }
               return under_crown;
            });
            if (crown_land.empty())
            {
               continue;
            }
            auto crown_realm = std::make_shared<ck3::Realm>(crown, realm.GetHolder());
            crown_realm->AddHeldTitle(crown);
            crown_realm->FindCapital(context.id_title_map, ck3_world.GetCountyDetails(), false);
            pending.emplace_back(PendingRealm{crown_realm,
                {crown},
                current.holder_id,
                {},
                current.smallest_vassal,
                std::move(crown_land),
                current.realm});
            ++personal_unions_;
         }
      }
      for (const auto& county: counties)
      {
         AddCounty(*country, *county, context);
      }
      SettleCapital(*country, realm, context);
      AssignPopulationFaithAndCulture(*country, realm, rulers_religion, context);

      // Each vassal ruler becomes a country of its own, holding the land under its titles.
      for (const auto& [vassal_holder_id, vassal_titles]: vassal_titles_by_holder)
      {
         if (auto vassal_realm = MakeVassalRealm(vassal_titles, vassal_holder_id, ck3_world, context.id_title_map))
         {
            pending.emplace_back(
                PendingRealm{vassal_realm, vassal_titles, vassal_holder_id, tag_choice->tag, current.smallest_vassal});
         }
      }

      if (!current.liege_tag.empty())
      {
         country->SetLiegeTag(current.liege_tag);
         dependencies_.emplace_back(Dependency{current.liege_tag, tag_choice->tag});
      }
      countries_.emplace_back(std::move(country));
   }

   // A crown in personal union is ruled by its ruler's other realm's ruler, written there.
   for (const auto& country: countries_)
   {
      if (!country->GetUnionWith())
      {
         continue;
      }
      const auto primary = std::ranges::find_if(countries_, [&country](const std::shared_ptr<Country>& other) {
         return other->GetSourceRealm() == country->GetUnionWith();
      });
      if (primary != countries_.end() && (*primary)->IsWritten() && (*primary)->HasRuler() && country->IsWritten() &&
          country->HasRuler())
      {
         country->SetUnionRulerId((*primary)->GetRulerId());
      }
   }

   AssignTributaries(ck3_world.GetVassalContracts(),
       ck3_world.GetWars(),
       imperial_rulers.has_value() ? std::optional(imperial_rulers->emperor) : std::nullopt);
   FitSubjectTypes(game_definitions);
   if (imperial_rulers.has_value())
   {
      AssignEmpire(*imperial_rulers->crown, imperial_rulers->emperor, imperial_rulers->princes);
   }
   AssignMandate(context, vassal_options);
   AssignAlliances(ck3_world.GetRelations());
   AssignWars(context);
   AssignTruces(ck3_world.GetRelations());
   AssignRivalsAndFriends(ck3_world.GetOpinions());
   AssignBuildings(context);
   if (vassal_options.de_jure_cores)
   {
      AssignDeJureCores(context);
   }

   // A ruler's men-at-arms become a standing army. An EU5 regiment of this age is 500 men (a
   // REGIMENT_SIZE of 1000 at max_strength 0.5), and a few is all EU5's own economies carry.
   constexpr int kMenPerRegiment = 500;
   constexpr int kMostRegiments = 20;
   for (const auto& [ruler, country]: MapCountriesByRuler())
   {
      const auto men = ck3_world.GetArmies().GetMenAtArms().find(ruler);
      if (men != ck3_world.GetArmies().GetMenAtArms().end() && men->second >= kMenPerRegiment &&
          country->GetCapitalLocation().has_value())
      {
         standing_armies_.emplace(country->GetTag(), std::min(men->second / kMenPerRegiment, kMostRegiments));
      }
   }
   if (vassal_options.confederations)
   {
      AssignConfederations(ck3_world);
   }
   AssignFamilies(ck3_world);
   AssignPastRulers(ck3_world);
   AssignDynasties(context);
   AssignWorksOfArt(ck3_world.GetArtifacts());
   AssignFlags(ck3_world);
   AssignRanks();
   AssignDevelopment();

   std::ranges::sort(countries_, [](const std::shared_ptr<Country>& lhs, const std::shared_ptr<Country>& rhs) {
      return lhs->GetLocations().size() > rhs->GetLocations().size();
   });
}

std::optional<std::string> eu5::EU5World::ResolveCapitalLocation(const ck3::Realm& realm, const Context& context)
{
   if (!realm.GetCapitalCounty())
   {
      return std::nullopt;
   }
   const auto& landed_titles = context.ck3_world.GetLandedTitles();
   const auto& capital_county = *realm.GetCapitalCounty();
   // The barony the ruler sits in, then the county's own capital, then the rest of the county. CK3
   // lists a county's capital first, which covers counties the save left bare.
   std::vector<std::string> barony_keys;
   if (realm.GetCapitalBarony())
   {
      barony_keys.emplace_back(realm.GetCapitalBarony()->GetKey());
   }
   barony_keys.emplace_back(CapitalBaronyKey(capital_county, context.id_title_map));
   std::ranges::copy(BaronyKeysOf(capital_county, context.id_title_map, landed_titles),
       std::back_inserter(barony_keys));
   for (const auto& barony_key: barony_keys)
   {
      const auto& locations = context.mappers.GetProvinceMapper().GetLocationsOfBarony(barony_key);
      if (!locations.empty())
      {
         return locations.front();
      }
   }
   return std::nullopt;
}

void eu5::EU5World::SettleCapital(Country& country, const ck3::Realm& realm, const Context& context)
{
   const auto& owned = country.GetLocations();
   if (owned.empty())
   {
      country.ClearCapitalLocation();
      return;
   }
   const auto is_owned = [&owned](const std::string& location) {
      return std::ranges::find(owned, location) != owned.end();
   };
   if (const auto& capital = country.GetCapitalLocation(); capital.has_value() && is_owned(*capital))
   {
      return;
   }
   // Where two CK3 baronies share an EU5 location, a neighbour may have taken the capital's first. The
   // capital is then the first place the country does hold in its CK3 capital county.
   const auto& landed_titles = context.ck3_world.GetLandedTitles();
   const auto settle_in = [&](const ck3::Title& county) {
      for (const auto& barony_key: BaronyKeysOf(county, context.id_title_map, landed_titles))
      {
         const auto& locations = context.mappers.GetProvinceMapper().GetLocationsOfBarony(barony_key);
         if (const auto held = std::ranges::find_if(locations, is_owned); held != locations.end())
         {
            country.SetCapitalLocation(*held);
            return true;
         }
      }
      return false;
   };
   if (realm.GetCapitalCounty() && settle_in(*realm.GetCapitalCounty()))
   {
      ++capitals_moved_;
      return;
   }
   // Failing that the ruler moves to another county of their own, and failing that to the place in the
   // realm where the most people live.
   ++capitals_moved_away_;
   if (const auto& holder = realm.GetHolder(); holder && holder->GetCharacterRealm().has_value())
   {
      for (const auto& title: holder->GetCharacterRealm()->GetDomain())
      {
         const auto county = title.GetPointer().lock();
         if (county && county->GetLevel() == ck3::Level::kCounty && settle_in(*county))
         {
            return;
         }
      }
   }
   const auto& all_pops = context.location_data.GetPops();
   const auto population_of = [&all_pops](const std::string& location) {
      double population = 0.0;
      if (const auto pops = all_pops.find(location); pops != all_pops.end())
      {
         for (const auto& pop: pops->second)
         {
            population += pop.size;
         }
      }
      return population;
   };
   country.SetCapitalLocation(*std::ranges::max_element(owned, {}, population_of));
}

std::optional<eu5::EU5World::TagChoice> eu5::EU5World::ChooseTag(const ck3::Realm& realm,
    const std::optional<std::string>& capital_location,
    Context& context)
{
   const auto& title_key = realm.GetPrimaryTitle()->GetKey();
   const auto mapped = context.mappers.GetTagMapper().GetEU5Tag(title_key, capital_location);
   // Two realms can map to the same tag - a title and a capital both pointing at it. The second one
   // needs its own, or it would silently take over the first one's land.
   const bool duplicate = mapped.has_value() && context.assigned_tags.contains(*mapped);
   if (mapped.has_value() && !duplicate)
   {
      context.used_tags.insert(*mapped);
      context.assigned_tags.insert(*mapped);
      return TagChoice{*mapped, false};
   }

   auto generated = GenerateTag(title_key, context.used_tags);
   // A tag is also the key of the country's name.
   while (!generated.empty() && !text_keys_->IsFree(generated, {"", "_ADJ"}))
   {
      context.used_tags.insert(generated);
      generated = GenerateTag(title_key, context.used_tags);
   }
   if (generated.empty())
   {
      ++realms_without_tag_;
      return std::nullopt;
   }
   if (duplicate)
   {
      ++duplicate_tags_regenerated_;
   }
   else
   {
      ++realms_with_generated_tag_;
   }
   context.used_tags.insert(generated);
   context.assigned_tags.insert(generated);
   return TagChoice{std::move(generated), true};
}

void eu5::EU5World::MarkForDefinition(Country& country, const TagChoice& tag_choice, const Context& context)
{
   if (tag_choice.generated)
   {
      country.SetNeedsDefinition(true);
      return;
   }
   // tag_mappings still carries EU4 era tags that EU5 never defines - the Ottomans are TUR, not
   // OTT. Writing an undefined tag makes EU5 reject that block, and a rejected block early in the
   // file takes the rest down with it, so those tags need a definition written for them.
   if (context.game_definitions.IsLoaded() && !context.game_definitions.HasTag(tag_choice.tag))
   {
      country.SetNeedsDefinition(true);
      undefined_tags_.insert(tag_choice.tag);
   }
}

void eu5::EU5World::NameCountry(Country& country,
    const ck3::Title& title,
    const TagChoice& tag_choice,
    const Context& context)
{
   // A name the player gave it stands.
   const auto naming = TitleNamingOf(title.GetKey());
   if (naming == TitleNaming::kPlain || (title.GetCustomName().has_value() && !title.GetCustomName()->empty()))
   {
      return;
   }
   if (naming == TitleNaming::kPeople)
   {
      country.SetName(CleanCK3Name(title.GetAdjective()));
      return;
   }
   // The name its ruler's culture has for it - Garðariki for a Norse Novgorod - is what CK3 called it.
   if (title.HasCulturalName())
   {
      return;
   }
   // EU5's own name for the country the title stands for - Arabia, Byzantium, or one it only has names
   // for until somebody forms it, as Rome - or else CK3's for the kingdom of the same land.
   if (!tag_choice.generated && !context.game_definitions.GetTextKeys().IsFree(tag_choice.tag) &&
       context.mappers.GetTagMapper().GetEU5Tag(title.GetKey(), std::nullopt) == tag_choice.tag)
   {
      country.SetKeepsEU5Name(true);
      return;
   }
   const auto& titles = context.ck3_world.GetTitles().GetTitles();
   if (const auto kingdom = titles.find("k_" + title.GetKey().substr(2)); kingdom != titles.end())
   {
      country.SetName(CleanCK3Name(kingdom->second->GetName()));
   }
}

std::optional<std::string> eu5::EU5World::AssignCapitalFaithAndCulture(Country& country,
    const ck3::Realm& realm,
    const std::optional<std::string>& capital_location,
    const Context& context)
{
   const auto& definitions = context.game_definitions;

   // A faith that maps to nothing EU5 has, even through a relative, falls back to what EU5 already
   // believes the capital is.
   const auto vanilla_religion =
       capital_location.has_value() ? context.location_data.GetDominantReligion(*capital_location) : std::string{};
   const auto faith = realm.GetFaith();
   const auto mapped_religion = faith ? MapFaith(*faith, context) : std::nullopt;
   if (mapped_religion.has_value())
   {
      country.SetReligion(*mapped_religion);
   }
   else if (!vanilla_religion.empty())
   {
      if (faith)
      {
         ++religions_replaced_;
         unmapped_faiths_.insert(faith->GetCustomName().empty() ? faith->GetTag() : faith->GetCustomName());
      }
      country.SetReligion(vanilla_religion);
   }

   // A first guess from the capital, so a country whose land holds no pops still has a culture.
   // It is replaced by one of the population's own once the land is known.
   if (!capital_location.has_value())
   {
      return mapped_religion;
   }
   const auto culture = context.location_data.GetDominantCulture(*capital_location);
   if (!culture.empty() && (!definitions.IsLoaded() || definitions.HasCulture(culture)))
   {
      country.SetCulture(culture);
   }
   return mapped_religion;
}

void eu5::EU5World::AddCounty(Country& country, const ck3::Title& county, Context& context)
{
   const auto& landed_titles = context.ck3_world.GetLandedTitles();
   const auto barony_keys = BaronyKeysOf(county, context.id_title_map, landed_titles);
   if (barony_keys.empty())
   {
      // CK3's Chinese noble family counties are flagged landless and hold no barony, so they are
      // expected to contribute nothing rather than being a gap in the conversion.
      const auto landed_title = landed_titles.GetLandedTitles().find(county.GetKey());
      if (landed_title != landed_titles.GetLandedTitles().end() && landed_title->second->IsLandless())
      {
         ++landless_counties_;
      }
      else
      {
         ++counties_without_baronies_;
      }
      return;
   }

   const auto county_data = ReadCountyData(county, context);
   for (const auto& barony_key: barony_keys)
   {
      for (const auto& location: context.mappers.GetProvinceMapper().GetLocationsOfBarony(barony_key))
      {
         if (context.claimed_locations.insert(location).second)
         {
            ClaimLocation(country, location, county_data, context);
         }
      }
   }
}

eu5::EU5World::CountyData eu5::EU5World::ReadCountyData(const ck3::Title& county, const Context& context)
{
   CountyData county_data;
   const auto& details = context.ck3_world.GetCountyDetails().GetCountyDetails();
   const auto county_detail = details.find(county.GetKey());
   if (county_detail == details.end())
   {
      return county_data;
   }

   // The county's own faith, not the ruler's, so religious minorities within a realm survive.
   if (const auto faith = county_detail->second->GetFaith().GetPointer().lock(); faith)
   {
      if (const auto mapped = MapFaith(*faith, context); mapped.has_value())
      {
         county_data.religion = *mapped;
      }
   }
   // CK3's own development for this county, carried so the player's building up of their realm is
   // not thrown away in favour of EU5's default terrain score.
   county_data.development = county_detail->second->GetDevelopment();
   // The county's own culture, kept as the CK3 object so each location can be judged against
   // whatever EU5 already has there.
   county_data.culture = county_detail->second->GetCulture().GetPointer().lock();
   return county_data;
}

void eu5::EU5World::ClaimLocation(Country& country,
    const std::string& location,
    const CountyData& county_data,
    const Context& context)
{
   country.AddLocation(location);
   if (county_data.development >= 0)
   {
      location_development_.insert_or_assign(location, county_data.development);
   }
   // With EU5's cultures chosen, the people are left as EU5 has them in 1337, faith and all.
   if (vanilla_cultures_)
   {
      return;
   }
   if (!county_data.religion.empty())
   {
      location_religions_.insert_or_assign(location, county_data.religion);
   }

   // EU5 is far more granular than CK3, so its own culture is kept wherever it is a plausible
   // member of the CK3 one. Only where the two genuinely disagree - because a campaign moved a
   // culture somewhere it does not belong - is the location rewritten.
   if (!county_data.culture)
   {
      return;
   }
   county_cultures_.insert_or_assign(location, county_data.culture);
   const auto vanilla_culture = context.location_data.GetDominantCulture(location);
   if (vanilla_culture.empty() || culture_resolver_.IsCompatible(*county_data.culture, vanilla_culture))
   {
      return;
   }
   // With cultures split by where they live, the EU5 culture of that family the place has comes
   // first: CK3's Norse in Normandy become Danes, not Norwegians.
   std::string converted_culture;
   if (regional_culture_mapper_ != nullptr)
   {
      const auto& culture = *county_data.culture;
      if (const auto regional = regional_culture_mapper_->Match(culture.GetTemplate().value_or(culture.GetName()),
              map_areas_->PlacesOf(location)))
      {
         converted_culture = *regional;
         ++regional_cultures_;
      }
   }
   if (converted_culture.empty())
   {
      converted_culture = culture_resolver_.Resolve(*county_data.culture, vanilla_culture);
   }
   if (converted_culture.empty())
   {
      return;
   }
   location_cultures_.insert_or_assign(location, converted_culture);
   culture_resolver_.MarkUsed(converted_culture);
   ++cultures_replaced_;
}

eu5::EU5World::PopulationWeights eu5::EU5World::WeighPopulation(const Country& country,
    const std::shared_ptr<ck3::Culture>& rulers_culture,
    const Context& context) const
{
   PopulationWeights weights;
   const auto& location_data = context.location_data;
   for (const auto& location: country.GetLocations())
   {
      const auto pops = location_data.GetPops().find(location);
      if (pops == location_data.GetPops().end())
      {
         continue;
      }
      // Majority pops get rewritten to the county's converted culture and faith, so weigh what the
      // game will actually see rather than what EU5 shipped.
      const auto converted_culture = location_cultures_.find(location);
      const auto vanilla_culture = location_data.GetDominantCulture(location);
      const auto converted_religion = location_religions_.find(location);
      const auto vanilla_religion = location_data.GetDominantReligion(location);
      // The majority are whom CK3 says they are. It has no word on the rest.
      const auto county_culture = county_cultures_.find(location);
      const bool rulers_county = rulers_culture && county_culture != county_cultures_.end() &&
                                 county_culture->second->GetID() == rulers_culture->GetID();
      for (const auto& pop: pops->second)
      {
         const bool is_majority = pop.culture == vanilla_culture;
         const auto& culture =
             is_majority && converted_culture != location_cultures_.end() ? converted_culture->second : pop.culture;
         weights.culture[culture] += pop.size;
         if (is_majority ? rulers_county : rulers_culture && culture_resolver_.StandsFor(culture, *rulers_culture))
         {
            weights.rulers_culture[culture] += pop.size;
         }
         const bool religion_rewritten =
             converted_religion != location_religions_.end() && pop.religion == vanilla_religion;
         weights.religion[religion_rewritten ? converted_religion->second : pop.religion] += pop.size;
      }
   }
   return weights;
}

void eu5::EU5World::AssignPopulationFaithAndCulture(Country& country,
    const ck3::Realm& realm,
    const std::optional<std::string>& rulers_religion,
    const Context& context)
{
   // Now that the land is known, the country's religion and culture are settled against the pops
   // it actually holds. Its ruler's come first, as they did in CK3; the people's largest stands in
   // for a faith or culture EU5 has no place for.
   const auto rulers_culture = realm.GetCulture();
   const auto weights = WeighPopulation(country, rulers_culture, context);
   country.SetUninhabited(weights.culture.empty() && !context.location_data.GetPops().empty());
   const auto& definitions = context.game_definitions;
   const auto locals = country.GetCapitalLocation().has_value()
                           ? context.location_data.GetDominantCulture(*country.GetCapitalLocation())
                           : std::string{};
   const auto resolved_culture = rulers_culture ? culture_resolver_.Resolve(*rulers_culture, locals) : std::string{};
   if (const auto culture = ChoosePrimaryCulture(resolved_culture, weights.rulers_culture, weights.culture);
       culture.has_value())
   {
      // A generated culture is not in EU5's own definitions but will be shipped alongside.
      if (!definitions.IsLoaded() || definitions.HasCulture(*culture) ||
          culture_resolver_.GetGeneratedCultures().contains(*culture))
      {
         country.SetCulture(*culture);
         culture_resolver_.MarkUsed(*culture);
         // A country without people has nobody to differ from.
         const auto peoples = ChoosePrimaryCulture({}, {}, weights.culture);
         if (peoples.has_value() && culture != peoples)
         {
            ++minority_culture_rulers_;
            const bool shared = weights.culture.contains(*culture);
            cultures_without_people_ += shared ? 0 : 1;
            country.SetRulesStrangers(country.RulesStrangers() || !shared);
            Log(LogLevel::Debug) << "   " << country.GetTag() << " has its ruler's culture, " << *culture
                                 << (shared ? "" : ", which none of its people share") << "; the largest among them is "
                                 << *peoples << ".";
         }
      }
   }
   if (const auto religion = ChooseStateReligion(rulers_religion, weights.religion); religion.has_value())
   {
      if (IsKnownReligion(*religion, context))
      {
         country.SetReligion(*religion);
         // A country without people has nobody to differ from.
         const auto peoples = ChooseStateReligion(std::nullopt, weights.religion);
         if (peoples.has_value() && religion != peoples)
         {
            ++minority_faith_rulers_;
            const auto followers = weights.religion.find(*religion);
            const bool shared = followers != weights.religion.end() && followers->second > 0.0;
            faiths_without_followers_ += shared ? 0 : 1;
            country.SetRulesStrangers(country.RulesStrangers() || !shared);
            Log(LogLevel::Debug) << "   " << country.GetTag() << " follows its ruler's faith, " << *religion
                                 << (shared ? "" : ", which none of its people share") << "; the largest among them is "
                                 << *peoples << ".";
         }
      }
   }
   AssignReligiousSchool(country, realm, context);
}

void eu5::EU5World::AssignReligiousSchool(Country& country, const ck3::Realm& realm, const Context& context)
{
   // Its ruler's rite's school, where religion_map gives one of the country's own religion. Two of
   // EU5's schools belong to a single culture, and stay with EU5's default for anyone else.
   static const std::set<std::string> kOneCultureSchools = {"alevism_school", "alawi_school"};
   const auto faith = realm.GetFaith();
   if (!faith || !country.GetReligion().has_value())
   {
      return;
   }
   const auto& mapper = context.mappers.GetReligionMapper();
   for (const auto& tag: FaithTagsToTry(*faith))
   {
      const auto school = mapper.GetSchool(tag);
      if (school.has_value() && mapper.GetEU5Religion(tag) == country.GetReligion() &&
          !kOneCultureSchools.contains(*school))
      {
         country.SetReligiousSchool(*school);
         return;
      }
   }
}

void eu5::EU5World::AssignAlliances(const ck3::Relations& relations)
{
   const auto country_of_ruler = MapCountriesByRuler();
   for (const auto& [first_id, second_id]: relations.GetAlliances())
   {
      const auto first = country_of_ruler.find(first_id);
      const auto second = country_of_ruler.find(second_id);
      // Most CK3 alliances bind courtiers and kin rather than rulers, and only rulers have countries.
      if (first == country_of_ruler.end() || second == country_of_ruler.end() || first->second == second->second)
      {
         continue;
      }
      // EU5 ends an alliance the moment either side is a subject.
      if (!first->second->GetLiegeTag().empty() || !second->second->GetLiegeTag().empty())
      {
         continue;
      }
      alliances_.emplace(std::min(first->second->GetTag(), second->second->GetTag()),
          std::max(first->second->GetTag(), second->second->GetTag()));
   }
}

void eu5::EU5World::FitSubjectTypes(const GameDefinitions& game_definitions)
{
   std::map<std::string, std::shared_ptr<Country>> country_of_tag;
   for (const auto& country: countries_)
   {
      country_of_tag.emplace(country->GetTag(), country);
   }
   const auto generated_cultures = culture_resolver_.GetUsedGeneratedCultures();
   const auto is_indian = [&](const Country& country) {
      if (!country.GetCulture().has_value())
      {
         return false;
      }
      const CultureDefinition* definition = game_definitions.GetCultureDefinition(*country.GetCulture());
      if (definition == nullptr)
      {
         const auto generated = generated_cultures.find(*country.GetCulture());
         definition = generated == generated_cultures.end() ? nullptr : &generated->second;
      }
      return definition != nullptr && std::ranges::find(definition->groups, "indian_group") != definition->groups.end();
   };

   std::vector<Dependency> fitted;
   for (auto dependency: dependencies_)
   {
      const auto liege = country_of_tag.find(dependency.liege_tag);
      const auto subject = country_of_tag.find(dependency.vassal_tag);
      if (liege == country_of_tag.end() || subject == country_of_tag.end())
      {
         fitted.push_back(dependency);
         continue;
      }
      // Indian cultures get the samanta advance, and a country with it may not hold vassals
      // (in_game/common/subject_types/vassal.txt); its subjects are samantas instead.
      if (dependency.subject_type == "vassal" && is_indian(*liege->second))
      {
         dependency.subject_type = "samanta";
         ++samantas_;
      }
      // EU5 has tribes and hordes pay tribute to anyone, and anyone to a horde; a settled country to a
      // settled one only where that one has a government reform for it (tributary.txt), or it drops the
      // tributary on the first day. CK3 has no such rule - the mandalas of Southeast Asia and the
      // emperors of Constantinople live off such tribute - so those overlords start with the reform.
      const auto subject_government = GovernmentTypeFor(subject->second->GetSourceRealm()->GetGovernment());
      const auto liege_government = GovernmentTypeFor(liege->second->GetSourceRealm()->GetGovernment());
      if (dependency.subject_type == "tributary" && subject_government != "tribe" &&
          subject_government != "steppe_horde" && liege_government != "steppe_horde")
      {
         liege->second->SetTakesTribute(true);
         ++settled_tributaries_;
      }
      fitted.push_back(dependency);
   }
   dependencies_ = std::move(fitted);
}

std::set<std::string> eu5::EU5World::GetTributaryTags() const
{
   std::set<std::string> tags;
   for (const auto& dependency: dependencies_)
   {
      if (dependency.subject_type == "tributary")
      {
         tags.insert(dependency.vassal_tag);
      }
   }
   return tags;
}

void eu5::EU5World::AssignBuildings(const Context& context)
{
   // CK3 building to the EU5 one closest to it, first by its name until CK3 1.21 and then by those of
   // the districts since. A castle makes a stockade obsolete in EU5, so the walls outrank the hill
   // fort where a holding had both.
   static const std::vector<std::pair<std::string, std::string>> kBuildings = {{"curtain_walls", "castle"},
       {"pb_walls", "castle"},
       {"hill_forts", "stockade"},
       {"pb_border_forts", "stockade"},
       {"fortified_holds", "stockade"},
       {"market_villages", "market_village"},
       {"market_fairs", "market_village"},
       {"pb_market", "market_village"}};
   std::map<std::string, std::string> owner_of_location;
   for (const auto& country: countries_)
   {
      if (country->IsWritten())
      {
         for (const auto& location: country->GetLocations())
         {
            owner_of_location.emplace(location, country->GetTag());
         }
      }
   }
   std::set<std::pair<std::string, std::string>> placed;
   for (const auto& [province, holding]: context.ck3_world.GetProvinceHoldings().GetProvinceHoldings())
   {
      if (!holding)
      {
         continue;
      }
      // A barony can stand for several EU5 locations; its buildings go in the first, not in each.
      const auto& locations = context.mappers.GetProvinceMapper().GetEU5Locations(province);
      if (locations.empty())
      {
         continue;
      }
      const auto owner = owner_of_location.find(locations.front());
      if (owner == owner_of_location.end())
      {
         continue;
      }
      std::set<std::string> ck3_types;
      for (const auto& building: holding->GetBuildings())
      {
         ck3_types.insert(building.GetType());
      }
      for (const auto& [ck3_type, eu5_type]: kBuildings)
      {
         if (!ck3_types.contains(ck3_type) ||
             (eu5_type == "stockade" && placed.contains({locations.front(), "castle"})))
         {
            continue;
         }
         if (placed.emplace(locations.front(), eu5_type).second)
         {
            buildings_.push_back({eu5_type, locations.front(), owner->second});
         }
      }
   }
}

void eu5::EU5World::AssignTruces(const ck3::Relations& relations)
{
   const auto country_of_ruler = MapCountriesByRuler();
   std::set<std::pair<std::string, std::string>> at_war;
   for (const auto& war: wars_)
   {
      for (const auto& attacker: war.attackers)
      {
         for (const auto& defender: war.defenders)
         {
            at_war.emplace(std::min(attacker.tag, defender.tag), std::max(attacker.tag, defender.tag));
         }
      }
   }

   const auto tributaries = GetTributaryTags();
   const auto makes_peace = [&tributaries](const Country& country) {
      return country.GetLiegeTag().empty() || tributaries.contains(country.GetTag());
   };
   std::map<std::pair<std::string, std::string>, int> months_left;
   for (const auto& [characters, end]: relations.GetTruces())
   {
      const auto first = country_of_ruler.find(characters.first);
      const auto second = country_of_ruler.find(characters.second);
      // Truces bind rulers; only those of countries that fight their own wars mean anything in EU5,
      // where other subjects make no peace of their own. A tributary needs none with its overlord.
      if (first == country_of_ruler.end() || second == country_of_ruler.end() || first->second == second->second ||
          !makes_peace(*first->second) || !makes_peace(*second->second) ||
          first->second->GetLiegeTag() == second->second->GetTag() ||
          second->second->GetLiegeTag() == first->second->GetTag())
      {
         continue;
      }
      const auto pair = std::pair(std::min(first->second->GetTag(), second->second->GetTag()),
          std::max(first->second->GetTag(), second->second->GetTag()));
      if (at_war.contains(pair))
      {
         continue;
      }
      // What was left of it when CK3 saved is what is left of it when EU5 starts.
      const auto months = static_cast<int>(std::ceil(end.diffInYears(conversion_date_) * 12.0F));
      if (months <= 0)
      {
         continue;
      }
      if (const auto [known, added] = months_left.emplace(pair, months); !added)
      {
         known->second = std::max(known->second, months);
      }
   }
   for (const auto& [pair, months]: months_left)
   {
      truces_.push_back({pair.first, pair.second, months});
   }
}

void eu5::EU5World::AssignRivalsAndFriends(const ck3::Opinions& opinions)
{
   // EU5's own countries never start with more than three rivals.
   constexpr int kMostRivals = 3;
   static const std::set<std::string> kRivalries = {"rival", "nemesis"};
   static const std::set<std::string> kFriendships = {"friend", "best_friend", "lover", "soulmate"};

   const auto country_of_ruler = MapCountriesByRuler();
   std::map<std::string, int> rivals_of;
   std::set<std::pair<std::string, std::string>> rivals;
   for (const auto& [characters, relations]: opinions.GetScriptedRelations())
   {
      const auto owner = country_of_ruler.find(characters.first);
      const auto target = country_of_ruler.find(characters.second);
      // Most of CK3's rivals and friends are courtiers; only rulers have countries.
      if (owner == country_of_ruler.end() || target == country_of_ruler.end() || owner->second == target->second)
      {
         continue;
      }
      const auto& first = owner->second->GetTag();
      const auto& second = target->second->GetTag();
      const auto allied = alliances_.contains({std::min(first, second), std::max(first, second)});
      if (std::ranges::any_of(relations, [](const std::string& relation) {
             return kRivalries.contains(relation);
          }))
      {
         // A subject's rivalries are its overlord's business in EU5, and allies don't rival each other.
         if (!owner->second->GetLiegeTag().empty() || !target->second->GetLiegeTag().empty() || allied ||
             rivals_of[first] >= kMostRivals)
         {
            continue;
         }
         if (rivals.emplace(first, second).second)
         {
            rivals_.emplace_back(first, second);
            ++rivals_of[first];
         }
      }
      else if (std::ranges::any_of(relations, [](const std::string& relation) {
                  return kFriendships.contains(relation);
               }))
      {
         good_relations_.emplace_back(first, second);
      }
   }
}

void eu5::EU5World::AssignWars(const Context& context)
{
   const auto country_of_ruler = MapCountriesByRuler();
   std::map<std::string, std::string> owner_of_location;
   for (const auto& country: countries_)
   {
      if (country->IsWritten())
      {
         for (const auto& location: country->GetLocations())
         {
            owner_of_location.emplace(location, country->GetTag());
         }
      }
   }
   const auto locations_under = [this, &context](const std::string& title_key) {
      return LocationsUnder(title_key, context);
   };

   const auto tributaries = GetTributaryTags();
   const auto fights_for_itself = [&tributaries](const Country& country) {
      return country.GetLiegeTag().empty() || tributaries.contains(country.GetTag());
   };
   for (const auto& war: context.ck3_world.GetWars().GetWars())
   {
      const auto attacker = country_of_ruler.find(war.attacker);
      const auto defender = country_of_ruler.find(war.defender);
      // Only wars between independent countries and tributaries: EU5's other subjects fight their
      // overlords' wars, not their own, and a war inside one realm has nothing to be fought over once
      // it is one country.
      if (attacker == country_of_ruler.end() || defender == country_of_ruler.end() ||
          attacker->second == defender->second || !fights_for_itself(*attacker->second) ||
          !fights_for_itself(*defender->second))
      {
         ++wars_skipped_;
         continue;
      }

      ConvertedWar converted;
      converted.name = war.name;
      converted.start_date = war.start_date;
      std::set<std::string> joined{attacker->second->GetTag(), defender->second->GetTag()};
      converted.attackers.push_back({attacker->second->GetTag(), "Instigator", ""});
      converted.defenders.push_back({defender->second->GetTag(), "Target", ""});

      // Everyone else joins behind a country already in the war: a subject behind its liege, anyone
      // independent behind the leader as an ally. Subjects of countries sitting the war out stay out,
      // except tributaries, who join by themselves where their overlord isn't in it.
      const auto join = [&](const std::vector<long long>& characters, std::vector<WarParticipant>& side) {
         std::vector<std::shared_ptr<Country>> waiting;
         for (const auto character: characters)
         {
            const auto country = country_of_ruler.find(character);
            if (country != country_of_ruler.end() && !joined.contains(country->second->GetTag()))
            {
               waiting.push_back(country->second);
            }
         }
         bool tributaries_join = false;
         for (bool progress = true; progress;)
         {
            progress = false;
            for (auto& country: waiting)
            {
               if (!country || joined.contains(country->GetTag()))
               {
                  continue;
               }
               const auto& liege = country->GetLiegeTag();
               const bool liege_on_side = std::ranges::any_of(side, [&liege](const WarParticipant& participant) {
                  return participant.tag == liege;
               });
               const bool by_itself =
                   liege.empty() || (tributaries_join && fights_for_itself(*country) && !joined.contains(liege));
               if (by_itself || liege_on_side)
               {
                  side.push_back({country->GetTag(),
                      liege_on_side ? "Subject" : "Scripted",
                      liege_on_side ? liege : side.front().tag});
                  joined.insert(country->GetTag());
                  country.reset();
                  progress = true;
               }
            }
            // Tributaries last, once it is clear which overlords are in the war.
            if (!progress && !tributaries_join)
            {
               tributaries_join = true;
               progress = true;
            }
         }
      };
      join(war.attackers, converted.attackers);
      join(war.defenders, converted.defenders);

      // The war is over a location of the land at stake the defenders hold, the war leader's first.
      std::string fallback;
      for (const auto title_id: war.targeted_titles)
      {
         const auto title = context.id_title_map.find(title_id);
         if (title == context.id_title_map.end())
         {
            continue;
         }
         for (const auto& location: locations_under(title->second->GetKey()))
         {
            const auto owner = owner_of_location.find(location);
            if (owner == owner_of_location.end())
            {
               continue;
            }
            if (owner->second == defender->second->GetTag())
            {
               converted.target_location = location;
               break;
            }
            if (fallback.empty() &&
                std::ranges::any_of(converted.defenders, [&owner](const WarParticipant& participant) {
                   return participant.tag == owner->second;
                }))
            {
               fallback = location;
            }
         }
         if (!converted.target_location.empty())
         {
            break;
         }
      }
      if (converted.target_location.empty())
      {
         converted.target_location = fallback.empty() ? defender->second->GetCapitalLocation().value_or("") : fallback;
      }
      if (converted.target_location.empty())
      {
         ++wars_skipped_;
         continue;
      }
      if (!converted.name.empty())
      {
         converted.name_key = text_keys_->Free("ck3_war_" + std::to_string(wars_.size()));
      }
      wars_.push_back(std::move(converted));
   }
}

std::vector<std::string> eu5::EU5World::LocationsUnder(const std::string& title_key, const Context& context)
{
   const auto& titles = context.ck3_world.GetTitles().GetTitles();
   const auto& landed_titles = context.ck3_world.GetLandedTitles();
   // Down through its de jure vassals, as the save has them now, to its baronies.
   std::vector<std::string> locations;
   std::vector<std::string> pending{title_key};
   while (!pending.empty())
   {
      const auto key = pending.back();
      pending.pop_back();
      if (key.starts_with("b_"))
      {
         const auto mapped = context.mappers.GetProvinceMapper().GetLocationsOfBarony(key);
         locations.insert(locations.end(), mapped.begin(), mapped.end());
         continue;
      }
      const auto title = titles.find(key);
      const auto children = title == titles.end()
                                ? landed_titles.GetChildren(key)
                                : DeJureVassalKeysOf(*title->second, context.id_title_map, landed_titles);
      pending.insert(pending.end(), children.begin(), children.end());
   }
   return locations;
}

void eu5::EU5World::AssignDeJureCores(const Context& context)
{
   std::map<std::string, std::string> owner_of_location;
   std::map<std::string, std::shared_ptr<Country>> by_tag;
   for (const auto& country: countries_)
   {
      if (country->IsWritten())
      {
         by_tag.emplace(country->GetTag(), country);
         for (const auto& location: country->GetLocations())
         {
            owner_of_location.emplace(location, country->GetTag());
         }
      }
   }
   // Who a country answers to in the end, so a vassal holds no claim on its own liege's land.
   const auto top_of = [&by_tag](std::string tag) {
      for (int depth = 0; depth < 10; ++depth)
      {
         const auto country = by_tag.find(tag);
         if (country == by_tag.end() || country->second->GetLiegeTag().empty())
         {
            break;
         }
         tag = country->second->GetLiegeTag();
      }
      return tag;
   };

   for (const auto& [tag, country]: by_tag)
   {
      std::set<std::string> cores;
      for (const auto& title: country->GetSourceRealm()->GetHeldTitles())
      {
         if (!title || title->GetLevel() < ck3::Level::kDuchy)
         {
            continue;
         }
         for (const auto& location: LocationsUnder(title->GetKey(), context))
         {
            const auto owner = owner_of_location.find(location);
            if (owner != owner_of_location.end() && owner->second != tag && top_of(owner->second) != top_of(tag))
            {
               cores.insert(location);
            }
         }
      }
      de_jure_cores_ += cores.size();
      country->SetDeJureCores({cores.begin(), cores.end()});
   }
}

void eu5::EU5World::AssignFamilies(const ck3::CK3World& ck3_world)
{
   const auto& characters = ck3_world.GetCharacters().GetAllCharacters();
   // Everyone is converted once. A son who rules a country of his own is that country's ruler, not
   // also a child in his father's household.
   std::set<long long> converted;
   for (const auto& country: countries_)
   {
      if (country->IsWritten() && country->HasRuler())
      {
         converted.insert(country->GetSourceRealm()->GetHolder()->GetID());
      }
   }
   const auto convertible = [&converted](const std::shared_ptr<ck3::Character>& character) {
      return character && !character->IsDead() && !converted.contains(character->GetID()) &&
             !CleanCK3Name(character->GetName()).empty();
   };

   for (const auto& country: countries_)
   {
      if (!country->IsWritten() || !country->HasRuler() || country->IsInUnion())
      {
         continue;
      }
      const auto& ruler = country->GetSourceRealm()->GetHolder();
      std::map<long long, std::string> family_ids{{ruler->GetID(), country->GetRulerId()}};
      const auto add = [&](const std::shared_ptr<ck3::Character>& character, FamilyMember member) {
         member.id = "ck3_char_" + std::to_string(character->GetID());
         member.character = character;
         family_ids.emplace(character->GetID(), member.id);
         converted.insert(character->GetID());
         country->AddFamilyMember(std::move(member));
         ++family_members_;
      };

      // EU5 treats a marriage declared on one side as mutual, as its own start data does.
      if (const auto& spouse = ruler->GetSpouse(); spouse.has_value())
      {
         if (const auto partner = spouse->GetPointer().lock(); convertible(partner))
         {
            add(partner, FamilyMember{.spouse = country->GetRulerId()});
         }
      }
      for (const auto& child_link: ruler->GetChildren())
      {
         if (const auto child = child_link.GetPointer().lock(); convertible(child))
         {
            FamilyMember member;
            (ruler->IsFemale() ? member.mother : member.father) = country->GetRulerId();
            add(child, std::move(member));
         }
      }

      // CK3 keeps the line of succession on the primary title; the first living one is the heir.
      for (const auto& heir_link: country->GetSourceRealm()->GetPrimaryTitle()->GetHeirs())
      {
         const auto heir = characters.find(heir_link.GetID());
         if (heir == characters.end() || !heir->second || heir->second->IsDead())
         {
            continue;
         }
         if (const auto known = family_ids.find(heir->first); known != family_ids.end())
         {
            if (known->second != country->GetRulerId())
            {
               country->SetHeirId(known->second);
               ++heirs_;
            }
         }
         else if (convertible(heir->second))
         {
            add(heir->second, FamilyMember{});
            country->SetHeirId(family_ids.at(heir->first));
            ++heirs_;
         }
         break;
      }

      // The council sits at court, where EU5 picks a country's cabinet from.
      if (const auto& realm = ruler->GetCharacterRealm(); realm.has_value())
      {
         for (const auto& task_link: realm->GetCouncil())
         {
            const auto task = task_link.GetPointer().lock();
            if (!task || !task->GetHolder().has_value())
            {
               continue;
            }
            if (const auto councillor = task->GetHolder()->GetPointer().lock(); convertible(councillor))
            {
               add(councillor, FamilyMember{});
               ++councillors_;
            }
         }
      }
   }
}

void eu5::EU5World::AssignPastRulers(const ck3::CK3World& ck3_world)
{
   // EU5's own countries list a score of past reigns at most, Sweden's back to 1196.
   constexpr std::size_t kMostPastRulers = 20;
   const auto& characters = ck3_world.GetCharacters().GetAllCharacters();

   // The living converted elsewhere are named by the id they have there.
   std::map<long long, std::string> converted;
   for (const auto& country: countries_)
   {
      if (!country->IsWritten() || !country->HasRuler())
      {
         continue;
      }
      converted.emplace(country->GetSourceRealm()->GetHolder()->GetID(), country->GetRulerId());
      for (const auto& member: country->GetFamily())
      {
         converted.emplace(member.character->GetID(), member.id);
      }
   }
   std::set<long long> written_dead;

   for (const auto& country: countries_)
   {
      if (!country->IsWritten() || !country->HasRuler())
      {
         continue;
      }
      const auto& realm = country->GetSourceRealm();
      const auto& title = realm->GetPrimaryTitle();
      if (!title)
      {
         continue;
      }
      const auto reigns = ReignsFrom(title->GetHolderHistory());
      // The history must end with the present ruler, or it isn't this country's to tell.
      if (reigns.empty() || reigns.back().holder != realm->GetHolder()->GetID() || reigns.back().end.has_value())
      {
         continue;
      }
      std::vector<std::shared_ptr<ck3::Character>> holders;
      std::vector<std::string> names;
      for (const auto& reign: reigns)
      {
         const auto found = characters.find(reign.holder);
         holders.push_back(found == characters.end() ? nullptr : found->second);
         names.push_back(holders.back() ? CharacterNameKey(CleanCK3Name(holders.back()->GetName())) : std::string{});
      }
      names.back() = country->GetRulerNameKey();

      // EU5 numbers the rulers of monarchies and theocracies (use_regnal_number).
      const auto government = GovernmentTypeFor(realm->GetGovernment());
      const auto numbered = government == "monarchy" || government == "theocracy";
      const auto numbers = numbered ? RegnalNumbers(reigns, names) : std::vector<int>(reigns.size(), 0);
      if (numbered)
      {
         std::map<std::string, int> highest;
         std::map<std::string, std::string> spelled;
         for (std::size_t reign = 0; reign < reigns.size(); ++reign)
         {
            if (numbers[reign] > 0)
            {
               highest[names[reign]] = std::max(highest[names[reign]], numbers[reign]);
               if (holders[reign])
               {
                  spelled.emplace(names[reign], CleanCK3Name(holders[reign]->GetName()));
               }
            }
         }
         country->SetRegnalNumber(numbers.back());
         country->SetRegnalNumbers(std::move(highest));
         country->SetRegnalNames(std::move(spelled));
         if (numbers.back() > 0)
         {
            ++numbered_rulers_;
         }
      }
      const auto first = reigns.size() > kMostPastRulers + 1 ? reigns.size() - kMostPastRulers - 1 : 0;
      for (auto reign = first; reign + 1 < reigns.size(); ++reign)
      {
         AddPastRuler(*country, reigns[reign], holders[reign], numbers[reign], converted, written_dead);
      }
   }
}

void eu5::EU5World::AddPastRuler(Country& country,
    const Reign& reign,
    const std::shared_ptr<ck3::Character>& holder,
    const int regnal_number,
    const std::map<long long, std::string>& converted,
    std::set<long long>& written_dead)
{
   if (!holder || !reign.end.has_value() || CleanCK3Name(holder->GetName()).empty())
   {
      return;
   }
   PastRuler past{.start = OntoEU5Calendar(reign.start, conversion_date_),
       .end = OntoEU5Calendar(*reign.end, conversion_date_),
       .regnal_number = regnal_number};
   // A reign too far back to land on EU5's calendar is left out.
   if (past.start.getYear() < 1 || !(past.start < past.end))
   {
      return;
   }
   if (const auto elsewhere = converted.find(holder->GetID()); elsewhere != converted.end())
   {
      past.id = elsewhere->second;
   }
   else if (holder->IsDead() && holder->GetDeathDate().has_value())
   {
      past.id = "ck3_char_" + std::to_string(holder->GetID());
      // The dead are written once, by the first country that names them.
      if (written_dead.insert(holder->GetID()).second)
      {
         past.character = holder;
      }
   }
   else
   {
      return;
   }
   country.AddPastRuler(std::move(past));
   ++past_rulers_;
}

void eu5::EU5World::AssignConfederations(const ck3::CK3World& ck3_world)
{
   const auto country_of_ruler = MapCountriesByRuler();
   for (const auto& [id, confederation]: ck3_world.GetConfederations().GetConfederations())
   {
      if (!confederation)
      {
         continue;
      }
      // Only tribes may belong to EU5's (can_join_trigger), and only those answering to nobody.
      ConvertedConfederation converted;
      for (const auto& member: confederation->GetMembers())
      {
         const auto country = country_of_ruler.find(member.GetID());
         if (country == country_of_ruler.end() || !country->second->GetLiegeTag().empty() ||
             GovernmentTypeFor(country->second->GetSourceRealm()->GetGovernment()) != "tribe" ||
             std::ranges::find(converted.members, country->second->GetTag()) != converted.members.end())
         {
            continue;
         }
         converted.members.push_back(country->second->GetTag());
         const auto& house = country->second->GetSourceRealm()->GetHolder()->GetHouse();
         if (converted.leader.empty() && house.has_value() && confederation->GetLeaderHouse().has_value() &&
             house->GetID() == confederation->GetLeaderHouse()->GetID())
         {
            converted.leader = converted.members.back();
         }
      }
      if (converted.members.size() < 2)
      {
         continue;
      }
      if (converted.leader.empty())
      {
         converted.leader = converted.members.front();
      }
      confederations_.push_back(std::move(converted));
   }
}

void eu5::EU5World::AssignDynasties(const Context& context)
{
   const auto add_house_of = [this, &context](const ck3::Character& character, const Country& country) {
      if (!character.GetHouse().has_value() || !country.GetCapitalLocation().has_value())
      {
         return;
      }
      const auto house = character.GetHouse()->GetPointer().lock();
      if (!house)
      {
         return;
      }
      // A house EU5 has as a dynasty becomes that one, with the name, the arms and the events EU5 gives
      // it. One that branched off in the campaign is nobody EU5 knows, whatever its dynasty.
      const auto founding = house->GetDynasty().GetPointer().lock();
      const auto eu5s = context.mappers.GetDynastyMapper().GetEU5Dynasty(house->GetKey(),
          !house->IsDynastysOwn()                           ? std::string()
          : founding && !founding->GetDefinedName().empty() ? founding->GetDefinedName()
                                                            : house->GetName());
      if (eu5s.has_value() && context.game_definitions.HasDynasty(*eu5s))
      {
         dynasties_.try_emplace(house->GetID(), ConvertedDynasty{*eu5s, house, *country.GetCapitalLocation(), true});
         return;
      }
      dynasties_.try_emplace(house->GetID(),
          ConvertedDynasty{text_keys_->Free("ck3_house_" + std::to_string(house->GetID())),
              house,
              *country.GetCapitalLocation()});
   };
   for (const auto& country: countries_)
   {
      if (!country->IsWritten() || !country->HasRuler())
      {
         continue;
      }
      add_house_of(*country->GetSourceRealm()->GetHolder(), *country);
      for (const auto& member: country->GetFamily())
      {
         add_house_of(*member.character, *country);
      }
      for (const auto& past: country->GetPastRulers())
      {
         if (past.character)
         {
            add_house_of(*past.character, *country);
         }
      }
   }
}

void eu5::EU5World::AssignWorksOfArt(const ck3::Artifacts& artifacts)
{
   // CK3's kinds of artifact onto EU5's kinds of art. Arms and armour are weapons; crowns, thrones,
   // sceptres, seals and jewels are regalia; tapestries hang as paintings. Tableware, boxes and
   // curiosities have no counterpart and stay behind.
   static const std::map<std::string, std::string> kKinds = {{"sword", "weapon"},
       {"axe", "weapon"},
       {"mace", "weapon"},
       {"hammer", "weapon"},
       {"spear", "weapon"},
       {"dagger", "weapon"},
       {"bow", "weapon"},
       {"longbow", "weapon"},
       {"crossbow", "weapon"},
       {"composite", "weapon"},
       {"armor_brigandine", "weapon"},
       {"armor_lamellar", "weapon"},
       {"armor_laminar", "weapon"},
       {"armor_mail", "weapon"},
       {"armor_plate", "weapon"},
       {"armor_scale", "weapon"},
       {"helmet_simple", "weapon"},
       {"wall_shield", "weapon"},
       {"wall_shield_special", "weapon"},
       {"regalia", "regalia"},
       {"regalia_simple", "regalia"},
       {"helmet", "regalia"},
       {"scepter_pedestal", "regalia"},
       {"throne", "regalia"},
       {"throne_special", "regalia"},
       {"seal_of_investiture", "regalia"},
       {"seal_of_investiture_court", "regalia"},
       {"ring", "regalia"},
       {"necklace", "regalia"},
       {"necklace_pedestal", "regalia"},
       {"brooch", "regalia"},
       {"brooch_pedestal", "regalia"},
       {"book", "treatise"},
       {"journal", "treatise"},
       {"chronicle", "chronicle"},
       {"tapestry", "painting"},
       {"wall_big", "painting"},
       {"wall_small", "painting"},
       {"wall_icon_court_large", "icon"},
       {"wall_icon_court_small", "icon"},
       {"sculpture", "statue"},
       {"pedestal", "statue"},
       {"urn", "statue"},
       {"animal_skull", "statue"}};
   // EU5's own works of art run from about 25 to 77. CK3's common artifacts are trinkets.
   static const std::map<std::string, int> kQualities = {{"masterwork", 35}, {"famed", 50}, {"illustrious", 65}};
   // EU5's richest courts start with a handful; a CK3 treasury can hold dozens.
   constexpr std::size_t kMostPerCountry = 8;

   auto country_of = MapCountriesByRuler();
   for (const auto& country: countries_)
   {
      if (country->IsWritten())
      {
         for (const auto& member: country->GetFamily())
         {
            country_of.try_emplace(member.character->GetID(), country);
         }
      }
   }
   std::map<std::string, std::vector<std::pair<const ck3::Artifact*, std::string>>> art_of;
   std::map<std::string, std::string> capital_of;
   for (const auto& artifact: artifacts.GetArtifacts())
   {
      const auto country = country_of.find(artifact.owner);
      const auto kind = kKinds.find(artifact.type);
      if (country == country_of.end() || kind == kKinds.end() || !kQualities.contains(artifact.rarity) ||
          !country->second->GetCapitalLocation().has_value() || artifact.name.empty())
      {
         continue;
      }
      art_of[country->second->GetTag()].emplace_back(&artifact, kind->second);
      capital_of.emplace(country->second->GetTag(), *country->second->GetCapitalLocation());
   }
   for (auto& [tag, art]: art_of)
   {
      std::ranges::stable_sort(art, [](const auto& lhs, const auto& rhs) {
         return kQualities.at(lhs.first->rarity) > kQualities.at(rhs.first->rarity);
      });
      art.resize(std::min(art.size(), kMostPerCountry));
      for (const auto& [artifact, kind]: art)
      {
         ConvertedWorkOfArt work{.type = kind,
             .location = capital_of.at(tag),
             .quality = kQualities.at(artifact->rarity),
             .key = text_keys_->Free("ck3_artifact_" + std::to_string(artifact->id), {"", "_desc"}),
             .name = artifact->name,
             .description = artifact->description};
         // Made as long before EU5's start as it was before the save.
         if (const auto created = artifact->created ? ReignStart(*artifact->created, conversion_date_) : std::nullopt)
         {
            work.creation_date = *created;
         }
         works_of_art_.push_back(std::move(work));
      }
   }
}

void eu5::EU5World::InheritLandLeftBehind(const VanillaCountries& vanilla_countries)
{
   std::map<std::string, std::shared_ptr<Country>> owner_of;
   for (const auto& country: countries_)
   {
      if (country->IsWritten())
      {
         for (const auto& location: country->GetLocations())
         {
            owner_of.emplace(location, country);
         }
      }
   }
   for (const auto& vanilla: vanilla_countries.GetCountries())
   {
      std::map<std::string, int> share;
      std::map<std::string, std::shared_ptr<Country>> country_of_tag;
      std::vector<std::string> left;
      for (const auto& location: vanilla.owned)
      {
         if (const auto owner = owner_of.find(location); owner != owner_of.end())
         {
            ++share[owner->second->GetTag()];
            country_of_tag.emplace(owner->second->GetTag(), owner->second);
         }
         else
         {
            left.push_back(location);
         }
      }
      // A country CK3 covers whole, or doesn't reach at all, leaves nothing behind.
      if (share.empty() || left.empty())
      {
         continue;
      }
      const auto heir = std::ranges::max_element(share, [](const auto& lhs, const auto& rhs) {
         return lhs.second < rhs.second;
      });
      const auto& country = country_of_tag.at(heir->first);
      for (const auto& location: left)
      {
         if (owner_of.emplace(location, country).second)
         {
            country->AddLocation(location);
            ++inherited_locations_;
         }
      }
   }
   Log(LogLevel::Info) << "<> " << inherited_locations_ << " locations EU5's countries held beyond CK3's map went to "
                       << "the converted countries that inherited the rest of theirs.";
}

std::vector<eu5::RealmSummary> eu5::EU5World::SummariseRealms(const ck3::CK3World& ck3_world)
{
   const auto id_title_map = MapTitlesById(ck3_world.GetTitles());
   const auto de_facto_children = MapDeFactoChildren(ck3_world.GetTitles());
   const auto highest_title_of_holder = MapHighestTitleOfHolder(id_title_map);

   std::vector<RealmSummary> summaries;
   for (const auto& realm: ck3_world.GetRealms().GetRealms())
   {
      if (!realm->GetPrimaryTitle() || !realm->GetHolder())
      {
         continue;
      }
      RealmSummary summary{.key = realm->GetPrimaryTitle()->GetKey(),
          .name = CleanCK3Name(realm->GetRealmName()),
          .tier = realm->GetTier()};

      // Everyone below the ruler who holds a county or more, each counted once at their highest title.
      std::set<long long> visited;
      std::set<long long> vassals;
      std::vector<TitlePtr> to_visit = realm->GetHeldTitles();
      while (!to_visit.empty())
      {
         const auto title = to_visit.back();
         to_visit.pop_back();
         if (!title || !visited.insert(title->GetID()).second)
         {
            continue;
         }
         summary.counties += title->GetLevel() == ck3::Level::kCounty ? 1 : 0;
         if (title->GetLevel() >= ck3::Level::kCounty && title->GetHolder().has_value() &&
             title->GetHolder()->GetID() != realm->GetHolder()->GetID())
         {
            vassals.insert(title->GetHolder()->GetID());
         }
         if (const auto children = de_facto_children.find(title->GetID()); children != de_facto_children.end())
         {
            to_visit.insert(to_visit.end(), children->second.begin(), children->second.end());
         }
      }
      for (const auto vassal: vassals)
      {
         const auto highest = highest_title_of_holder.find(vassal);
         const auto tier = highest == highest_title_of_holder.end() ? ck3::Level::kCounty : highest->second;
         if (tier >= ck3::Level::kKingdom)
         {
            ++summary.kings;
         }
         else if (tier == ck3::Level::kDuchy)
         {
            ++summary.dukes;
         }
         else
         {
            ++summary.counts;
         }
      }
      // A realm of one ruler has nobody to keep.
      if (!vassals.empty())
      {
         summaries.push_back(std::move(summary));
      }
   }
   std::ranges::stable_sort(summaries, [](const RealmSummary& lhs, const RealmSummary& rhs) {
      return lhs.counties > rhs.counties;
   });
   return summaries;
}

std::string eu5::EU5World::DynastyIdOf(const ck3::Character& character) const
{
   if (!character.GetHouse().has_value())
   {
      return {};
   }
   const auto dynasty = dynasties_.find(character.GetHouse()->GetID());
   return dynasty == dynasties_.end() ? std::string{} : dynasty->second.id;
}

void eu5::EU5World::AssignFlags(const ck3::CK3World& ck3_world)
{
   const auto& coats_of_arms = ck3_world.GetCoatsOfArms().GetCoatsOfArms();
   for (const auto& country: countries_)
   {
      // A tag EU5 defines has a flag EU5's artists drew for it, which is kept. The tags the
      // conversion invents have none, and would fly a blank.
      if (!country->IsWritten() || !country->NeedsDefinition())
      {
         continue;
      }
      const auto& coat_of_arms_id = country->GetSourceRealm()->GetPrimaryTitle()->GetCoatOfArmsId();
      if (!coat_of_arms_id.has_value())
      {
         continue;
      }
      if (const auto coat_of_arms = coats_of_arms.find(*coat_of_arms_id); coat_of_arms != coats_of_arms.end())
      {
         flags_.emplace(country->GetTag(), coat_of_arms->second);
      }
   }

   // EU5 finds a dynasty's coat of arms under the dynasty's own key, as its Aberffraw's. A cadet house
   // with no coat of its own bears its dynasty's.
   // Houses that are EU5's own keep the arms EU5 drew for them, all but the player's, who may have
   // designed theirs.
   std::optional<long long> players_house;
   if (const auto player = ck3_world.GetPlayerId(); player.has_value())
   {
      const auto& characters = ck3_world.GetCharacters().GetAllCharacters();
      if (const auto character = characters.find(*player);
          character != characters.end() && character->second->GetHouse().has_value())
      {
         players_house = character->second->GetHouse()->GetID();
      }
   }
   for (const auto& dynasty: dynasties_ | std::views::values)
   {
      if (dynasty.is_eu5s && dynasty.house->GetID() != players_house)
      {
         continue;
      }
      auto coat_of_arms_id = dynasty.house->GetCoatOfArmsId();
      if (!coat_of_arms_id.has_value())
      {
         if (const auto founding = dynasty.house->GetDynasty().GetPointer().lock())
         {
            coat_of_arms_id = founding->GetCoatOfArmsId();
         }
      }
      if (!coat_of_arms_id.has_value())
      {
         continue;
      }
      if (const auto coat_of_arms = coats_of_arms.find(*coat_of_arms_id); coat_of_arms != coats_of_arms.end())
      {
         if (dynasty.is_eu5s)
         {
            players_arms_.emplace(dynasty.id, coat_of_arms->second);
            continue;
         }
         flags_.emplace(dynasty.id, coat_of_arms->second);
         ++house_coats_;
      }
   }
}

std::optional<std::string> eu5::EU5World::MapFaith(const ck3::Faith& faith, const Context& context)
{
   if (auto custom = CustomReligionFor(faith, context); custom.has_value())
   {
      return custom;
   }
   return MapToExistingReligion(faith, context);
}

namespace
{
// A CK3 tag as an EU5 key: lower case letters, digits and underscores.
std::string ReligionKeyFrom(const std::string& text)
{
   std::string key;
   for (const char character: text)
   {
      const auto lower = static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
      key += (std::isalnum(static_cast<unsigned char>(lower)) != 0 && static_cast<unsigned char>(lower) < 128) ? lower
                                                                                                               : '_';
   }
   return key;
}
}  // namespace

std::optional<std::string> eu5::EU5World::CustomReligionFor(const ck3::Faith& faith, const Context& context)
{
   const auto& mapper = context.mappers.GetReligionMapper();
   const auto parent = faith.GetParentFaith();
   // A rite is its faith's: the Roman and Mozarabic rites stay Catholic, and the Iconoclast rite of
   // the Iconoclast faith is Iconoclast.
   const ck3::Faith& owner = parent ? *parent : faith;

   // A faith EU5 has no religion for: a heresy religion_map marks own_religion, or any faith the
   // campaign made that it does not map - a reformed faith, a rite grown into a faith of its own.
   const bool marked = mapper.IsOwnReligion(owner.GetTag());
   if (!marked && (!owner.IsCampaignMade() || std::ranges::any_of(FaithTagsToTry(owner), [&mapper](const auto& tag) {
          return mapper.GetEU5Religion(tag).has_value();
       })))
   {
      return std::nullopt;
   }
   if (const auto known = custom_religion_of_faith_.find(&owner); known != custom_religion_of_faith_.end())
   {
      return known->second.empty() ? std::nullopt : std::optional(known->second);
   }

   // The religion it grew from: the one religion_map names for it, or else what its own rites are in
   // EU5, its main rite first, or failing those its relatives'.
   const auto& definitions = context.game_definitions;
   std::optional<std::string> base = marked ? mapper.GetEU5Religion(owner.GetTag()) : std::nullopt;
   for (const auto& rite: owner.GetRites())
   {
      for (const auto& tag: rite && !base.has_value() ? FaithTagsToTry(*rite) : std::vector<std::string>{})
      {
         if (const auto mapped = mapper.GetEU5Religion(tag); mapped.has_value() && definitions.HasReligion(*mapped))
         {
            base = mapped;
            break;
         }
      }
   }
   if (!base.has_value())
   {
      base = MapToExistingReligion(owner, context);
   }

   // EU5's Islam, Hinduism and Jainism hold their sects as schools within the religion, which a new
   // religion could not offer: those keep the religion, and take a school.
   const auto base_block = base.has_value() ? definitions.GetReligionBlock(*base) : std::string();
   if (!base.has_value() || base_block.empty() || definitions.ReligionHasSchools(*base))
   {
      custom_religion_of_faith_.emplace(&owner, "");
      return std::nullopt;
   }

   CustomReligion religion;
   const auto stem = "ck3_" + ReligionKeyFrom(owner.GetTag().empty() ? owner.GetCustomName() : owner.GetTag());
   religion.key = stem;
   for (int suffix = 2; custom_religions_.contains(religion.key) || definitions.HasReligion(religion.key) ||
                        !text_keys_->IsFree(religion.key, {"", "_ADJ", "_desc"});
       ++suffix)
   {
      religion.key = stem + "_" + std::to_string(suffix);
   }
   religion.base = *base;
   religion.base_block = base_block;
   religion.ck3_tag = owner.GetTag();
   religion.name = owner.GetCustomName();
   religion.adjective = owner.GetCustomAdjective();
   religion.description = owner.GetDescription();

   // CK3 1.20 keeps much of a faith in its rites: its colour, and its tenets, with whether each is
   // held, permitted, merely known or prohibited. The faith's own word first, then its main rite's.
   std::vector<const ck3::Faith*> sources = {&owner};
   if (!owner.GetRites().empty() && owner.GetRites().front())
   {
      sources.push_back(owner.GetRites().front().get());
   }
   for (const auto* source: sources)
   {
      if (const auto& color = source->GetColor(); color.has_value() && !religion.color.has_value())
      {
         religion.color = color->getRgbComponents();
      }
      for (const auto& doctrine: source->GetDoctrines())
      {
         if (religion.pluralism.empty() && doctrine.starts_with("doctrine_pluralism_"))
         {
            religion.pluralism = doctrine.substr(std::string("doctrine_pluralism_").size());
         }
      }
      // Dulia, the veneration of saints, or hyperdulia, the greater veneration of one.
      for (const auto* tenet: {"tenet_dulia", "tenet_hyperdulia"})
      {
         if (const auto status = source->GetTenetStatus(tenet); status.has_value())
         {
            const bool permitted = *status == "core" || *status == "permitted";
            religion.venerates_saints = religion.venerates_saints.value_or(false) || permitted;
         }
      }
      if (religion.venerates_saints.has_value())
      {
         break;
      }
   }

   // Its base may have come from a relative, but the faith has a religion of its own, not theirs.
   faiths_by_relative_.erase(owner.GetCustomName().empty() ? owner.GetTag() : owner.GetCustomName());
   custom_religions_.emplace(religion.key, religion);
   custom_religion_of_faith_.emplace(&owner, religion.key);
   return religion.key;
}

bool eu5::EU5World::IsKnownReligion(const std::string& religion, const Context& context) const
{
   return !context.game_definitions.IsLoaded() || context.game_definitions.HasReligion(religion) ||
          custom_religions_.contains(religion);
}

std::string eu5::EU5World::BaseReligionOf(const std::string& religion) const
{
   const auto custom = custom_religions_.find(religion);
   return custom == custom_religions_.end() ? religion : custom->second.base;
}

std::optional<std::string> eu5::EU5World::MapToExistingReligion(const ck3::Faith& faith, const Context& context)
{
   const auto& mapper = context.mappers.GetReligionMapper();
   const auto defined = [&context](const std::optional<std::string>& religion) {
      return religion.has_value() &&
             (!context.game_definitions.IsLoaded() || context.game_definitions.HasReligion(*religion));
   };
   // Its own name first, and for a CK3 1.20 rite the faith it belongs to.
   for (const auto& tag: FaithTagsToTry(faith))
   {
      if (auto religion = mapper.GetEU5Religion(tag); defined(religion))
      {
         return religion;
      }
   }

   // A faith a campaign creates - a reformed pagan faith, a heresy - has no mapping of its own, and
   // neither do a few of CK3's. Rather than let the land fall back to whatever EU5 put there, which
   // may be another religion altogether, it takes the religion of the nearest faith that does map:
   // the first of its own CK3 religion's faiths, so a heresy stays in its family.
   const auto religion = faith.GetReligion().GetPointer().lock();
   if (!religion)
   {
      return std::nullopt;
   }
   const auto own_faith = faith.GetParentFaith();
   for (const auto& sibling_link: religion->GetFaiths())
   {
      const auto sibling = sibling_link.GetPointer().lock();
      if (!sibling || sibling->GetID() == faith.GetID() || sibling == own_faith)
      {
         continue;
      }
      // A sibling stands for its rites too: since CK3 1.20 the rites carry the names religion_map knows.
      std::vector<std::string> tags = {sibling->GetTag()};
      for (const auto& rite: sibling->GetRites())
      {
         if (rite)
         {
            tags.push_back(rite->GetTag());
         }
      }
      for (const auto& tag: tags)
      {
         if (auto mapped = mapper.GetEU5Religion(tag); defined(mapped))
         {
            faiths_by_relative_.insert(faith.GetCustomName().empty() ? faith.GetTag() : faith.GetCustomName());
            return mapped;
         }
      }
   }
   return std::nullopt;
}

std::map<long long, std::shared_ptr<eu5::Country>> eu5::EU5World::MapCountriesByRuler() const
{
   std::map<long long, std::shared_ptr<Country>> country_of_ruler;
   for (const auto& country: countries_)
   {
      if (const auto& holder = country->GetSourceRealm()->GetHolder();
          holder && country->IsWritten() && !country->IsInUnion())
      {
         country_of_ruler.try_emplace(holder->GetID(), country);
      }
   }
   return country_of_ruler;
}

void eu5::EU5World::AssignEmpire(const ck3::Title& crown, const long long emperor, const std::set<long long>& princes)
{
   const auto country_of_ruler = MapCountriesByRuler();
   const auto emperors_country = country_of_ruler.find(emperor);
   if (emperors_country == country_of_ruler.end())
   {
      Log(LogLevel::Warning)
          << "The Holy Roman Emperor has no land of his own in EU5, so his princes are on their own.";
      return;
   }
   std::set<std::string> tags{emperors_country->second->GetTag()};
   for (const auto prince: princes)
   {
      if (const auto country = country_of_ruler.find(prince); country != country_of_ruler.end())
      {
         tags.insert(country->second->GetTag());
      }
   }
   // As in EU5's own, its princes' vassals are in it with them, but not those who only pay them tribute.
   for (bool grew = true; grew;)
   {
      grew = false;
      for (const auto& dependency: dependencies_)
      {
         if (dependency.subject_type != "tributary" && tags.contains(dependency.liege_tag))
         {
            grew = tags.insert(dependency.vassal_tag).second || grew;
         }
      }
   }

   std::set<long long> voters;
   for (const auto& elector: crown.GetElectors())
   {
      voters.insert(elector.GetID());
   }
   std::vector<ImperialCountry> members;
   for (const auto& country: countries_)
   {
      if (!country->IsWritten() || !tags.contains(country->GetTag()))
      {
         continue;
      }
      const auto& realm = *country->GetSourceRealm();
      ImperialCountry member;
      member.tag = country->GetTag();
      member.government = GovernmentTypeFor(realm.GetGovernment());
      member.religion = country->GetReligion().value_or(std::string());
      member.tier = realm.GetTier();
      member.locations = country->GetLocations().size();
      member.is_subject = !country->GetLiegeTag().empty();
      member.is_elector = realm.GetHolder() && voters.contains(realm.GetHolder()->GetID());
      members.emplace_back(std::move(member));
   }
   empire_ = ArrangeEmpire(emperors_country->second->GetTag(), std::move(members));
   empire_->reign_start = ReignStart(crown.GetLastHolderChangeDate(), conversion_date_);
}

void eu5::EU5World::AssignMandate(const Context& context, const VassalOptions& vassal_options)
{
   static const std::set<std::string> kChina{"north_china_region",
       "south_china_region",
       "west_china_region",
       "east_china_region"};
   if (vassal_options.celestial == "none")
   {
      return;
   }
   const auto china = std::ranges::find_if(context.id_title_map, [](const auto& entry) {
      return entry.second->GetKey() == "h_china";
   });
   MiddleKingdom middle_kingdom;
   std::shared_ptr<Country> emperor;
   TitlePtr crown;
   if (china != context.id_title_map.end() && china->second->GetHolder().has_value())
   {
      const auto country_of_ruler = MapCountriesByRuler();
      if (const auto holder = country_of_ruler.find(china->second->GetHolder()->GetID());
          holder != country_of_ruler.end() && holder->second->IsWritten())
      {
         emperor = holder->second;
         crown = china->second;
         middle_kingdom.holds_china = true;
      }
   }
   if (!emperor && vassal_options.celestial == "biggest" && vassal_options.map_areas != nullptr)
   {
      std::ptrdiff_t most = 0;
      for (const auto& country: countries_)
      {
         if (!country->IsWritten() || !country->GetLiegeTag().empty())
         {
            continue;
         }
         const auto government = GovernmentTypeFor(country->GetSourceRealm()->GetGovernment());
         if (government == "republic" || government == "theocracy")
         {
            continue;
         }
         const auto in_china = std::ranges::count_if(country->GetLocations(), [&](const std::string& location) {
            const auto region = vassal_options.map_areas->RegionOf(location);
            return region.has_value() && kChina.contains(*region);
         });
         if (in_china > most)
         {
            most = in_china;
            emperor = country;
            crown = country->GetSourceRealm()->GetPrimaryTitle();
         }
      }
   }
   if (!emperor)
   {
      return;
   }

   // As in EU5's own, everyone subject to the emperor is in it, those who only pay tribute too.
   middle_kingdom.emperor = emperor->GetTag();
   middle_kingdom.members = {emperor->GetTag()};
   std::set<std::string> tags{emperor->GetTag()};
   for (std::size_t index = 0; index < middle_kingdom.members.size(); ++index)
   {
      const auto liege = middle_kingdom.members[index];
      for (const auto& dependency: dependencies_)
      {
         if (dependency.liege_tag == liege && tags.insert(dependency.vassal_tag).second)
         {
            middle_kingdom.members.emplace_back(dependency.vassal_tag);
         }
      }
   }
   middle_kingdom.reign_start = ReignStart(crown->GetLastHolderChangeDate(), conversion_date_);
   middle_kingdom_ = std::move(middle_kingdom);
}

void eu5::EU5World::AssignTributaries(const ck3::VassalContracts& contracts,
    const ck3::Wars& wars,
    const std::optional<long long>& emperor)
{
   std::set<std::pair<long long, long long>> opponents;
   for (const auto& war: wars.GetWars())
   {
      opponents.emplace(war.attacker, war.defender);
      opponents.emplace(war.defender, war.attacker);
   }
   // The country each ruler became, to find both sides of a contract.
   const auto country_of_ruler = MapCountriesByRuler();
   std::map<std::string, std::shared_ptr<Country>> country_of_tag;
   for (const auto& country: countries_)
   {
      country_of_tag.emplace(country->GetTag(), country);
   }
   // Whether a country sits anywhere above another in the subject hierarchy.
   const auto is_overlord_of = [&country_of_tag](const std::string& candidate, const Country& country) {
      for (auto liege = country.GetLiegeTag(); !liege.empty();)
      {
         if (liege == candidate)
         {
            return true;
         }
         const auto next = country_of_tag.find(liege);
         liege = next == country_of_tag.end() ? std::string{} : next->second->GetLiegeTag();
      }
      return false;
   };

   for (const auto& contract: contracts.GetTributaries())
   {
      const auto tributary = country_of_ruler.find(contract.vassal_id);
      const auto suzerain = country_of_ruler.find(contract.liege_id);
      if (tributary == country_of_ruler.end() || suzerain == country_of_ruler.end() ||
          tributary->second == suzerain->second)
      {
         ++tributaries_skipped_;
         continue;
      }
      if (opponents.contains({contract.vassal_id, contract.liege_id}))
      {
         ++tributaries_at_war_;
         continue;
      }
      // EU5 gives a country one overlord, so one that is already a subject stays with that one; and a
      // suzerain that is itself below the tributary would make a loop EU5 cannot represent.
      if (!tributary->second->GetLiegeTag().empty() || is_overlord_of(tributary->second->GetTag(), *suzerain->second))
      {
         ++tributaries_skipped_;
         continue;
      }
      // Nobody's subject can be emperor in EU5. And his country is his own land alone: EU5 has no overlord
      // beneath their subject, and would have a king who paid the Empire tribute come down to a count's rank.
      if (emperor == contract.vassal_id ||
          (emperor == contract.liege_id &&
              suzerain->second->GetSourceRealm()->GetTier() < tributary->second->GetSourceRealm()->GetTier()))
      {
         ++tributaries_skipped_;
         continue;
      }
      tributary->second->SetLiegeTag(suzerain->second->GetTag());
      dependencies_.emplace_back(Dependency{suzerain->second->GetTag(), tributary->second->GetTag(), "tributary"});
      ++tributaries_;
   }
}

void eu5::EU5World::LogReport() const
{
   LogLandReport();
   LogTagReport();
   LogFaithAndCultureReport();
   LogCountryList();
}

void eu5::EU5World::LogLandReport() const
{
   std::size_t total_locations = 0;
   std::size_t without_land = 0;
   std::size_t without_people = 0;
   std::size_t without_capital = 0;
   std::size_t without_religion = 0;
   for (const auto& country: countries_)
   {
      if (country->GetLocations().empty())
      {
         ++without_land;
         continue;
      }
      if (country->IsUninhabited())
      {
         ++without_people;
         continue;
      }
      total_locations += country->GetLocations().size();
      without_capital += country->GetCapitalLocation().has_value() ? 0 : 1;
      without_religion += country->GetReligion().has_value() ? 0 : 1;
   }

   Log(LogLevel::Info) << "<> " << countries_.size() - without_land - without_people << " EU5 countries holding "
                       << total_locations << " locations.";
   if (without_land > 0)
   {
      Log(LogLevel::Info) << "   " << without_land
                          << " realms are too small for EU5's map, where a neighbour holds the same places, and are "
                             "left out.";
   }
   if (without_people > 0)
   {
      Log(LogLevel::Info) << "   " << without_people
                          << " realms have only land where nobody lives in EU5, and are left out.";
   }
   if (realms_without_tag_ > 0)
   {
      Log(LogLevel::Warning) << "   " << realms_without_tag_ << " realms could not be given any tag and were dropped.";
   }
   if (without_capital > 0)
   {
      Log(LogLevel::Warning) << "   " << without_capital << " countries have no EU5 capital location.";
   }
   if (without_religion > 0)
   {
      Log(LogLevel::Warning) << "   " << without_religion << " countries have no EU5 religion.";
   }
   if (counties_without_baronies_ > 0)
   {
      Log(LogLevel::Warning) << "   " << counties_without_baronies_ << " counties had no baronies to draw land from.";
   }
   if (tributaries_ > 0 || tributaries_skipped_ > 0)
   {
      Log(LogLevel::Info) << "   " << tributaries_ << " CK3 tributaries became EU5 tributaries; "
                          << tributaries_skipped_
                          << " could not, their ruler having no country or already being a subject, and "
                          << tributaries_at_war_ << " are at war with their overlord and start free.";
      Log(LogLevel::Info) << "   " << settled_tributaries_
                          << " tributaries are settled countries, and their overlords start with the government "
                             "reform EU5 asks for to keep them.";
   }
   Log(LogLevel::Info) << "   " << samantas_ << " subjects of Indian overlords are samantas, as EU5 has them.";
   Log(LogLevel::Info) << "   " << alliances_.size() << " alliances between independent countries.";
   if (middle_kingdom_.has_value())
   {
      Log(LogLevel::Info) << "   " << middle_kingdom_->emperor << " holds the Mandate of Heaven, "
                          << (middle_kingdom_->holds_china ? "as China's hegemon in CK3" : "with the most of China")
                          << ", over " << middle_kingdom_->members.size() - 1 << " subjects.";
   }
   if (empire_.has_value())
   {
      Log(LogLevel::Info) << "   the Holy Roman Empire: " << empire_->members.size() << " countries under "
                          << empire_->emperor << ", elected by "
                          << JoinNames(std::set(empire_->electors.begin(), empire_->electors.end()))
                          << " and the bishops "
                          << JoinNames(
                                 std::set(empire_->archbishop_electors.begin(), empire_->archbishop_electors.end()));
   }
   Log(LogLevel::Info) << "   " << truces_.size() << " truces between independent countries.";
   Log(LogLevel::Info) << "   " << standing_armies_.size()
                       << " countries keep their CK3 men-at-arms as a standing army.";
   Log(LogLevel::Info) << "   " << buildings_.size()
                       << " castles, stockades and market villages built in CK3 stand in EU5.";
   Log(LogLevel::Info) << "   " << raised_to_era_
                       << " countries start at the technology level of their culture's CK3 era.";
   Log(LogLevel::Info) << "   " << overlords_raised_to_subject_nations_
                       << " overlords start at technology level 2 so EU5 lets them keep their vassals.";
   Log(LogLevel::Info) << "   " << wars_.size() << " CK3 wars carry on in EU5; " << wars_skipped_
                       << " could not, a side having no independent country.";
   Log(LogLevel::Info) << "   " << councillors_
                       << " CK3 councillors sit at their ruler's court, ready for the cabinet.";
   Log(LogLevel::Info) << "   " << family_members_ << " family members converted alongside their rulers, " << heirs_
                       << " of the countries with a named heir.";
   const auto cultural_names = std::ranges::count_if(countries_, [](const std::shared_ptr<Country>& country) {
      const auto& title = country->GetSourceRealm()->GetPrimaryTitle();
      return country->IsWritten() && title && title->HasCulturalName();
   });
   Log(LogLevel::Info) << "   " << cultural_names << " countries go by the name their ruler's culture has for them.";
   Log(LogLevel::Info) << "   " << de_jure_cores_ << " cores on de jure land others hold.";
   Log(LogLevel::Info) << "   " << personal_unions_ << " foreign crowns held in personal union.";
   Log(LogLevel::Info) << "   " << confederations_.size() << " tribal confederations stay together.";
   Log(LogLevel::Info) << "   " << past_rulers_ << " past reigns remembered, and " << numbered_rulers_
                       << " rulers numbered among those of their name.";
   const auto eu5s_own = std::ranges::count_if(dynasties_ | std::views::values, &ConvertedDynasty::is_eu5s);
   Log(LogLevel::Info) << "   " << dynasties_.size() << " CK3 houses become EU5 dynasties, " << eu5s_own
                       << " of them EU5's own, and " << house_coats_ << " with their CK3 coat of arms.";
   Log(LogLevel::Info) << "   " << flags_.size() - house_coats_
                       << " countries without an EU5 flag fly their CK3 coat of arms.";
}

void eu5::EU5World::LogTagReport() const
{
   if (realms_with_generated_tag_ > 0)
   {
      Log(LogLevel::Info) << "   " << realms_with_generated_tag_
                          << " realms had no mapping and were given a generated tag.";
   }
   if (duplicate_tags_regenerated_ > 0)
   {
      Log(LogLevel::Info) << "   " << duplicate_tags_regenerated_
                          << " realms mapped to a tag already taken and were given a generated one.";
   }
   if (!undefined_tags_.empty())
   {
      std::string tag_list;
      for (const auto& tag: undefined_tags_)
      {
         tag_list += tag + " ";
      }
      Log(LogLevel::Info) << "   " << undefined_tags_.size()
                          << " tags are not defined by EU5 and get a generated definition: " << tag_list;
   }
}

void eu5::EU5World::LogFaithAndCultureReport() const
{
   if (!custom_religions_.empty())
   {
      std::string names;
      for (const auto& [key, religion]: custom_religions_)
      {
         names += (names.empty() ? "" : ", ") + (religion.name.empty() ? religion.ck3_tag : religion.name) + " (from " +
                  religion.base + ")";
      }
      Log(LogLevel::Info) << "   " << custom_religions_.size()
                          << " CK3 faiths EU5 has no religion for become religions of their own: " << names;
   }
   if (capitals_moved_ + capitals_moved_away_ > 0)
   {
      Log(LogLevel::Info) << "   " << capitals_moved_
                          << " capitals moved to another place in the same CK3 county, a neighbour holding theirs, and "
                          << capitals_moved_away_ << " to another county, where neighbours hold all of theirs.";
   }
   if (!faiths_by_relative_.empty())
   {
      Log(LogLevel::Info) << "   " << faiths_by_relative_.size()
                          << " CK3 faiths with no EU5 religion of their own take their nearest relative's: "
                          << JoinNames(faiths_by_relative_);
   }
   if (religions_replaced_ > 0)
   {
      Log(LogLevel::Warning) << "   " << religions_replaced_
                             << " countries' faith maps to no EU5 religion even through a relative; they take the "
                                "capital's. "
                             << JoinNames(unmapped_faiths_);
   }
   Log(LogLevel::Info) << "   " << cultures_replaced_
                       << " locations had a culture CK3 disagrees with, rewritten from the county.";
   if (regional_culture_mapper_ != nullptr)
   {
      Log(LogLevel::Info) << "   " << regional_cultures_ << " of them took the EU5 culture of where they lie.";
   }
   if (vanilla_cultures_)
   {
      Log(LogLevel::Info) << "   The people keep EU5's own cultures and faiths; rulers keep CK3's.";
   }
   Log(LogLevel::Info) << "   " << minority_faith_rulers_
                       << " countries follow their ruler's faith though another is larger among their people, and "
                       << minority_culture_rulers_ << " have their ruler's culture though another is larger.";
   if (faiths_without_followers_ > 0)
   {
      Log(LogLevel::Info) << "   In " << faiths_without_followers_
                          << " of those, only the court in the capital shares the ruler's faith yet.";
   }
   if (cultures_without_people_ > 0)
   {
      Log(LogLevel::Info) << "   In " << cultures_without_people_
                          << " countries, only the court in the capital shares the ruler's culture.";
   }
   const auto generated_cultures = culture_resolver_.GetUsedGeneratedCultures();
   if (!generated_cultures.empty())
   {
      Log(LogLevel::Info) << "   " << generated_cultures.size()
                          << " CK3 cultures have no EU5 equivalent and get a generated definition.";
   }
   if (!culture_resolver_.GetUnresolved().empty())
   {
      Log(LogLevel::Warning)
          << "   " << culture_resolver_.GetUnresolved().size()
          << " CK3 cultures could not be placed in EU5 by group, language or land, and are left out: "
          << JoinNames(culture_resolver_.GetUnresolved());
   }
}

void eu5::EU5World::LogCountryList() const
{
   for (const auto& country: countries_)
   {
      if (country->GetLocations().empty())
      {
         continue;
      }
      Log(LogLevel::Info) << "   " << country->GetTag() << " <- " << country->GetSourceRealm()->GetRealmName() << " ("
                          << country->GetSourceRealm()->GetPrimaryTitle()->GetKey() << ")"
                          << " | capital: " << country->GetCapitalLocation().value_or("none")
                          << " | religion: " << country->GetReligion().value_or("none")
                          << " | culture: " << country->GetCulture().value_or("none")
                          << " | ruler: " << country->GetSourceRealm()->GetFaithName() << ", "
                          << country->GetSourceRealm()->GetCultureName()
                          << " | locations: " << country->GetLocations().size();
   }
}

namespace
{
// EU5 ranks, weakest first. A country's rank comes from its CK3 title tier.
const std::vector<std::string> kRanks = {"rank_county", "rank_duchy", "rank_kingdom", "rank_empire"};

std::size_t RankIndexFor(ck3::Level tier)
{
   switch (tier)
   {
      case ck3::Level::kEmpire:
      case ck3::Level::kHegemony:
         return 3;
      case ck3::Level::kKingdom:
         return 2;
      case ck3::Level::kDuchy:
         return 1;
      default:
         return 0;
   }
}
}  // namespace

void eu5::EU5World::AssignRanks()
{
   std::map<std::string, std::size_t> rank_index;
   for (const auto& country: countries_)
   {
      rank_index[country->GetTag()] = RankIndexFor(country->GetSourceRealm()->GetTier());
   }

   // EU5 refuses a vassal that outranks its liege - vassal.txt requires
   // country_rank_level >= scope:target.country_rank_level - and silently drops the relationship.
   // Walking lieges first is not enough, because a liege can itself be someone's vassal, so this
   // repeats until nothing more needs lowering.
   bool changed = true;
   while (changed)
   {
      changed = false;
      for (const auto& country: countries_)
      {
         const auto& liege_tag = country->GetLiegeTag();
         if (liege_tag.empty())
         {
            continue;
         }
         const auto liege = rank_index.find(liege_tag);
         if (liege == rank_index.end())
         {
            continue;
         }
         auto& own = rank_index[country->GetTag()];
         if (own > liege->second)
         {
            own = liege->second;
            ++vassals_demoted_;
            changed = true;
         }
      }
   }

   for (const auto& country: countries_)
   {
      country->SetRank(kRanks[rank_index[country->GetTag()]]);
   }
}

void eu5::EU5World::AssignDevelopment()
{
   if (location_development_.empty())
   {
      return;
   }

   // EU5 only hands a development bonus to a few hundred notable places; giving one to every
   // converted location would inflate the whole world. The save's own median is the baseline, so
   // only land the player developed beyond ordinary gets a bonus, and the scale calibrates itself
   // whether the save is an early start or a late one.
   std::vector<int> values;
   values.reserve(location_development_.size());
   for (const auto& [location, development]: location_development_)
   {
      values.emplace_back(development);
   }
   std::ranges::sort(values);
   development_baseline_ = values[values.size() / 2];

   // EU5's own bonuses top out at 30. With EU5's development chosen, no location gets one, but the
   // technology below still follows how developed the CK3 land was.
   constexpr int kMaxBonus = 30;
   for (const auto& [location, development]: location_development_)
   {
      if (!ck3_development_)
      {
         break;
      }
      const auto bonus = std::min(development - development_baseline_, kMaxBonus);
      if (bonus > 0)
      {
         development_bonuses_.insert_or_assign(location, bonus);
      }
   }

   // Technology is judged on absolute CK3 development, not against the save's median. Half of any
   // save sits below its own median by definition, so a relative test would demote half the world
   // no matter when the save was taken. Absolute thresholds instead mean an early save converts as
   // genuinely less advanced and a late one as more, which is the point of converting at 1337.
   constexpr double kAdvanced = 15.0;
   constexpr double kModerate = 8.0;
   constexpr double kRudimentary = 3.0;
   for (const auto& country: countries_)
   {
      double total = 0;
      int counted = 0;
      for (const auto& location: country->GetLocations())
      {
         const auto development = location_development_.find(location);
         if (development != location_development_.end())
         {
            total += development->second;
            ++counted;
         }
      }
      if (counted == 0)
      {
         continue;
      }
      const auto mean = total / counted;
      if (mean >= kAdvanced)
      {
         country->SetTechnologyLevel(3);
      }
      else if (mean >= kModerate)
      {
         country->SetTechnologyLevel(2);
      }
      else if (mean >= kRudimentary)
      {
         country->SetTechnologyLevel(1);
      }
      else
      {
         country->SetTechnologyLevel(0);
      }
   }

   // A culture's CK3 era is the least it knows: a late medieval realm with poor land is still late
   // medieval. Development can place a country above its era's floor, never below it.
   const std::map<std::string, int> kEraFloor = {{"culture_era_tribal", 0},
       {"culture_era_early_medieval", 1},
       {"culture_era_high_medieval", 2},
       {"culture_era_late_medieval", 3}};
   for (const auto& country: countries_)
   {
      const auto& holder = country->GetSourceRealm()->GetHolder();
      if (!holder || !holder->GetCulture().has_value())
      {
         continue;
      }
      const auto culture = holder->GetCulture()->GetPointer().lock();
      if (!culture)
      {
         continue;
      }
      if (const auto floor = kEraFloor.find(culture->GetEra());
          floor != kEraFloor.end() && country->GetTechnologyLevel() < floor->second)
      {
         country->SetTechnologyLevel(floor->second);
         ++raised_to_era_;
      }
   }

   // EU5 only lets a country hold vassals once it has Subject Nations, which needs Codified Laws - an
   // advance countries start with from technology level 2. Every one of EU5's own overlords starts
   // there or higher; a converted one below it has its vassals dissolved on the first day.
   constexpr int kSubjectNationsLevel = 2;
   std::map<std::string, std::shared_ptr<Country>> country_of_tag;
   for (const auto& country: countries_)
   {
      country_of_tag.emplace(country->GetTag(), country);
   }
   for (const auto& dependency: dependencies_)
   {
      const auto liege = country_of_tag.find(dependency.liege_tag);
      if (dependency.subject_type == "vassal" && liege != country_of_tag.end() &&
          liege->second->GetTechnologyLevel() < kSubjectNationsLevel)
      {
         liege->second->SetTechnologyLevel(kSubjectNationsLevel);
         ++overlords_raised_to_subject_nations_;
      }
   }
}

std::set<std::string> eu5::EU5World::GetConvertedLocations() const
{
   std::set<std::string> locations;
   for (const auto& country: countries_)
   {
      locations.insert(country->GetLocations().begin(), country->GetLocations().end());
   }
   return locations;
}
