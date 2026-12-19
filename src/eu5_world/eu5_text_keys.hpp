#ifndef EU5_TEXT_KEYS_H
#define EU5_TEXT_KEYS_H

#include <cstdint>
#include <filesystem>
#include <istream>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

namespace eu5
{

// EU5 finds a text by a hash of its key, the 32 bit MurmurHash3. Of two keys with the same one it
// keeps a single text, and logs a "Localization key hash collision".
[[nodiscard]] std::uint32_t TextKeyHash(std::string_view key);

// The keys of EU5's own texts. It has a quarter of a million and a conversion adds thousands, so every
// few conversions one of those would share its hash with one of EU5's: a CK3 house has taken the place
// of a choice in one of Venice's events.
class TextKeys
{
  public:
   TextKeys() = default;
   explicit TextKeys(const std::filesystem::path& eu5_directory);

   // Those of a localisation file.
   void Add(std::istream& input);

   // Whether texts can go by a key with each of these endings and leave EU5's alone.
   [[nodiscard]] bool IsFree(const std::string& key, const std::vector<std::string>& endings = {""}) const;
   // The key itself where it is free, and otherwise one like it that is.
   [[nodiscard]] std::string Free(std::string key, const std::vector<std::string>& endings = {""}) const;

   [[nodiscard]] auto size() const { return hashes_.size(); }

  private:
   std::unordered_set<std::uint32_t> hashes_;
};

}  // namespace eu5

#endif  // EU5_TEXT_KEYS_H
