#include "eu5_text_keys.hpp"

#include <algorithm>
#include <bit>
#include <fstream>
#include <ranges>
#include <system_error>

std::uint32_t eu5::TextKeyHash(const std::string_view key)
{
   constexpr std::uint32_t kFirst = 0xCC9E2D51U;
   constexpr std::uint32_t kSecond = 0x1B873593U;
   // The little endian number in up to four bytes of the key.
   const auto word_at = [key](const std::size_t start) {
      std::uint32_t word = 0;
      for (const char character: key.substr(start, 4) | std::views::reverse)
      {
         word = word << 8U | static_cast<std::uint32_t>(static_cast<unsigned char>(character));
      }
      return std::rotl(word * kFirst, 15) * kSecond;
   };

   std::uint32_t hash = 0;
   const auto whole = key.size() - key.size() % 4;
   for (std::size_t start = 0; start < whole; start += 4)
   {
      hash = std::rotl(hash ^ word_at(start), 13) * 5U + 0xE6546B64U;
   }
   hash ^= word_at(whole);
   hash ^= static_cast<std::uint32_t>(key.size());
   hash ^= hash >> 16U;
   hash *= 0x85EBCA6BU;
   hash ^= hash >> 13U;
   hash *= 0xC2B2AE35U;
   return hash ^ hash >> 16U;
}

eu5::TextKeys::TextKeys(const std::filesystem::path& eu5_directory)
{
   // The keys are the same in every language.
   for (const auto* part: {"loading_screen", "main_menu", "in_game"})
   {
      const auto folder = eu5_directory / "game" / part / "localization" / "english";
      std::error_code error;
      if (!std::filesystem::is_directory(folder, error))
      {
         continue;
      }
      for (const auto& entry: std::filesystem::recursive_directory_iterator(folder, error))
      {
         if (entry.is_regular_file() && entry.path().extension() == ".yml")
         {
            std::ifstream file(entry.path());
            Add(file);
         }
      }
   }
}

void eu5::TextKeys::Add(std::istream& input)
{
   // key: "text", or key:0 "text"
   for (std::string line; std::getline(input, line);)
   {
      const auto start = line.find_first_not_of(" \t");
      const auto colon = line.find(':');
      if (start == std::string::npos || line[start] == '#' || colon == std::string::npos || colon <= start)
      {
         continue;
      }
      const auto key = std::string_view(line).substr(start, colon - start);
      if (key.find_first_of(" \t\"") == std::string_view::npos)
      {
         hashes_.insert(TextKeyHash(key));
      }
   }
}

bool eu5::TextKeys::IsFree(const std::string& key, const std::vector<std::string>& endings) const
{
   return std::ranges::none_of(endings, [this, &key](const std::string& ending) {
      return hashes_.contains(TextKeyHash(key + ending));
   });
}

std::string eu5::TextKeys::Free(std::string key, const std::vector<std::string>& endings) const
{
   while (!IsFree(key, endings))
   {
      key += '_';
   }
   return key;
}
