#ifndef EU5_CULTURE_RESOLVER_H
#define EU5_CULTURE_RESOLVER_H

#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "eu5_game_definitions.hpp"

namespace ck3
{
class Culture;
}

namespace commonItems
{
class LocalizationDatabase;
}

namespace mappers
{
class CultureGroupMapper;
class CultureMapper;
class LanguageMapper;
}  // namespace mappers

namespace eu5
{

// Decides what a CK3 culture means in EU5 terms.
//
// EU5 is roughly ten times more granular than CK3: there is no german culture, there are twenty
// seven of them. So a one to one mapping cannot be written, and flattening Westphalia, Swabia and
// the Palatinate into a single "german" would lose more than it converts.
//
// Instead EU5's own culture is kept wherever CK3 has nothing finer to say - that is, wherever the
// EU5 culture already belongs to a group or speaks a language the CK3 culture maps onto, and no
// other of CK3's cultures is closer to it. Only land where the two genuinely disagree, because the
// player moved a culture somewhere it does not belong, is overwritten: Westphalia stays Westphalian
// among CK3's Saxons, but not once it is Bavarian, though all of them are German. Where CK3's
// culture has no EU5 equivalent at all - norse, and every
// hybrid or divergent culture a campaign invents - a definition is generated so it keeps its name
// rather than being forced into the nearest stranger.
class CultureResolver
{
  public:
   CultureResolver() = default;
   CultureResolver(const GameDefinitions& game_definitions,
       const mappers::CultureGroupMapper& culture_group_mapper,
       const mappers::LanguageMapper& language_mapper,
       const mappers::CultureMapper* culture_mapper = nullptr);

   // Whether EU5's culture is a finer grained member of the CK3 one. Nothing when EU5 does not define
   // it, as with a culture the converter generated, which belongs to one CK3 culture only.
   [[nodiscard]] std::optional<bool> IsPartOf(const std::string& eu5_culture, const ck3::Culture& ck3_culture) const;

   // Whether people of this EU5 culture are the CK3 one's even on land CK3 gives to another: its very
   // culture, or where EU5 has none, those of its finer ones who speak its language. Moroccans among
   // the Berbers are Maghrebi, for CK3 has no say over them.
   [[nodiscard]] bool StandsFor(const std::string& eu5_culture, const ck3::Culture& ck3_culture) const;

   // True when EU5's detail should stand where CK3 has this culture. Also true when nothing is known
   // about the EU5 culture, since overwriting on ignorance is worse than leaving the game's own data
   // alone.
   [[nodiscard]] bool IsCompatible(const ck3::Culture& ck3_culture, const std::string& eu5_culture) const;

   // The save's own cultures, to know which of EU5's are a CK3 culture too - castilian is in both,
   // EU5's picard only in EU5 - and which of CK3's each of the others is closest to.
   void NoteCK3Cultures(const std::map<long long, std::shared_ptr<ck3::Culture>>& ck3_cultures);

   // The EU5 culture a CK3 culture should become, generating a definition if EU5 has no
   // equivalent. One whose heritage and language the configurables do not know, such as a mod's,
   // speaks the language of the EU5 culture living on its land, `local_culture`. Empty when that is
   // not known either.
   [[nodiscard]] std::string Resolve(const ck3::Culture& ck3_culture, const std::string& local_culture = {});

   // The EU5 language of those who speak a CK3 one: the court of a ruler of this culture, or with the
   // culture's own language, its people. EU5's cultures speak dialects wherever a language has any, so
   // it is then its default dialect, else the one most of the culture's relatives speak.
   [[nodiscard]] std::optional<std::string> GetSpokenLanguage(const std::string& ck3_language,
       const ck3::Culture* ck3_culture) const;

   // Marks a generated culture as actually used, so unused definitions are not shipped.
   void MarkUsed(const std::string& eu5_culture);

   [[nodiscard]] std::map<std::string, CultureDefinition> GetUsedGeneratedCultures() const;
   [[nodiscard]] const auto& GetGeneratedCultures() const { return generated_cultures_; }
   [[nodiscard]] const auto& GetUnresolved() const { return unresolved_; }

  private:
   // The EU5 culture groups of each link for a CK3 culture, by heritage, then language, then name list.
   [[nodiscard]] std::vector<std::vector<std::string>> LinkedGroups(const ck3::Culture& ck3_culture) const;
   // Those of the most particular link, which say whether an EU5 culture is a finer detail of the CK3 one.
   [[nodiscard]] std::vector<std::string> GroupsFor(const ck3::Culture& ck3_culture) const;
   // Those of every link: EU5's Irish are both Celtic and Hibernian.
   [[nodiscard]] std::vector<std::string> AllGroupsFor(const ck3::Culture& ck3_culture) const;
   // The EU5 cultures that would be the CK3 culture of this name, whether EU5 has them or not.
   [[nodiscard]] std::vector<std::string> CandidatesFor(const std::string& ck3_name) const;
   // The name a CK3 culture goes by in EU5's key style: its template's, or for a dynamic one its own.
   [[nodiscard]] static std::string NameOf(const ck3::Culture& ck3_culture);
   [[nodiscard]] std::optional<std::string> LanguageFor(const ck3::Culture& ck3_culture) const;
   // The language and groups EU5 gives a CK3 culture, or would: those of its own version of it, else
   // of the one that would be generated.
   [[nodiscard]] CultureDefinition ProfileOf(const ck3::Culture& ck3_culture) const;

   const GameDefinitions* game_definitions_ = nullptr;
   const mappers::CultureGroupMapper* culture_group_mapper_ = nullptr;
   const mappers::LanguageMapper* language_mapper_ = nullptr;
   const mappers::CultureMapper* culture_mapper_ = nullptr;

   // A language spoken by some existing EU5 culture in a group, for generated cultures whose own
   // language is unmapped.
   std::map<std::string, std::string> group_language_;

   std::map<std::string, std::string> resolved_;
   std::map<std::string, CultureDefinition> generated_cultures_;
   std::set<std::string> used_cultures_;
   std::set<std::string> unresolved_;
   // EU5 culture to the CK3 culture of the same name.
   std::map<std::string, std::string> ck3_counterparts_;
   // The profile of each of CK3's own cultures, by name.
   std::map<std::string, CultureDefinition> ck3_profiles_;
};


// What a generated culture is called in one of EU5's languages: CK3's own name for it in that
// language where CK3 has one, then in English, then the name the campaign gave it, then its key.
[[nodiscard]] std::string CultureDisplayName(const std::string& key,
    const CultureDefinition& definition,
    const commonItems::LocalizationDatabase& ck3_names,
    const std::string& language);
}  // namespace eu5

#endif  // EU5_CULTURE_RESOLVER_H
