#include "eu5_country.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <map>
#include <string_view>
#include <utility>

#include "src/ck3_world/realms/realm.hpp"
#include "src/ck3_world/religions/faith.hpp"

eu5::Country::Country(std::string tag, std::shared_ptr<ck3::Realm> source_realm):
    tag_(std::move(tag)),
    source_realm_(std::move(source_realm))
{
}

namespace
{
// EU5 keys are lowercase identifiers, so anything from CK3 has to be reduced to that.
std::string ToKey(const std::string& text)
{
   std::string key;
   for (const char character: text)
   {
      if (std::isalnum(static_cast<unsigned char>(character)) != 0)
      {
         key += static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
      }
      else if (!key.empty() && key.back() != '_')
      {
         key += '_';
      }
   }
   while (!key.empty() && key.back() == '_')
   {
      key.pop_back();
   }
   return key;
}
}  // namespace

bool eu5::Country::HasRuler() const
{
   if (!source_realm_ || !culture_.has_value() || !religion_.has_value())
   {
      return false;
   }
   return source_realm_->GetHolder() != nullptr && !GetRulerName().empty();
}

std::string eu5::Country::GetRulerId() const
{
   if (!union_ruler_id_.empty())
   {
      return union_ruler_id_;
   }
   return "ck3_" + ToKey(tag_) + "_ruler";
}

std::string eu5::Country::GetRulerName() const
{
   if (!source_realm_)
   {
      return {};
   }
   const auto name = source_realm_->GetRulerName();
   return name == "unknown" ? std::string{} : CleanCK3Name(name);
}

std::string eu5::Country::GetRulerNameKey() const
{
   return CharacterNameKey(GetRulerName());
}

std::string eu5::CharacterNameKey(const std::string& clean_name)
{
   const auto key = ToKey(clean_name);
   return key.empty() ? std::string{} : "ck3_name_" + key;
}

namespace
{
// Minimal UTF-8 encoder; CK3 escapes never exceed the basic multilingual plane.
void AppendUtf8(std::string& target, unsigned int codepoint)
{
   if (codepoint < 0x80U)
   {
      target += static_cast<char>(codepoint);
   }
   else if (codepoint < 0x800U)
   {
      target += static_cast<char>(0xC0U | (codepoint >> 6U));
      target += static_cast<char>(0x80U | (codepoint & 0x3FU));
   }
   else
   {
      target += static_cast<char>(0xE0U | (codepoint >> 12U));
      target += static_cast<char>(0x80U | ((codepoint >> 6U) & 0x3FU));
      target += static_cast<char>(0x80U | (codepoint & 0x3FU));
   }
}

// The melt writes its escapes in uppercase hex - Zhuo_68B2 - so a name that merely has four hex
// letters after an underscore, Domnall_Dabaill or Abu_Abdallah, is left as it is.
bool IsEscapeDigit(char character)
{
   return (character >= '0' && character <= '9') || (character >= 'A' && character <= 'F');
}

// Half of a UTF-16 surrogate pair is no character on its own, and written as UTF-8 it makes the
// whole file invalid.
bool IsSurrogate(unsigned int codepoint)
{
   return codepoint >= 0xD800U && codepoint <= 0xDFFFU;
}
}  // namespace

eu5::TitleNaming eu5::TitleNamingOf(const std::string& title_key)
{
   // By key, since a save has its titles' names in whatever language it was played in.
   static const std::map<std::string, TitleNaming> kNamings = {{"e_arabia", TitleNaming::kEmpire},
       {"e_byzantium", TitleNaming::kEmpire},
       {"e_hre", TitleNaming::kEmpire},
       {"e_latin_empire", TitleNaming::kEmpire},
       {"e_mongol_empire", TitleNaming::kEmpire},
       {"e_persia", TitleNaming::kEmpire},
       {"h_eastern_roman_empire", TitleNaming::kEmpire},
       {"h_roman_empire", TitleNaming::kEmpire},
       {"e_deccan", TitleNaming::kPeople},
       {"e_kirghiz_khanate", TitleNaming::kPeople},
       {"e_uyghur_khanate", TitleNaming::kPeople},
       {"e_wendish_empire", TitleNaming::kPeople},
       {"k_magyar", TitleNaming::kPeople},
       {"k_naiman", TitleNaming::kPeople}};
   const auto naming = kNamings.find(title_key);
   return naming == kNamings.end() ? TitleNaming::kPlain : naming->second;
}

std::string eu5::Country::GetName() const
{
   return name_.empty() ? CleanCK3Name(source_realm_->GetRealmName()) : name_;
}

std::string eu5::CleanCK3Name(const std::string& name)
{
   std::string clean;
   bool spelled_out = false;
   for (std::size_t index = 0; index < name.size(); ++index)
   {
      if (name[index] != '_')
      {
         spelled_out = true;
         clean += name[index];
         continue;
      }
      // _HHHH is a codepoint the melt escaped.
      if (index + 4 < name.size() && IsEscapeDigit(name[index + 1]) && IsEscapeDigit(name[index + 2]) &&
          IsEscapeDigit(name[index + 3]) && IsEscapeDigit(name[index + 4]))
      {
         if (const auto codepoint = static_cast<unsigned int>(std::stoul(name.substr(index + 1, 4), nullptr, 16));
             !IsSurrogate(codepoint))
         {
            // Chinese names that sound alike are told apart by their character, which CK3 doesn't show:
            // Cui_6F3C is Cui.
            constexpr unsigned int kFirstEastAsianCharacter = 0x2E80U;
            if (codepoint < kFirstEastAsianCharacter || !spelled_out)
            {
               AppendUtf8(clean, codepoint);
            }
            index += 4;
            continue;
         }
      }
      // Between the end of one word and the capital of the next it is a space: Aillil_Fland_Becc.
      if (!clean.empty() && std::islower(static_cast<unsigned char>(clean.back())) != 0 && index + 1 < name.size() &&
          std::isupper(static_cast<unsigned char>(name[index + 1])) != 0)
      {
         clean += ' ';
         continue;
      }
      // A lost character. Drop the underscore, and lowercase the capital it stranded mid-word.
      if (clean.size() > 1 && std::isupper(static_cast<unsigned char>(clean.back())) != 0)
      {
         clean.back() = static_cast<char>(std::tolower(static_cast<unsigned char>(clean.back())));
      }
   }
   return clean;
}

std::string eu5::NicknameKey(const std::string& nickname, const std::string& nickname_text)
{
   if (nickname.empty())
   {
      return {};
   }
   const auto key = ToKey(nickname_text.empty() ? nickname : nickname_text);
   return key.empty() ? std::string{} : "ck3_nick_" + key;
}

std::string eu5::NicknameText(const std::string& nickname,
    const std::string& nickname_text,
    const commonItems::LocalizationDatabase& ck3_nicknames,
    const std::string& language)
{
   auto key = nickname;
   // A few nicknames are another nickname: nick_the_bald_ironic is "$nick_the_bald$".
   for (int follows = 0; follows < 2; ++follows)
   {
      const auto block = ck3_nicknames.GetLocalizationBlock(key);
      if (!block.has_value())
      {
         break;
      }
      const auto text = block->GetLocalization(language);
      if (text.size() > 2 && text.front() == '$' && text.back() == '$' && text.find('$', 1) == text.size() - 1)
      {
         key = text.substr(1, text.size() - 2);
         continue;
      }
      if (!text.empty() && text.find_first_of("[$#") == std::string::npos)
      {
         return text;
      }
      break;
   }
   return nickname_text.empty() ? nickname : nickname_text;
}

namespace
{
// The largest share among those `wanted` accepts. Shares of equal size go to the first by name, so
// the same save always converts the same way.
std::optional<std::string> LargestShare(const eu5::PopulationShares& population)
{
   std::optional<std::string> largest;
   double size = 0.0;
   for (const auto& [name, share]: population)
   {
      if (share > 0.0 && (!largest.has_value() || share > size))
      {
         largest = name;
         size = share;
      }
   }
   return largest;
}
}  // namespace

std::string eu5::GovernmentTypeFor(const std::string& ck3_government)
{
   // Tribes, and the herders and wanua chiefdoms that live like them.
   for (const auto* tribal: {"tribal", "herder", "wanua"})
   {
      if (ck3_government.starts_with(tribal))
      {
         return "tribe";
      }
   }
   // The nomads of the steppe are EU5's hordes.
   if (ck3_government.starts_with("nomad"))
   {
      return "steppe_horde";
   }
   // Since CK3 1.20 a bishop's realm is ecclesiastical, apart from theocracies; holy orders that hold
   // land are ruled by their clergy too.
   for (const auto* clerical: {"theocracy", "ecclesiastical", "holy_order", "monastic_holy_order"})
   {
      if (ck3_government.starts_with(clerical))
      {
         return "theocracy";
      }
   }
   for (const auto* republican: {"republic", "merchant"})
   {
      if (ck3_government.starts_with(republican))
      {
         return "republic";
      }
   }
   // Feudal and clan realms, the administrative empires, the Chinese, Japanese and mandala courts:
   // EU5 sees all of them as monarchies.
   return "monarchy";
}

std::vector<std::string> eu5::FaithTagsToTry(const ck3::Faith& faith)
{
   std::vector<std::string> tags;
   const auto add = [&tags](const std::string& tag, const std::string_view suffix) {
      if (tag.empty())
      {
         return;
      }
      for (const auto& candidate:
          {tag, tag.ends_with(suffix) && tag.size() > suffix.size() ? tag.substr(0, tag.size() - suffix.size()) : ""})
      {
         if (!candidate.empty() && std::ranges::find(tags, candidate) == tags.end())
         {
            tags.push_back(candidate);
         }
      }
   };
   add(faith.GetTag(), "_rite");
   if (const auto parent = faith.GetParentFaith())
   {
      add(parent->GetTag(), "_faith");
      for (const auto& rite: parent->GetRites())
      {
         if (rite && rite->GetID() != faith.GetID())
         {
            add(rite->GetTag(), {});
         }
      }
   }
   return tags;
}

std::optional<std::string> eu5::ChooseStateReligion(const std::optional<std::string>& rulers_religion,
    const PopulationShares& population)
{
   if (rulers_religion.has_value())
   {
      return rulers_religion;
   }
   return LargestShare(population);
}

std::optional<std::string> eu5::ChoosePrimaryCulture(const std::string& rulers_culture,
    const PopulationShares& rulers_people,
    const PopulationShares& population)
{
   if (auto culture = LargestShare(rulers_people); culture.has_value())
   {
      return culture;
   }
   return rulers_culture.empty() ? LargestShare(population) : rulers_culture;
}

int eu5::StartingGoldFor(const double ck3_gold)
{
   constexpr double kLowest = -500.0;
   constexpr double kHighest = 2500.0;
   return static_cast<int>(std::lround(std::clamp(ck3_gold, kLowest, kHighest)));
}

int eu5::AbilityFromSkill(const int ck3_skill)
{
   constexpr int kBase = 15;
   constexpr int kPerSkillPoint = 6;
   return std::clamp(kBase + kPerSkillPoint * ck3_skill, 0, 100);
}
