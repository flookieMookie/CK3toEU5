#include <sstream>

#include "gtest/gtest.h"
#include "src/ck3_world/dynasties/house.hpp"

TEST(CK3WorldHouseTests, HouseIDLoads)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream input;
   const ck3::House house(input, 42);

   EXPECT_EQ(42, house.GetID());
}

TEST(CK3WorldHouseTests, LoadValuesDefaultToBlank)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream input;
   const ck3::House house(input, 1);

   EXPECT_TRUE(house.GetKey().empty());
   EXPECT_TRUE(house.GetName().empty());
   EXPECT_TRUE(house.GetLocalizedName().empty());
   EXPECT_TRUE(house.GetPrefix().empty());
   EXPECT_EQ(house.GetDynasty().GetID(), -1);
}

TEST(CK3WorldHouseTests, HousePrimitivesCanBeLoaded)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream input;
   input << "key = \"house_vimaranes\"\n";
   input << "name = \"dynn_Villeneuve\"\n";
   input << "localized_name = \"Gaye\"\n";
   input << "prefix = \"dynnp_de\"\n";
   input << "dynasty = 19\n";
   input << "head_of_house = 178\n";

   const ck3::House house(input, 42);

   EXPECT_EQ("house_vimaranes", house.GetKey());
   EXPECT_EQ("dynn_Villeneuve", house.GetName());
   EXPECT_EQ("Gaye", house.GetLocalizedName());
   EXPECT_EQ("dynnp_de", house.GetPrefix());
   EXPECT_EQ(19, house.GetDynasty().GetID());
   EXPECT_TRUE(house.GetHouseHead().has_value());
   EXPECT_EQ(house.GetHouseHead()->GetID(), 178);  // NOLINT
}

TEST(CK3WorldHouseTests, OnlyADynastysFirstHouseIsItsOwn)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream first("name = \"dynn_Piast\" parent_dynasty_house = 4294967295");
   std::stringstream historical("key = \"house_habsburg\"");
   std::stringstream founded("name = \"dynn_New\" parent_dynasty_house = 12");
   EXPECT_TRUE(ck3::House(first, 1).IsDynastysOwn());
   EXPECT_FALSE(ck3::House(historical, 2).IsDynastysOwn());
   EXPECT_FALSE(ck3::House(founded, 3).IsDynastysOwn());
}
