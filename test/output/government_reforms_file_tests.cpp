#include <string>

#include "gtest/gtest.h"
#include "src/output/out_file_classes/setup/government_reforms_file.hpp"

namespace out
{

TEST(OutputGovernmentReformsFileTests, MandalasAreEU5sOwnWhereItAllowsThem)  // NOLINT : clang-tidy doens't like gtest
{
   EXPECT_EQ("mandala_system", TributeReformFor("south_east_asia", "theravada", "buddhist", {}));
   EXPECT_EQ("mandala_system", TributeReformFor("south_east_asia", "hindu", "dharmic", {}));
   // Not outside Southeast Asia, nor for other religions there.
   EXPECT_EQ(kTributeReform, TributeReformFor("western_europe", "orthodox", "christian", {}));
   EXPECT_EQ(kTributeReform, TributeReformFor("south_east_asia", "sunni", "muslim", {}));
   EXPECT_EQ(kTributeReform, TributeReformFor(std::nullopt, std::nullopt, std::nullopt, {}));
}

TEST(OutputGovernmentReformsFileTests, OneReformForTributeIsEnough)  // NOLINT : clang-tidy doens't like gtest
{
   EXPECT_FALSE(TributeReformFor("south_east_asia", "theravada", "buddhist", {"mandala_system"}).has_value());
   // The mandala system is a major reform, of which a country has only one.
   EXPECT_EQ(kTributeReform, TributeReformFor("south_east_asia", "theravada", "buddhist", {"some_other_reform"}));
}

TEST(OutputGovernmentReformsFileTests, TheReformIsNamedInEveryLanguage)  // NOLINT : clang-tidy doens't like gtest
{
   EXPECT_EQ("Tribute System", TributeReformName("english"));
   EXPECT_EQ("Tributsystem", TributeReformName("german"));
   EXPECT_EQ("Tribute System", TributeReformName("a language EU5 adds"));
}

}  // namespace out
