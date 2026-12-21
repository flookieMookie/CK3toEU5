#include "gtest/gtest.h"
#include "src/eu5_world/eu5_start_date.hpp"

namespace eu5
{

TEST(Eu5StartDateTests, TheStartIsEU5sTheSavesOrTheOneAskedFor)  // NOLINT : clang-tidy doens't like gtest
{
   const date save("1121.6.15");
   EXPECT_EQ(date("1337.4.1"), ChooseStartDate("1337", save));
   EXPECT_EQ(date("1121.6.15"), ChooseStartDate("ck3", save));
   EXPECT_EQ(date("1444.11.11"), ChooseStartDate("1444.11.11", save));
   // What EU5's start has happen up to March has to be behind it.
   EXPECT_EQ(date("1121.4.1"), ChooseStartDate("ck3", date("1121.1.1")));
   EXPECT_EQ(date("1066.4.1"), ChooseStartDate("1066", save));
}

TEST(Eu5StartDateTests, AStartEU5CantHaveIsIn1337)  // NOLINT : clang-tidy doens't like gtest
{
   const date save("1121.6.15");
   EXPECT_EQ(date("1337.4.1"), ChooseStartDate("soon", save));
   EXPECT_EQ(date("1337.4.1"), ChooseStartDate("", save));
   EXPECT_EQ(date("1337.4.1"), ChooseStartDate("1444.2.30", save));
   EXPECT_EQ(date("1337.4.1"), ChooseStartDate("1900", save));
}

TEST(Eu5StartDateTests, OnlyDatesMove)  // NOLINT : clang-tidy doens't like gtest
{
   EXPECT_EQ("birth_date = 1084.5.2 adm = 45 size = 0.25 key = ck3_1300.1.1 }",
       MoveDates("birth_date = 1300.5.2 adm = 45 size = 0.25 key = ck3_1300.1.1 }", -216));
   EXPECT_EQ("start_date=1444.3.1", MoveDates("start_date=1337.3.1", 107));
   // EU5's calendar starts in year 1.
   EXPECT_EQ("{ 1.2.3 }", MoveDates("{ 100.2.3 }", -216));
   // And this one is never.
   EXPECT_EQ("until = 9999.1.1", MoveDates("until = 9999.1.1", -216));
}

TEST(Eu5StartDateTests, OnlyThe1337BookmarkChanges)  // NOLINT : clang-tidy doens't like gtest
{
   EXPECT_EQ("bookmark_1337 = {\n\tstart_date   = 1121.6.15\n\tend_date = 1836.12.31\n}\n",
       BookmarksStartingOn("bookmark_1337 = {\n\tstart_date   = 1337.4.1\n\tend_date = 1836.12.31\n}\n",
           date("1121.6.15")));
   EXPECT_TRUE(BookmarksStartingOn("other = { start_date = 1658.1.1 }", date("1121.6.15")).empty());
}

}  // namespace eu5
