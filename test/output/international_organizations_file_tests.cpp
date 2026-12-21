#include <set>
#include <string>

#include "gtest/gtest.h"
#include "src/output/out_file_classes/setup/international_organizations_file.hpp"

namespace out
{

namespace
{
OrganizationMembership MakeMembership()
{
   OrganizationMembership membership;
   membership.kept_tags = {"AZT", "INC"};
   membership.converted_religions = {{"PAP", "catholic"},
       {"BYZ", "orthodox"},
       {"SER", "catholic"},
       {"HAB", "catholic"}};
   membership.characters = {"azt_tenoch"};
   return membership;
}
}  // namespace

TEST(OutputInternationalOrganizationsTests,
    AChurchKeepsAConvertedLeaderOfItsFaith)  // NOLINT : clang-tidy doens't like gtest
{
   const std::string church =
       "\tadd_international_organization = {\n"
       "\t\ttype = catholic_church\n"
       "\t\tmembers = { PAP }\n"
       "\t\tleader = PAP\n"
       "\t\truler_term = { character = pap_benedetto_xii start_date = 1334.12.20 }\n"
       "\t}\n";

   const auto fitted = FitOrganization(church, MakeMembership());

   ASSERT_TRUE(fitted.has_value());
   EXPECT_EQ(
       "\tadd_international_organization = {\n"
       "\t\ttype = catholic_church\n"
       "\t\tmembers = { PAP }\n"
       "\t\tleader = PAP\n"
       "\t}\n",
       *fitted);
}

TEST(OutputInternationalOrganizationsTests, MembersNoLongerOfTheFaithLeave)  // NOLINT : clang-tidy doens't like gtest
{
   const std::string patriarchate =
       "\tadd_international_organization = {\n"
       "\t\ttype = autocephalous_patriarchate\n"
       "\t\tmembers = {\n"
       "\t\t\tBYZ SER NOV # Serbia converted Catholic; Novgorod was replaced\n"
       "\t\t}\n"
       "\t\tvariables = { religion = religion:orthodox seat = location:constantinople }\n"
       "\t}\n";

   const auto fitted = FitOrganization(patriarchate, MakeMembership());

   ASSERT_TRUE(fitted.has_value());
   EXPECT_NE(std::string::npos, fitted->find("members = { BYZ }"));
   EXPECT_NE(std::string::npos, fitted->find("seat = location:constantinople"));
}

TEST(OutputInternationalOrganizationsTests, PoliticalOnesNeedTheirLeaderKept)  // NOLINT : clang-tidy doens't like gtest
{
   const std::string hre =
       "\tadd_international_organization = {\n"
       "\t\ttype = hre\n"
       "\t\tmembers = { HAB AZT }\n"
       "\t\tleader = HAB\n"
       "\t}\n";

   // HAB converted, and a converted country keeps a political membership by tag alone never.
   EXPECT_FALSE(FitOrganization(hre, MakeMembership()).has_value());
}

TEST(OutputInternationalOrganizationsTests, EmptyOrganizationsGo)  // NOLINT : clang-tidy doens't like gtest
{
   const std::string sect =
       "\tadd_international_organization = {\n"
       "\t\ttype = sect\n"
       "\t\tmembers = { DAI SSG }\n"
       "\t\tvariables = { religion = religion:mahayana }\n"
       "\t}\n";

   EXPECT_FALSE(FitOrganization(sect, MakeMembership()).has_value());
}

namespace
{
const std::string kEmpire =
    "\tadd_international_organization = {\n"
    "\t\ttype = hre\n"
    "\t\tcreation_date = 962.2.2\n"
    "\n"
    "\t\tmap_color = hsv360 { 40 50 70 }\n"
    "\t\tmembers = { UBV HAB # } not the end\n"
    "\t\tBOH }\n"
    "\t\tleader = UBV\n"
    "\t\tregions = { south_german_region }\n"
    "\t\tlocations = { trevoux }\n"
    "\t\temperor = { UBV }\n"
    "\t\telector = { BOH }\n"
    "\t\tprimas_germaniae = { SLZ }\n"
    "\t\tlaws = {\n"
    "\t\t\thre_religion_catholic\n"
    "\t\t\tonly_imperial_religion_policy\n"
    "\t\t\tno_golden_bull_policy\n"
    "\t\t}\n"
    "\t\truler_term = { character = ubv_ludwig_iv_wittelsbach start_date = 1322.9.28 regnal_number = 4 }\n"
    "\t\tregnal_numbers = { name_charles = 3 }\n"
    "\t\tvariables = { imperial_authority = 5 }\n"
    "\t}\n";

eu5::HolyRomanEmpire MakeEmpire()
{
   eu5::HolyRomanEmpire empire;
   empire.emperor = "BDE";
   empire.religion = "catholic";
   empire.members = {"BDE", "SAX", "BAV", "MAI"};
   empire.electors = {"SAX"};
   empire.archbishop_electors = {"MAI"};
   empire.princes = {"BAV"};
   empire.reign_start = date("1320.5.6");
   return empire;
}
}  // namespace

TEST(OutputInternationalOrganizationsTests, TheEmpireIsTheConvertedOne)  // NOLINT : clang-tidy doens't like gtest
{
   const auto refounded = RefoundEmpire(kEmpire,
       MakeEmpire(),
       {"baden", "mainz"},
       "ck3_char_7",
       {"hre_religion_catholic", "hre_religion_lutheran"});

   ASSERT_TRUE(refounded.has_value());
   EXPECT_EQ(
       "\tadd_international_organization = {\n"
       "\t\ttype = hre\n"
       "\t\tcreation_date = 962.2.2\n"
       "\t\tmap_color = hsv360 { 40 50 70 }\n"
       "\t\tmembers = {\n\t\t\tBDE SAX BAV MAI\n\t\t}\n"
       "\t\tleader = BDE\n"
       "\t\tlocations = {\n\t\t\tbaden mainz\n\t\t}\n"
       "\t\temperor = {\n\t\t\tBDE\n\t\t}\n"
       "\t\telector = {\n\t\t\tSAX\n\t\t}\n"
       "\t\tarchbishop_elector = {\n\t\t\tMAI\n\t\t}\n"
       "\t\timperial_prince = {\n\t\t\tBAV\n\t\t}\n"
       "\t\truler_term = { character = ck3_char_7 start_date = 1320.5.6 }\n"
       "\t\tlaws = {\n"
       "\t\t\thre_religion_catholic\n"
       "\t\t\tonly_imperial_religion_policy\n"
       "\t\t\tno_golden_bull_policy\n"
       "\t\t}\n"
       "\t\tvariables = { imperial_authority = 5 }\n"
       "\t}\n",
       *refounded);
}

TEST(OutputInternationalOrganizationsTests, TheEmpiresReligionIsItsEmperors)  // NOLINT : clang-tidy doens't like gtest
{
   const std::set<std::string> laws = {"hre_religion_catholic", "hre_religion_lutheran"};
   auto empire = MakeEmpire();
   empire.religion = "lutheran";
   const auto lutheran = RefoundEmpire(kEmpire, empire, {}, "", laws);
   ASSERT_TRUE(lutheran.has_value());
   EXPECT_NE(std::string::npos, lutheran->find("hre_religion_lutheran\n\t\t\tonly_imperial_religion_policy"));
   EXPECT_EQ(std::string::npos, lutheran->find("hre_religion_catholic"));
   EXPECT_EQ(std::string::npos, lutheran->find("ruler_term"));

   // EU5 has no law for an Orthodox Empire, and an emperor of another faith than the Empire's can't be one.
   empire.religion = "orthodox";
   const auto orthodox = RefoundEmpire(kEmpire, empire, {}, "", laws);
   ASSERT_TRUE(orthodox.has_value());
   EXPECT_NE(std::string::npos, orthodox->find("laws = {\n\t\t\tno_golden_bull_policy\n\t\t}"));
}

TEST(OutputInternationalOrganizationsTests, OnlyAnEntryWithMembersIsAnEmpire)  // NOLINT : clang-tidy doens't like gtest
{
   EXPECT_FALSE(RefoundEmpire("\tadd_international_organization = {\n\t\ttype = hre\n\t}\n", MakeEmpire(), {}, "", {})
           .has_value());
}

TEST(OutputInternationalOrganizationsTests,
    TheMandateGoesToWhoeverHoldsItNow)  // NOLINT : clang-tidy doens't like gtest
{
   const std::string yuan =
       "\tadd_international_organization = {\n"
       "\t\ttype = middle_kingdom\n"
       "\t\tmembers = { CHI DAI }\n"
       "\t\tregions = { north_china_region }\n"
       "\t\tleader = CHI\n"
       "\t\tcelestial_governor = { KOR }\n"
       "\t\truler_term = { character = kublai_khan start_date = 1271.12.18 }\n"
       "\t\tvariables = { celestial_authority = 75 num_of_celestial_governors = 1 }\n"
       "\t}\n";
   eu5::MiddleKingdom middle_kingdom;
   middle_kingdom.emperor = "SNG";
   middle_kingdom.members = {"SNG", "NZH"};
   middle_kingdom.reign_start = date(1330, 1, 1);
   const auto refounded = RefoundMiddleKingdom(yuan, middle_kingdom, "ck3_char_9");
   ASSERT_TRUE(refounded.has_value());
   EXPECT_EQ(
       "\tadd_international_organization = {\n"
       "\t\ttype = middle_kingdom\n"
       "\t\tmembers = {\n\t\t\tSNG NZH\n\t\t}\n"
       "\t\tleader = SNG\n"
       "\t\truler_term = { character = ck3_char_9 start_date = 1330.1.1 }\n"
       "\t\tregions = { north_china_region }\n"
       "\t\tvariables = { celestial_authority = 75 num_of_celestial_governors = 0 }\n"
       "\t}\n",
       *refounded);
}

}  // namespace out
