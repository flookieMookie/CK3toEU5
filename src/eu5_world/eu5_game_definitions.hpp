#ifndef EU5_GAME_DEFINITIONS_H
#define EU5_GAME_DEFINITIONS_H

#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "src/eu5_world/eu5_text_keys.hpp"

namespace eu5
{

// An EU5 culture as the game itself defines it. A definition carries a good deal more, but the
// language and the groups are what decides whether a CK3 culture and an EU5 one are the same
// people described at different resolutions.
struct CultureDefinition
{
   std::string language;
   std::vector<std::string> groups;
   // Only for cultures the converter generates: the CK3 culture they came from, so they can be
   // given CK3's name for it. The template is set for CK3's own cultures, the name for a
   // campaign's hybrid and divergent ones.
   std::string ck3_template;
   std::string ck3_name;
   // The graphical culture tags - indian_gfx and the like - that give the culture's people their
   // portraits and units. A generated culture takes those of its nearest EU5 relative.
   std::vector<std::string> gfx_tags;
};

// What EU5 actually defines: country tags, cultures and religions, scraped from the install.
//
// The configurables carry a lot of EU4 era names that EU5 renamed or never had - the Ottomans are
// TUR rather than OTT, Shia is shia rather than shiite - and writing one into the output makes EU5
// reject the block it appears in. A rejected block near the top of 10_countries.txt takes the rest
// of the file with it, silently, so everything the converter emits is checked against this first.
class GameDefinitions
{
  public:
   GameDefinitions() = default;
   explicit GameDefinitions(const std::filesystem::path& eu5_directory);

   [[nodiscard]] bool HasTag(const std::string& tag) const { return tags_.contains(tag); }
   [[nodiscard]] bool HasCulture(const std::string& culture) const { return cultures_.contains(culture); }
   [[nodiscard]] bool HasReligion(const std::string& religion) const { return religions_.contains(religion); }
   [[nodiscard]] bool HasLanguage(const std::string& language) const { return languages_.contains(language); }
   [[nodiscard]] bool HasCultureGroup(const std::string& group) const { return culture_groups_.contains(group); }

   // One of the dynasties EU5 starts with, from 04_dynasties.txt.
   [[nodiscard]] bool HasDynasty(const std::string& dynasty) const { return dynasties_.contains(dynasty); }

   [[nodiscard]] const auto& GetTags() const { return tags_; }
   [[nodiscard]] const auto& GetCultures() const { return cultures_; }
   [[nodiscard]] const auto& GetReligions() const { return religions_; }
   // A religion's whole definition, key = { ... }, as EU5 writes it; empty if it has none.
   [[nodiscard]] std::string GetReligionBlock(const std::string& religion) const;
   // Whether a religion's countries choose a school within it, as Islam's do.
   [[nodiscard]] bool ReligionHasSchools(const std::string& religion) const;
   // For tests, and for religions a conversion adds.
   void AddReligionBlock(const std::string& religion, const std::string& block)
   {
      religions_.insert(religion);
      religion_blocks_[religion] = block;
   }
   // The languages and dialects EU5's cultures speak. Where a language has dialects they speak those.
   [[nodiscard]] const auto& GetLanguages() const { return languages_; }
   // A language's dialects, the default one first where EU5 names one; empty for a language without any.
   [[nodiscard]] std::vector<std::string> GetDialects(const std::string& language) const;
   [[nodiscard]] bool HasDefaultDialect(const std::string& language) const
   {
      return languages_with_default_dialect_.contains(language);
   }
   [[nodiscard]] const auto& GetCultureGroups() const { return culture_groups_; }
   [[nodiscard]] const auto& GetCultureDefinitions() const { return culture_definitions_; }

   // The keys of its texts, which the mod's own have to stay clear of.
   [[nodiscard]] const auto& GetTextKeys() const { return text_keys_; }

   // Null when EU5 does not define this culture.
   [[nodiscard]] const CultureDefinition* GetCultureDefinition(const std::string& culture) const;

   // False when the EU5 install could not be read, in which case nothing can be validated.
   [[nodiscard]] bool IsLoaded() const { return !tags_.empty(); }

  private:
   // Collects the top level keys of every .txt in the folder.
   void LoadKeys(const std::filesystem::path& folder, std::set<std::string>& target, const std::string& pattern);
   // Culture definitions need their contents as well as their names.
   void LoadCultures(const std::filesystem::path& folder);
   void LoadReligionBlocks(const std::filesystem::path& folder);
   void LoadDialects(const std::filesystem::path& folder);
   void LoadDynasties(const std::filesystem::path& file_path);

   std::set<std::string> tags_;
   std::set<std::string> cultures_;
   std::set<std::string> religions_;
   std::map<std::string, std::string> religion_blocks_;
   std::set<std::string> languages_;
   std::set<std::string> dynasties_;
   std::map<std::string, std::vector<std::string>> dialects_;
   std::set<std::string> languages_with_default_dialect_;
   std::set<std::string> culture_groups_;
   std::map<std::string, CultureDefinition> culture_definitions_;
   TextKeys text_keys_;
};

}  // namespace eu5

#endif  // EU5_GAME_DEFINITIONS_H
