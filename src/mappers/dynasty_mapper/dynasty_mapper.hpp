#ifndef MAPPERS_DYNASTY_MAPPER_H
#define MAPPERS_DYNASTY_MAPPER_H

#include <filesystem>
#include <istream>
#include <map>
#include <optional>
#include <string>

namespace mappers
{

// Which of EU5's own dynasties a CK3 house is, from data/configurables/dynasty_map.txt:
//    link = { eu5 = habsburg_dynasty ck3 = house_habsburg }
//    link = { eu5 = piast_dynasty ck3 = dynn_Piast }
// A house goes by its key in CK3's common/dynasty_houses, or, when it is the one its dynasty started
// with, by the dynasty's name in common/dynasties. The first link for either wins.
class DynastyMapper
{
  public:
   DynastyMapper() = default;
   explicit DynastyMapper(std::istream& input_stream);
   explicit DynastyMapper(const std::filesystem::path& file_path);

   // The house's own key is asked first; either may be empty.
   [[nodiscard]] std::optional<std::string> GetEU5Dynasty(const std::string& house_key,
       const std::string& dynasty_name) const;

  private:
   void ParseMappings(std::istream& input_stream);

   std::map<std::string, std::string> ck3_to_eu5_;
};

}  // namespace mappers

#endif  // MAPPERS_DYNASTY_MAPPER_H
