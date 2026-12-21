#ifndef EU5_COUNTRY_H
#define EU5_COUNTRY_H

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "Date.h"
#include "external/commonItems/Localization/LocalizationDatabase.h"

namespace ck3
{
class Character;
class Faith;
class Realm;
}  // namespace ck3

namespace eu5
{

// CK3 names come out of the melt with escapes. A codepoint is written as an underscore followed by
// four hex digits (Cui_6F3C is Cui + U+6F3C), which this restores. Characters the melt could not
// represent leave a bare underscore behind instead - E_thelred for AEthelred, SigfriT_ for
// Sigfrid - and those are unrecoverable, so the underscore is dropped and the stranded capital
// lowercased to keep the name readable. Only uppercase escapes that make a real character count,
// and an underscore joining two words - Domnall_Dabaill - is the space between them.
[[nodiscard]] std::string CleanCK3Name(const std::string& name);

// The localisation key a character's cleaned first name is written under. Shared by everyone of the
// same name, so each is localised once.
[[nodiscard]] std::string CharacterNameKey(const std::string& clean_name);

// The localisation key for a CK3 nickname - nick_the_great, which the save rendered as "the Great" -
// built from the rendered text, since a few CK3 nicknames read differently for each character ("the
// Irish" from nick_the_own_culture). Empty for a character without one.
[[nodiscard]] std::string NicknameKey(const std::string& nickname, const std::string& nickname_text);

// A nickname's text in one language: CK3's own where it is plain text, else what the save rendered
// for the character. Most of CK3's non-English nicknames are scripted by gender or culture, which EU5
// can't evaluate. A nickname that only points at another - "$nick_the_bald$" - is followed.
[[nodiscard]] std::string NicknameText(const std::string& nickname,
    const std::string& nickname_text,
    const commonItems::LocalizationDatabase& ck3_nicknames,
    const std::string& language);

// The CK3 tags to look a faith up by in religion_map, nearest first. CK3 1.20 divides faiths into
// rites, which is what counties and characters belong to: many rites carry the name their faith had
// before, some add _rite to it, and the rest go by the faith they belong to - whose name may end in
// _faith where the old one did not - and then by its other rites, its main one first.
[[nodiscard]] std::vector<std::string> FaithTagsToTry(const ck3::Faith& faith);

// The EU5 government type - monarchy, republic, theocracy, tribe or steppe_horde - for a CK3
// government such as feudal_government. CK3 has many more; each goes to the nearest of EU5's.
[[nodiscard]] std::string GovernmentTypeFor(const std::string& ck3_government);

// How many people a country holds of each religion, or of each culture.
using PopulationShares = std::map<std::string, double>;

// The religion a country follows. It is its ruler's, as the realm's was in CK3: an Orthodox emperor
// who conquered China rules an Orthodox empire, however many of his subjects are Buddhist, and a
// Norse king of York is no Catholic because York is. Only a ruler whose faith EU5 has no religion
// for leaves it to the people, whose largest it then is. Nothing for such a country without people.
[[nodiscard]] std::optional<std::string> ChooseStateReligion(const std::optional<std::string>& rulers_religion,
    const PopulationShares& population);

// The country's primary culture, on the same principle. CK3's cultures are broader than EU5's, so
// where some of the country's people are of the ruler's, it is the largest of EU5's cultures among
// those: a French duke in Burgundy is Burgundian. With none of them it is the ruler's own all the
// same, as EU5 itself has French princes over the Greeks of Achaea and Catalan dukes over those of
// Athens. Only a culture EU5 has no place for, and so an empty one, leaves it to the people.
[[nodiscard]] std::optional<std::string> ChoosePrimaryCulture(const std::string& rulers_culture,
    const PopulationShares& rulers_people,
    const PopulationShares& population);

// A country's starting treasury from its CK3 ruler's gold. The two games count money on much the same
// scale at their starts, so it carries over as it is, held within the range EU5's own start data uses -
// from -500, a country deep in debt, to 2500 - so a late campaign's hoard doesn't break the economy.
[[nodiscard]] int StartingGoldFor(double ck3_gold);

// An EU5 ability - adm, dip or mil, 0 to 100 - from the CK3 skill it corresponds to: stewardship,
// diplomacy, martial. The save holds base skills, which among CK3's landed characters average 5 with
// a spread of about 3; EU5's own characters average about 46 with a spread of about 20. The scale
// lines the two up, so an average CK3 ruler is an average EU5 one and a 14 is as good as EU5 gets.
[[nodiscard]] int AbilityFromSkill(int ck3_skill);

// How a CK3 title is named. EU5 puts a country's rank into its full name itself, so one whose CK3 name
// has it already would be the Arabian Empire Empire.
enum class TitleNaming
{
   kPlain,   // after its land alone, as nearly all are: Egypt
   kEmpire,  // after its land and its rank: the Arabian Empire
   kPeople   // after its people and its rank, the people being its adjective: the Kirghiz Khanate
};
[[nodiscard]] TitleNaming TitleNamingOf(const std::string& title_key);

// Someone from the ruler's family converted alongside them. Parents and spouse are EU5 character
// IDs, set only where that person is converted too.
struct FamilyMember
{
   std::string id;
   std::shared_ptr<ck3::Character> character;
   std::string father;
   std::string mother;
   std::string spouse;
};

// A ruler of the country before the present one, from its primary title's history. Character is set
// where the country writes them itself; otherwise id is someone converted elsewhere.
struct PastRuler
{
   std::string id;
   std::shared_ptr<ck3::Character> character;
   date start;
   date end;
   int regnal_number = 0;
};

// An EU5 country converted from one independent CK3 realm. Locations are EU5 location names, the
// keys 10_countries.txt is written in.
class Country
{
  public:
   Country(std::string tag, std::shared_ptr<ck3::Realm> source_realm);

   [[nodiscard]] const auto& GetTag() const { return tag_; }
   [[nodiscard]] const auto& GetSourceRealm() const { return source_realm_; }
   // What the country is called: what its realm was in CK3, unless it was given a name without its rank.
   [[nodiscard]] std::string GetName() const;
   // Whether EU5's own name for the tag serves, in each of EU5's languages.
   [[nodiscard]] auto KeepsEU5Name() const { return keeps_eu5_name_; }
   [[nodiscard]] const auto& GetCapitalLocation() const { return capital_location_; }
   [[nodiscard]] const auto& GetLocations() const { return locations_; }
   [[nodiscard]] const auto& GetReligion() const { return religion_; }
   // The school of its ruler's rite; nothing where EU5's default for the religion stands.
   [[nodiscard]] const auto& GetReligiousSchool() const { return religious_school_; }
   [[nodiscard]] const auto& GetCulture() const { return culture_; }
   // True when EU5 has no definition for this tag and the converter must write one.
   [[nodiscard]] auto NeedsDefinition() const { return needs_definition_; }
   // EU5 rejects a vassal that outranks its liege, so rank is decided once the liege is known.
   [[nodiscard]] const auto& GetRank() const { return rank_; }
   [[nodiscard]] auto GetTechnologyLevel() const { return technology_level_; }
   // The EU5 language the CK3 ruler's court spoke, where CK3 kept one and EU5 has it.
   [[nodiscard]] const auto& GetCourtLanguage() const { return court_language_; }
   [[nodiscard]] const auto& GetLiegeTag() const { return liege_tag_; }
   // Whether settled countries pay it tribute, which takes a government reform in EU5.
   [[nodiscard]] auto TakesTribute() const { return takes_tribute_; }
   [[nodiscard]] const auto& GetFamily() const { return family_; }
   // The realm whose ruler also rules this one, a crown held in personal union. Null for the rest.
   [[nodiscard]] const auto& GetUnionWith() const { return union_with_; }
   // Whether its ruler is another country's, which writes them.
   [[nodiscard]] auto IsInUnion() const { return !union_ruler_id_.empty(); }
   // Land of its de jure titles that another realm holds, which EU5 calls its cores conquered by others.
   [[nodiscard]] const auto& GetDeJureCores() const { return de_jure_cores_; }
   // Its earlier rulers, oldest first, as far as EU5 can be told of them.
   [[nodiscard]] const auto& GetPastRulers() const { return past_rulers_; }
   // The present ruler's regnal number; 0 where the country doesn't number its rulers.
   [[nodiscard]] auto GetRegnalNumber() const { return regnal_number_; }
   // The highest number given to each name, by its localisation key, so the next ruler of a name
   // counts on from it.
   [[nodiscard]] const auto& GetRegnalNumbers() const { return regnal_numbers_; }
   // Those names themselves, by the same keys: some belong only to rulers too long ago to be written.
   [[nodiscard]] const auto& GetRegnalNames() const { return regnal_names_; }
   // Empty when the heir isn't converted.
   [[nodiscard]] const auto& GetHeirId() const { return heir_id_; }
   // Whether nobody lives on its land in EU5, as on Madeira and the highest plains of Tibet.
   [[nodiscard]] auto IsUninhabited() const { return uninhabited_; }
   // Whether none of its people share its ruler's faith, or none their culture.
   [[nodiscard]] auto RulesStrangers() const { return rules_strangers_; }
   // Whether the country makes it into the mod at all. One with no land is left out, and so is one
   // without people, of which EU5 starts none, and one needing a definition that lacks the culture or
   // religion a definition requires, since EU5 would reject it. Anything else that names a country
   // must check this, or it names one EU5 lacks.
   [[nodiscard]] bool IsWritten() const
   {
      return !locations_.empty() && !uninhabited_ &&
             (!needs_definition_ || (culture_.has_value() && religion_.has_value()));
   }

   // A ruler can only be written when the realm has a holder and EU5 will accept their culture and
   // religion, since a character naming something EU5 does not define is rejected.
   [[nodiscard]] bool HasRuler() const;
   // Stable per country, so 10_characters and 10_countries agree.
   [[nodiscard]] std::string GetRulerId() const;
   [[nodiscard]] std::string GetRulerName() const;
   // The localisation key the ruler's name is written under.
   [[nodiscard]] std::string GetRulerNameKey() const;

   void SetName(std::string name) { name_ = std::move(name); }
   void SetKeepsEU5Name(bool keeps_eu5_name) { keeps_eu5_name_ = keeps_eu5_name; }
   void SetCapitalLocation(std::string location) { capital_location_ = std::move(location); }
   void ClearCapitalLocation() { capital_location_.reset(); }
   void SetReligion(std::string religion) { religion_ = std::move(religion); }
   void SetReligiousSchool(std::string school) { religious_school_ = std::move(school); }
   void SetCulture(std::string culture) { culture_ = std::move(culture); }
   void SetNeedsDefinition(bool needs_definition) { needs_definition_ = needs_definition; }
   void SetUninhabited(bool uninhabited) { uninhabited_ = uninhabited; }
   void SetRulesStrangers(bool rules_strangers) { rules_strangers_ = rules_strangers; }
   void SetTechnologyLevel(int level) { technology_level_ = level; }
   void SetCourtLanguage(std::string language) { court_language_ = std::move(language); }
   void SetRank(std::string rank) { rank_ = std::move(rank); }
   void SetLiegeTag(std::string liege_tag) { liege_tag_ = std::move(liege_tag); }
   void SetTakesTribute(bool takes_tribute) { takes_tribute_ = takes_tribute; }
   void AddFamilyMember(FamilyMember member) { family_.push_back(std::move(member)); }
   void SetHeirId(std::string heir_id) { heir_id_ = std::move(heir_id); }
   void SetUnionWith(std::shared_ptr<ck3::Realm> realm) { union_with_ = std::move(realm); }
   void SetUnionRulerId(std::string ruler_id) { union_ruler_id_ = std::move(ruler_id); }
   void SetDeJureCores(std::vector<std::string> cores) { de_jure_cores_ = std::move(cores); }
   void AddPastRuler(PastRuler ruler) { past_rulers_.push_back(std::move(ruler)); }
   void SetRegnalNumber(int number) { regnal_number_ = number; }
   void SetRegnalNumbers(std::map<std::string, int> numbers) { regnal_numbers_ = std::move(numbers); }
   void SetRegnalNames(std::map<std::string, std::string> names) { regnal_names_ = std::move(names); }
   void AddLocation(std::string location) { locations_.emplace_back(std::move(location)); }

  private:
   std::string tag_;
   std::shared_ptr<ck3::Realm> source_realm_;

   std::string name_;
   bool keeps_eu5_name_ = false;
   std::optional<std::string> capital_location_;
   std::optional<std::string> religion_;
   std::optional<std::string> religious_school_;
   std::optional<std::string> culture_;
   bool needs_definition_ = false;
   bool uninhabited_ = false;
   bool rules_strangers_ = false;
   std::string rank_ = "rank_county";
   int technology_level_ = 3;
   std::optional<std::string> court_language_;
   std::string liege_tag_;
   bool takes_tribute_ = false;
   std::vector<FamilyMember> family_;
   std::string heir_id_;
   std::vector<PastRuler> past_rulers_;
   std::vector<std::string> de_jure_cores_;
   std::shared_ptr<ck3::Realm> union_with_;
   std::string union_ruler_id_;
   int regnal_number_ = 0;
   std::map<std::string, int> regnal_numbers_;
   std::map<std::string, std::string> regnal_names_;
   std::vector<std::string> locations_;
};

}  // namespace eu5

#endif  // EU5_COUNTRY_H
