#ifndef OUT_VANILLA_START_FILE_H
#define OUT_VANILLA_START_FILE_H

#include <filesystem>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "src/eu5_world/eu5_building_types.hpp"
#include "src/eu5_world/eu5_vanilla_characters.hpp"
#include "src/eu5_world/eu5_vanilla_countries.hpp"
#include "src/eu5_world/eu5_world.hpp"
#include "src/output/out_file_classes/output_file.hpp"

namespace out
{

// Walks the entries of one of EU5's own start files - anything beginning entry_depth braces in - and
// replaces each with what transform returns for it, dropping it when that is empty. Everything
// outside the entries is kept as it is.
[[nodiscard]] std::string TransformEntries(const std::string& contents,
    int entry_depth,
    const std::function<std::optional<std::string>(const std::string& entry)>& transform);

// One of EU5's start files with entries added at the end of its section of that name - unit_manager in
// 27_armies, say - or in a new one where it has none. Of several with the name, the last takes them.
//
// EU5 reads each section for its own kind of entry and passes over anything else. Added simply before
// the file's last brace, every converted army once ended up among the sieges, and none reached the game.
[[nodiscard]] std::string AddToSection(const std::string& contents,
    const std::string& section,
    const std::string& entries);

// Keeps the entries of one of EU5's own start files that concern only the given countries.
//
// The file is copied line by line; an entry is anything that begins at entry_depth braces in, and
// is kept only if every country tag it names - a three letter uppercase token - is allowed, and it is
// not about a place among the taken locations, like a siege of one. Comments are ignored when looking
// for tags. Everything outside the entries is kept as it is.
[[nodiscard]] std::string KeepEntriesAbout(const std::string& contents,
    int entry_depth,
    const std::set<std::string>& allowed_tags,
    const std::set<std::string>& taken_locations = {});

// Every country tag - three letter uppercase token - named outside comments.
[[nodiscard]] std::set<std::string> TagsNamedIn(const std::string& text);

// The text with every mention of a character the mod doesn't define taken out: lines naming one as
// character = X - a saint, a pope's ruler term - or as a religious order's head_character go, and an
// artist = X is dropped from its work of art, which stays. EU5's own history names people who never
// lived in a world converted from CK3.
[[nodiscard]] std::string WithoutMissingCharacters(const std::string& text, const std::set<std::string>& characters);

// The ids of the vanilla characters the mod keeps: those the vanilla countries kept on land CK3
// doesn't cover need. See VanillaCharacters::KeptFor.
[[nodiscard]] std::set<std::string> KeptVanillaCharacters(const eu5::VanillaCharacters& vanilla_characters,
    const std::vector<const eu5::VanillaCountry*>& kept_countries);

// Who holds what in the converted world, for handing EU5's own buildings to their new owners.
struct BuildingOwnership
{
   // Location to the country holding it in 1337, and in the converted world.
   std::map<std::string, std::string> vanilla_owners;
   std::map<std::string, std::string> current_owners;
   // The vanilla countries kept as they are.
   std::set<std::string> kept_tags;
   // By the converted countries' tags: their religions and the groups those are in, their governments,
   // the government reforms they start with and their capitals.
   std::map<std::string, std::string> religions;
   std::map<std::string, std::string> religion_groups;
   std::map<std::string, std::string> governments;
   std::map<std::string, std::set<std::string>> reforms;
   std::map<std::string, std::string> capitals;
   // Where EU5 lets each type of building stand.
   eu5::BuildingTypes building_types;
};

// One of EU5's building entries - castle = { tag = SWE level = 1 location = stockholm } - fitted to the
// converted world. A building is the land's, so it passes to whoever holds its location now, whoever
// EU5 names. One that countries build in each other's land, like a Hanseatic kontor, describes a
// relationship that doesn't carry over, so it stays only where both sides are kept vanilla countries.
// What the new owner can't have goes: a royal court outside its capital, a republic's assembly in a
// kingdom, a cardinal's seat where it isn't Catholic. Entries naming no owner are kept as they are.
// Empty when it goes.
[[nodiscard]] std::optional<std::string> FitBuilding(const std::string& entry, const BuildingOwnership& ownership);

// Writes one of EU5's start files - wars, rivals, opinions, armies, AI personalities - keeping only
// what concerns the vanilla countries the conversion keeps on land CK3 doesn't cover.
//
// Left as they are, these carry EU5's 1337 into the converted world: a converted country that
// happens to share a tag with a vanilla one would start in a vanilla war, hate a vanilla rival, and
// march armies led by characters who no longer exist. The converted countries' own relations come
// from CK3 instead.
class VanillaStartFile: public OutputFile
{
  public:
   VanillaStartFile(const std::string& name,
       FileWriter& file_writer,
       const eu5::EU5World& eu5_world,
       const eu5::VanillaCountries& vanilla_countries,
       std::filesystem::path eu5_directory,
       int entry_depth,
       std::function<std::string(const std::string& kept)> complete = {});

   void Create(const std::filesystem::path& folder_path) override;

  private:
   const eu5::EU5World& eu5_world_;
   const eu5::VanillaCountries& vanilla_countries_;
   std::filesystem::path eu5_directory_;
   int entry_depth_;
   // Adds the converted world's own entries to what is kept of EU5's.
   std::function<std::string(const std::string& kept)> complete_;
};

// The buildings CK3 holdings had, as entries of EU5's building_manager, leaving out any the location
// already has in EU5's own start (existing) - and stockades where there is a castle.
//
// A country only keeps as many forts as its fort limit (fort_limits, by tag; with none given, nothing
// is capped) leaves room for beside the ones EU5 already gives it - a castle counting one, a stockade
// half - castles first. CK3 realms are walled far more densely than EU5 allows, and a country over its
// limit pays for it in defensiveness from the first day.
[[nodiscard]] std::string WriteConvertedBuildings(const std::vector<eu5::ConvertedBuilding>& buildings,
    const std::string& existing,
    const std::map<std::string, double>& fort_limits = {});

// Entries for EU5's work_of_art_manager: the CK3 artifacts kept as works of art.
[[nodiscard]] std::string WriteWorksOfArt(const std::vector<eu5::ConvertedWorkOfArt>& works);

// About what EU5 will make a country's fort limit: one, another for every ten locations, and one more
// for a kingdom or two for an empire. Cities and advances add a little more on top.
[[nodiscard]] double FortLimitFor(std::size_t locations, const std::string& rank);

// EU5's own buildings without the forts that would take a country over its fort limit (by tag; one
// without a limit here keeps all of them). A small realm on the Teutonic Order's land can't keep nine
// castles: the one in its capital stays first, then castles before stockades.
[[nodiscard]] std::string WithinFortLimits(const std::string& contents,
    const std::map<std::string, double>& fort_limits,
    const std::map<std::string, std::string>& capitals);

// Writes one of EU5's start files about places - buildings in 07_cities_and_buildings, cardinals'
// seats and saints in 13_religion, works of art in 11_art, the orders of 04_religious_orders - fitted
// to the converted world: each building passes to whoever holds its location now (see FitBuilding),
// and characters who no longer exist are taken out (see WithoutMissingCharacters).
class VanillaLocationsFile: public OutputFile
{
  public:
   VanillaLocationsFile(const std::string& name,
       FileWriter& file_writer,
       const eu5::EU5World& eu5_world,
       const eu5::VanillaCountries& vanilla_countries,
       const eu5::VanillaCharacters& vanilla_characters,
       std::filesystem::path eu5_directory,
       std::function<std::string(const std::string& fitted)> complete = {});

   void Create(const std::filesystem::path& folder_path) override;

  private:
   const eu5::EU5World& eu5_world_;
   const eu5::VanillaCountries& vanilla_countries_;
   const eu5::VanillaCharacters& vanilla_characters_;
   // Adds the converted world's own entries to EU5's once those are fitted.
   std::function<std::string(const std::string& fitted)> complete_;
   std::filesystem::path eu5_directory_;
};

}  // namespace out

#endif  // OUT_VANILLA_START_FILE_H
