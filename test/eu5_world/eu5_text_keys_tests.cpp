#include <sstream>
#include <string>

#include "gtest/gtest.h"
#include "src/eu5_world/eu5_text_keys.hpp"

namespace eu5
{

TEST(EU5WorldTextKeysTests, KeysAreHashedAsEU5Does)  // NOLINT : clang-tidy doens't like gtest
{
   // EU5's log: "Key 'flavor_ven.2.entry' and 'ck3_house_3993' have the same hash: 2087197385."
   EXPECT_EQ(2087197385U, TextKeyHash("flavor_ven.2.entry"));
   EXPECT_EQ(2087197385U, TextKeyHash("ck3_house_3993"));
   // And MurmurHash3's own test values.
   EXPECT_EQ(0U, TextKeyHash(""));
   EXPECT_EQ(0x2E4FF723U, TextKeyHash("The quick brown fox jumps over the lazy dog"));
}

TEST(EU5WorldTextKeysTests, AKeyThatWouldTakeThePlaceOfEU5sIsChanged)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream input;
   input << "\xEF\xBB\xBFl_english:\n";
   input << "  # flavor_xyz: \"Not this\"\n";
   input << "  flavor_ven.2.entry: \"Such is life: \\\"sad\\\"\"\n";
   input << "  AND:0 \"and\"\n";
   TextKeys keys;
   keys.Add(input);

   EXPECT_TRUE(keys.IsFree("ck3_house_3994"));
   EXPECT_FALSE(keys.IsFree("ck3_house_3993"));
   EXPECT_FALSE(keys.IsFree("AND"));
   EXPECT_TRUE(keys.IsFree("flavor_xyz"));
   EXPECT_EQ("ck3_house_3994", keys.Free("ck3_house_3994"));
   EXPECT_EQ("ck3_house_3993_", keys.Free("ck3_house_3993"));
   // A text with a description needs both of its keys free.
   EXPECT_EQ("ck3_house__", keys.Free("ck3_house_", {"", "3993"}));
}

}  // namespace eu5
