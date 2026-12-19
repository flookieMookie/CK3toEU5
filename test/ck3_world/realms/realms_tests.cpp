#include <algorithm>
#include <sstream>

#include "gtest/gtest.h"
#include "src/ck3_world/characters/characters.hpp"
#include "src/ck3_world/council_manager/councillor_tasks.hpp"
#include "src/ck3_world/cultures/cultures.hpp"
#include "src/ck3_world/geography/county_details.hpp"
#include "src/ck3_world/realms/realms.hpp"
#include "src/ck3_world/religions/religions.hpp"
#include "src/ck3_world/titles/title.hpp"
#include "src/ck3_world/titles/titles.hpp"

namespace ck3
{

TEST(CK3WorldRealmsTests, RealmsDefaultToEmpty)  // NOLINT : clang-tidy doens't like gtest
{
   const Realms realms;

   ASSERT_TRUE(realms.GetRealms().empty());
}

TEST(CK3WorldRealmsTests, OnlyTheIndependentTitleBecomesARealm)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream title_input;
   title_input << "landed_titles={\n";
   title_input << "1={key=k_munster holder=100 capital=2}\n";
   title_input << "2={key=c_desmond holder=100 de_facto_liege=1}\n";
   title_input << "3={key=c_ormond holder=200 de_facto_liege=1}\n";
   title_input << "}";
   const Titles titles(title_input);

   std::stringstream character_input;
   character_input << "100={first_name=\"Gerad\" landed_data={domain={ 1 2 } government=\"feudal_government\"}}\n";
   character_input << "200={first_name=\"Donnchad\" landed_data={domain={ 3 }}}\n";
   Characters characters;
   characters.ParseCharacters(character_input);
   const CouncillorTasks councillor_tasks;
   characters.LinkTitles(titles, councillor_tasks);

   const CountyDetails county_details;
   const Realms realms(titles, characters, county_details);

   // The vassal count is under a held liege, so only the king is a realm.
   ASSERT_EQ(1, realms.GetRealms().size());
   ASSERT_EQ("k_munster", realms.GetRealms().front()->GetPrimaryTitle()->GetKey());
   ASSERT_EQ("Gerad", realms.GetRealms().front()->GetRulerName());
   ASSERT_EQ("feudal_government", realms.GetRealms().front()->GetGovernment());
}

TEST(CK3WorldRealmsTests, RealmGathersDeFactoVassalCounties)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream title_input;
   title_input << "landed_titles={\n";
   title_input << "1={key=k_munster holder=100 capital=2}\n";
   title_input << "2={key=c_desmond holder=100 de_facto_liege=1}\n";
   title_input << "3={key=c_ormond holder=200 de_facto_liege=1}\n";
   title_input << "}";
   const Titles titles(title_input);

   std::stringstream character_input;
   character_input << "100={first_name=\"Gerad\" landed_data={domain={ 1 2 }}}\n";
   character_input << "200={first_name=\"Donnchad\" landed_data={domain={ 3 }}}\n";
   Characters characters;
   characters.ParseCharacters(character_input);
   const CouncillorTasks councillor_tasks;
   characters.LinkTitles(titles, councillor_tasks);

   const CountyDetails county_details;
   const Realms realms(titles, characters, county_details);

   // The king's own county plus the one his vassal count holds beneath him.
   ASSERT_EQ(1, realms.GetRealms().size());
   ASSERT_EQ(2, realms.GetRealms().front()->GetCounties().size());
}

TEST(CK3WorldRealmsTests, CapitalCountyIsResolved)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream title_input;
   title_input << "landed_titles={\n";
   title_input << "1={key=k_munster holder=100 capital=2}\n";
   title_input << "2={key=c_desmond holder=100 de_facto_liege=1}\n";
   title_input << "}";
   const Titles titles(title_input);

   std::stringstream character_input;
   character_input << "100={first_name=\"Gerad\" landed_data={domain={ 1 2 }}}\n";
   Characters characters;
   characters.ParseCharacters(character_input);
   const CouncillorTasks councillor_tasks;
   characters.LinkTitles(titles, councillor_tasks);

   const CountyDetails county_details;
   const Realms realms(titles, characters, county_details);

   ASSERT_NE(nullptr, realms.GetRealms().front()->GetCapitalCounty());
   ASSERT_EQ("c_desmond", realms.GetRealms().front()->GetCapitalCounty()->GetKey());
}

TEST(CK3WorldRealmsTests, TheCapitalIsWhereTheRulerSits)  // NOLINT : clang-tidy doens't like gtest
{
   // The de jure capital of Gwynedd is another ruler's. CK3 saves the prince's own seat with him, as
   // a barony.
   std::stringstream title_input;
   title_input << "landed_titles={\n";
   title_input << "1={key=d_gwynedd holder=100 capital=2}\n";
   title_input << "2={key=c_cardiganshire holder=200 capital=2}\n";
   title_input << "3={key=c_gwynedd holder=100 de_facto_liege=1 capital=3 de_jure_vassals={ 4 5 }}\n";
   title_input << "4={key=b_caernarfon holder=100 de_jure_liege=3 capital=3 capital_barony=yes}\n";
   title_input << "5={key=b_aberffraw holder=100 de_jure_liege=3 capital=3}\n";
   title_input << "}";
   const Titles titles(title_input);

   std::stringstream character_input;
   character_input << "100={first_name=\"Rhodri\" landed_data={domain={ 1 3 4 5 } realm_capital=5}}\n";
   character_input << "200={first_name=\"Gwgon\" landed_data={domain={ 2 }}}\n";
   Characters characters;
   characters.ParseCharacters(character_input);
   const CouncillorTasks councillor_tasks;
   characters.LinkTitles(titles, councillor_tasks);

   const CountyDetails county_details;
   const Realms realms(titles, characters, county_details);

   const auto gwynedd = std::ranges::find_if(realms.GetRealms(), [](const auto& realm) {
      return realm->GetPrimaryTitle()->GetKey() == "d_gwynedd";
   });
   ASSERT_NE(realms.GetRealms().end(), gwynedd);
   ASSERT_NE(nullptr, (*gwynedd)->GetCapitalCounty());
   EXPECT_EQ("c_gwynedd", (*gwynedd)->GetCapitalCounty()->GetKey());
   ASSERT_NE(nullptr, (*gwynedd)->GetCapitalBarony());
   EXPECT_EQ("b_aberffraw", (*gwynedd)->GetCapitalBarony()->GetKey());
   // The other ruler's save has no seat, so their title's capital stands in.
   const auto cardigan = std::ranges::find_if(realms.GetRealms(), [](const auto& realm) {
      return realm->GetPrimaryTitle()->GetKey() == "c_cardiganshire";
   });
   ASSERT_NE(realms.GetRealms().end(), cardigan);
   ASSERT_NE(nullptr, (*cardigan)->GetCapitalCounty());
   EXPECT_EQ("c_cardiganshire", (*cardigan)->GetCapitalCounty()->GetKey());
   EXPECT_EQ(nullptr, (*cardigan)->GetCapitalBarony());
}

TEST(CK3WorldRealmsTests, TitleWithADestroyedLiegeIsIndependent)  // NOLINT : clang-tidy doens't like gtest
{
   // CK3 leaves destroyed titles in the save with no holder. A vassal of one is really independent.
   std::stringstream title_input;
   title_input << "landed_titles={\n";
   title_input << "1={key=e_gone}\n";
   title_input << "2={key=k_munster holder=100 capital=3 de_facto_liege=1}\n";
   title_input << "3={key=c_desmond holder=100 de_facto_liege=2}\n";
   title_input << "}";
   const Titles titles(title_input);

   std::stringstream character_input;
   character_input << "100={first_name=\"Gerad\" landed_data={domain={ 2 3 }}}\n";
   Characters characters;
   characters.ParseCharacters(character_input);
   const CouncillorTasks councillor_tasks;
   characters.LinkTitles(titles, councillor_tasks);

   const CountyDetails county_details;
   const Realms realms(titles, characters, county_details);

   ASSERT_EQ(1, realms.GetRealms().size());
   ASSERT_EQ("k_munster", realms.GetRealms().front()->GetPrimaryTitle()->GetKey());
}

TEST(CK3WorldRealmsTests, LandlessTitularTitlesAreNotRealms)  // NOLINT : clang-tidy doens't like gtest
{
   // A mercenary company holds no county or barony, so it is not a realm.
   std::stringstream title_input;
   title_input << "landed_titles={\n";
   title_input << "1={key=d_mercenary_company holder=100}\n";
   title_input << "}";
   const Titles titles(title_input);

   std::stringstream character_input;
   character_input << "100={first_name=\"Sellsword\" landed_data={domain={ 1 }}}\n";
   Characters characters;
   characters.ParseCharacters(character_input);
   const CouncillorTasks councillor_tasks;
   characters.LinkTitles(titles, councillor_tasks);

   const CountyDetails county_details;
   const Realms realms(titles, characters, county_details);

   ASSERT_TRUE(realms.GetRealms().empty());
}

TEST(CK3WorldRealmsTests, OneRealmPerRulerHoldingSeveralTitles)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream title_input;
   title_input << "landed_titles={\n";
   title_input << "1={key=k_munster holder=100 capital=3}\n";
   title_input << "2={key=k_leinster holder=100}\n";
   title_input << "3={key=c_desmond holder=100 de_facto_liege=1}\n";
   title_input << "4={key=c_dublin holder=100 de_facto_liege=2}\n";
   title_input << "}";
   const Titles titles(title_input);

   std::stringstream character_input;
   character_input << "100={first_name=\"Gerad\" landed_data={domain={ 1 2 3 4 }}}\n";
   Characters characters;
   characters.ParseCharacters(character_input);
   const CouncillorTasks councillor_tasks;
   characters.LinkTitles(titles, councillor_tasks);

   const CountyDetails county_details;
   const Realms realms(titles, characters, county_details);

   ASSERT_EQ(1, realms.GetRealms().size());
   ASSERT_EQ(2, realms.GetRealms().front()->GetHeldTitles().size());
   ASSERT_EQ(2, realms.GetRealms().front()->GetCounties().size());
   // Domain order decides the primary title.
   ASSERT_EQ("k_munster", realms.GetRealms().front()->GetPrimaryTitle()->GetKey());
}

TEST(CK3WorldRealmsTests, CultureAndFaithFallBackToTheCapitalCounty)  // NOLINT : clang-tidy doens't like gtest
{
   // Historical rulers are often stored with no culture or faith of their own.
   std::stringstream title_input;
   title_input << "landed_titles={\n";
   title_input << "1={key=k_italy holder=100 capital=2}\n";
   title_input << "2={key=c_lombardia holder=100 de_facto_liege=1}\n";
   title_input << "}";
   const Titles titles(title_input);

   std::stringstream character_input;
   character_input << "100={first_name=\"Louis\" landed_data={domain={ 1 2 }}}\n";
   Characters characters;
   characters.ParseCharacters(character_input);
   const CouncillorTasks councillor_tasks;
   characters.LinkTitles(titles, councillor_tasks);

   std::stringstream culture_input;
   culture_input << "cultures={\n";
   culture_input << "\t133={culture_template=\"italian\"}\n";
   culture_input << "}\n";
   const Cultures cultures(culture_input);

   std::stringstream religion_input;
   religion_input << "faiths={\n";
   religion_input << "23={tag=\"catholic\"}\n";
   religion_input << "}";
   const Religions religions(religion_input);

   std::stringstream county_input;
   county_input << "counties = {\n";
   county_input << "c_lombardia = { development = 13 culture = 133 faith = 23 }\n";
   county_input << "}";
   CountyDetails county_details(county_input);
   county_details.LinkCultures(cultures);
   county_details.LinkReligions(religions);

   const Realms realms(titles, characters, county_details);

   ASSERT_EQ("italian", realms.GetRealms().front()->GetCultureName());
   ASSERT_EQ("catholic", realms.GetRealms().front()->GetFaithName());
   // The culture and faith themselves fall back the same way.
   ASSERT_NE(nullptr, realms.GetRealms().front()->GetCulture());
   ASSERT_NE(nullptr, realms.GetRealms().front()->GetFaith());
   EXPECT_EQ("catholic", realms.GetRealms().front()->GetFaith()->GetTag());
}

TEST(CK3WorldRealmsTests, MerchantCompaniesAreNotRealms)  // NOLINT : clang-tidy doens't like gtest
{
   // CK3 1.21's merchant companies are counties by rank, with a capital in someone else's land.
   std::stringstream title_input;
   title_input << "landed_titles={\n";
   title_input << "1={type=\"title_type_default_static\" key=c_toledo holder=100 capital=1}\n";
   title_input
       << "2={type=\"title_type_merchant_family\" key=c_merchant_starting_abalia_toledo holder=200 capital=1}\n";
   title_input << "3={type=\"title_type_merchant_family\" key=c_merchant_of_toledo holder=300 de_facto_liege=1}\n";
   title_input << "}";
   const Titles titles(title_input);

   std::stringstream character_input;
   character_input << "100={first_name=\"Musa\" landed_data={domain={ 1 }}}\n";
   character_input << "200={first_name=\"Avraham\" landed_data={domain={ 2 } government=\"merchant_government\"}}\n";
   character_input << "300={first_name=\"Yitzhak\" landed_data={domain={ 3 } government=\"merchant_government\"}}\n";
   Characters characters;
   characters.ParseCharacters(character_input);
   const CouncillorTasks councillor_tasks;
   characters.LinkTitles(titles, councillor_tasks);

   const CountyDetails county_details;
   const Realms realms(titles, characters, county_details);

   ASSERT_EQ(1, realms.GetRealms().size());
   ASSERT_EQ("c_toledo", realms.GetRealms().front()->GetPrimaryTitle()->GetKey());
   // Nor does a company under a count add to the count's land.
   ASSERT_EQ(1, realms.GetRealms().front()->GetCounties().size());
}

}  // namespace ck3
