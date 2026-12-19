#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "GameVersion.h"
#include "gtest/gtest.h"
#include "src/mappers/province_mapper/land_changes.hpp"
#include "src/mappers/province_mapper/province_mapper.hpp"

namespace mappers
{

namespace
{
// The old map: Leuven's barony covers Hasselt too, Monaco stands where Ventimiglia will.
ProvinceMapper OldMap()
{
   std::stringstream input;
   input << "0.0.0 = {\n";
   input << "link = { ck3 = 2105 eu5 = leuven eu5 = hasselt }\n";
   input << "link = { ck3 = 2022 eu5 = ventimiglia }\n";
   input << "link = { ck3 = 8755 eu5 = lecce }\n";
   input << "}";
   return ProvinceMapper(input);
}

// The new one splits Hasselt off, renames Monaco, and moves Lecce to a province of its own.
LandChanges NewMap()
{
   std::stringstream input;
   input << "1.21 = {\n";
   input << "new = { barony = b_hasselt eu5 = hasselt } # c_loon\n";
   input << "new = { barony = b_lecce eu5 = lecce }\n";
   input << "new = { barony = b_tienen }\n";
   input << "former = { barony = b_monaco ck3 = 2022 } # now b_ventimiglia\n";
   input << "former = { barony = b_lecce ck3 = 8755 } # now b_gallipoli\n";
   input << "}";
   return LandChanges(input);
}

// What an installed game from after the change says.
const std::map<std::string, long long> kProvinces{{"b_leuven", 2105},
    {"b_hasselt", 13363},
    {"b_tienen", 13361},
    {"b_ventimiglia", 2022},
    {"b_gallipoli", 8755},
    {"b_lecce", 13303}};

using Locations = std::vector<std::string>;
}  // namespace

TEST(MappersLandChangesTests, ChangesAreRead)  // NOLINT : clang-tidy doens't like gtest
{
   const auto changes = NewMap().GetChanges();

   ASSERT_EQ(1, changes.size());
   EXPECT_EQ(GameVersion("1.21"), changes[0].version);
   ASSERT_EQ(3, changes[0].new_baronies.size());
   EXPECT_EQ("b_hasselt", changes[0].new_baronies[0].barony);
   EXPECT_EQ(Locations{"hasselt"}, changes[0].new_baronies[0].eu5_locations);
   EXPECT_TRUE(changes[0].new_baronies[2].eu5_locations.empty());
   ASSERT_EQ(2, changes[0].former_baronies.size());
   EXPECT_EQ("b_monaco", changes[0].former_baronies[0].barony);
   EXPECT_EQ(2022, changes[0].former_baronies[0].ck3_province);
}

TEST(MappersLandChangesTests, NewBaroniesTakeTheirLandFromTheirNeighbours)  // NOLINT : clang-tidy doens't like gtest
{
   auto mapper = OldMap();
   mapper.FitToSave(NewMap(),
       GameVersion("1.21.1.1"),
       {"b_leuven", "b_hasselt", "b_tienen", "b_ventimiglia", "b_gallipoli", "b_lecce"},
       kProvinces);

   EXPECT_EQ(Locations{"leuven"}, mapper.GetLocationsOfBarony("b_leuven"));
   EXPECT_EQ(Locations{"hasselt"}, mapper.GetLocationsOfBarony("b_hasselt"));
   EXPECT_EQ(std::vector<long long>{13363}, mapper.GetCK3Provinces("hasselt"));
   EXPECT_EQ(Locations{"ventimiglia"}, mapper.GetLocationsOfBarony("b_ventimiglia"));
   EXPECT_EQ(Locations{"lecce"}, mapper.GetLocationsOfBarony("b_lecce"));
}

TEST(MappersLandChangesTests, OlderSavesKeepTheOldLand)  // NOLINT : clang-tidy doens't like gtest
{
   // The save knows nothing of Hasselt, and its Monaco and Lecce are where the installed game has
   // other baronies.
   auto mapper = OldMap();
   mapper.FitToSave(NewMap(), GameVersion("1.20.3"), {"b_leuven", "b_monaco", "b_lecce"}, kProvinces);

   EXPECT_EQ((Locations{"leuven", "hasselt"}), mapper.GetLocationsOfBarony("b_leuven"));
   EXPECT_EQ(Locations{"ventimiglia"}, mapper.GetLocationsOfBarony("b_monaco"));
   EXPECT_EQ(Locations{"lecce"}, mapper.GetLocationsOfBarony("b_lecce"));
}

TEST(MappersLandChangesTests, LandStaysWithItsNeighboursWhenNobodyHoldsTheNewBarony)  // NOLINT
{
   auto mapper = OldMap();
   mapper.FitToSave(NewMap(), GameVersion("1.21.2"), {"b_leuven"}, kProvinces);

   EXPECT_EQ((Locations{"leuven", "hasselt"}), mapper.GetLocationsOfBarony("b_leuven"));
   EXPECT_TRUE(mapper.GetLocationsOfBarony("b_hasselt").empty());
}

TEST(MappersLandChangesTests, BaroniesTheGameDroppedAreFoundInNewerSavesToo)  // NOLINT : clang-tidy doens't like gtest
{
   // A campaign begun before the change and carried on after it may keep its old baronies.
   auto mapper = OldMap();
   mapper.FitToSave(NewMap(), GameVersion("1.21.2"), {"b_monaco"}, kProvinces);

   EXPECT_EQ(Locations{"ventimiglia"}, mapper.GetLocationsOfBarony("b_monaco"));
}

TEST(MappersLandChangesTests, MissingLandIsToldFromLandTooSmallToShow)  // NOLINT : clang-tidy doens't like gtest
{
   auto provinces = kProvinces;
   provinces.emplace("b_overlooked", 99999);
   auto mapper = OldMap();
   mapper.FitToSave(NewMap(),
       GameVersion("1.21.2"),
       {"b_tienen", "b_overlooked", "b_gallipoli", "b_lecce", "b_hasselt"},
       provinces);

   EXPECT_TRUE(mapper.GetLocationsOfBarony("b_tienen").empty());
   EXPECT_TRUE(mapper.IsKnownToHaveNoLocation("b_tienen"));
   // Lecce took the only location it had.
   EXPECT_TRUE(mapper.GetLocationsOfBarony("b_gallipoli").empty());
   EXPECT_TRUE(mapper.IsKnownToHaveNoLocation("b_gallipoli"));
   EXPECT_TRUE(mapper.GetLocationsOfBarony("b_overlooked").empty());
   EXPECT_FALSE(mapper.IsKnownToHaveNoLocation("b_overlooked"));
   EXPECT_FALSE(mapper.IsKnownToHaveNoLocation("b_not_even_a_title"));
   EXPECT_FALSE(mapper.IsKnownToHaveNoLocation("b_hasselt"));
}

}  // namespace mappers
