#include <sstream>

#include "gtest/gtest.h"
#include "src/mappers/regional_culture_mapper/regional_culture_mapper.hpp"

namespace mappers
{

TEST(MappersRegionalCultureMapperTests, TheFirstRuleForThePlaceWins)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream input;
   input << "link = { eu5 = icelandic ck3 = norse region = north_atlantic_islands_region }\n";
   input << "link = { eu5 = danish ck3 = norse region = france_region region = denmark_area }\n";
   input << "link = { eu5 = swedish ck3 = norse region = europe }\n";
   input << "link = { eu5 = norwegian ck3 = norse } # one to one, left to culture_map.txt\n";
   const RegionalCultureMapper mapper(input);

   EXPECT_EQ(3, mapper.size());
   EXPECT_EQ("danish", mapper.Match("norse", {"rouen", "caux_province", "normandy_area", "france_region", "europe"}));
   EXPECT_EQ("swedish", mapper.Match("norse", {"uppsala", "svealand_area", "scandinavian_region", "europe"}));
   EXPECT_EQ(std::nullopt, mapper.Match("norse", {"cairo", "egypt_region", "africa"}));
   EXPECT_EQ(std::nullopt, mapper.Match("german", {"rouen", "france_region"}));
}

TEST(MappersRegionalCultureMapperTests, RulesForCulturesEU5LacksAreDropped)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream input;
   input << "link = { eu5 = made_up ck3 = norse region = europe }\n";
   input << "link = { eu5 = swedish ck3 = norse region = europe }\n";
   RegionalCultureMapper mapper(input);
   mapper.KeepOnly({"swedish"});

   EXPECT_EQ("swedish", mapper.Match("norse", {"europe"}));
}

}  // namespace mappers
