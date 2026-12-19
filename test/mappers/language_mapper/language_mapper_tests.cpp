#include <sstream>

#include "gtest/gtest.h"
#include "src/mappers/language_mapper/language_mapper.hpp"

namespace mappers
{

TEST(MappersLanguageMapperTests, MappingsDefaultToEmpty)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream input;
   const LanguageMapper mapper(input);

   ASSERT_TRUE(mapper.GetMappings().empty());
   ASSERT_FALSE(mapper.GetEU5Language("language_arabic").has_value());
}

TEST(MappersLanguageMapperTests, LanguageMapsToLanguage)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream input;
   input << "link = { eu5 = arabic_language ck3 = language_arabic }\n";
   input << "link = { eu5 = greek_language ck3 = language_greek }\n";
   const LanguageMapper mapper(input);

   ASSERT_EQ("arabic_language", mapper.GetEU5Language("language_arabic"));
   ASSERT_EQ("greek_language", mapper.GetEU5Language("language_greek"));
}

TEST(MappersLanguageMapperTests, SeveralLanguagesShareOne)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream input;
   input << "link = { eu5 = serbo_croatian_language ck3 = language_south_slavic ck3 = language_slavonic }\n";
   const LanguageMapper mapper(input);

   ASSERT_EQ(2, mapper.GetMappings().size());
   ASSERT_EQ("serbo_croatian_language", mapper.GetEU5Language("language_slavonic"));
}

TEST(MappersLanguageMapperTests, NameListsTellSpeakersOfOneLanguageApart)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream input;
   input << "link = { eu5 = galician_dialect ck3 = language_iberian name_list = name_list_galician }\n";
   input << "link = { eu5 = castilian_dialect ck3 = language_iberian }\n";
   input << "link = { eu5 = portuguese_dialect ck3 = language_iberian name_list = name_list_portuguese name_list = "
            "name_list_lusitanian }\n";
   const LanguageMapper mapper(input);

   // Cultures have their name lists without the prefix.
   EXPECT_EQ("galician_dialect", mapper.GetEU5Language("language_iberian", {"galician"}));
   EXPECT_EQ("portuguese_dialect", mapper.GetEU5Language("language_iberian", {"portuguese"}));
   EXPECT_EQ("portuguese_dialect", mapper.GetEU5Language("language_iberian", {"name_list_lusitanian"}));
   // A hybrid has those of both its parents.
   EXPECT_EQ("galician_dialect", mapper.GetEU5Language("language_iberian", {"french", "galician"}));
   // Everyone else takes the link without one, wherever it stands in the file.
   EXPECT_EQ("castilian_dialect", mapper.GetEU5Language("language_iberian", {"visigothic"}));
   EXPECT_EQ("castilian_dialect", mapper.GetEU5Language("language_iberian"));
}

TEST(MappersLanguageMapperTests, ANameListAloneIsNoLanguage)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream input;
   input << "link = { eu5 = karluk_language ck3 = language_turkic name_list = name_list_karluk }\n";
   const LanguageMapper mapper(input);

   EXPECT_EQ("karluk_language", mapper.GetEU5Language("language_turkic", {"karluk"}));
   EXPECT_FALSE(mapper.GetEU5Language("language_turkic", {"turkish"}).has_value());
   EXPECT_FALSE(mapper.GetEU5Language("language_turkic").has_value());
   EXPECT_FALSE(mapper.GetEU5Language("language_iranian", {"karluk"}).has_value());
}

TEST(MappersLanguageMapperTests, UnmappedLanguageReturnsNothing)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream input;
   input << "link = { eu5 = ??? ck3 = language_mystery }\n";
   input << "link = { eu5 = greek_language ck3 = language_greek }\n";
   const LanguageMapper mapper(input);

   ASSERT_FALSE(mapper.GetEU5Language("language_mystery").has_value());
   ASSERT_EQ("greek_language", mapper.GetEU5Language("language_greek"));
}

}  // namespace mappers
