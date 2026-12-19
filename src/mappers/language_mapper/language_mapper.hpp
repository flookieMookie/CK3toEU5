#ifndef MAPPERS_LANGUAGE_MAPPER_H
#define MAPPERS_LANGUAGE_MAPPER_H

#include <filesystem>
#include <istream>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>

namespace mappers
{

// Maps CK3 languages onto EU5 languages, from data/configurables/language_map.txt.
// One eu5 language per link, one or more ck3 languages:
//    link = { eu5 = castilian_dialect ck3 = language_iberian }
//
// CK3 has one language where EU5 has several, so a link may also name ck3 name lists. It then applies
// only to cultures with one of them, and before a link for the language alone:
//    link = { eu5 = galician_dialect ck3 = language_iberian name_list = name_list_galician }
class LanguageMapper
{
  public:
   LanguageMapper() = default;
   explicit LanguageMapper(std::istream& input_stream);
   explicit LanguageMapper(const std::filesystem::path& file_path);

   // The EU5 language of those who speak this CK3 one and take their names from these lists.
   [[nodiscard]] std::optional<std::string> GetEU5Language(const std::string& ck3_language,
       const std::set<std::string>& ck3_name_lists = {}) const;
   [[nodiscard]] const auto& GetMappings() const { return ck3_language_to_eu5_language_; }

  private:
   void ParseMappings(std::istream& input_stream);

   std::map<std::string, std::string> ck3_language_to_eu5_language_;
   std::map<std::pair<std::string, std::string>, std::string> ck3_language_and_name_list_to_eu5_language_;
};

}  // namespace mappers

#endif  // MAPPERS_LANGUAGE_MAPPER_H
