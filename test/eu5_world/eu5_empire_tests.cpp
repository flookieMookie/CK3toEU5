#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "gtest/gtest.h"
#include "src/ck3_world/titles/title.hpp"
#include "src/ck3_world/titles/titles.hpp"
#include "src/eu5_world/eu5_empire.hpp"

namespace eu5
{

namespace
{
using TitlePtr = std::shared_ptr<ck3::Title>;

// Heinrich (1) holds the Empire, the crown of Germany, Franconia and two counties. Otto (2) is Duke of
// Bavaria with a count (5) under him, the bishop of Bamberg (3) holds a county, and a baron (4) sits
// in one of Heinrich's own.
ck3::Titles MakeTitles()
{
   std::stringstream input;
   input << "landed_titles={\n";
   input << "1={key=e_hre holder=1}\n";
   input << "2={key=k_germany holder=1 de_jure_vassals={ 3 4 }}\n";
   input << "3={key=d_franconia holder=1 de_jure_liege=2 de_jure_vassals={ 5 6 }}\n";
   input << "4={key=d_bavaria holder=2 de_facto_liege=1 de_jure_liege=2 de_jure_vassals={ 7 8 9 }}\n";
   input << "5={key=c_worms holder=1 de_facto_liege=2 de_jure_liege=3 de_jure_vassals={ 10 }}\n";
   input << "6={key=c_bamberg holder=3 de_facto_liege=1 de_jure_liege=3}\n";
   input << "7={key=c_munich holder=2 de_facto_liege=4 de_jure_liege=4}\n";
   input << "8={key=c_passau holder=5 de_facto_liege=4 de_jure_liege=4}\n";
   input << "9={key=c_cham holder=1 de_facto_liege=1 de_jure_liege=4}\n";
   input << "10={key=b_speyer holder=4 de_facto_liege=5 de_jure_liege=5}\n";
   input << "}";
   return ck3::Titles(input);
}

std::map<long long, TitlePtr> ById(const ck3::Titles& titles)
{
   std::map<long long, TitlePtr> by_id;
   for (const auto& [key, title]: titles.GetTitles())
   {
      by_id.emplace(title->GetID(), title);
   }
   return by_id;
}

std::map<long long, std::vector<TitlePtr>> DeFactoChildren(const std::map<long long, TitlePtr>& titles)
{
   std::map<long long, std::vector<TitlePtr>> children;
   for (const auto& [id, title]: titles)
   {
      if (const auto& liege = title->GetDeFactoLiege(); liege.has_value())
      {
         children[liege->GetID()].emplace_back(title);
      }
   }
   return children;
}

std::vector<std::string> KeysOf(const std::vector<TitlePtr>& titles)
{
   std::vector<std::string> keys;
   for (const auto& title: titles)
   {
      keys.emplace_back(title->GetKey());
   }
   return keys;
}
}  // namespace

TEST(EU5WorldEmpireTests, WhoeverAnswersToTheEmperorIsAPrince)  // NOLINT : clang-tidy doens't like gtest
{
   const auto titles = ById(MakeTitles());
   auto children = DeFactoChildren(titles);

   const auto princes = TakePrinces({titles.at(1), titles.at(2), titles.at(3)}, 1, children);

   ASSERT_EQ(2, princes.size());
   EXPECT_EQ((std::vector<std::string>{"d_bavaria"}), KeysOf(princes.at(2)));
   EXPECT_EQ((std::vector<std::string>{"c_bamberg"}), KeysOf(princes.at(3)));
   // What the emperor keeps is his own, his barons' included; the Duke keeps his count.
   EXPECT_EQ((std::vector<std::string>{"c_cham"}), KeysOf(children.at(1)));
   EXPECT_EQ((std::vector<std::string>{"c_worms"}), KeysOf(children.at(2)));
   EXPECT_EQ((std::vector<std::string>{"b_speyer"}), KeysOf(children.at(5)));
   EXPECT_EQ((std::vector<std::string>{"c_munich", "c_passau"}), KeysOf(children.at(4)));
}

TEST(EU5WorldEmpireTests, BishopsHoldTheirLandByTheirChurchTitle)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream input;
   input << "landed_titles={\n";
   input << "1={key=e_hre holder=1}\n";
   input << "2={key=d_et_mainz type=title_type_ecclesiastical holder=2 de_facto_liege=1}\n";
   input << "3={key=c_mainz holder=2 de_facto_liege=2}\n";
   input << "4={key=c_fugger type=title_type_merchant_family holder=3 de_facto_liege=1}\n";
   input << "}";
   const auto titles = ById(ck3::Titles(input));
   auto children = DeFactoChildren(titles);

   const auto princes = TakePrinces({titles.at(1)}, 1, children);

   ASSERT_EQ(1, princes.size());
   EXPECT_EQ((std::vector<std::string>{"d_et_mainz"}), KeysOf(princes.at(2)));
   EXPECT_EQ((std::vector<std::string>{"c_mainz"}), KeysOf(children.at(2)));
   // A family of merchants has the rank of a count, but no land to make a country of.
   EXPECT_EQ((std::vector<std::string>{"c_fugger"}), KeysOf(children.at(1)));
}

TEST(EU5WorldEmpireTests, TheEmperorsCountryIsNamedAfterHisOwnLand)  // NOLINT : clang-tidy doens't like gtest
{
   const auto titles = ById(MakeTitles());
   const std::vector domain{titles.at(1), titles.at(2), titles.at(3), titles.at(5), titles.at(9)};

   // The crown of Germany is his, but hardly any of its land.
   EXPECT_EQ("d_franconia", EmperorsOwnTitle(domain, titles.at(5), titles)->GetKey());
   // Without a duchy of his own it is his capital.
   EXPECT_EQ("c_worms",
       EmperorsOwnTitle({titles.at(1), titles.at(2), titles.at(9), titles.at(5)}, titles.at(5), titles)->GetKey());
   EXPECT_EQ("c_cham", EmperorsOwnTitle({titles.at(1), titles.at(9)}, titles.at(5), titles)->GetKey());
   EXPECT_EQ(nullptr, EmperorsOwnTitle({titles.at(1), titles.at(2)}, titles.at(5), titles));
}

TEST(EU5WorldEmpireTests, AKingdomMostlyHisOwnNamesIt)  // NOLINT : clang-tidy doens't like gtest
{
   const auto titles = ById(MakeTitles());

   EXPECT_EQ("k_germany",
       EmperorsOwnTitle({titles.at(1), titles.at(2), titles.at(3), titles.at(5), titles.at(6), titles.at(9)},
           titles.at(5),
           titles)
           ->GetKey());
}

TEST(EU5WorldEmpireTests, TheGreatestElectTheEmperor)  // NOLINT : clang-tidy doens't like gtest
{
   using ck3::Level;
   const auto empire = ArrangeEmpire("PAL",
       {{"PAL", "monarchy", "catholic", Level::kDuchy, 5},
           {"BOH", "monarchy", "catholic", Level::kKingdom, 60},
           {"SAX", "monarchy", "catholic", Level::kDuchy, 30},
           {"BAV", "monarchy", "catholic", Level::kDuchy, 40},
           {"SWA", "monarchy", "catholic", Level::kDuchy, 20},
           {"HAB", "monarchy", "catholic", Level::kCounty, 2, false, true},
           {"WEN", "monarchy", "slavic_pagan", Level::kKingdom, 80},
           {"MOR", "monarchy", "catholic", Level::kDuchy, 50, true},
           {"FRN", "republic", "catholic", Level::kCounty, 1},
           {"MAI", "theocracy", "catholic", Level::kDuchy, 4},
           {"KOL", "theocracy", "catholic", Level::kDuchy, 6},
           {"TRI", "theocracy", "catholic", Level::kCounty, 3},
           {"BAM", "theocracy", "catholic", Level::kCounty, 2},
           {"FRI", "tribe", "catholic", Level::kCounty, 7}});

   EXPECT_EQ("PAL", empire.emperor);
   EXPECT_EQ("catholic", empire.religion);
   // One who voted in CK3 comes before greater ones; a heathen and a vassal have no vote.
   EXPECT_EQ((std::vector<std::string>{"HAB", "BOH", "BAV", "SAX"}), empire.electors);
   EXPECT_EQ((std::vector<std::string>{"KOL", "MAI", "TRI"}), empire.archbishop_electors);
   EXPECT_EQ((std::vector<std::string>{"BAM"}), empire.prelates);
   EXPECT_EQ((std::vector<std::string>{"WEN", "MOR", "SWA", "FRN"}), empire.princes);
   ASSERT_EQ(14, empire.members.size());
   EXPECT_EQ("PAL", empire.members.front());
   EXPECT_EQ("WEN", empire.members.at(1));
   EXPECT_EQ("FRN", empire.members.back());
}

}  // namespace eu5
