#include "eu5_culture_resolver.hpp"

#include <algorithm>
#include <cctype>
#include <utility>

#include "eu5_country.hpp"
#include "external/commonItems/Localization/LocalizationDatabase.h"
#include "src/ck3_world/cultures/culture.hpp"
#include "src/mappers/culture_group_mapper/culture_group_mapper.hpp"
#include "src/mappers/culture_mapper/culture_mapper.hpp"
#include "src/mappers/language_mapper/language_mapper.hpp"

namespace
{
// CK3 culture names reach us as save tokens or as player typed text, neither of which is
// necessarily a legal EU5 key.
std::string SanitizeName(const std::string& name)
{
   std::string clean;
   for (const char character: name)
   {
      const auto lowered = static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
      if ((lowered >= 'a' && lowered <= 'z') || (lowered >= '0' && lowered <= '9'))
      {
         clean += lowered;
      }
      else if (!clean.empty() && clean.back() != '_')
      {
         clean += '_';
      }
   }
   while (!clean.empty() && clean.back() == '_')
   {
      clean.pop_back();
   }
   return clean;
}

std::size_t CountShared(const std::vector<std::string>& groups, const std::vector<std::string>& others)
{
   return static_cast<std::size_t>(std::ranges::count_if(groups, [&others](const std::string& group) {
      return std::ranges::find(others, group) != others.end();
   }));
}

// Whether a culture is closer to one relative than to another. Speaking its language counts most. Else
// it has to share both more of its groups and a larger part of them: Walloons, whom EU5 counts among
// the Dutch and Germans too, are no less French for it, nor are Sorbs less Polabian than Czech.
bool IsCloser(const eu5::CultureDefinition& culture,
    const eu5::CultureDefinition& relative,
    const eu5::CultureDefinition& other)
{
   const bool speaks_relatives = !culture.language.empty() && culture.language == relative.language;
   const bool speaks_others = !culture.language.empty() && culture.language == other.language;
   if (speaks_relatives != speaks_others)
   {
      return speaks_relatives;
   }
   const auto shared = CountShared(relative.groups, culture.groups);
   const auto shared_with_other = CountShared(other.groups, culture.groups);
   return shared > shared_with_other &&
          (shared_with_other == 0 || shared * other.groups.size() > shared_with_other * relative.groups.size());
}
}  // namespace

eu5::CultureResolver::CultureResolver(const GameDefinitions& game_definitions,
    const mappers::CultureGroupMapper& culture_group_mapper,
    const mappers::LanguageMapper& language_mapper,
    const mappers::CultureMapper* culture_mapper):
    game_definitions_(&game_definitions),
    culture_group_mapper_(&culture_group_mapper),
    language_mapper_(&language_mapper),
    culture_mapper_(culture_mapper)
{
   for (const auto& [name, definition]: game_definitions.GetCultureDefinitions())
   {
      if (definition.language.empty())
      {
         continue;
      }
      for (const auto& group: definition.groups)
      {
         group_language_.try_emplace(group, definition.language);
      }
   }
}

std::vector<std::vector<std::string>> eu5::CultureResolver::LinkedGroups(const ck3::Culture& ck3_culture) const
{
   if (culture_group_mapper_ == nullptr)
   {
      return {};
   }

   // A link for this heritage and language together is the most particular, so it comes first.
   std::vector links{culture_group_mapper_->GetEU5CultureGroups(ck3_culture.GetHeritage(), ck3_culture.GetLanguage()),
       culture_group_mapper_->GetEU5CultureGroups(ck3_culture.GetHeritage()),
       culture_group_mapper_->GetEU5CultureGroupsForLanguage(ck3_culture.GetLanguage())};
   for (const auto& name_list: ck3_culture.GetNameLists())
   {
      links.emplace_back(culture_group_mapper_->GetEU5CultureGroupsForNameList(name_list));
   }

   // A group EU5 does not define would be rejected along with the culture that named it.
   if (game_definitions_ != nullptr && game_definitions_->IsLoaded())
   {
      for (auto& groups: links)
      {
         std::erase_if(groups, [this](const std::string& group) {
            return !game_definitions_->HasCultureGroup(group);
         });
      }
   }
   std::erase_if(links, [](const std::vector<std::string>& groups) {
      return groups.empty();
   });
   return links;
}

std::vector<std::string> eu5::CultureResolver::GroupsFor(const ck3::Culture& ck3_culture) const
{
   const auto links = LinkedGroups(ck3_culture);
   return links.empty() ? std::vector<std::string>() : links.front();
}

std::vector<std::string> eu5::CultureResolver::AllGroupsFor(const ck3::Culture& ck3_culture) const
{
   std::vector<std::string> all;
   for (const auto& groups: LinkedGroups(ck3_culture))
   {
      for (const auto& group: groups)
      {
         if (std::ranges::find(all, group) == all.end())
         {
            all.push_back(group);
         }
      }
   }
   return all;
}

std::optional<std::string> eu5::CultureResolver::LanguageFor(const ck3::Culture& ck3_culture) const
{
   if (language_mapper_ == nullptr)
   {
      return std::nullopt;
   }

   auto language = language_mapper_->GetEU5Language(ck3_culture.GetLanguage(), ck3_culture.GetNameLists());
   if (language.has_value() && game_definitions_ != nullptr && game_definitions_->IsLoaded() &&
       !game_definitions_->HasLanguage(*language))
   {
      return std::nullopt;
   }
   return language;
}

std::optional<std::string> eu5::CultureResolver::GetSpokenLanguage(const std::string& ck3_language,
    const ck3::Culture* ck3_culture) const
{
   if (language_mapper_ == nullptr)
   {
      return std::nullopt;
   }

   // A foreign language at court says nothing about the culture's own dialect.
   const bool is_own = ck3_culture != nullptr && ck3_culture->GetLanguage() == ck3_language;
   auto language =
       language_mapper_->GetEU5Language(ck3_language, is_own ? ck3_culture->GetNameLists() : std::set<std::string>{});
   if (!language.has_value() || game_definitions_ == nullptr || !game_definitions_->IsLoaded() ||
       game_definitions_->HasLanguage(*language))
   {
      return language;
   }

   const auto groups = is_own ? AllGroupsFor(*ck3_culture) : std::vector<std::string>{};
   std::optional<std::string> spoken;
   std::pair<std::size_t, int> most_relatives{0, 0};
   for (const auto& dialect: game_definitions_->GetDialects(*language))
   {
      // By how close they are first: the Welsh are British and Celtic, the Bretons French and Celtic.
      std::pair<std::size_t, int> relatives{0, 0};
      for (const auto& [name, definition]: game_definitions_->GetCultureDefinitions())
      {
         if (definition.language == dialect)
         {
            const auto shared = CountShared(definition.groups, groups);
            relatives = shared > relatives.first
                            ? std::pair(shared, 1)
                            : std::pair(relatives.first, relatives.second + (shared == relatives.first));
         }
      }
      if (relatives > most_relatives)
      {
         spoken = dialect;
         most_relatives = relatives;
      }
      // The default comes first, and is taken wherever anyone speaks it.
      if (spoken.has_value() && game_definitions_->HasDefaultDialect(*language))
      {
         break;
      }
   }
   return spoken;
}

eu5::CultureDefinition eu5::CultureResolver::ProfileOf(const ck3::Culture& ck3_culture) const
{
   if (game_definitions_ != nullptr)
   {
      for (const auto& candidate: CandidatesFor(NameOf(ck3_culture)))
      {
         if (const auto* definition = game_definitions_->GetCultureDefinition(candidate); definition != nullptr)
         {
            return *definition;
         }
      }
   }
   CultureDefinition profile;
   profile.language = GetSpokenLanguage(ck3_culture.GetLanguage(), &ck3_culture).value_or("");
   profile.groups = AllGroupsFor(ck3_culture);
   return profile;
}

bool eu5::CultureResolver::IsCompatible(const ck3::Culture& ck3_culture, const std::string& eu5_culture) const
{
   return IsPartOf(eu5_culture, ck3_culture).value_or(true);
}

bool eu5::CultureResolver::StandsFor(const std::string& eu5_culture, const ck3::Culture& ck3_culture) const
{
   if (game_definitions_ == nullptr)
   {
      return false;
   }
   const auto candidates = CandidatesFor(NameOf(ck3_culture));
   if (std::ranges::any_of(candidates, [this](const std::string& candidate) {
          return game_definitions_->HasCulture(candidate);
       }))
   {
      return std::ranges::find(candidates, eu5_culture) != candidates.end();
   }
   const auto* definition = game_definitions_->GetCultureDefinition(eu5_culture);
   if (definition == nullptr || definition->language.empty())
   {
      return false;
   }
   const auto noted = ck3_profiles_.find(NameOf(ck3_culture));
   const auto& language = noted != ck3_profiles_.end() ? noted->second.language : ProfileOf(ck3_culture).language;
   return definition->language == language && IsPartOf(eu5_culture, ck3_culture).value_or(false);
}

std::optional<bool> eu5::CultureResolver::IsPartOf(const std::string& eu5_culture,
    const ck3::Culture& ck3_culture) const
{
   if (game_definitions_ == nullptr)
   {
      return std::nullopt;
   }
   const auto* definition = game_definitions_->GetCultureDefinition(eu5_culture);
   if (definition == nullptr)
   {
      // Not a culture we can reason about.
      return std::nullopt;
   }

   // The very culture, by CK3's name or EU5's own for it.
   const auto candidates = CandidatesFor(NameOf(ck3_culture));
   if (std::ranges::find(candidates, eu5_culture) != candidates.end())
   {
      return true;
   }

   // A culture the campaign made - a hybrid, a divergence - is nobody's finer detail of an older one:
   // it is the players' own, and goes on the map wherever CK3 has it.
   if (!ck3_culture.GetTemplate().has_value())
   {
      return false;
   }

   // EU5's culture is one CK3 has too - castilian, norman - and CK3 says this county is another, so
   // it is no finer detail of CK3's but a different culture: Andalusian land that stayed Andalusian
   // in the campaign is not Castilian because EU5's 1337 says so.
   if (const auto counterpart = ck3_counterparts_.find(eu5_culture);
       counterpart != ck3_counterparts_.end() && counterpart->second != NameOf(ck3_culture))
   {
      return false;
   }

   const auto groups = GroupsFor(ck3_culture);
   const auto language = LanguageFor(ck3_culture);
   if (CountShared(definition->groups, groups) == 0 && (!language.has_value() || *language != definition->language))
   {
      return false;
   }

   // Related, but another of CK3's cultures may be closer, and then it is a detail of that one.
   const auto noted = ck3_profiles_.find(NameOf(ck3_culture));
   const auto profile = noted != ck3_profiles_.end() ? noted->second : ProfileOf(ck3_culture);
   return std::ranges::none_of(ck3_profiles_, [definition, &profile](const auto& other) {
      return IsCloser(*definition, other.second, profile);
   });
}

std::string eu5::CultureResolver::NameOf(const ck3::Culture& ck3_culture)
{
   // A vanilla CK3 culture keeps its template key; a dynamic one has only its generated name.
   return SanitizeName(ck3_culture.GetTemplate().has_value() ? *ck3_culture.GetTemplate() : ck3_culture.GetName());
}

void eu5::CultureResolver::NoteCK3Cultures(const std::map<long long, std::shared_ptr<ck3::Culture>>& ck3_cultures)
{
   if (game_definitions_ == nullptr)
   {
      return;
   }
   for (const auto& [id, culture]: ck3_cultures)
   {
      if (!culture || !culture->GetTemplate().has_value())
      {
         continue;
      }
      const auto name = NameOf(*culture);
      ck3_profiles_.try_emplace(name, ProfileOf(*culture));
      for (const auto& candidate: CandidatesFor(name))
      {
         if (game_definitions_->HasCulture(candidate))
         {
            ck3_counterparts_.emplace(candidate, name);
         }
      }
   }
}

std::vector<std::string> eu5::CultureResolver::CandidatesFor(const std::string& ck3_name) const
{
   if (ck3_name.empty() || (culture_mapper_ != nullptr && culture_mapper_->IsUnknownToEU5(ck3_name)))
   {
      return {};
   }
   // EU5 may have the culture under a name of its own, and then its culture of CK3's name is another
   // people: CK3's Prussians are EU5's Pruthenians, and its Prussians are Germans.
   if (culture_mapper_ != nullptr)
   {
      if (auto renamed = culture_mapper_->GetEU5Culture(ck3_name); renamed.has_value())
      {
         return {std::move(*renamed)};
      }
   }
   // Its keys are inconsistent about the suffix - english and armenian_culture are both top level
   // culture keys - so both spellings have to be tried.
   return {ck3_name, ck3_name + "_culture"};
}

std::string eu5::CultureResolver::Resolve(const ck3::Culture& ck3_culture, const std::string& local_culture)
{
   const auto& key = ck3_culture.GetName();
   if (const auto cached = resolved_.find(key); cached != resolved_.end())
   {
      return cached->second;
   }

   // A vanilla CK3 culture keeps its template key; a dynamic one has only its generated name.
   const auto& source_name = ck3_culture.GetTemplate().has_value() ? *ck3_culture.GetTemplate() : key;
   const auto name = SanitizeName(source_name);
   if (name.empty())
   {
      unresolved_.insert(key);
      resolved_.emplace(key, "");
      return {};
   }

   // EU5 already has this culture.
   if (game_definitions_ != nullptr)
   {
      for (const auto& candidate: CandidatesFor(name))
      {
         if (game_definitions_->HasCulture(candidate))
         {
            resolved_.emplace(key, candidate);
            return candidate;
         }
      }
   }

   // A culture needs a language, but not a group: EU5 gives its Copts and Ainu none.
   const auto groups = AllGroupsFor(ck3_culture);
   auto language = GetSpokenLanguage(ck3_culture.GetLanguage(), &ck3_culture);
   if (!language.has_value())
   {
      // Borrow the language of an EU5 culture already in the group. Wrong in detail, but it keeps
      // the culture on the map instead of discarding it.
      const auto borrowed = groups.empty() ? group_language_.end() : group_language_.find(groups.front());
      const auto* locals =
          game_definitions_ != nullptr ? game_definitions_->GetCultureDefinition(local_culture) : nullptr;
      if (borrowed != group_language_.end())
      {
         language = borrowed->second;
      }
      else if (locals != nullptr && !locals->language.empty())
      {
         language = locals->language;
      }
      else
      {
         // Not remembered, for there may be locals the next time.
         unresolved_.insert(key);
         return {};
      }
   }
   unresolved_.erase(key);

   // Two CK3 cultures can sanitize to the same key - a campaign may name a hybrid after a culture
   // that already exists elsewhere in the save. The key is also its name's, which mustn't be EU5's.
   std::string generated_name = name;
   int suffix = 2;
   while (generated_cultures_.contains(generated_name) ||
          (game_definitions_ != nullptr && !game_definitions_->GetTextKeys().IsFree(generated_name)))
   {
      generated_name = name + "_" + std::to_string(suffix++);
   }

   CultureDefinition definition{*language,
       groups,
       ck3_culture.GetTemplate().value_or(""),
       ck3_culture.GetLocalizedName().value_or(""),
       {}};
   // Without graphical culture tags EU5 has no portraits or units for a culture's people. Borrow
   // those of its nearest EU5 relative: one speaking the same language, else one in the same groups.
   if (game_definitions_ != nullptr)
   {
      std::pair<bool, std::size_t> nearest{false, 0};
      for (const auto& [relative, candidate]: game_definitions_->GetCultureDefinitions())
      {
         const std::pair nearness{candidate.language == definition.language,
             CountShared(candidate.groups, definition.groups)};
         if (!candidate.gfx_tags.empty() && nearness > nearest)
         {
            definition.gfx_tags = candidate.gfx_tags;
            nearest = nearness;
         }
      }
   }
   generated_cultures_.insert_or_assign(generated_name, std::move(definition));
   resolved_.emplace(key, generated_name);
   return generated_name;
}

void eu5::CultureResolver::MarkUsed(const std::string& eu5_culture)
{
   used_cultures_.insert(eu5_culture);
}

std::map<std::string, eu5::CultureDefinition> eu5::CultureResolver::GetUsedGeneratedCultures() const
{
   std::map<std::string, CultureDefinition> used;
   for (const auto& [name, definition]: generated_cultures_)
   {
      if (used_cultures_.contains(name))
      {
         used.emplace(name, definition);
      }
   }
   return used;
}

std::string eu5::CultureDisplayName(const std::string& key,
    const CultureDefinition& definition,
    const commonItems::LocalizationDatabase& ck3_names,
    const std::string& language)
{
   if (!definition.ck3_template.empty())
   {
      if (const auto block = ck3_names.GetLocalizationBlock(definition.ck3_template); block.has_value())
      {
         // A few CK3 names are built from other keys, which EU5 would show raw.
         if (auto name = block->GetLocalization(language);
             !name.empty() && name.find_first_of("$[") == std::string::npos)
         {
            return name;
         }
      }
   }
   // A vanilla culture's name in the save is just its key again, which is no better than the key.
   if (!definition.ck3_name.empty() && definition.ck3_name != definition.ck3_template)
   {
      return CleanCK3Name(definition.ck3_name);
   }

   std::string name;
   bool start_of_word = true;
   for (const char character: key)
   {
      if (character == '_')
      {
         name += ' ';
         start_of_word = true;
         continue;
      }
      name += start_of_word ? static_cast<char>(std::toupper(static_cast<unsigned char>(character))) : character;
      start_of_word = false;
   }
   return name;
}
