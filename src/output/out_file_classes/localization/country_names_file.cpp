#include "country_names_file.hpp"

#include <external/commonItems/Log.h>

#include <algorithm>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "src/ck3_world/characters/character.hpp"
#include "src/ck3_world/dynasties/house.hpp"
#include "src/ck3_world/realms/realm.hpp"
#include "src/ck3_world/titles/title.hpp"
#include "src/eu5_world/eu5_country.hpp"
#include "src/output/out_file_classes/setup/government_reforms_file.hpp"
#include "src/output/out_file_classes/setup/religions_file.hpp"

namespace
{
// Paradox localisation files are UTF-8 with a byte order mark; the game will not read them without.
const std::string kByteOrderMark = "\xEF\xBB\xBF";

// CK3 names arrive with control characters around dynamic name segments, and a stray quote would
// end the localisation string early.
std::string Sanitize(const std::string& name)
{
   std::string clean;
   for (const char character: name)
   {
      // Control codes, and the backslashes the save escapes its quotes with.
      if (static_cast<unsigned char>(character) < 0x20 || character == '\\')
      {
         continue;
      }
      if (character == '"')
      {
         clean += '\'';
         continue;
      }
      clean += character;
   }
   return clean;
}

void WriteEntry(std::ostringstream& output, const std::string& key, const std::string& text)
{
   output << " " << key << ": \"" << Sanitize(text) << "\"\n";
}

// EU5 shows a country's adjective wherever it describes something as belonging to the country - its
// army, its people. CK3 keeps one for every title; where it doesn't, the name reads better than a
// raw key.
std::string AdjectiveFor(const ck3::Realm& realm, const std::string& name)
{
   const auto& primary_title = realm.GetPrimaryTitle();
   if (primary_title && !primary_title->GetAdjective().empty())
   {
      return eu5::CleanCK3Name(primary_title->GetAdjective());
   }
   return name;
}

// A house's name as CK3 shows it: what the campaign named it, else CK3's own name in this language,
// else its key without the dynn_ prefix every CK3 house key carries.
std::string DynastyName(const ck3::House& house,
    const commonItems::LocalizationDatabase& ck3_dynasty_names,
    const std::string& language)
{
   if (!house.GetLocalizedName().empty())
   {
      return eu5::CleanCK3Name(house.GetLocalizedName());
   }
   if (const auto block = ck3_dynasty_names.GetLocalizationBlock(house.GetName()); block.has_value())
   {
      // A few CK3 names are built from other keys, which EU5 would show raw.
      if (auto name = block->GetLocalization(language); !name.empty() && name.find_first_of("$[") == std::string::npos)
      {
         return name;
      }
   }
   auto name = house.GetName();
   if (name.starts_with("dynn_"))
   {
      name.erase(0, 5);
   }
   std::ranges::replace(name, '_', ' ');
   return name;
}
}  // namespace

namespace out
{

CountryNamesFile::CountryNamesFile(const std::string& name,
    FileWriter& file_writer,
    const eu5::EU5World& eu5_world,
    const commonItems::LocalizationDatabase& ck3_culture_names,
    const commonItems::LocalizationDatabase& ck3_dynasty_names,
    const commonItems::LocalizationDatabase& ck3_nicknames,
    const commonItems::LocalizationDatabase& ck3_religion_names,
    std::string language):
    OutputFile(name, file_writer),
    eu5_world_(eu5_world),
    ck3_culture_names_(ck3_culture_names),
    ck3_dynasty_names_(ck3_dynasty_names),
    ck3_nicknames_(ck3_nicknames),
    ck3_religion_names_(ck3_religion_names),
    language_(std::move(language))
{
}

void CountryNamesFile::Create(const std::filesystem::path& folder_path)
{
   Log(LogLevel::Info) << "\tCreating " << GetName();

   std::ostringstream output;
   output << kByteOrderMark << "l_" << language_ << ":\n";

   int written = 0;
   std::set<std::string> ruler_names;
   for (const auto& country: eu5_world_.GetCountries())
   {
      if (country->GetLocations().empty())
      {
         continue;
      }
      const auto name = country->GetName();
      if (Sanitize(name).empty())
      {
         continue;
      }
      if (!country->KeepsEU5Name())
      {
         WriteEntry(output, country->GetTag(), name);
         WriteEntry(output, country->GetTag() + "_ADJ", AdjectiveFor(*country->GetSourceRealm(), name));
         // EU5 puts an article before some of its countries' names, as in "the Rhine". Ours have none.
         if (const auto article = country->GetTag() + "_THE";
             !country->NeedsDefinition() && !eu5_world_.GetTextKeys().IsFree(article))
         {
            WriteEntry(output, article, "$empty_text$");
         }
         ++written;
      }

      // Ruler names are written as keys so the game shows them properly rather than a raw token.
      if (country->HasRuler())
      {
         const auto key = eu5_world_.GetTextKeys().Free(country->GetRulerNameKey());
         if (!key.empty() && ruler_names.insert(key).second)
         {
            WriteEntry(output, key, country->GetRulerName());
         }
      }
      for (const auto& member: country->GetFamily())
      {
         const auto member_name = eu5::CleanCK3Name(member.character->GetName());
         const auto key = eu5_world_.GetTextKeys().Free(eu5::CharacterNameKey(member_name));
         if (!key.empty() && ruler_names.insert(key).second)
         {
            WriteEntry(output, key, member_name);
         }
      }

      for (const auto& past: country->GetPastRulers())
      {
         if (!past.character)
         {
            continue;
         }
         const auto past_name = eu5::CleanCK3Name(past.character->GetName());
         const auto key = eu5_world_.GetTextKeys().Free(eu5::CharacterNameKey(past_name));
         if (!key.empty() && ruler_names.insert(key).second)
         {
            WriteEntry(output, key, past_name);
         }
      }

      // The names it numbers its rulers by, held by some too long ago to be written themselves.
      for (const auto& [regnal_key, regnal_name]: country->GetRegnalNames())
      {
         const auto key = eu5_world_.GetTextKeys().Free(regnal_key);
         if (!key.empty() && ruler_names.insert(key).second)
         {
            WriteEntry(output, key, regnal_name);
         }
      }

      // Nicknames, for the ruler, the family and the rulers before alike.
      std::vector<const ck3::Character*> people;
      if (const auto& holder = country->GetSourceRealm()->GetHolder(); country->HasRuler() && holder)
      {
         people.push_back(holder.get());
      }
      for (const auto& member: country->GetFamily())
      {
         people.push_back(member.character.get());
      }
      for (const auto& past: country->GetPastRulers())
      {
         if (past.character)
         {
            people.push_back(past.character.get());
         }
      }
      for (const auto* person: people)
      {
         const auto key =
             eu5_world_.GetTextKeys().Free(eu5::NicknameKey(person->GetNickname(), person->GetNicknameText()));
         if (!key.empty() && ruler_names.insert(key).second)
         {
            WriteEntry(output,
                key,
                eu5::NicknameText(person->GetNickname(), person->GetNicknameText(), ck3_nicknames_, language_));
         }
      }
   }

   for (const auto& [house_id, dynasty]: eu5_world_.GetDynasties())
   {
      if (dynasty.is_eu5s)
      {
         continue;
      }
      WriteEntry(output, dynasty.id, DynastyName(*dynasty.house, ck3_dynasty_names_, language_));
   }

   // CK3 wrote war and artifact names out in the player's language when it saved, so they read the
   // same everywhere.
   for (const auto& war: eu5_world_.GetWars())
   {
      if (!war.name_key.empty())
      {
         WriteEntry(output, war.name_key, war.name);
      }
   }
   for (const auto& work: eu5_world_.GetWorksOfArt())
   {
      WriteEntry(output, work.key, work.name);
      WriteEntry(output, work.key + "_desc", work.description);
   }

   const auto cultures = eu5_world_.GetCultureResolver().GetUsedGeneratedCultures();
   for (const auto& [key, definition]: cultures)
   {
      WriteEntry(output, key, eu5::CultureDisplayName(key, definition, ck3_culture_names_, language_));
   }

   for (const auto& [key, religion]: eu5_world_.GetCustomReligions())
   {
      const auto texts = CustomReligionTexts(religion, ck3_religion_names_, language_);
      WriteEntry(output, key, texts.name);
      WriteEntry(output, key + "_ADJ", texts.adjective);
      WriteEntry(output, key + "_desc", texts.description);
   }

   // What it does, in EU5's own words.
   WriteEntry(output, kTributeReform, TributeReformName(language_));
   WriteEntry(output, kTributeReform + "_desc", "$MODIFIER_TYPE_DESC_allow_tributary_subject$");

   Log(LogLevel::Info) << "\t<> Wrote " << written << " country names, " << cultures.size() << " culture names and "
                       << eu5_world_.GetCustomReligions().size() << " religion names in " << language_ << ".";
   UseFileWriter().CreateEmptyAndWrite(folder_path / GetName(), output.str());
}

}  // namespace out
