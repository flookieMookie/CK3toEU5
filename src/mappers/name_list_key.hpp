#ifndef MAPPERS_NAME_LIST_KEY_H
#define MAPPERS_NAME_LIST_KEY_H

#include <string>
#include <string_view>

namespace mappers
{

// A CK3 name list as ck3::Culture knows it: irish. The configurables call it name_list_irish, as CK3 does.
[[nodiscard]] inline std::string NameListKey(std::string_view name_list)
{
   constexpr std::string_view kPrefix = "name_list_";
   return std::string(name_list.starts_with(kPrefix) ? name_list.substr(kPrefix.size()) : name_list);
}

}  // namespace mappers

#endif  // MAPPERS_NAME_LIST_KEY_H
