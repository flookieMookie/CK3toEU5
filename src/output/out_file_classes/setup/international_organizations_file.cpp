#include "international_organizations_file.hpp"

#include <external/commonItems/Log.h>

#include <algorithm>
#include <fstream>
#include <iterator>
#include <regex>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "src/eu5_world/eu5_setup_folder.hpp"
#include "vanilla_start_file.hpp"

namespace
{
const std::regex kMembers(R"(members\s*=\s*\{[^}]*\})");
const std::regex kLeader(R"(\bleader\s*=\s*([A-Z0-9]{3})\b)");
const std::regex kReligion(R"(\breligion\s*=\s*religion:([a-z0-9_]+))");
const std::regex kType(R"(\btype\s*=\s*([a-z0-9_]+))");
const std::regex kCharacter(R"(\bcharacter\s*=\s*([A-Za-z0-9_]+))");

// The religion a religious organisation serves, where its entry says or its type implies it.
// Political ones - the HRE, the Ilkhanate - have none.
std::optional<std::string> ReligionOf(const std::string& organization)
{
   if (std::smatch religion; std::regex_search(organization, religion, kReligion))
   {
      return religion[1].str();
   }
   if (std::smatch type; std::regex_search(organization, type, kType))
   {
      if (type[1].str() == "catholic_church")
      {
         return "catholic";
      }
      if (type[1].str() == "shinto")
      {
         return "shinto";
      }
   }
   return std::nullopt;
}

// A field of an entry, with its text as it stands: members = { UBV HAB }.
struct Field
{
   std::string key;
   std::string text;
};

// The fields of an entry, without its comments.
std::vector<Field> FieldsOf(const std::string& entry)
{
   const std::string space = " \t\r\n";
   std::string text;
   std::istringstream lines(entry);
   for (std::string line; std::getline(lines, line);)
   {
      text += line.substr(0, line.find('#')) + "\n";
   }
   std::vector<Field> fields;
   const auto open = text.find('{');
   const auto close = text.rfind('}');
   if (open == std::string::npos || close == std::string::npos)
   {
      return fields;
   }
   for (auto at = text.find_first_not_of(space, open + 1); at < close; at = text.find_first_not_of(space, at))
   {
      const auto start = at;
      const auto equals = text.find('=', start);
      if (equals >= close)
      {
         break;
      }
      at = text.find_first_not_of(space, equals + 1);
      // A value is a word, a block, or a word saying what the block after it is: hsv360 { 40 50 70 }.
      if (text[at] != '{')
      {
         at = text.find_first_of(space + "{}", at);
         if (const auto next = text.find_first_not_of(space, at); text[next] == '{')
         {
            at = next;
         }
      }
      if (text[at] == '{')
      {
         int depth = 0;
         do
         {
            depth += text[at] == '{' ? 1 : (text[at] == '}' ? -1 : 0);
            ++at;
         } while (depth > 0 && at < text.size());
      }
      const auto key = text.substr(start, equals - start);
      fields.push_back({key.substr(0, key.find_last_not_of(space) + 1), text.substr(start, at - start)});
   }
   return fields;
}

template <typename Names>
void WriteNames(std::ostringstream& output, const std::string& key, const Names& names)
{
   constexpr int kNamesPerLine = 20;
   if (names.empty())
   {
      return;
   }
   output << "\t\t" << key << " = {";
   int written = 0;
   for (const auto& name: names)
   {
      output << (written++ % kNamesPerLine == 0 ? "\n\t\t\t" : " ") << name;
   }
   output << "\n\t\t}\n";
}

// EU5's laws for the Empire, with the emperor's religion for the imperial one - or with neither that nor
// the electors bound to it where EU5 has no law for his, which would shut him out of his own Empire.
std::string WithImperialReligion(const std::string& laws,
    const std::string& religion,
    const std::set<std::string>& religion_laws)
{
   static const std::regex kImperialReligion(R"(\bhre_religion_[a-z0-9_]+)");
   static const std::regex kReligiousLaws(R"(\s*\b(hre_religion_|only_imperial_religion_)[a-z0-9_]+)");
   const auto law = "hre_religion_" + religion;
   if (religion_laws.contains(law))
   {
      return std::regex_replace(laws, kImperialReligion, law);
   }
   return std::regex_replace(laws, kReligiousLaws, "");
}

// Every religion EU5 has a law for the Empire to take: hre_religion_catholic, hre_religion_lutheran...
std::set<std::string> ReligionLaws(const std::filesystem::path& eu5_directory)
{
   static const std::regex kLaw(R"(^\s*(hre_religion_[a-z0-9_]+)\s*=\s*\{)");
   std::set<std::string> laws;
   std::error_code error;
   const auto folder = eu5_directory / "game" / "in_game" / "common" / "laws";
   for (const auto& file: std::filesystem::directory_iterator(folder, error))
   {
      std::ifstream input(file.path());
      for (std::string line; std::getline(input, line);)
      {
         if (std::smatch law; line.contains("hre_religion_") && std::regex_search(line, law, kLaw))
         {
            laws.insert(law[1].str());
         }
      }
   }
   return laws;
}
}  // namespace

std::optional<std::string> out::RefoundEmpire(const std::string& organization,
    const eu5::HolyRomanEmpire& empire,
    const std::set<std::string>& locations,
    const std::string& emperors_id,
    const std::set<std::string>& religion_laws)
{
   static const std::set<std::string> kOfTheOldEmpire = {"leader",
       "regions",
       "areas",
       "provinces",
       "locations",
       "emperor",
       "elector",
       "archbishop_elector",
       "free_city",
       "imperial_peasant_republic",
       "imperial_prelate",
       "imperial_prince",
       "ruler_term",
       "regnal_numbers"};
   const auto fields = FieldsOf(organization);
   if (std::ranges::find(fields, "members", &Field::key) == fields.end())
   {
      return std::nullopt;
   }

   std::ostringstream output;
   output << "\tadd_international_organization = {\n";
   for (const auto& [key, text]: fields)
   {
      if (key == "members")
      {
         WriteNames(output, "members", empire.members);
         output << "\t\tleader = " << empire.emperor << "\n";
         WriteNames(output, "locations", locations);
         WriteNames(output, "emperor", std::vector{empire.emperor});
         WriteNames(output, "elector", empire.electors);
         WriteNames(output, "archbishop_elector", empire.archbishop_electors);
         WriteNames(output, "imperial_prelate", empire.prelates);
         WriteNames(output, "imperial_prince", empire.princes);
         if (!emperors_id.empty() && empire.reign_start.has_value())
         {
            output << "\t\truler_term = { character = " << emperors_id << " start_date = " << *empire.reign_start
                   << " }\n";
         }
      }
      else if (key == "laws")
      {
         output << "\t\t" << WithImperialReligion(text, empire.religion, religion_laws) << "\n";
      }
      // Anything else that names countries names those of EU5's 1337.
      else if (!kOfTheOldEmpire.contains(key) && TagsNamedIn(text).empty())
      {
         output << "\t\t" << text << "\n";
      }
   }
   output << "\t}\n";
   return output.str();
}

std::optional<std::string> out::FitOrganization(const std::string& organization,
    const OrganizationMembership& membership)
{
   const auto religion = ReligionOf(organization);
   const auto qualifies = [&membership, &religion](const std::string& tag) {
      if (membership.kept_tags.contains(tag))
      {
         return true;
      }
      const auto converted = membership.converted_religions.find(tag);
      return religion.has_value() && converted != membership.converted_religions.end() &&
             converted->second == *religion;
   };

   std::smatch members_match;
   if (!std::regex_search(organization, members_match, kMembers))
   {
      return std::nullopt;
   }
   std::string members;
   for (const auto& tag: TagsNamedIn(members_match.str()))
   {
      if (qualifies(tag))
      {
         members += tag + " ";
      }
   }
   if (members.empty())
   {
      return std::nullopt;
   }
   if (std::smatch leader; std::regex_search(organization, leader, kLeader) && !qualifies(leader[1].str()))
   {
      return std::nullopt;
   }

   auto fitted = members_match.prefix().str() + "members = { " + members + "}" + members_match.suffix().str();
   fitted = WithoutMissingCharacters(fitted, membership.characters);

   // Anything else it names - a Tatar overlord, a tax collector - has to be in good standing too.
   const auto outside_members = std::regex_replace(fitted, kMembers, "");
   if (!std::ranges::all_of(TagsNamedIn(outside_members), qualifies))
   {
      return std::nullopt;
   }
   return fitted;
}

std::optional<std::string> out::RefoundMiddleKingdom(const std::string& organization,
    const eu5::MiddleKingdom& middle_kingdom,
    const std::string& emperors_id)
{
   static const std::set<std::string> kOfTheYuan = {"leader",
       "celestial_governor",
       "ruler_term",
       "regnal_numbers",
       "variables"};
   const auto fields = FieldsOf(organization);
   if (std::ranges::find(fields, "members", &Field::key) == fields.end())
   {
      return std::nullopt;
   }

   std::ostringstream output;
   output << "\tadd_international_organization = {\n";
   for (const auto& [key, text]: fields)
   {
      if (key == "members")
      {
         WriteNames(output, "members", middle_kingdom.members);
         output << "\t\tleader = " << middle_kingdom.emperor << "\n";
         if (!emperors_id.empty() && middle_kingdom.reign_start.has_value())
         {
            output << "\t\truler_term = { character = " << emperors_id
                   << " start_date = " << *middle_kingdom.reign_start << " }\n";
         }
      }
      else if (key == "variables")
      {
         // The Yuan's one celestial governor is Korea's king, who isn't there.
         static const std::regex kGovernors(R"(num_of_celestial_governors\s*=\s*\d+)");
         output << "\t\t" << std::regex_replace(text, kGovernors, "num_of_celestial_governors = 0") << "\n";
      }
      else if (!kOfTheYuan.contains(key) && TagsNamedIn(text).empty())
      {
         output << "\t\t" << text << "\n";
      }
   }
   output << "\t}\n";
   return output.str();
}

namespace out
{

InternationalOrganizationsFile::InternationalOrganizationsFile(const std::string& name,
    FileWriter& file_writer,
    const eu5::EU5World& eu5_world,
    const eu5::VanillaCountries& vanilla_countries,
    const eu5::VanillaCharacters& vanilla_characters,
    std::filesystem::path eu5_directory):
    OutputFile(name, file_writer),
    eu5_world_(eu5_world),
    vanilla_countries_(vanilla_countries),
    vanilla_characters_(vanilla_characters),
    eu5_directory_(std::move(eu5_directory))
{
}

void InternationalOrganizationsFile::Create(const std::filesystem::path& folder_path)
{
   Log(LogLevel::Info) << "\tCreating " << GetName();

   std::ifstream vanilla(eu5::StartSetupFolder(eu5_directory_) / GetName());
   if (!vanilla.is_open())
   {
      Log(LogLevel::Warning) << "\t<> EU5's " << GetName() << " not found - skipping, vanilla will apply.";
      return;
   }
   std::string contents((std::istreambuf_iterator<char>(vanilla)), std::istreambuf_iterator<char>());
   if (contents.starts_with("\xEF\xBB\xBF"))
   {
      contents.erase(0, 3);
   }

   OrganizationMembership membership;
   const auto kept_countries = vanilla_countries_.GetUntouched(eu5_world_.GetConvertedLocations());
   for (const auto* country: kept_countries)
   {
      membership.kept_tags.insert(country->tag);
   }
   for (const auto& country: eu5_world_.GetCountries())
   {
      if (country->IsWritten() && country->GetReligion().has_value())
      {
         membership.converted_religions.emplace(country->GetTag(), *country->GetReligion());
      }
   }
   // Converted characters never appear in EU5's own history, so only the vanilla ones carried over
   // for kept countries can be named there.
   membership.characters = KeptVanillaCharacters(vanilla_characters_, kept_countries);

   const auto& empire = eu5_world_.GetEmpire();
   std::set<std::string> imperial_land;
   std::string emperors_id;
   std::set<std::string> religion_laws;
   if (empire.has_value())
   {
      const std::set<std::string> members(empire->members.begin(), empire->members.end());
      for (const auto& country: eu5_world_.GetCountries())
      {
         if (!members.contains(country->GetTag()))
         {
            continue;
         }
         imperial_land.insert(country->GetLocations().begin(), country->GetLocations().end());
         if (country->GetTag() == empire->emperor && country->HasRuler())
         {
            emperors_id = country->GetRulerId();
         }
      }
      religion_laws = ReligionLaws(eu5_directory_);
   }

   const auto& middle_kingdom = eu5_world_.GetMiddleKingdom();
   std::string china_emperors_id;
   if (middle_kingdom.has_value())
   {
      const auto china = std::ranges::find_if(eu5_world_.GetCountries(), [&middle_kingdom](const auto& country) {
         return country->GetTag() == middle_kingdom->emperor;
      });
      if (china != eu5_world_.GetCountries().end() && (*china)->HasRuler())
      {
         china_emperors_id = (*china)->GetRulerId();
      }
   }

   bool refounded = false;
   int kept = 0;
   int dropped = 0;
   const auto fitted = TransformEntries(contents, 1, [&](const std::string& organization) {
      if (std::smatch type;
          empire.has_value() && std::regex_search(organization, type, kType) && type[1].str() == "hre")
      {
         auto result = RefoundEmpire(organization, *empire, imperial_land, emperors_id, religion_laws);
         refounded = result.has_value();
         return result;
      }
      auto result = FitOrganization(organization, membership);
      // In a save without China on its map the Yuan still rule there, and only CK3's own hegemon of
      // China would take the Mandate from them.
      if (std::smatch type; middle_kingdom.has_value() && (middle_kingdom->holds_china || !result.has_value()) &&
                            std::regex_search(organization, type, kType) && type[1].str() == "middle_kingdom")
      {
         result = RefoundMiddleKingdom(organization, *middle_kingdom, china_emperors_id);
         if (result.has_value())
         {
            Log(LogLevel::Info) << "\t<> Gave " << middle_kingdom->emperor << " the Mandate of Heaven.";
         }
      }
      ++(result.has_value() ? kept : dropped);
      return result;
   });

   Log(LogLevel::Info) << "\t<> Kept " << kept << " of EU5's international organisations, fitted to the converted "
                       << "world; dropped " << dropped << ".";
   if (refounded)
   {
      Log(LogLevel::Info) << "\t<> Refounded the Holy Roman Empire with " << empire->members.size() << " countries.";
   }
   else if (empire.has_value())
   {
      Log(LogLevel::Warning) << "\t<> EU5's Holy Roman Empire is not in its " << GetName()
                             << ", so the emperor's princes are independent countries.";
   }
   // CK3's tribal confederations, written as EU5 writes its own Oghuz ones.
   auto with_confederations = fitted;
   if (const auto& confederations = eu5_world_.GetConfederations(); !confederations.empty())
   {
      std::ostringstream added;
      for (const auto& confederation: confederations)
      {
         added << "\n\tadd_international_organization = {\n";
         added << "\t\ttype = tribal_confederation\n";
         added << "\t\tcreation_date = 1337.1.1\n";
         WriteNames(added, "members", confederation.members);
         added << "\t\tleader = " << confederation.leader << "\n";
         added << "\t}\n";
      }
      if (const auto end = with_confederations.find_last_of('}'); end != std::string::npos)
      {
         with_confederations.insert(end, added.str());
      }
      Log(LogLevel::Info) << "\t<> Kept " << confederations.size() << " tribal confederations together.";
   }
   // No byte order mark: EU5 reads its start files with a strict reader that takes one for part of
   // the first key and drops that whole section. Its own start files have none.
   UseFileWriter().CreateEmptyAndWrite(folder_path / GetName(), with_confederations);
}

}  // namespace out
