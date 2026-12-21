#ifndef EU5_WORLD_H
#define EU5_WORLD_H

#include <Date.h>

#include <array>
#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "eu5_country.hpp"
#include "eu5_culture_resolver.hpp"
#include "eu5_empire.hpp"
#include "eu5_game_definitions.hpp"
#include "eu5_location_data.hpp"
#include "eu5_ruler_traits.hpp"
#include "src/ck3_world/coats_of_arms/coats_of_arms.hpp"
#include "src/ck3_world/titles/title.hpp"

namespace ck3
{
class CK3World;
class Character;
class Culture;
class Faith;
class House;
class Realm;
class Title;
class VassalContracts;
class Relations;
class Opinions;
class Artifacts;
class Wars;
}  // namespace ck3

namespace mappers
{
class Mappers;
class RegionalCultureMapper;
}  // namespace mappers

namespace eu5
{
class VanillaCountries;
class MapAreas;

// Which CK3 vassals become EU5 countries of their own - subjects of their liege - rather than land
// of their liege's country.
struct VassalOptions
{
   // The lowest rank of vassal ruler that does. Kings by default, so a great realm stays one great
   // country; dukes; or counts, which is every vassal there is.
   ck3::Level smallest = ck3::Level::kKingdom;
   // The realms that applies in, by the key of their primary title. Empty means all of them; with
   // some named, the others keep only their vassal kings.
   std::set<std::string> realms;
   // Whether the Holy Roman Empire becomes EU5's, with everyone under the emperor one of its princes
   // whatever the above, or one country like any other realm.
   bool imperial_princes = true;
   // The CK3 title whose realm that is: the Holy Roman Empire's own, or another the player chose.
   std::string imperial_title = "e_hre";
   // The other empires whose vassals all go free, by the key of their primary title, or every one.
   std::set<std::string> shattered_empires;
   bool shatter_all_empires = false;
   // Whether an empire that is divided is divided down to its dukes, or its kings keep theirs.
   bool shatter_to_dukes = false;
   // Who holds the Mandate of Heaven: "biggest", whoever holds China in CK3 or else the most of it;
   // "hegemon", only who holds China; or "none".
   std::string celestial = "biggest";
   // Whether countries hold cores on the land of their de jure titles that others hold.
   bool de_jure_cores = true;
   // Whether CK3's tribal confederations stay EU5's, or their members go their own way.
   bool confederations = true;
   // Whether every country knows the regions of its own land, as CK3's rulers did, or only what
   // EU5's 1337 owner of its capital knew and the areas it holds.
   bool ck3_discovery = true;
   // Whether land the CK3 save developed beyond ordinary gets a development bonus, or EU5's own
   // development stands everywhere.
   bool ck3_development = true;
   // Whether the people keep the cultures and faiths EU5 gives them in 1337, with only rulers
   // keeping CK3's.
   bool vanilla_cultures = false;
   // EU5's map, to place each location by.
   const MapAreas* map_areas = nullptr;
   // For cultures split by where they live: the rules.
   // Null for one EU5 culture per CK3 culture, the default.
   const mappers::RegionalCultureMapper* regional_cultures = nullptr;
};

// A CK3 tribal confederation that stays one in EU5: its members by tag, its leader among them.
struct ConvertedConfederation
{
   std::string leader;
   std::vector<std::string> members;
};

// An independent CK3 realm as the launcher lists it, for the player to choose whose vassals to keep.
struct RealmSummary
{
   std::string key;  // its primary title - e_hre
   std::string name;
   ck3::Level tier = ck3::Level::kCounty;
   int counties = 0;
   // Its vassal rulers, by the highest title each holds.
   int kings = 0;
   int dukes = 0;
   int counts = 0;
};

// A CK3 vassal relationship, written out as an EU5 subject.
// A CK3 faith EU5 has no religion for - one the campaign made, or a heresy EU5 lacks - written as an
// EU5 religion of its own, modelled on the one it is nearest to.
struct CustomReligion
{
   std::string key;
   std::string base;        // the EU5 religion it grew from
   std::string base_block;  // that religion's own definition, which this one's is made from
   std::string ck3_tag;     // for CK3's own name for it, in every language it has one
   std::string name;        // as the save has it, in the language the game was played in
   std::string adjective;
   std::string description;
   std::optional<std::array<int, 3>> color;
   std::string pluralism;                 // pluralistic, righteous or fundamentalist, from its doctrine
   std::optional<bool> venerates_saints;  // whether CK3 permits its saints; nothing if it never says
};

struct Dependency
{
   std::string liege_tag;
   std::string vassal_tag;
   // vassal for CK3 vassalage, tributary for CK3 tributaries.
   std::string subject_type = "vassal";
};

// A country's part in a converted war, as EU5 asks it to join: the leader as Instigator or Target,
// the rest called in by a country already in it - its liege as Subject, the leader as an ally.
struct WarParticipant
{
   std::string tag;
   std::string reason;  // Instigator, Target, Subject or Scripted
   std::string caller;  // empty for the leaders
};

// A CK3 war between rulers who both became independent countries, fought in EU5 over one location
// of the land at stake.
struct ConvertedWar
{
   std::string name_key;  // localisation key for the CK3 name, or empty if the save gave none
   std::string name;
   date start_date = date("1.1.1");
   std::string target_location;
   std::vector<WarParticipant> attackers;
   std::vector<WarParticipant> defenders;
};

// A CK3 truce between rulers who both became independent countries, with the months it still has
// to run from EU5's start.
struct ConvertedTruce
{
   std::string first_tag;
   std::string second_tag;
   int months = 0;
};

// A building a CK3 holding had, as the EU5 building standing in its place.
struct ConvertedBuilding
{
   std::string type;  // castle, stockade, market_village
   std::string location;
   std::string tag;
};

// A CK3 artifact as the EU5 work of art nearest it, kept in its owner's capital.
struct ConvertedWorkOfArt
{
   std::string type;  // weapon, regalia, treatise, chronicle, painting, icon, statue
   std::string location;
   int quality = 0;
   date creation_date = date("1337.1.1");
   std::string key;  // localisation key for the name CK3 gave it, and with _desc its description
   std::string name;
   std::string description;
};

// A CK3 house written as an EU5 dynasty. EU5's dynasty is the family name a character carries,
// which in CK3 is the house - Karling - rather than the wider dynasty.
struct ConvertedDynasty
{
   std::string id;
   std::shared_ptr<ck3::House> house;
   // An EU5 location, required for every dynasty: the capital of the first country it rules.
   std::string home;
   // One of EU5's own, which already has a name, a home and a coat of arms there.
   bool is_eu5s = false;
};

// Turns the independent CK3 realms into EU5 countries: a tag, a capital, and the EU5 locations the
// realm holds, walked down from its counties through their baronies.
class EU5World
{
  public:
   EU5World() = default;
   EU5World(const ck3::CK3World& ck3_world,
       const mappers::Mappers& mappers,
       const GameDefinitions& game_definitions,
       const LocationData& location_data,
       const VassalOptions& vassal_options = {});

   // The save's independent realms that have vassals at all, largest first.
   [[nodiscard]] static std::vector<RealmSummary> SummariseRealms(const ck3::CK3World& ck3_world);

   [[nodiscard]] const auto& GetCountries() const { return countries_; }
   [[nodiscard]] auto GetRealmsWithoutTag() const { return realms_without_tag_; }
   [[nodiscard]] auto GetCountiesWithoutBaronies() const { return counties_without_baronies_; }
   // The CK3 save's date, so converted rulers can be aged onto EU5's start date instead of being
   // born five centuries before the campaign begins.
   [[nodiscard]] const auto& GetConversionDate() const { return conversion_date_; }
   // CK3's trait names, indexed by the IDs its characters' traits carry.
   [[nodiscard]] const auto& GetCK3TraitNames() const { return ck3_trait_names_; }
   [[nodiscard]] const auto& GetLocationReligions() const { return location_religions_; }
   [[nodiscard]] const auto& GetLocationCultures() const { return location_cultures_; }
   [[nodiscard]] const auto& GetCultureResolver() const { return culture_resolver_; }
   [[nodiscard]] const auto& GetCustomReligions() const { return custom_religions_; }
   // The EU5 religion a religion of the conversion's own grew from; any other religion is its own base.
   [[nodiscard]] std::string BaseReligionOf(const std::string& religion) const;
   [[nodiscard]] const auto& GetDependencies() const { return dependencies_; }
   // EU5's Holy Roman Empire, in a world that has one.
   [[nodiscard]] const auto& GetEmpire() const { return empire_; }
   // EU5's Middle Kingdom, when someone holds the Mandate of Heaven.
   [[nodiscard]] const auto& GetMiddleKingdom() const { return middle_kingdom_; }
   [[nodiscard]] const auto& GetConfederations() const { return confederations_; }
   // Whether countries know the regions of their own land, or only what EU5's 1337 countries knew.
   [[nodiscard]] bool GetCK3Discovery() const { return ck3_discovery_; }
   // Every EU5 location any converted country holds.
   [[nodiscard]] std::set<std::string> GetConvertedLocations() const;
   // Each allied pair of independent countries, as tags, once.
   [[nodiscard]] const auto& GetAlliances() const { return alliances_; }
   [[nodiscard]] const auto& GetDynasties() const { return dynasties_; }
   [[nodiscard]] const auto& GetWars() const { return wars_; }
   [[nodiscard]] const auto& GetTruces() const { return truces_; }
   // Each country that rivals another, as EU5 sets one up: first rivals second.
   [[nodiscard]] const auto& GetRivals() const { return rivals_; }
   // Each country whose ruler was a friend, lover or soulmate of another's, first liking second.
   [[nodiscard]] const auto& GetGoodRelations() const { return good_relations_; }
   // Country tag to the regiments of its standing army, from its CK3 ruler's men-at-arms.
   [[nodiscard]] const auto& GetStandingArmies() const { return standing_armies_; }
   [[nodiscard]] const auto& GetBuildings() const { return buildings_; }
   [[nodiscard]] const auto& GetWorksOfArt() const { return works_of_art_; }
   // Country tag to the CK3 coat of arms it flies, for the tags the conversion invents.
   [[nodiscard]] const auto& GetFlags() const { return flags_; }
   // The arms of the player's house where it became a dynasty of EU5's own, whose arms they replace.
   [[nodiscard]] const auto& GetPlayersArms() const { return players_arms_; }
   // The keys of EU5's texts, which those of the conversion's own have to stay clear of.
   [[nodiscard]] const auto& GetTextKeys() const { return *text_keys_; }
   // The EU5 dynasty a converted character belongs to, or empty.
   [[nodiscard]] std::string DynastyIdOf(const ck3::Character& character) const;
   [[nodiscard]] const auto& GetDevelopmentBonuses() const { return development_bonuses_; }

   void LogReport() const;

   // Land EU5's 1337 countries held beyond CK3's reach goes to the converted country that inherited
   // most of the rest of theirs, so the edges of CK3's map aren't left without an owner.
   void InheritLandLeftBehind(const VanillaCountries& vanilla_countries);

  private:
   // CK3 tributaries rule their own land, so they are already countries; this makes them subjects. One
   // at war with its overlord has thrown the tribute off. The Holy Roman Emperor, if there is one, pays
   // none, and takes none from a ruler who outranks what is left to him.
   void AssignTributaries(const ck3::VassalContracts& contracts,
       const ck3::Wars& wars,
       const std::optional<long long>& emperor);
   // The Holy Roman Empire, once the countries of its emperor and princes are known, by CK3's ids.
   void AssignEmpire(const ck3::Title& crown, long long emperor, const std::set<long long>& princes);
   // Each subject in the form EU5 accepts at game start: Indian overlords hold samantas rather than
   // vassals, and those who take tribute from settled countries need a reform for it.
   void FitSubjectTypes(const GameDefinitions& game_definitions);
   // The countries that pay tribute, who unlike other subjects fight wars of their own.
   [[nodiscard]] std::set<std::string> GetTributaryTags() const;
   // Alliances between CK3 rulers who both became independent countries.
   void AssignAlliances(const ck3::Relations& relations);
   // Truces between CK3 rulers who both became independent countries, and aren't at war again.
   void AssignTruces(const ck3::Relations& relations);
   // CK3 rulers' rivals and nemeses as EU5 rivals, their friends and lovers as good relations.
   void AssignRivalsAndFriends(const ck3::Opinions& opinions);
   // Each converted ruler's living spouse, children and heir, as characters alongside them.
   void AssignFamilies(const ck3::CK3World& ck3_world);
   // The rulers before each country's present one, and the regnal numbers their names have reached.
   void AssignPastRulers(const ck3::CK3World& ck3_world);
   // CK3's tribal confederations whose tribes stay tribes in EU5.
   void AssignConfederations(const ck3::CK3World& ck3_world);
   void AddPastRuler(Country& country,
       const Reign& reign,
       const std::shared_ptr<ck3::Character>& holder,
       int regnal_number,
       const std::map<long long, std::string>& converted,
       std::set<long long>& written_dead);
   struct Context;
   // The houses of everyone converted, as EU5 dynasties.
   void AssignDynasties(const Context& context);
   // The artifacts of converted rulers and their families, as works of art in their capitals.
   void AssignWorksOfArt(const ck3::Artifacts& artifacts);
   // Arms from CK3 for the countries EU5 has no flag for.
   void AssignFlags(const ck3::CK3World& ck3_world);
   // The country each CK3 ruler became, among those written to the mod.
   [[nodiscard]] std::map<long long, std::shared_ptr<Country>> MapCountriesByRuler() const;
   // Vassals cannot outrank their liege, so ranks are settled after every country exists.
   void AssignRanks();
   // Carries CK3 development onto EU5 and derives a technology level from it.
   void AssignDevelopment();

   // The steps each CK3 ruler goes through on its way to becoming a country, in the order the
   // constructor runs them.
   // Every EU5 location under a CK3 title.
   [[nodiscard]] static std::vector<std::string> LocationsUnder(const std::string& title_key, const Context& context);
   // Cores on the land of a country's de jure titles that another realm holds.
   void AssignDeJureCores(const Context& context);
   // Gives the Mandate of Heaven to China's hegemon, or whoever holds the most of it.
   void AssignMandate(const Context& context, const VassalOptions& vassal_options);
   struct TagChoice
   {
      std::string tag;
      bool generated = false;
   };
   // Gives a country whose CK3 title has its rank in its name - the Arabian Empire - one without.
   static void NameCountry(Country& country,
       const ck3::Title& title,
       const TagChoice& tag_choice,
       const Context& context);
   // What a CK3 county carries onto every EU5 location made from it.
   struct CountyData
   {
      std::string religion;
      int development = -1;
      std::shared_ptr<ck3::Culture> culture;
   };
   struct PopulationWeights
   {
      std::map<std::string, double> culture;
      // Of those, the people who are of the ruler's CK3 culture.
      std::map<std::string, double> rulers_culture;
      std::map<std::string, double> religion;
   };

   // The fortifications and market villages of CK3 holdings, as the EU5 buildings nearest them.
   void AssignBuildings(const Context& context);
   // Active CK3 wars between independent countries, once every country and subject is known.
   void AssignWars(const Context& context);
   [[nodiscard]] static std::optional<std::string> ResolveCapitalLocation(const ck3::Realm& realm,
       const Context& context);
   [[nodiscard]] std::optional<TagChoice> ChooseTag(const ck3::Realm& realm,
       const std::optional<std::string>& capital_location,
       Context& context);
   void MarkForDefinition(Country& country, const TagChoice& tag_choice, const Context& context);
   // Returns the EU5 religion of the ruler's faith, where it has one.
   std::optional<std::string> AssignCapitalFaithAndCulture(Country& country,
       const ck3::Realm& realm,
       const std::optional<std::string>& capital_location,
       const Context& context);
   void AddCounty(Country& country, const ck3::Title& county, Context& context);
   [[nodiscard]] CountyData ReadCountyData(const ck3::Title& county, const Context& context);
   // The EU5 religion for a CK3 faith, falling back to its nearest mapped relative for the faiths a
   // campaign creates and the few religion_map misses.
   [[nodiscard]] std::optional<std::string> MapFaith(const ck3::Faith& faith, const Context& context);
   // The EU5 religion EU5 itself has for a faith: by name, by its faith and rites, or by a relative's.
   [[nodiscard]] std::optional<std::string> MapToExistingReligion(const ck3::Faith& faith, const Context& context);
   // The religion of the conversion's own a faith gets, if it is one that needs one.
   [[nodiscard]] std::optional<std::string> CustomReligionFor(const ck3::Faith& faith, const Context& context);
   [[nodiscard]] bool IsKnownReligion(const std::string& religion, const Context& context) const;
   void ClaimLocation(Country& country,
       const std::string& location,
       const CountyData& county_data,
       const Context& context);
   [[nodiscard]] PopulationWeights WeighPopulation(const Country& country,
       const std::shared_ptr<ck3::Culture>& rulers_culture,
       const Context& context) const;
   void AssignReligiousSchool(Country& country, const ck3::Realm& realm, const Context& context);
   // The capital, once the land is known: a place of the country's own, in its CK3 capital county if
   // it holds any there.
   void SettleCapital(Country& country, const ck3::Realm& realm, const Context& context);
   void AssignPopulationFaithAndCulture(Country& country,
       const ck3::Realm& realm,
       const std::optional<std::string>& rulers_religion,
       const Context& context);

   void LogLandReport() const;
   void LogTagReport() const;
   void LogFaithAndCultureReport() const;
   void LogCountryList() const;

   std::vector<std::shared_ptr<Country>> countries_;
   date conversion_date_ = date("1.1.1");
   std::vector<std::string> ck3_trait_names_;
   // EU5 location to the religion of the CK3 county it was converted from.
   std::map<std::string, std::string> location_religions_;
   // EU5 location to the culture converted from the CK3 county, where the two disagree.
   std::map<std::string, std::string> location_cultures_;
   // EU5 location to the CK3 culture of its county, which is that of most people there.
   std::map<std::string, std::shared_ptr<ck3::Culture>> county_cultures_;
   CultureResolver culture_resolver_;
   const TextKeys* text_keys_;
   std::vector<Dependency> dependencies_;
   std::optional<HolyRomanEmpire> empire_;
   std::optional<MiddleKingdom> middle_kingdom_;
   std::set<std::pair<std::string, std::string>> alliances_;
   std::vector<ConvertedWar> wars_;
   std::vector<ConvertedTruce> truces_;
   std::vector<std::pair<std::string, std::string>> rivals_;
   std::vector<std::pair<std::string, std::string>> good_relations_;
   std::map<std::string, int> standing_armies_;
   std::vector<ConvertedBuilding> buildings_;
   std::vector<ConvertedWorkOfArt> works_of_art_;
   int wars_skipped_ = 0;
   int samantas_ = 0;
   int settled_tributaries_ = 0;
   int tributaries_at_war_ = 0;
   int overlords_raised_to_subject_nations_ = 0;
   int raised_to_era_ = 0;
   int councillors_ = 0;
   int inherited_locations_ = 0;
   std::map<long long, ConvertedDynasty> dynasties_;
   std::map<std::string, ck3::CoatOfArms> flags_;
   std::map<std::string, ck3::CoatOfArms> players_arms_;
   // EU5 location to the CK3 development of the county it came from, and the bonus that becomes.
   std::map<std::string, int> location_development_;
   std::map<std::string, int> development_bonuses_;
   int development_baseline_ = 0;
   bool ck3_discovery_ = true;
   bool ck3_development_ = true;

   std::size_t realms_without_tag_ = 0;
   std::size_t counties_without_baronies_ = 0;
   std::size_t landless_counties_ = 0;
   std::map<std::string, CustomReligion> custom_religions_;
   std::map<const ck3::Faith*, std::string> custom_religion_of_faith_;  // empty: the faith needs none
   std::size_t religions_replaced_ = 0;
   std::size_t capitals_moved_ = 0;
   std::size_t capitals_moved_away_ = 0;
   std::size_t cultures_replaced_ = 0;
   std::size_t regional_cultures_ = 0;
   bool vanilla_cultures_ = false;
   const mappers::RegionalCultureMapper* regional_culture_mapper_ = nullptr;
   const MapAreas* map_areas_ = nullptr;
   // Countries whose ruler and people differ, and which of the two the country followed.
   std::size_t minority_faith_rulers_ = 0;
   std::size_t faiths_without_followers_ = 0;
   std::size_t minority_culture_rulers_ = 0;
   std::size_t cultures_without_people_ = 0;
   std::size_t realms_with_generated_tag_ = 0;
   std::size_t duplicate_tags_regenerated_ = 0;
   std::size_t vassals_demoted_ = 0;
   std::size_t tributaries_ = 0;
   std::size_t tributaries_skipped_ = 0;
   std::size_t family_members_ = 0;
   std::size_t heirs_ = 0;
   std::size_t past_rulers_ = 0;
   std::size_t de_jure_cores_ = 0;
   std::size_t personal_unions_ = 0;
   std::size_t house_coats_ = 0;
   std::vector<ConvertedConfederation> confederations_;
   std::size_t numbered_rulers_ = 0;
   // CK3 faiths with no religion of their own that took a relative's, by name.
   std::set<std::string> faiths_by_relative_;
   // CK3 faiths nothing maps, not even a relative, by name.
   std::set<std::string> unmapped_faiths_;
   std::set<std::string> undefined_tags_;
};

}  // namespace eu5

#endif  // EU5_WORLD_H
