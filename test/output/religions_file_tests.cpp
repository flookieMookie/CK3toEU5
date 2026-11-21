#include <external/commonItems/Localization/LocalizationDatabase.h>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "gtest/gtest.h"
#include "src/eu5_world/eu5_game_definitions.hpp"
#include "src/output/out_file_classes/setup/religions_file.hpp"

namespace
{
// Catholicism as EU5 1.4 defines it, shortened.
const std::string kCatholic =
    "catholic = {\n"
    "\tcolor = religion_catholic\n"
    "\tgroup = christian\n"
    "\n"
    "\thas_religious_head = yes\n"
    "\thas_cardinals = yes\n"
    "\thas_canonization = yes\n"
    "\n"
    "\timportant_country = PAP\n"
    "\n"
    "\tdefinition_modifier = {\n"
    "\t\tmonthly_religious_influence = 0.1\n"
    "\t\tcountry_allow_canonization = yes\n"
    "\t\tblock_from_change_to_empire_rank_catholic = yes\n"
    "\t\ttolerance_heathen = 1 # a comment\n"
    "\t}\n"
    "\t\n"
    "\topinions = {\n"
    "\t\torthodox = kindred\n"
    "\t\tsunni = enemy\n"
    "\t}\n"
    "\t\n"
    "\ttags = { catholic_gfx western_christian_gfx christian_gfx abrahamic_gfx }\n"
    "}";

// A religion that has none of what a converted one may add.
const std::string kPlain =
    "plain = {\n"
    "\tcolor = religion_plain\n"
    "\tgroup = pagan\n"
    "\tenable = 1100.1.1\n"
    "}";

bool Balanced(const std::string& text)
{
   int depth = 0;
   for (const char character: text)
   {
      depth += character == '{' ? 1 : (character == '}' ? -1 : 0);
      if (depth < 0)
      {
         return false;
      }
   }
   return depth == 0;
}

int Occurrences(const std::string& text, const std::string& part)
{
   int count = 0;
   for (auto position = text.find(part); position != std::string::npos; position = text.find(part, position + 1))
   {
      ++count;
   }
   return count;
}

eu5::CustomReligion Joachimism()
{
   eu5::CustomReligion religion;
   religion.key = "ck3_joachimite";
   religion.base = "catholic";
   religion.base_block = kCatholic;
   religion.ck3_tag = "joachimite";
   return religion;
}
}  // namespace

namespace out
{

TEST(OutputReligionsFileTests, AReligionOfItsOwnIsItsBasesWithoutThePope)  // NOLINT : clang-tidy doens't like gtest
{
   auto religion = Joachimism();
   religion.color = std::array{10, 20, 30};
   const auto block = CustomReligionBlock(religion);

   EXPECT_TRUE(block.starts_with("ck3_joachimite = {\n"));
   EXPECT_TRUE(Balanced(block));
   EXPECT_NE(std::string::npos, block.find("\tcolor = rgb { 10 20 30 }\n"));
   EXPECT_EQ(std::string::npos, block.find("religion_catholic"));
   EXPECT_NE(std::string::npos, block.find("\tgroup = christian\n"));
   EXPECT_NE(std::string::npos, block.find("tags = { catholic_gfx"));
   // No pope, cardinals or Papal State of its own.
   EXPECT_EQ(std::string::npos, block.find("has_religious_head"));
   EXPECT_EQ(std::string::npos, block.find("has_cardinals"));
   EXPECT_EQ(std::string::npos, block.find("important_country"));
   EXPECT_EQ(std::string::npos, block.find("empire_rank_catholic"));
   // Its base's opinions, and a poor one of the base itself.
   EXPECT_NE(std::string::npos, block.find("\topinions = {\n\t\tcatholic = negative\n\t\torthodox = kindred\n"));
   // Nothing said about saints or pluralism leaves the base's own.
   EXPECT_NE(std::string::npos, block.find("\thas_canonization = yes\n"));
   EXPECT_NE(std::string::npos, block.find("\t\tcountry_allow_canonization = yes\n"));
   EXPECT_NE(std::string::npos, block.find("\t\ttolerance_heathen = 1"));
}

TEST(OutputReligionsFileTests, PluralismBecomesTolerance)  // NOLINT : clang-tidy doens't like gtest
{
   auto religion = Joachimism();
   religion.pluralism = "pluralistic";
   const auto pluralistic = CustomReligionBlock(religion);
   EXPECT_TRUE(Balanced(pluralistic));
   EXPECT_EQ(1, Occurrences(pluralistic, "tolerance_heathen = 1"));
   EXPECT_EQ(1, Occurrences(pluralistic, "\t\ttolerance_heretic = 1\n"));
   EXPECT_EQ(std::string::npos, pluralistic.find("tolerance_own"));

   religion.pluralism = "fundamentalist";
   const auto fundamentalist = CustomReligionBlock(religion);
   EXPECT_TRUE(Balanced(fundamentalist));
   // The base's tolerance of heathens gives way to the doctrine's.
   EXPECT_EQ(1, Occurrences(fundamentalist, "tolerance_heathen"));
   EXPECT_NE(std::string::npos, fundamentalist.find("\t\ttolerance_heathen = -1\n"));
   EXPECT_NE(std::string::npos, fundamentalist.find("\t\ttolerance_heretic = -1\n"));
   EXPECT_NE(std::string::npos, fundamentalist.find("\t\ttolerance_own = 1\n"));
   // All within the definition's modifiers.
   const auto modifiers = fundamentalist.find("definition_modifier = {");
   const auto opinions = fundamentalist.find("opinions = {");
   EXPECT_LT(modifiers, fundamentalist.find("tolerance_own"));
   EXPECT_LT(fundamentalist.find("tolerance_own"), opinions);
}

TEST(OutputReligionsFileTests, OnlyAFaithThatPermitsSaintsCanonises)  // NOLINT : clang-tidy doens't like gtest
{
   auto religion = Joachimism();
   religion.venerates_saints = false;
   const auto without = CustomReligionBlock(religion);
   EXPECT_TRUE(Balanced(without));
   EXPECT_EQ(std::string::npos, without.find("canonization"));
   EXPECT_NE(std::string::npos, without.find("monthly_religious_influence = 0.1"));

   eu5::CustomReligion plain;
   plain.key = "ck3_plain";
   plain.base = "plain";
   plain.base_block = kPlain;
   plain.venerates_saints = true;
   plain.pluralism = "pluralistic";
   const auto with = CustomReligionBlock(plain);
   EXPECT_TRUE(Balanced(with));
   EXPECT_NE(std::string::npos, with.find("\thas_canonization = yes\n"));
   EXPECT_NE(std::string::npos, with.find("\tdefinition_modifier = {\n"));
   EXPECT_NE(std::string::npos, with.find("\t\tcountry_allow_canonization = yes\n"));
   EXPECT_NE(std::string::npos, with.find("\t\ttolerance_heretic = 1\n"));
   // A base without opinions still gets one of itself, and a converted faith exists already.
   EXPECT_NE(std::string::npos, with.find("\topinions = {\n\t\tplain = negative\n\t}\n"));
   EXPECT_EQ(std::string::npos, with.find("enable"));
   EXPECT_NE(std::string::npos, with.find("\tcolor = religion_plain\n"));
}

TEST(OutputReligionsFileTests, AFaithKeepsCK3sNameInEveryLanguage)  // NOLINT : clang-tidy doens't like gtest
{
   commonItems::LocalizationDatabase names("english", {"french"});
   std::stringstream english;
   english << "l_english:\n iconoclast:0 \"Iconoclasm\"\n iconoclast_adj:0 \"Iconoclast\"\n"
           << " iconoclast_desc:0 \"Against images.\"\n adamites_desc:0 \"[GetFaith.GetName] and more\"\n";
   std::stringstream french;
   french << "l_french:\n iconoclast:0 \"Iconoclasme\"\n iconoclast_adj:0 \"Iconoclaste\"\n";
   ASSERT_GT(names.ScrapeStream(english), 0);
   ASSERT_GT(names.ScrapeStream(french), 0);

   eu5::CustomReligion iconoclasm;
   iconoclasm.key = "ck3_iconoclast";
   iconoclasm.base = "orthodox";
   iconoclasm.ck3_tag = "iconoclast";
   iconoclasm.name = "Iconoclasm";  // as an English save has it
   const auto in_french = CustomReligionTexts(iconoclasm, names, "french");
   EXPECT_EQ("Iconoclasme", in_french.name);
   EXPECT_EQ("Iconoclaste", in_french.adjective);
   EXPECT_EQ("Against images.", in_french.description);  // French has none of its own

   // Renamed in the campaign, it is what the player called it everywhere.
   iconoclasm.name = "Breakers of Images";
   iconoclasm.adjective = "Image-breaking";
   const auto renamed = CustomReligionTexts(iconoclasm, names, "french");
   EXPECT_EQ("Breakers of Images", renamed.name);
   EXPECT_EQ("Image-breaking", renamed.adjective);
   EXPECT_EQ("An offshoot of $orthodox$, carried over from Crusader Kings III.", renamed.description);

   // Nothing to go on but its key; CK3's scripted text is no use to EU5.
   eu5::CustomReligion adamites;
   adamites.key = "ck3_adamites";
   adamites.base = "catholic";
   adamites.ck3_tag = "adamites";
   const auto unnamed = CustomReligionTexts(adamites, names, "english");
   EXPECT_EQ("Adamites", unnamed.name);
   EXPECT_EQ("Adamites", unnamed.adjective);
   EXPECT_EQ("An offshoot of $catholic$, carried over from Crusader Kings III.", unnamed.description);
}

TEST(OutputReligionsFileTests, EU5sReligionsAreReadWhole)  // NOLINT : clang-tidy doens't like gtest
{
   const auto root = std::filesystem::temp_directory_path() / "ck3toeu5_religions_tests";
   const auto folder = root / "game" / "in_game" / "common" / "religions";
   std::filesystem::create_directories(folder);
   {
      std::ofstream file(folder / "test.txt");
      file << "\xEF\xBB\xBF# religions\n"
           << kCatholic << "\n"
           << "sunni = { # with a comment {\n\tgroup = muslim\n\treligious_school = {\n\t\thanafi_school\n\t}\n}\n"
           << "\tnot_a_religion = { }\n";
   }
   const eu5::GameDefinitions definitions(root);
   std::filesystem::remove_all(root);

   EXPECT_EQ(kCatholic, definitions.GetReligionBlock("catholic"));
   EXPECT_TRUE(definitions.GetReligionBlock("sunni").ends_with("hanafi_school\n\t}\n}"));
   EXPECT_TRUE(definitions.ReligionHasSchools("sunni"));
   EXPECT_FALSE(definitions.ReligionHasSchools("catholic"));
   EXPECT_TRUE(definitions.GetReligionBlock("not_a_religion").empty());
   EXPECT_TRUE(definitions.GetReligionBlock("nowhere").empty());
}

}  // namespace out
