#include <sstream>

#include "gtest/gtest.h"
#include "src/ck3_world/religions/faith.hpp"
#include "src/eu5_world/eu5_country.hpp"

namespace eu5
{

TEST(EU5WorldCountryTests, CharacterNameKeysAreSharedByName)  // NOLINT : clang-tidy doens't like gtest
{
   EXPECT_EQ("ck3_name_louis", CharacterNameKey("Louis"));
   EXPECT_EQ(CharacterNameKey("Louis"), CharacterNameKey("louis"));
   EXPECT_EQ("ck3_name_al_mu_tazz", CharacterNameKey("Al-Mu'tazz"));
}

TEST(EU5WorldCountryTests, NamesWithNothingUsableHaveNoKey)  // NOLINT : clang-tidy doens't like gtest
{
   EXPECT_TRUE(CharacterNameKey("").empty());
   EXPECT_TRUE(CharacterNameKey("--").empty());
}

TEST(EU5WorldCountryTests, StartingGoldCarriesOverWithinEU5sRange)  // NOLINT : clang-tidy doens't like gtest
{
   EXPECT_EQ(452, StartingGoldFor(452.03832));
   EXPECT_EQ(0, StartingGoldFor(0.2));
   EXPECT_EQ(2500, StartingGoldFor(40000.0));
   EXPECT_EQ(-500, StartingGoldFor(-9000.0));
   EXPECT_EQ(-120, StartingGoldFor(-120.4));
}

TEST(EU5WorldCountryTests, SkillsBecomeAbilitiesOnEU5sScale)  // NOLINT : clang-tidy doens't like gtest
{
   EXPECT_EQ(15, AbilityFromSkill(0));
   EXPECT_EQ(45, AbilityFromSkill(5));  // CK3's average ruler, EU5's average character
   EXPECT_EQ(75, AbilityFromSkill(10));
   EXPECT_EQ(100, AbilityFromSkill(30));
   EXPECT_EQ(0, AbilityFromSkill(-5));
}

TEST(EU5WorldCountryTests, EscapedNamesAreRestored)  // NOLINT : clang-tidy doens't like gtest
{
   // The character only tells names that sound alike apart; CK3 shows Cui.
   EXPECT_EQ("Cui", CleanCK3Name("Cui_6F3C"));
   EXPECT_EQ("Shimin", CleanCK3Name("Shimin_4E16_6C11"));
   // A name of nothing but characters keeps them.
   EXPECT_EQ("\xE6\xBC\xBC\xE6\xBC\xBC", CleanCK3Name("_6F3C_6F3C"));
   EXPECT_EQ("Ethelred", CleanCK3Name("E_thelred"));
   EXPECT_EQ("Sigfrit", CleanCK3Name("SigfriT_"));
}

TEST(EU5WorldCountryTests, WordsAfterAnUnderscoreAreNotEscapes)  // NOLINT : clang-tidy doens't like gtest
{
   // _Daba would be half a surrogate pair, which as UTF-8 made the whole localisation file invalid.
   EXPECT_EQ("Domnall Dabaill", CleanCK3Name("Domnall_Dabaill"));
   EXPECT_EQ("Abu Abdallah", CleanCK3Name("Abu_Abdallah"));
   EXPECT_EQ("Aillil Fland Becc", CleanCK3Name("Aillil_Fland_Becc"));
}

TEST(EU5WorldCountryTests, NicknamesAreKeyedByTheirText)  // NOLINT : clang-tidy doens't like gtest
{
   EXPECT_EQ("ck3_nick_the_great", NicknameKey("nick_the_great", "the Great"));
   // Two characters with CK3's culture nickname read differently, so they get different keys.
   EXPECT_EQ("ck3_nick_the_irish", NicknameKey("nick_the_own_culture", "the Irish"));
   EXPECT_TRUE(NicknameKey("", "").empty());
}

TEST(EU5WorldCountryTests, NicknamesUseCK3sTextWhereItIsPlain)  // NOLINT : clang-tidy doens't like gtest
{
   commonItems::LocalizationDatabase nicknames("english", {"french", "german"});
   std::stringstream english;
   english
       << "l_english:\n nick_the_great: \"the Great\"\n nick_the_bald: \"the Bald\"\n"
       << " nick_the_bald_ironic: \"$nick_the_bald$\"\n nick_the_own_culture: \"the [CHARACTER.GetCulture.GetName]\"\n";
   std::stringstream french;
   french << "l_french:\n nick_the_great: \"[CHARACTER.Custom('FR_LeLa')] Grand\"\n";
   std::stringstream german;
   german << "l_german:\n nick_the_great: \"der Gro\xC3\x9F"
             "e\"\n";
   ASSERT_GT(nicknames.ScrapeStream(english), 0);
   ASSERT_GT(nicknames.ScrapeStream(french), 0);
   ASSERT_GT(nicknames.ScrapeStream(german), 0);

   EXPECT_EQ("the Great", NicknameText("nick_the_great", "the Great", nicknames, "english"));
   EXPECT_EQ(
       "der Gro\xC3\x9F"
       "e",
       NicknameText("nick_the_great", "the Great", nicknames, "german"));
   // Scripted by gender in French, so the save's own text stands in.
   EXPECT_EQ("the Great", NicknameText("nick_the_great", "the Great", nicknames, "french"));
   EXPECT_EQ("the Bald", NicknameText("nick_the_bald_ironic", "the Bald", nicknames, "english"));
   EXPECT_EQ("the Irish", NicknameText("nick_the_own_culture", "the Irish", nicknames, "english"));
}

TEST(EU5WorldCountryTests, AFaithIsLookedUpByItsOwnName)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream input;
   input << "tag=\"catholic\"";
   const ck3::Faith faith(input, 13);
   EXPECT_EQ(std::vector<std::string>{"catholic"}, FaithTagsToTry(faith));
}

TEST(EU5WorldCountryTests, ARiteIsLookedUpByItsNameThenItsFaithsAndItsSiblings)  // NOLINT
{
   std::stringstream input;
   input << "tag=\"christian_faith\" main_rite=0";
   const auto christian = std::make_shared<ck3::Faith>(input, 12);
   const std::map<long long, std::shared_ptr<ck3::Faith>> faiths = {{12, christian}};
   const auto roman = std::make_shared<ck3::Faith>(0, "roman_rite", "", 12);
   const auto cathar = std::make_shared<ck3::Faith>(74, "cathar_rite", "", 12);
   roman->LinkParentFaith(faiths, roman);
   cathar->LinkParentFaith(faiths, cathar);

   // Its own name, without _rite as the faith used to be called, its faith with and without _faith,
   // then the faith's other rites, main one first.
   EXPECT_EQ((std::vector<std::string>{"cathar_rite", "cathar", "christian_faith", "christian", "roman_rite"}),
       FaithTagsToTry(*cathar));
}

TEST(EU5WorldCountryTests, ACountryFollowsItsRulersFaithNotItsLargest)  // NOLINT : clang-tidy doens't like gtest
{
   // An Orthodox emperor who conquered China: most of his subjects are Buddhist, the empire is not.
   const PopulationShares population = {{"mahayana", 9000.0}, {"orthodox", 800.0}, {"sunni", 300.0}};
   EXPECT_EQ("orthodox", ChooseStateReligion("orthodox", population));
}

TEST(EU5WorldCountryTests, ARulersFaithStandsEvenWhereNobodySharesIt)  // NOLINT : clang-tidy doens't like gtest
{
   // A Norse king of York, whose people are all Catholic.
   const PopulationShares population = {{"catholic", 900.0}, {"judaism", 10.0}};
   EXPECT_EQ("norse", ChooseStateReligion("norse", population));
}

TEST(EU5WorldCountryTests, AFaithEU5HasNoReligionForLeavesItToThePeople)  // NOLINT : clang-tidy doens't like gtest
{
   const PopulationShares population = {{"mahayana", 9000.0}, {"sunni", 300.0}, {"orthodox", 0.0}};
   EXPECT_EQ("mahayana", ChooseStateReligion(std::nullopt, population));
}

TEST(EU5WorldCountryTests, ACountryWithoutPeopleChoosesNothing)  // NOLINT : clang-tidy doens't like gtest
{
   EXPECT_FALSE(ChooseStateReligion(std::nullopt, {}).has_value());
   EXPECT_FALSE(ChoosePrimaryCulture("", {}, {}).has_value());
}

TEST(EU5WorldCountryTests, ACountryHasTheLargestOfItsRulersCultures)  // NOLINT : clang-tidy doens't like gtest
{
   // CK3's Greek covers several of EU5's cultures; the largest of them in the country is its own.
   const PopulationShares population = {{"han", 9000.0}, {"greek", 500.0}, {"pontic", 700.0}, {"turkish", 600.0}};
   EXPECT_EQ("pontic", ChoosePrimaryCulture("greek", {{"greek", 500.0}, {"pontic", 700.0}}, population));
}

TEST(EU5WorldCountryTests, ARulersCultureStandsEvenWhereNobodySharesIt)  // NOLINT : clang-tidy doens't like gtest
{
   // A Norse emperor of China is no Chinese.
   const PopulationShares population = {{"han", 9000.0}, {"turkish", 600.0}};
   EXPECT_EQ("norse", ChoosePrimaryCulture("norse", {}, population));
}

TEST(EU5WorldCountryTests, ACultureEU5HasNoPlaceForLeavesItToThePeople)  // NOLINT : clang-tidy doens't like gtest
{
   const PopulationShares population = {{"han", 9000.0}, {"turkish", 600.0}};
   EXPECT_EQ("han", ChoosePrimaryCulture("", {}, population));
   // Those on its own land first, though EU5 has only its own name for them.
   EXPECT_EQ("turkish", ChoosePrimaryCulture("", {{"turkish", 600.0}}, population));
}

TEST(EU5WorldCountryTests, ThereIsNoCountryWhereNobodyLives)  // NOLINT : clang-tidy doens't like gtest
{
   Country madeira("MAD", nullptr);
   EXPECT_FALSE(madeira.IsWritten());
   madeira.AddLocation("funchal");
   EXPECT_TRUE(madeira.IsWritten());
   madeira.SetUninhabited(true);
   EXPECT_FALSE(madeira.IsWritten());
}

TEST(EU5WorldCountryTests, EqualSharesGoToTheFirstByName)  // NOLINT : clang-tidy doens't like gtest
{
   const PopulationShares population = {{"sunni", 50.0}, {"hindu", 50.0}};
   EXPECT_EQ("hindu", ChooseStateReligion(std::nullopt, population));
}

TEST(EU5WorldCountryTests, EveryCK3GovernmentHasAnEU5One)  // NOLINT : clang-tidy doens't like gtest
{
   EXPECT_EQ("monarchy", GovernmentTypeFor("feudal_government"));
   EXPECT_EQ("monarchy", GovernmentTypeFor("clan_government"));
   EXPECT_EQ("monarchy", GovernmentTypeFor("mandala_government"));
   EXPECT_EQ("monarchy", GovernmentTypeFor("administrative_government"));
   EXPECT_EQ("tribe", GovernmentTypeFor("tribal_government"));
   EXPECT_EQ("tribe", GovernmentTypeFor("herder_government"));
   EXPECT_EQ("steppe_horde", GovernmentTypeFor("nomad_government"));
   EXPECT_EQ("theocracy", GovernmentTypeFor("theocracy_government"));
   // CK3 1.20 parted a bishop's realm from a theocracy.
   EXPECT_EQ("theocracy", GovernmentTypeFor("ecclesiastical_government"));
   EXPECT_EQ("theocracy", GovernmentTypeFor("holy_order_government"));
   EXPECT_EQ("republic", GovernmentTypeFor("republic_government"));
   EXPECT_EQ("republic", GovernmentTypeFor("merchant_government"));
   // A government a mod adds is a monarchy until said otherwise.
   EXPECT_EQ("monarchy", GovernmentTypeFor("some_mod_government"));
}

TEST(EU5WorldCountryTests, TitlesNamedWithTheirRankAreKnownByKey)  // NOLINT : clang-tidy doens't like gtest
{
   EXPECT_EQ(TitleNaming::kEmpire, TitleNamingOf("e_arabia"));
   EXPECT_EQ(TitleNaming::kEmpire, TitleNamingOf("e_hre"));
   EXPECT_EQ(TitleNaming::kPeople, TitleNamingOf("e_kirghiz_khanate"));
   EXPECT_EQ(TitleNaming::kPeople, TitleNamingOf("k_magyar"));
   EXPECT_EQ(TitleNaming::kPlain, TitleNamingOf("k_egypt"));
}

}  // namespace eu5
