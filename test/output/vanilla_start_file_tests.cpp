#include <set>
#include <string>

#include "gtest/gtest.h"
#include "src/output/out_file_classes/setup/vanilla_start_file.hpp"

namespace out
{

TEST(OutputVanillaStartFileTests, EntriesAboutOnlyKeptCountriesStay)  // NOLINT : clang-tidy doens't like gtest
{
   const std::string rivals =
       "diplomacy_manager = {\n"
       "\trival = { first = FRA second = ENG }\n"
       "\trival = { first = AZT second = INC } # both kept\n"
       "\trival = { first = AZT second = ENG }\n"
       "}\n";

   const auto kept = KeepEntriesAbout(rivals, 1, {"AZT", "INC"});

   EXPECT_EQ(
       "diplomacy_manager = {\n"
       "\trival = { first = AZT second = INC } # both kept\n"
       "}\n",
       kept);
}

TEST(OutputVanillaStartFileTests, MultiLineEntriesAreJudgedWhole)  // NOLINT : clang-tidy doens't like gtest
{
   const std::string wars =
       "war_manager = {\n"
       "\tcivil_war = {\n"
       "\t\twar_name = { name = \"CIVIL_WAR_NAME\" first = { name = \"SCO\" } }\n"
       "\t\tattacker = { country = SBL }\n"
       "\t}\n"
       "\twar = {\n"
       "\t\tattacker = { country = AZT }\n"
       "\t\tdefender = { country = TLX } # TLX is not kept\n"
       "\t}\n"
       "\twar = {\n"
       "\t\tattacker = { country = AZT }\n"
       "\t\tdefender = { country = INC }\n"
       "\t}\n"
       "}\n";

   const auto kept = KeepEntriesAbout(wars, 1, {"AZT", "INC"});

   EXPECT_EQ(
       "war_manager = {\n"
       "\twar = {\n"
       "\t\tattacker = { country = AZT }\n"
       "\t\tdefender = { country = INC }\n"
       "\t}\n"
       "}\n",
       kept);
}

TEST(OutputVanillaStartFileTests, DeeperEntriesAndCommentsAreHandled)  // NOLINT : clang-tidy doens't like gtest
{
   const std::string personalities =
       "countries = {\n"
       "\tcountries = {\n"
       "\t\t# a comment naming FRA is not an entry\n"
       "\t\tFRA = { ai_personality = ai_expansionist }  # France\n"
       "\t\tAZT = { ai_personality = ai_aggressive }\n"
       "\t}\n"
       "}\n";

   const auto kept = KeepEntriesAbout(personalities, 2, {"AZT"});

   EXPECT_EQ(
       "countries = {\n"
       "\tcountries = {\n"
       "\t\t# a comment naming FRA is not an entry\n"
       "\t\tAZT = { ai_personality = ai_aggressive }\n"
       "\t}\n"
       "}\n",
       kept);
}

namespace
{
BuildingOwnership MakeOwnership()
{
   BuildingOwnership ownership;
   ownership.vanilla_owners = {{"stockholm", "SWE"},
       {"visby", "SWE"},
       {"bergen", "NOR"},
       {"cuzco", "INC"},
       {"toulouse", "FRA"},
       {"lyon", "FRA"}};
   ownership.current_owners = {{"stockholm", "DAN"},
       {"bergen", "NOR"},
       {"cuzco", "INC"},
       {"toulouse", "TOU"},
       {"lyon", "FRA"}};
   ownership.kept_tags = {"INC"};
   ownership.religions = {{"DAN", "catholic"}, {"NOR", "catholic"}, {"TOU", "catharism"}, {"FRA", "catholic"}};
   return ownership;
}
}  // namespace

TEST(OutputVanillaStartFileTests, ABuildingPassesToTheLandsNewOwner)  // NOLINT : clang-tidy doens't like gtest
{
   const auto fitted =
       FitBuilding("\tcastle = { tag = SWE level = 1 location = stockholm } # the Three Crowns\n", MakeOwnership());

   ASSERT_TRUE(fitted.has_value());
   EXPECT_EQ("\tcastle = { tag = DAN level = 1 location = stockholm } # the Three Crowns\n", *fitted);
}

TEST(OutputVanillaStartFileTests, BuildingsOnLandNobodyHoldsGo)  // NOLINT : clang-tidy doens't like gtest
{
   EXPECT_FALSE(FitBuilding("\tcastle = { tag = SWE level = 1 location = visby }\n", MakeOwnership()).has_value());
}

TEST(OutputVanillaStartFileTests,
    ForeignOwnedBuildingsStayOnlyBetweenKeptCountries)  // NOLINT : clang-tidy doens't like gtest
{
   // A Swedish building in Norway describes a 1337 relationship the converted world doesn't have.
   EXPECT_FALSE(FitBuilding("\tkontor = { tag = SWE level = 1 location = bergen }\n", MakeOwnership()).has_value());
}

TEST(OutputVanillaStartFileTests, KeptCountriesKeepTheirBuildings)  // NOLINT : clang-tidy doens't like gtest
{
   const std::string temple = "\ttemple = { tag = INC level = 2 location = cuzco }\n";

   EXPECT_EQ(temple, FitBuilding(temple, MakeOwnership()));
}

TEST(OutputVanillaStartFileTests, CardinalsSitOnlyInCatholicLands)  // NOLINT : clang-tidy doens't like gtest
{
   EXPECT_FALSE(
       FitBuilding("\tseat_of_cardinal = { tag = FRA level = 1 location = toulouse }\n", MakeOwnership()).has_value());
   EXPECT_TRUE(
       FitBuilding("\tseat_of_cardinal = { tag = FRA level = 1 location = lyon }\n", MakeOwnership()).has_value());
}

TEST(OutputVanillaStartFileTests, EntriesWithoutAnOwnerAreKept)  // NOLINT : clang-tidy doens't like gtest
{
   const std::string location = "\tstockholm = { rank = city }\n";

   EXPECT_EQ(location, FitBuilding(location, MakeOwnership()));
}

TEST(OutputVanillaStartFileTests, SaintsWhoNeverLivedGo)  // NOLINT : clang-tidy doens't like gtest
{
   const std::string religion =
       "\tcatholic = {\n"
       "\t\tsaint = { character = eng_edward_the_confessor country = ENG }\n"
       "\t\tsaint = { character = inc_pachacuti country = INC }\n"
       "\t\t#saint = { character = hun_istvan_i_arpad country = HUN } # not yet scripted\n"
       "\t}\n";

   EXPECT_EQ(
       "\tcatholic = {\n"
       "\t\tsaint = { character = inc_pachacuti country = INC }\n"
       "\t\t#saint = { character = hun_istvan_i_arpad country = HUN } # not yet scripted\n"
       "\t}\n",
       WithoutMissingCharacters(religion, {"inc_pachacuti"}));
}

TEST(OutputVanillaStartFileTests, WorksOfArtOutliveTheirMissingArtists)  // NOLINT : clang-tidy doens't like gtest
{
   const std::string art =
       "\tpainting = { artist = pap_simone_martini location = naples quality = 50 } # Saint Louis\n"
       "\tregalia = { artist = inc_goldsmith location = cuzco quality = 40 }\n";

   EXPECT_EQ(
       "\tpainting = { location = naples quality = 50 } # Saint Louis\n"
       "\tregalia = { artist = inc_goldsmith location = cuzco quality = 40 }\n",
       WithoutMissingCharacters(art, {"inc_goldsmith"}));
}

TEST(OutputVanillaStartFileTests, CK3BuildingsJoinEU5sOwnWithoutDoubling)  // NOLINT : clang-tidy doens't like gtest
{
   // Dublin is a town, where EU5 has no market villages.
   const std::string existing =
       "locations={\n\tdublin = { rank = town }\n}\n"
       "building_manager = {\n\tcastle = { tag = SWE level = 1 location = stockholm }\n}\n";
   const std::vector<eu5::ConvertedBuilding> buildings = {{"castle", "stockholm", "SWE"},
       {"stockade", "stockholm", "SWE"},
       {"market_village", "stockholm", "SWE"},
       {"stockade", "uppsala", "SWE"},
       {"market_village", "dublin", "DUB"}};

   EXPECT_EQ(
       "\tmarket_village = { tag = SWE level = 1 location = stockholm }\n"
       "\tstockade = { tag = SWE level = 1 location = uppsala }\n",
       WriteConvertedBuildings(buildings, existing));
}

TEST(OutputVanillaStartFileTests, ConvertedFortsStayWithinTheFortLimit)  // NOLINT : clang-tidy doens't like gtest
{
   // Sweden already has a castle from EU5, and room for two and a half; castles go before stockades.
   const std::string existing = "building_manager = {\n\tcastle = { tag = SWE level = 1 location = stockholm }\n}\n";
   const std::vector<eu5::ConvertedBuilding> buildings = {{"stockade", "uppsala", "SWE"},
       {"stockade", "visby", "SWE"},
       {"castle", "kalmar", "SWE"},
       {"stockade", "orebro", "SWE"},
       {"market_village", "orebro", "SWE"},
       {"castle", "bergen", "NOR"}};

   EXPECT_EQ(
       "\tstockade = { tag = SWE level = 1 location = uppsala }\n"
       "\tcastle = { tag = SWE level = 1 location = kalmar }\n"
       "\tmarket_village = { tag = SWE level = 1 location = orebro }\n",
       WriteConvertedBuildings(buildings, existing, {{"SWE", 2.5}, {"NOR", 0.5}}));
}

TEST(OutputVanillaStartFileTests, ArtifactsAreKeptWhereTheirOwnersRule)  // NOLINT : clang-tidy doens't like gtest
{
   const std::vector<eu5::ConvertedWorkOfArt> works = {{.type = "regalia",
       .location = "rome",
       .quality = 50,
       .creation_date = date("1336.1.1"),
       .key = "ck3_artifact_1",
       .name = "Papal Tiara"}};

   EXPECT_EQ(
       "\tregalia = { location = rome origin = rome quality = 50 creation_date = 1336.1.1 key = ck3_artifact_1 }\n",
       WriteWorksOfArt(works));
}

TEST(OutputVanillaStartFileTests, TheFortLimitGrowsWithLandAndRank)  // NOLINT : clang-tidy doens't like gtest
{
   EXPECT_DOUBLE_EQ(1.5, FortLimitFor(5, "rank_county"));
   EXPECT_DOUBLE_EQ(46.9, FortLimitFor(449, "rank_kingdom"));
   EXPECT_DOUBLE_EQ(5.0, FortLimitFor(20, "rank_empire"));
}

TEST(OutputVanillaStartFileTests, EntriesGoIntoTheirOwnSection)  // NOLINT : clang-tidy doens't like gtest
{
   // The shape of EU5 1.4's 27_armies.txt: armies before its last brace would be among the sieges.
   const std::string armies =
       "# Scaliger War\n"
       "unit_manager = {\n"
       "}\n"
       "unit_manager = {\n"
       "\tlevy = { country = MOR }\n"
       "} # } the second\n"
       "\n"
       "siege_manager = {\n"
       "}\n";

   EXPECT_EQ(
       "# Scaliger War\n"
       "unit_manager = {\n"
       "}\n"
       "unit_manager = {\n"
       "\tlevy = { country = MOR }\n"
       "\tarmy = { country = FRA }\n"
       "} # } the second\n"
       "\n"
       "siege_manager = {\n"
       "}\n",
       AddToSection(armies, "unit_manager", "\tarmy = { country = FRA }\n"));
   EXPECT_EQ("a = { b }\n", AddToSection("a = { }\n", "a", "b "));
}

TEST(OutputVanillaStartFileTests, AMissingSectionIsMade)  // NOLINT : clang-tidy doens't like gtest
{
   EXPECT_EQ("siege_manager = {\n}\n\nunit_manager = {\n\tarmy = { country = FRA }\n}\n",
       AddToSection("siege_manager = {\n}\n", "unit_manager", "\tarmy = { country = FRA }\n"));
}

TEST(OutputVanillaStartFileTests, EntriesAboutTakenPlacesGo)  // NOLINT : clang-tidy doens't like gtest
{
   // The siege of Tlemcen names no country, but nobody besieges the converted world's.
   const std::string sieges =
       "locations = {\n"
       "\ttlemcen = {\n"
       "\t\tsiege = 8\n"
       "\t}\n"
       "\tcuzco = {\n"
       "\t\tsiege = 2\n"
       "\t}\n"
       "}\n";

   EXPECT_EQ("locations = {\n\tcuzco = {\n\t\tsiege = 2\n\t}\n}\n", KeepEntriesAbout(sieges, 1, {}, {"tlemcen"}));
}

TEST(OutputVanillaStartFileTests, BuildingsGoOnlyToWhoCanHaveThem)  // NOLINT : clang-tidy doens't like gtest
{
   auto ownership = MakeOwnership();
   ownership.governments = {{"DAN", "monarchy"}, {"TOU", "republic"}, {"NOR", "monarchy"}};
   ownership.capitals = {{"DAN", "stockholm"}, {"TOU", "toulouse"}, {"NOR", "oslo"}};
   ownership.religion_groups = {{"DAN", "christian"}, {"TOU", "christian"}, {"NOR", "christian"}};
   ownership.reforms = {{"TOU", {"military_order_reform"}}};
   ownership.building_types.Add(
       "royal_court = { location_potential = { counts_as_capital = yes } "
       "country_potential = { government_type ?= government_type:monarchy } }\n"
       "madrasa = { country_potential = { religion.group = religion_group:muslim } }\n"
       "order_stronghold = { country_potential = { has_reform = government_reform:military_order_reform } }\n"
       "trade_office = { is_foreign = yes }\n"
       "castle = { }\n");
   const auto fits = [&ownership](const std::string& type, const std::string& tag, const std::string& location) {
      return FitBuilding("\t" + type + " = { tag = " + tag + " level = 1 location = " + location + " }\n", ownership)
          .has_value();
   };

   EXPECT_TRUE(fits("royal_court", "SWE", "stockholm"));
   EXPECT_FALSE(fits("royal_court", "NOR", "bergen"));    // not the capital
   EXPECT_FALSE(fits("royal_court", "FRA", "toulouse"));  // a republic now
   EXPECT_FALSE(fits("madrasa", "SWE", "stockholm"));
   EXPECT_TRUE(fits("order_stronghold", "FRA", "toulouse"));
   EXPECT_FALSE(fits("order_stronghold", "SWE", "stockholm"));
   // EU5 gives some of its own buildings to a country that doesn't hold the land: a castle is the
   // land's all the same, and a trade office never its own.
   EXPECT_TRUE(fits("castle", "SWE", "toulouse"));
   EXPECT_FALSE(fits("trade_office", "FRA", "toulouse"));
}

TEST(OutputVanillaStartFileTests, EU5sFortsStayWithinTheNewOwnersLimit)  // NOLINT : clang-tidy doens't like gtest
{
   const std::string forts =
       "building_manager = {\n"
       "\tstockade = { tag = PRU level = 1 location = elbing }\n"
       "\tcastle = { tag = PRU level = 1 location = malbork }\n"
       "\tcastle = { tag = PRU level = 1 location = torun }\n"
       "\tstockade = { tag = PRU level = 1 location = konigsberg }\n"
       "\tcathedral = { tag = PRU level = 1 location = konigsberg }\n"
       "\tcastle = { tag = INC level = 1 location = cuzco }\n"
       "}\n";

   // Room for two: the capital's stockade first, then a castle, then the other stockade.
   EXPECT_EQ(
       "building_manager = {\n"
       "\tstockade = { tag = PRU level = 1 location = elbing }\n"
       "\tcastle = { tag = PRU level = 1 location = malbork }\n"
       "\tstockade = { tag = PRU level = 1 location = konigsberg }\n"
       "\tcathedral = { tag = PRU level = 1 location = konigsberg }\n"
       "\tcastle = { tag = INC level = 1 location = cuzco }\n"
       "}\n",
       WithinFortLimits(forts, {{"PRU", 2.0}}, {{"PRU", "konigsberg"}}));
}

TEST(OutputVanillaStartFileTests, OrdersLoseHeadsWhoNeverLived)  // NOLINT : clang-tidy doens't like gtest
{
   EXPECT_EQ("\torder = {\n\t\tzeal = 85\n\t}\n",
       WithoutMissingCharacters("\torder = {\n\t\tzeal = 85\n\t\thead_character = nap_raymond_gramat\n\t}\n", {}));
}

}  // namespace out
