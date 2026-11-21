#include <sstream>

#include "gtest/gtest.h"
#include "src/ck3_world/religions/faith.hpp"

namespace ck3
{

TEST(CK3WorldFaithTests, FaithIDLoads)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream input;
   const Faith faith(input, 42);

   ASSERT_EQ(42, faith.GetID());
}

TEST(CK3WorldFaithTests, LoadValuesDefaultToBlank)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream input;
   const Faith faith(input, 1);

   ASSERT_TRUE(faith.GetTag().empty());
   ASSERT_TRUE(faith.GetDoctrines().empty());
   ASSERT_EQ(faith.GetReligion().GetID(), -1);
   ASSERT_FALSE(faith.GetReligionHead().has_value());
   ASSERT_TRUE(faith.GetCustomName().empty());
   ASSERT_TRUE(faith.GetCustomAdjective().empty());
   ASSERT_TRUE(faith.GetDescription().empty());
   ASSERT_TRUE(faith.GetFaithType().empty());
   ASSERT_TRUE(faith.GetIconPath().empty());
   ASSERT_TRUE(faith.IsReformed());
}

TEST(CK3WorldFaithTests, FaithPrimitivesCanBeLoaded)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream input;
   input << "tag=\"akom_pagan\"\n";
   input << "color=rgb { 229 178 76 }icon=\"i\\c\\on_path.dds\"\n";
   input << "doctrine=\"tenet_adorcism\"\n";
   input << "doctrine=\"doctrine_monogamy\"\n";
   input << "doctrine=\"doctrine_deviancy_shunned\"\n";
   input << "religion = 7\n";
   input << "name = \"Custom Name\"\n";
   input << "adjective = \"Custom Adj\"\n";
   input << "desc = \"Custom Desc\"\n";
   input << "icon = \"gfx/icon.dds\"\n";
   input << "faith_type = daoxue\n";
   input << "religious_head=42\n";
   input << "variables = { \"a bunch of nonsense \nreally\"}";

   const Faith faith(input, 41);

   ASSERT_EQ("akom_pagan", faith.GetTag());
   ASSERT_EQ(2, faith.GetDoctrines().size());
   ASSERT_EQ(1, faith.GetTenets().size());
   ASSERT_TRUE(faith.GetTenets().contains("tenet_adorcism"));
   ASSERT_TRUE(faith.GetDoctrines().contains("doctrine_monogamy"));
   ASSERT_TRUE(faith.GetDoctrines().contains("doctrine_deviancy_shunned"));
   ASSERT_EQ(7, faith.GetReligion().GetID());
   ASSERT_EQ("Custom Name", faith.GetCustomName());
   ASSERT_EQ("Custom Adj", faith.GetCustomAdjective());
   ASSERT_EQ("Custom Desc", faith.GetDescription());
   ASSERT_EQ("gfx/icon.dds", faith.GetIconPath());
   ASSERT_EQ("daoxue", faith.GetFaithType());
   ASSERT_TRUE(faith.IsReformed());
   ASSERT_EQ(faith.GetReligionHead()->GetID(), 42);  // NOLINT(bugprone-unchecked-optional-access)
}


TEST(CK3WorldFaithTests, UnreformedFaithLoaded)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream input;
   input << "tag=\"akom_pagan\"\n";
   input << "color=rgb { 229 178 76 }icon=\"i\\c\\on_path.dds\"\n";
   input << "doctrine=\"tenet_adorcism\"\n";
   input << "doctrine=\"doctrine_monogamy\"\n";
   input << "doctrine=\"doctrine_deviancy_shunned\"\n";
   input << "doctrine=west_african_unreformed_faith_doctrine\n";
   input << "religion = 7\n";
   input << "name = \"Custom Name\"\n";
   input << "adjective = \"Custom Adj\"\n";
   input << "desc = \"Custom Desc\"\n";
   input << "icon = \"gfx/icon.dds\"\n";
   input << "faith_type = daoxue\n";
   input << "variables = { \"a bunch of nonsense \nreally\"}";

   const Faith faith(input, 42);

   ASSERT_EQ("akom_pagan", faith.GetTag());
   ASSERT_FALSE(faith.IsReformed());
}

TEST(CK3WorldFaithTests, MissingReligiousHeadCanBeLoaded)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream input;
   input << "tag=\"akom_pagan\"\n";
   input << "religious_head=4294967295\n";

   const Faith faith(input, 42);

   ASSERT_EQ("akom_pagan", faith.GetTag());
   ASSERT_FALSE(faith.GetReligionHead().has_value());
}

TEST(CK3WorldFaithTests, TenetsHaveAStanding)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream input;
   input << "tag=\"roman_rite\"\n";
   input << "tenets={ { tenet=\"tenet_dulia\" status=permitted } { tenet=\"tenet_gnosticism\" status=prohibited } }\n";
   input << "tenet=\"tenet_communion\"\n";
   input << "doctrine=\"tenet_armed_pilgrimages\"\n";  // as CK3 wrote a tenet before 1.20
   const Faith faith(input, 0);

   EXPECT_EQ("permitted", faith.GetTenetStatus("tenet_dulia"));
   EXPECT_EQ("prohibited", faith.GetTenetStatus("tenet_gnosticism"));
   EXPECT_EQ("core", faith.GetTenetStatus("tenet_communion"));
   EXPECT_EQ("core", faith.GetTenetStatus("tenet_armed_pilgrimages"));
   EXPECT_FALSE(faith.GetTenetStatus("tenet_hyperdulia").has_value());
}

TEST(CK3WorldFaithTests, ACampaignsOwnFaithIsToldFromCK3s)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream historical;
   historical << "tag=\"iconoclast\" historical=yes name=\"Iconoclasm\"";
   EXPECT_FALSE(Faith(historical, 23).IsCampaignMade());

   std::stringstream campaign;
   campaign << "tag=\"joachimite\" historical=no name=\"Joachimism\" color=rgb { 10 20 30 }";
   const Faith joachimism(campaign, 22);
   EXPECT_TRUE(joachimism.IsCampaignMade());
   ASSERT_TRUE(joachimism.GetColor().has_value());
   EXPECT_EQ((std::array{10, 20, 30}), joachimism.GetColor()->getRgbComponents());

   // Before CK3 1.20 only a campaign's own faiths carried a name.
   std::stringstream old_historical;
   old_historical << "tag=\"insular_celtic\"";
   EXPECT_FALSE(Faith(old_historical, 3).IsCampaignMade());
   std::stringstream old_campaign;
   old_campaign << "tag=\"faith_1234\" name=\"Ancient Ways\"";
   EXPECT_TRUE(Faith(old_campaign, 4).IsCampaignMade());
}

}  // namespace ck3