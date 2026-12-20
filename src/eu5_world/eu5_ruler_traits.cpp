#include "eu5_ruler_traits.hpp"

#include <algorithm>
#include <functional>
#include <map>

namespace
{
struct TraitRule
{
   std::string ck3_trait;
   std::string eu5_trait;
   // Beyond the exclusions, what EU5's allow block asks of the character's abilities.
   std::function<bool(const eu5::Abilities&)> abilities_allow = [](const eu5::Abilities&) {
      return true;
   };
};

// In order of preference: CK3's personality traits describe the ruler best, then their lifestyle.
const std::vector<TraitRule> kRules = {
    {"brave", "bold_fighter"},
    {"craven",
        "craven",
        [](const eu5::Abilities& a) {
           return a.mil < 70;
        }},
    {"just",
        "just",
        [](const eu5::Abilities& a) {
           return a.adm > 33;
        }},
    {"callous", "cruel"},
    {"sadistic", "malevolent"},
    {"compassionate", "kind_hearted"},
    {"calm", "calm"},
    {"patient", "careful"},
    {"deceitful", "secretive"},
    {"honest",
        "incorruptible",
        [](const eu5::Abilities& a) {
           return a.adm >= 50;
        }},
    {"greedy", "greedy"},
    {"zealous", "zealot"},
    {"cynical", "free_thinker"},
    {"gregarious",
        "charismatic_negotiator",
        [](const eu5::Abilities& a) {
           return a.dip >= 50;
        }},
    {"trusting",
        "naive",
        [](const eu5::Abilities& a) {
           return a.dip < 80;
        }},
    {"stubborn",
        "strict",
        [](const eu5::Abilities& a) {
           return a.mil >= 50;
        }},
    {"diligent", "industrious"},
    {"strategist",
        "tactical_genius",
        [](const eu5::Abilities& a) {
           return a.mil >= 50;
        }},
    {"architect", "architectural_visionary"},
    {"scholar", "scholar"},
    {"administrator",
        "lawgiver",
        [](const eu5::Abilities& a) {
           return a.adm >= 66;
        }},
    {"diplomat",
        "silver_tongue",
        [](const eu5::Abilities& a) {
           return a.dip >= 50;
        }},
    {"schemer",
        "intricate_web_weaver",
        [](const eu5::Abilities& a) {
           return a.adm >= 50;
        }},
    {"avaricious",
        "midas_touched",
        [](const eu5::Abilities& a) {
           return a.adm >= 50;
        }},
    {"aggressive_attacker",
        "conqueror",
        [](const eu5::Abilities& a) {
           return a.mil >= 50;
        }},
    {"drunkard", "drunkard"},
    {"stuttering",
        "babbling_buffoon",
        [](const eu5::Abilities& a) {
           return a.dip < 80;
        }},
};

// The traits each EU5 trait's allow block rules out.
const std::map<std::string, std::set<std::string>> kExcludes = {
    {"just", {"cruel", "malevolent"}},
    {"cruel", {"just"}},
    {"kind_hearted", {"cruel", "malevolent"}},
    {"free_thinker", {"careful", "zealot", "tolerant"}},
    {"careful", {"naive", "free_thinker", "bold_fighter"}},
    {"secretive", {"loose_lips"}},
    {"intricate_web_weaver", {"loose_lips"}},
    {"zealot", {"tolerant", "free_thinker", "drunkard", "sinner"}},
    {"midas_touched", {"greedy"}},
    {"incorruptible", {"embezzler"}},
    {"charismatic_negotiator", {"babbling_buffoon"}},
    {"silver_tongue", {"babbling_buffoon", "naive"}},
    {"bold_fighter", {"careful", "craven"}},
    {"babbling_buffoon", {"charismatic_negotiator", "silver_tongue"}},
    {"drunkard", {"pious", "entrepreneur", "zealot"}},
    {"greedy", {"midas_touched"}},
    {"naive", {"silver_tongue", "careful"}},
    {"craven", {"inspiring_leader", "bold_fighter"}},
    {"malevolent", {"benevolent", "kind_hearted", "just"}},
};

bool Excludes(const std::string& trait, const std::string& other)
{
   const auto excluded = kExcludes.find(trait);
   return excluded != kExcludes.end() && excluded->second.contains(other);
}

const date kGameStartDate("1337.4.1");
}  // namespace

std::optional<date> eu5::ReignStart(const date& took_title, const date& conversion_date)
{
   if (took_title.getYear() >= 9999 || took_title.getYear() <= 1)
   {
      return std::nullopt;
   }
   auto start = took_title;
   start.ChangeByYears(kGameStartDate.getYear() - conversion_date.getYear());
   return kGameStartDate < start ? kGameStartDate : start;
}

std::vector<eu5::Reign> eu5::ReignsFrom(const std::vector<ck3::HolderChange>& history)
{
   std::vector<Reign> reigns;
   for (const auto& change: history)
   {
      if (!reigns.empty() && !reigns.back().end.has_value())
      {
         if (change.holder == reigns.back().holder)
         {
            continue;
         }
         reigns.back().end = change.when;
      }
      if (change.holder.has_value())
      {
         reigns.push_back(Reign{.holder = *change.holder, .start = change.when});
      }
   }
   return reigns;
}

std::vector<int> eu5::RegnalNumbers(const std::vector<Reign>& reigns, const std::vector<std::string>& names)
{
   std::vector<int> numbers(reigns.size(), 0);
   std::map<std::string, int> used;
   std::map<long long, int> given;
   for (std::size_t reign = 0; reign < reigns.size() && reign < names.size(); ++reign)
   {
      if (names[reign].empty())
      {
         continue;
      }
      if (const auto earlier = given.find(reigns[reign].holder); earlier != given.end())
      {
         numbers[reign] = earlier->second;
         continue;
      }
      numbers[reign] = ++used[names[reign]];
      given.emplace(reigns[reign].holder, numbers[reign]);
   }
   return numbers;
}

date eu5::OntoEU5Calendar(const date& ck3_date, const date& conversion_date)
{
   auto moved = ck3_date;
   moved.ChangeByYears(kGameStartDate.getYear() - conversion_date.getYear());
   return moved;
}

std::size_t eu5::RulerTraitSlots(const std::optional<date>& reign_start)
{
   if (!reign_start.has_value())
   {
      return 0;
   }
   const auto years = kGameStartDate.diffInYears(*reign_start);
   return years >= 25.0F ? 3 : years >= 10.0F ? 2 : years >= 1.0F ? 1 : 0;
}

std::vector<std::string> eu5::RulerTraitsFor(const std::set<std::string>& ck3_traits,
    const Abilities& abilities,
    const std::size_t most_traits)
{
   std::vector<std::string> traits;
   for (const auto& rule: kRules)
   {
      if (traits.size() >= most_traits)
      {
         break;
      }
      if (!ck3_traits.contains(rule.ck3_trait) || !rule.abilities_allow(abilities) ||
          std::ranges::find(traits, rule.eu5_trait) != traits.end())
      {
         continue;
      }
      // EU5 checks each trait against the others, either way round.
      if (std::ranges::any_of(traits, [&rule](const std::string& trait) {
             return Excludes(rule.eu5_trait, trait) || Excludes(trait, rule.eu5_trait);
          }))
      {
         continue;
      }
      traits.push_back(rule.eu5_trait);
   }
   return traits;
}
