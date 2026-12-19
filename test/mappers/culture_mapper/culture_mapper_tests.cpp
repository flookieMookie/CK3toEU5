#include <sstream>

#include "gtest/gtest.h"
#include "src/mappers/culture_mapper/culture_mapper.hpp"

namespace mappers
{

TEST(MappersCultureMapperTests, MappingsDefaultToEmpty)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream input;
   const CultureMapper mapper(input);

   EXPECT_TRUE(mapper.GetMappings().empty());
   EXPECT_FALSE(mapper.GetEU5Culture("slovien").has_value());
}

TEST(MappersCultureMapperTests, CK3CulturesMapToTheirEU5Name)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream input;
   input << "link = { eu5 = slovak ck3 = slovien }\n";
   input << "link = { eu5 = andalusi ck3 = andalusian ck3 = mozarabic } # several ck3 to one eu5\n";
   input << "link = { ck3 = avar } # EU5's are another people\n";
   const CultureMapper mapper(input);

   EXPECT_EQ("slovak", mapper.GetEU5Culture("slovien"));
   EXPECT_EQ("andalusi", mapper.GetEU5Culture("andalusian"));
   EXPECT_EQ("andalusi", mapper.GetEU5Culture("mozarabic"));
   EXPECT_FALSE(mapper.IsUnknownToEU5("slovien"));
   // A link without an EU5 culture says EU5 has none, whatever it calls by that name.
   EXPECT_FALSE(mapper.GetEU5Culture("avar").has_value());
   EXPECT_TRUE(mapper.IsUnknownToEU5("avar"));
   EXPECT_FALSE(mapper.IsUnknownToEU5("castilian"));
}

}  // namespace mappers
