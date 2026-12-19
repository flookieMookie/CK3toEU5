#include <sstream>

#include "gtest/gtest.h"
#include "src/ck3_world/geography/districts.hpp"
#include "src/ck3_world/geography/province_holding.hpp"
#include "src/ck3_world/geography/province_holdings.hpp"

namespace
{
ck3::Districts MakeDistricts()
{
   std::stringstream districts_input;
   districts_input << "={ database={\n"
                   << "\t0={ buildings={ 7 4294967295 } type=\"castle_holding_district\" owner=8289 }\n"
                   << "\t1={ buildings={ 8 9 4294967295 } type=\"walls_district\" owner=8289 }\n"
                   << "\t2=none\n"
                   << "\t3={ buildings={ 10 } type=\"staple_district\" owner=8289 title=12 }\n"
                   << "} }";
   std::stringstream buildings_input;
   buildings_input << "={ database={\n"
                   << "\t7={ type=\"castle_01\" oscar_192={ { oscar_192=max_68 max_71=0 } { oscar_192=max_70 } } }\n"
                   << "\t8={ type=\"pb_walls_01\" oscar_192={ } }\n"
                   << "\t9={ type=\"outer_walls_2\" disabled=yes }\n"
                   << "\t10={ type=\"staple_port_01\" }\n"
                   << "\t11=none\n"
                   << "} }";
   ck3::Districts districts;
   districts.ParseDistricts(districts_input);
   districts.ParseBuildings(buildings_input);
   return districts;
}
}  // namespace

TEST(CK3WorldDistrictsTests, DistrictsDefaultToEmpty)  // NOLINT : clang-tidy doens't like gtest
{
   const ck3::Districts districts;

   ASSERT_EQ(0, districts.CountDistricts());
   ASSERT_TRUE(districts.GetBuildings(0).empty());
}

TEST(CK3WorldDistrictsTests, DistrictsKnowTheirBuildings)  // NOLINT : clang-tidy doens't like gtest
{
   const auto districts = MakeDistricts();

   ASSERT_EQ(3, districts.CountDistricts());
   const auto walls = districts.GetBuildings(1);
   ASSERT_EQ(2, walls.size());
   ASSERT_EQ("pb_walls", walls[0].GetType());
   ASSERT_EQ(1, walls[0].GetLevel());
   ASSERT_EQ("outer_walls", walls[1].GetType());
   ASSERT_EQ(2, walls[1].GetLevel());
   ASSERT_TRUE(walls[1].IsDisabled());
}

TEST(CK3WorldDistrictsTests, EmptySlotsHaveNoBuildings)  // NOLINT : clang-tidy doens't like gtest
{
   const auto districts = MakeDistricts();

   ASSERT_EQ(1, districts.GetBuildings(0).size());
   ASSERT_TRUE(districts.GetBuildings(2).empty());
   ASSERT_TRUE(districts.GetBuildings(4294967295LL).empty());
}

TEST(CK3WorldDistrictsTests, HoldingsTakeTheBuildingsOfTheirDistricts)  // NOLINT : clang-tidy doens't like gtest
{
   // A capital holding of a CK3 1.21 save, as rakaly writes it. The duchy capital building used to be
   // a block; read as one, an ID swallowed everything after it.
   std::stringstream input;
   input << "496={ holding={ type=\"castle_holding\" oscar_104={ 1 4294967295 } oscar_34=5 oscar_112=5959 "
         << "special_building=15106 duchy_capital_building=3 oscar_116=0 jakob_143=16074 "
         << "special_building_type=\"hagia_sophia_01_district\" levy=4824 garrison=4825 income=6.0338 barter_goods=0 } "
         << "oscar_12=800 oscar_13=8 fort_level=12 }\n"
         << "497={ holding={ oscar_104={ 4294967295 } oscar_34=1 income=0 barter_goods=0 } oscar_12=100 }";
   ck3::ProvinceHoldings holdings(input);
   holdings.LinkDistricts(MakeDistricts());

   ASSERT_EQ(2, holdings.GetProvinceHoldings().size());
   const auto& capital = *holdings.GetProvinceHoldings().at(496);
   ASSERT_EQ("castle_holding", capital.GetHoldingType());
   ASSERT_EQ("hagia_sophia_01_district", capital.GetSpecialBuilding());
   ASSERT_NEAR(6.0338, capital.GetIncome(), 0.0001);
   ASSERT_EQ(3, capital.GetBuildings().size());
   ASSERT_EQ("pb_walls", capital.GetBuildings()[0].GetType());
   ASSERT_EQ("outer_walls", capital.GetBuildings()[1].GetType());
   ASSERT_EQ("castle", capital.GetBuildings()[2].GetType());
   ASSERT_TRUE(capital.GetDuchyCapitalBuilding().has_value());
   ASSERT_EQ("staple_port", capital.GetDuchyCapitalBuilding()->GetType());

   ASSERT_TRUE(holdings.GetProvinceHoldings().at(497)->GetBuildings().empty());
}

TEST(CK3WorldDistrictsTests, EarlierHoldingsKeepTheirOwnBuildings)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream input;
   input << "holding={ type=\"castle_holding\" buildings={ { type=\"castle_01\" } { type=\"curtain_walls_02\" } { } } "
         << "duchy_capital_building={ type=\"military_academy_01\" } }";
   ck3::ProvinceHolding holding(input);
   holding.LinkDistricts(ck3::Districts());

   ASSERT_EQ(2, holding.GetBuildings().size());
   ASSERT_EQ("curtain_walls", holding.GetBuildings()[1].GetType());
   ASSERT_TRUE(holding.GetDuchyCapitalBuilding().has_value());
   ASSERT_EQ("military_academy", holding.GetDuchyCapitalBuilding()->GetType());
}
