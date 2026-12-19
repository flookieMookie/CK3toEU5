#include <gmock/gmock-matchers.h>

#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <string>

#include "gtest/gtest.h"
#include "src/ck3_world/cultures/culture.hpp"
#include "src/eu5_world/eu5_culture_resolver.hpp"
#include "src/eu5_world/eu5_game_definitions.hpp"
#include "src/mappers/culture_group_mapper/culture_group_mapper.hpp"
#include "src/mappers/culture_mapper/culture_mapper.hpp"
#include "src/mappers/language_mapper/language_mapper.hpp"

namespace eu5
{

namespace
{
const std::string kCultures = R"(
french = { language = french_language tags = { french_gfx } culture_groups = { french_group } }
burgundian = { language = burgundian_dialect tags = { french_gfx } culture_groups = { french_group } }
norman = { language = norman_dialect culture_groups = { french_group } }
norwegian = { language = norwegian_dialect tags = { norwegian_gfx } culture_groups = { scandinavian_group } }
breton = { language = breton_dialect tags = { breton_gfx } culture_groups = { celtic_group french_group } }
cornish = { language = breton_dialect tags = { english_gfx } culture_groups = { british_group celtic_group } }
welsh = { language = welsh_dialect tags = { welsh_gfx } culture_groups = { british_group celtic_group } }
galician = { language = galician_dialect culture_groups = { iberian_group } }
castilian = { language = castilian_dialect culture_groups = { iberian_group } }
novgorodian = { language = novgorodian_dialect culture_groups = { russian_group slavic_group } }
muscovite = { language = russian_dialect tags = { russian_gfx } culture_groups = { russian_group slavic_group } }
slovak = { language = slovak_dialect culture_groups = { carpathian_group slavic_group } }
prussian = { language = low_german_dialect culture_groups = { german_group } }
westphalian = { language = low_german_dialect culture_groups = { german_group } }
austrian = { language = upper_german_dialect culture_groups = { german_group } }
walloon = { language = francique_dialect culture_groups = { dutch_group french_group german_group } }
provencal = { language = occitan_dialect culture_groups = { french_group } }
moroccan = { language = maghrebi_dialect culture_groups = { arabic_group maghrebi_group } }
sanhaja = { language = tamazight_language culture_groups = { amazigh_group maghrebi_group } }
pruthenian = { language = western_baltic_dialect culture_groups = { baltic_group } }
avar_culture = { language = dagestanian_language culture_groups = { caucasian_group } }
nogai = { language = kipchak_language tags = { steppe_gfx } culture_groups = { turkic_group } }
coptic_culture = { language = coptic_language }
)";

const std::string kLanguages = R"(
french_language = { male_names = { name_louis name_charles } }
east_slavic_language = {
	family = slavic_language_family
	male_names = { name_boris name_gleb }
	dialects = {
		novgorodian_dialect = { }
		russian_dialect = { default = yes }
	}
}
brythonic_language = { dialects = { breton_dialect = { dynasty_names = { a b } } welsh_dialect = { } } }
)";

const std::string kGroupLinks = R"(
link = { eu5 = french_group heritage = heritage_frankish }
link = { eu5 = scandinavian_group heritage = heritage_north_germanic }
link = { eu5 = british_group eu5 = celtic_group heritage = heritage_brythonic }
link = { eu5 = iberian_group heritage = heritage_iberian }
link = { eu5 = russian_group eu5 = slavic_group heritage = heritage_east_slavic }
link = { eu5 = slavic_group heritage = heritage_west_slavic }
link = { eu5 = bohemian_group heritage = heritage_west_slavic language = language_czech_slovak }
link = { eu5 = baltic_group heritage = heritage_baltic }
link = { eu5 = turkic_group heritage = heritage_turkic }
link = { eu5 = french_group name_list = name_list_pictish }
link = { eu5 = german_group heritage = heritage_central_germanic }
link = { eu5 = dutch_group eu5 = german_group heritage = heritage_low_countries }
link = { eu5 = arabic_group eu5 = maghrebi_group heritage = heritage_arabic }
link = { eu5 = amazigh_group eu5 = maghrebi_group heritage = heritage_berber }
)";

const std::string kLanguageLinks = R"(
link = { eu5 = french_language ck3 = language_french }
link = { eu5 = galician_dialect ck3 = language_iberian name_list = name_list_galician }
link = { eu5 = castilian_dialect ck3 = language_iberian }
link = { eu5 = east_slavic_language ck3 = language_east_slavic }
link = { eu5 = brythonic_language ck3 = language_brythonic }
link = { eu5 = coptic_language ck3 = language_egyptian }
link = { eu5 = oghuric_language ck3 = language_oghur }
link = { eu5 = low_german_dialect ck3 = language_saxon }
link = { eu5 = upper_german_dialect ck3 = language_high_german }
link = { eu5 = dutch_dialect ck3 = language_dutch }
link = { eu5 = occitan_dialect ck3 = language_occitano_romance }
link = { eu5 = maghrebi_dialect ck3 = language_arabic }
link = { eu5 = tamazight_language ck3 = language_berber }
)";

const std::string kCultureLinks = R"(
link = { eu5 = slovak ck3 = slovien }
link = { eu5 = pruthenian ck3 = prussian }
link = { ck3 = avar }
)";

class EU5WorldCultureResolverTests: public testing::Test
{
  protected:
   EU5WorldCultureResolverTests():
       folder_(MakeEU5()),
       definitions_(folder_),
       groups_(Stream(group_links_, kGroupLinks)),
       languages_(Stream(language_links_, kLanguageLinks)),
       cultures_(Stream(culture_links_, kCultureLinks)),
       resolver_(definitions_, groups_, languages_, &cultures_)
   {
      std::filesystem::remove_all(folder_);
   }

   static std::filesystem::path MakeEU5()
   {
      const auto root = std::filesystem::temp_directory_path() / "ck3toeu5_culture_resolver_tests";
      const auto game = root / "game" / "in_game";
      for (const auto& [folder, text]: std::map<std::filesystem::path, std::string>{
               {game / "setup" / "countries", "FRA = { }\n"},
               {game / "common" / "cultures", kCultures},
               {game / "common" / "languages", kLanguages},
           })
      {
         std::filesystem::create_directories(folder);
         std::ofstream(folder / "00_test.txt") << text;
      }
      return root;
   }

   static std::istream& Stream(std::stringstream& stream, const std::string& text)
   {
      stream << text;
      return stream;
   }

   // One of CK3's own cultures, as a save has it.
   static std::shared_ptr<ck3::Culture> MakeCulture(const std::string& name,
       const std::string& heritage,
       const std::string& language)
   {
      std::stringstream input("culture_template = " + name + "\nheritage = heritage_" + heritage +
                              "\nlanguage = language_" + language + "\nname_list = name_list_" + name + "\n");
      return std::make_shared<ck3::Culture>(input, 1);
   }

  private:
   std::stringstream group_links_;
   std::stringstream language_links_;
   std::stringstream culture_links_;

  protected:
   std::filesystem::path folder_;
   GameDefinitions definitions_;
   mappers::CultureGroupMapper groups_;
   mappers::LanguageMapper languages_;
   mappers::CultureMapper cultures_;
   CultureResolver resolver_;
};
}  // namespace

TEST_F(EU5WorldCultureResolverTests, EU5sDetailIsPartOfTheCK3Culture)  // NOLINT : clang-tidy doens't like gtest
{
   const auto french = MakeCulture("french", "frankish", "french");

   EXPECT_EQ(true, resolver_.IsPartOf("burgundian", *french));
   EXPECT_EQ(false, resolver_.IsPartOf("welsh", *french));
   EXPECT_TRUE(resolver_.IsCompatible(*french, "burgundian"));
   EXPECT_FALSE(resolver_.IsCompatible(*french, "welsh"));
}

TEST_F(EU5WorldCultureResolverTests, ACultureCK3HasTooIsNoDetailOfAnother)  // NOLINT : clang-tidy doens't like gtest
{
   const auto french = MakeCulture("french", "frankish", "french");
   const auto norman = MakeCulture("norman", "frankish", "french");
   EXPECT_EQ(true, resolver_.IsPartOf("norman", *french));

   resolver_.NoteCK3Cultures({{1, french}, {2, norman}});
   EXPECT_EQ(false, resolver_.IsPartOf("norman", *french));
   EXPECT_EQ(true, resolver_.IsPartOf("norman", *norman));
}

TEST_F(EU5WorldCultureResolverTests, EU5sDetailIsThatOfTheClosestCulture)  // NOLINT : clang-tidy doens't like gtest
{
   const auto saxon = MakeCulture("saxon", "central_germanic", "saxon");
   const auto bavarian = MakeCulture("bavarian", "central_germanic", "high_german");
   const auto swabian = MakeCulture("swabian", "central_germanic", "high_german");
   // All of them are German, and with nobody closer that would do.
   EXPECT_EQ(true, resolver_.IsPartOf("westphalian", *bavarian));

   resolver_.NoteCK3Cultures({{1, saxon}, {2, bavarian}, {3, swabian}});
   EXPECT_EQ(true, resolver_.IsPartOf("westphalian", *saxon));
   EXPECT_EQ(false, resolver_.IsPartOf("westphalian", *bavarian));
   // Where two are equally close, it is a detail of both.
   EXPECT_EQ(true, resolver_.IsPartOf("austrian", *bavarian));
   EXPECT_EQ(true, resolver_.IsPartOf("austrian", *swabian));
   EXPECT_EQ(false, resolver_.IsPartOf("austrian", *saxon));
}

TEST_F(EU5WorldCultureResolverTests, MoreGroupsAreNotCloserGroups)  // NOLINT : clang-tidy doens't like gtest
{
   const auto french = MakeCulture("french", "frankish", "french");
   const auto occitan = MakeCulture("occitan", "frankish", "occitano_romance");
   const auto dutch = MakeCulture("dutch", "low_countries", "dutch");
   resolver_.NoteCK3Cultures({{1, french}, {2, occitan}, {3, dutch}});

   // EU5's Walloons are in both the groups of CK3's Dutch, and in all the groups of its French.
   EXPECT_EQ(true, resolver_.IsPartOf("walloon", *french));
   EXPECT_EQ(true, resolver_.IsPartOf("walloon", *dutch));
   // Language tells those of one group apart.
   EXPECT_EQ(false, resolver_.IsPartOf("provencal", *french));
   EXPECT_EQ(true, resolver_.IsPartOf("provencal", *occitan));
}

TEST_F(EU5WorldCultureResolverTests, MinoritiesStandForACultureOnlyIfTheyAreIt)  // NOLINT
{
   const auto maghrebi = MakeCulture("maghrebi", "arabic", "arabic");
   const auto baranis = MakeCulture("baranis", "berber", "berber");
   const auto french = MakeCulture("french", "frankish", "french");
   resolver_.NoteCK3Cultures({{1, maghrebi}, {2, baranis}, {3, french}});

   // EU5 has no Maghrebi as such, only its Moroccans and others who speak the language.
   EXPECT_TRUE(resolver_.StandsFor("moroccan", *maghrebi));
   EXPECT_FALSE(resolver_.StandsFor("sanhaja", *maghrebi));
   EXPECT_TRUE(resolver_.StandsFor("sanhaja", *baranis));
   EXPECT_FALSE(resolver_.StandsFor("moroccan", *baranis));
   // It does have French.
   EXPECT_TRUE(resolver_.StandsFor("french", *french));
   EXPECT_FALSE(resolver_.StandsFor("burgundian", *french));
   EXPECT_FALSE(resolver_.StandsFor("nowhere", *maghrebi));
}

TEST_F(EU5WorldCultureResolverTests,
    GeneratedCulturesBelongToTheirOwnOnly)  // NOLINT : clang-tidy doens't like gtest
{
   const auto russian = MakeCulture("russian", "east_slavic", "east_slavic");
   const auto khazar = MakeCulture("khazar", "turkic", "oghur");

   // EU5 has neither, so both are made up. A Khazar khan of mostly Russian people is no Russian for it.
   EXPECT_EQ("russian", resolver_.Resolve(*russian));
   EXPECT_EQ("khazar", resolver_.Resolve(*khazar));
   EXPECT_EQ(std::nullopt, resolver_.IsPartOf("russian", *khazar));
   EXPECT_EQ(true, resolver_.IsPartOf("nogai", *khazar));
}

TEST_F(EU5WorldCultureResolverTests, CampaignCulturesStandForThemselves)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream input;
   input << "name = \"Nordic-French\"\nheritage = heritage_north_germanic\nlanguage = language_french\n";
   input << "name_list = name_list_norse\nname_list = name_list_french\n";
   const ck3::Culture hybrid(input, 300);

   // Neither parent's EU5 relatives are the hybrid.
   EXPECT_EQ(false, resolver_.IsPartOf("burgundian", hybrid));
   EXPECT_EQ(false, resolver_.IsPartOf("norwegian", hybrid));

   ASSERT_EQ("nordic_french", resolver_.Resolve(hybrid));
   const auto& definition = resolver_.GetGeneratedCultures().at("nordic_french");
   EXPECT_EQ("french_language", definition.language);
   EXPECT_THAT(definition.groups, testing::ElementsAre("scandinavian_group"));
   EXPECT_EQ("Nordic-French", definition.ck3_name);
}

TEST_F(EU5WorldCultureResolverTests, EU5sOwnNameForACultureIsUsed)  // NOLINT : clang-tidy doens't like gtest
{
   const auto slovien = MakeCulture("slovien", "west_slavic", "czech_slovak");

   EXPECT_EQ("slovak", resolver_.Resolve(*slovien));
   // Even where nothing but the link says so: EU5's Slovaks are not Bohemians.
   EXPECT_EQ(true, resolver_.IsPartOf("slovak", *slovien));
}

TEST_F(EU5WorldCultureResolverTests, NamesakesAreNotTheSamePeople)  // NOLINT : clang-tidy doens't like gtest
{
   // EU5's Prussians are Germans, and its Avars those of the Caucasus.
   const auto prussian = MakeCulture("prussian", "baltic", "baltic");
   EXPECT_EQ("pruthenian", resolver_.Resolve(*prussian));
   EXPECT_EQ(false, resolver_.IsPartOf("prussian", *prussian));

   const auto avar = MakeCulture("avar", "turkic", "oghur");
   EXPECT_EQ("avar", resolver_.Resolve(*avar));
   EXPECT_TRUE(resolver_.GetGeneratedCultures().contains("avar"));
   EXPECT_EQ(false, resolver_.IsPartOf("avar_culture", *avar));

   // Nor do they stand in the way of those EU5 does mean.
   resolver_.NoteCK3Cultures({{1, prussian}, {2, avar}});
   const auto saxon = MakeCulture("saxon", "central_germanic", "saxon");
   EXPECT_EQ(true, resolver_.IsPartOf("prussian", *saxon));
   EXPECT_EQ(false, resolver_.IsPartOf("pruthenian", *saxon));
}

TEST_F(EU5WorldCultureResolverTests, ACultureWithoutKinSpeaksAsItsNeighboursDo)  // NOLINT
{
   // Nothing is mapped for it, as for those of a CK3 mod. EU5's culture is no detail of it, then.
   const auto tocharian = MakeCulture("tocharian", "tocharian", "tocharian");
   EXPECT_EQ(false, resolver_.IsPartOf("nogai", *tocharian));
   EXPECT_FALSE(resolver_.IsCompatible(*tocharian, "nogai"));

   // With nobody on its land it can't be placed, until there is somebody.
   EXPECT_TRUE(resolver_.Resolve(*tocharian).empty());
   EXPECT_TRUE(resolver_.Resolve(*tocharian, "nowhere").empty());
   EXPECT_THAT(resolver_.GetUnresolved(), testing::ElementsAre("tocharian"));
   EXPECT_EQ("tocharian", resolver_.Resolve(*tocharian, "nogai"));
   EXPECT_TRUE(resolver_.GetUnresolved().empty());

   const auto& definition = resolver_.GetGeneratedCultures().at("tocharian");
   EXPECT_EQ("kipchak_language", definition.language);
   EXPECT_TRUE(definition.groups.empty());
   EXPECT_THAT(definition.gfx_tags, testing::ElementsAre("steppe_gfx"));
   EXPECT_EQ("tocharian", resolver_.Resolve(*tocharian));
}

TEST_F(EU5WorldCultureResolverTests, OneCK3LanguageCanBeSeveralOfEU5s)  // NOLINT : clang-tidy doens't like gtest
{
   const auto galician = MakeCulture("galician", "iberian", "iberian");
   const auto visigothic = MakeCulture("visigothic", "iberian", "iberian");

   EXPECT_EQ("galician_dialect", resolver_.GetSpokenLanguage("language_iberian", galician.get()));
   EXPECT_EQ("castilian_dialect", resolver_.GetSpokenLanguage("language_iberian", visigothic.get()));
   // At a foreign court it is the language alone that counts.
   const auto french = MakeCulture("french", "frankish", "french");
   EXPECT_EQ("castilian_dialect", resolver_.GetSpokenLanguage("language_iberian", french.get()));
   EXPECT_EQ("castilian_dialect", resolver_.GetSpokenLanguage("language_iberian", nullptr));
   EXPECT_EQ(std::nullopt, resolver_.GetSpokenLanguage("language_norse", french.get()));
}

TEST_F(EU5WorldCultureResolverTests, ALanguageOfDialectsIsSpokenAsOne)  // NOLINT : clang-tidy doens't like gtest
{
   EXPECT_THAT(definitions_.GetDialects("east_slavic_language"),
       testing::ElementsAre("russian_dialect", "novgorodian_dialect"));
   EXPECT_TRUE(definitions_.HasDefaultDialect("east_slavic_language"));
   EXPECT_FALSE(definitions_.HasDefaultDialect("brythonic_language"));
   EXPECT_TRUE(definitions_.GetDialects("french_language").empty());

   // EU5's default where it has one.
   const auto russian = MakeCulture("russian", "east_slavic", "east_slavic");
   EXPECT_EQ("russian_dialect", resolver_.GetSpokenLanguage("language_east_slavic", russian.get()));
   // Else the closest relatives': the Picts are British Celts like the Welsh, whom the Cornish equal in number.
   const auto cumbrian = MakeCulture("cumbrian", "brythonic", "brythonic");
   EXPECT_EQ("breton_dialect", resolver_.GetSpokenLanguage("language_brythonic", cumbrian.get()));
   // With no relatives, the one most cultures speak.
   EXPECT_EQ("breton_dialect", resolver_.GetSpokenLanguage("language_brythonic", nullptr));
}

TEST_F(EU5WorldCultureResolverTests,
    GeneratedCulturesTakeAfterTheirRelatives)  // NOLINT : clang-tidy doens't like gtest
{
   const auto russian = MakeCulture("russian", "east_slavic", "east_slavic");
   ASSERT_EQ("russian", resolver_.Resolve(*russian));
   const auto& definition = resolver_.GetGeneratedCultures().at("russian");
   EXPECT_EQ("russian_dialect", definition.language);
   EXPECT_THAT(definition.groups, testing::ElementsAre("russian_group", "slavic_group"));
   EXPECT_THAT(definition.gfx_tags, testing::ElementsAre("russian_gfx"));

   // Every link counts for what it belongs to, though only the first decides what belongs to it.
   const auto pictish = MakeCulture("pictish", "brythonic", "brythonic");
   ASSERT_EQ("pictish", resolver_.Resolve(*pictish));
   EXPECT_THAT(resolver_.GetGeneratedCultures().at("pictish").groups,
       testing::ElementsAre("british_group", "celtic_group", "french_group"));
   EXPECT_EQ(false, resolver_.IsPartOf("burgundian", *pictish));
}

TEST_F(EU5WorldCultureResolverTests, ACultureNeedsNoGroup)  // NOLINT : clang-tidy doens't like gtest
{
   const auto ancient_egyptian = MakeCulture("ancient_egyptian", "egyptian", "egyptian");

   ASSERT_EQ("ancient_egyptian", resolver_.Resolve(*ancient_egyptian));
   EXPECT_EQ("coptic_language", resolver_.GetGeneratedCultures().at("ancient_egyptian").language);
   EXPECT_TRUE(resolver_.GetGeneratedCultures().at("ancient_egyptian").groups.empty());
   EXPECT_EQ(true, resolver_.IsPartOf("coptic_culture", *ancient_egyptian));
   EXPECT_TRUE(resolver_.GetUnresolved().empty());
}

}  // namespace eu5
