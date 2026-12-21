#ifndef LAUNCHER_TRANSLATIONS_H
#define LAUNCHER_TRANSLATIONS_H

#include <array>
#include <cstddef>
#include <initializer_list>
#include <span>
#include <string>

// The launcher's words in the languages it speaks. The code holds the English, which is also what each
// text is looked up by, so a text nobody translated still reads as English.
namespace launcher
{

enum class Language : std::size_t
{
   kEnglish,
   kFrench,
   kGerman,
   kSpanish,
   kRussian,
   kPolish
};
inline constexpr std::size_t kLanguageCount = 6;

// One text in every language, in the order above, as UTF-8.
using TranslatedText = std::array<const char*, kLanguageCount>;
[[nodiscard]] std::span<const TranslatedText> AllTranslations();

// The language of a two letter code - "fr" - and English for one the launcher doesn't speak.
[[nodiscard]] Language LanguageFromCode(const std::string& code);
void SetLanguage(Language language);

// The text in the language in use, with each {} in it replaced by the next of the values.
[[nodiscard]] std::string Translate(const std::string& english, std::initializer_list<std::string> values = {});

}  // namespace launcher

#endif  // LAUNCHER_TRANSLATIONS_H
