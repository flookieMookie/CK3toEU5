#include <sstream>

#include "gtest/gtest.h"
#include "src/mappers/dynasty_mapper/dynasty_mapper.hpp"

namespace mappers
{

TEST(MappersDynastyMapperTests, HousesGoByTheirKeyOrTheirDynastysName)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream input;
   input << "link = { eu5 = habsburg_dynasty ck3 = house_habsburg }\n";
   input << "link = { eu5 = piast_dynasty ck3 = house_piast ck3 = dynn_Piast }\n";
   const DynastyMapper mapper(input);

   EXPECT_EQ("habsburg_dynasty", mapper.GetEU5Dynasty("house_habsburg", ""));
   EXPECT_EQ("piast_dynasty", mapper.GetEU5Dynasty("", "dynn_Piast"));
   // The house's own key comes before its dynasty's name.
   EXPECT_EQ("habsburg_dynasty", mapper.GetEU5Dynasty("house_habsburg", "dynn_Piast"));
   EXPECT_FALSE(mapper.GetEU5Dynasty("house_karling", "dynn_Karling").has_value());
   EXPECT_FALSE(mapper.GetEU5Dynasty("", "").has_value());
}

TEST(MappersDynastyMapperTests, TheFirstLinkWins)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream input;
   input << "link = { eu5 = first_dynasty ck3 = dynn_Same }\n";
   input << "link = { eu5 = second_dynasty ck3 = dynn_Same }\n";
   const DynastyMapper mapper(input);

   EXPECT_EQ("first_dynasty", mapper.GetEU5Dynasty("", "dynn_Same"));
}

}  // namespace mappers
