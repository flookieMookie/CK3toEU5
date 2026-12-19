#include <set>
#include <string>

#include "gtest/gtest.h"
#include "src/eu5_world/eu5_building_types.hpp"

namespace eu5
{

TEST(EU5WorldBuildingTypesTests, RulesComeFromEU5sDefinitions)  // NOLINT : clang-tidy doens't like gtest
{
   BuildingTypes types;
   types.Add(
       "trade_office = {\n"
       "\tis_foreign = yes\n"
       "\tcountry_potential = {\n"
       "\t\tNOR = { has_reform = government_reform:japanese_clan }\n"
       "\t}\n"
       "}\n"
       "royal_court = {\n"
       "\tis_foreign = no # built at home\n"
       "\tlocation_potential = {\n"
       "\t\tcounts_as_capital = yes\n"
       "\t}\n"
       "\tcountry_potential = {\n"
       "\t\tgovernment_type ?= government_type:monarchy\n"
       "\t}\n"
       "}\n"
       "order_headquarters = {\n"
       "\tlocation_potential = { counts_as_capital = yes }\n"
       "\tcountry_potential = { has_reform = government_reform:military_order_reform country_rank_level >= 2 }\n"
       "}\n"
       "stockade = { max_levels = 1 }\n");

   EXPECT_EQ(4, types.size());
   EXPECT_TRUE(types.RulesOf("trade_office").foreign);
   EXPECT_TRUE(types.RulesOf("trade_office").reform.empty());
   EXPECT_FALSE(types.RulesOf("royal_court").foreign);
   EXPECT_TRUE(types.RulesOf("royal_court").capital_only);
   EXPECT_EQ(std::set<std::string>{"monarchy"}, types.RulesOf("royal_court").governments);
   EXPECT_EQ("military_order_reform", types.RulesOf("order_headquarters").reform);
   EXPECT_FALSE(types.RulesOf("stockade").capital_only);
   EXPECT_FALSE(types.RulesOf("unheard_of").foreign);
}

TEST(EU5WorldBuildingTypesTests, OnlyWhatAlwaysHoldsIsARule)  // NOLINT : clang-tidy doens't like gtest
{
   // A chancery is open to several governments; the institute has a place of its own besides capitals.
   BuildingTypes types;
   types.Add(
       "chancery = {\n"
       "\tlocation_potential = { counts_as_capital = yes }\n"
       "\tcountry_potential = {\n"
       "\t\tOR = { government_type ?= government_type:monarchy government_type ?= government_type:tribe }\n"
       "\t}\n"
       "}\n"
       "institute_of_noble_maidens = {\n"
       "\tlocation_potential = { OR = { this = location:neva counts_as_capital = yes } }\n"
       "}\n"
       "alhambra = {\n"
       "\tcountry_potential = { OR = { government_type = government_type:monarchy culture = culture:andalusi } }\n"
       "}\n");

   EXPECT_EQ((std::set<std::string>{"monarchy", "tribe"}), types.RulesOf("chancery").governments);
   EXPECT_FALSE(types.RulesOf("institute_of_noble_maidens").capital_only);
   EXPECT_TRUE(types.RulesOf("alhambra").governments.empty());
}

TEST(EU5WorldBuildingTypesTests, ReligionsAreNamedInSeveralWays)  // NOLINT : clang-tidy doens't like gtest
{
   BuildingTypes types;
   types.Add(
       "orthodox_monastery = { country_potential = { religion ?= religion:orthodox } }\n"
       "madrasa = { country_potential = { religion ?= { group = religion_group:muslim } } }\n"
       "parish_church = { country_potential = { religion.group = religion_group:christian } }\n");

   EXPECT_EQ("orthodox", types.RulesOf("orthodox_monastery").religion);
   EXPECT_EQ("muslim", types.RulesOf("madrasa").religion_group);
   EXPECT_EQ("christian", types.RulesOf("parish_church").religion_group);
}

}  // namespace eu5
