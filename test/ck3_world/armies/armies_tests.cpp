#include <sstream>

#include "gtest/gtest.h"
#include "src/ck3_world/armies/armies.hpp"

namespace ck3
{

TEST(CK3WorldArmiesTests, MenAtArmsAreCountedForTheirOwner)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream input;
   input << "= {\n";
   input << "\tregiments={\n";
   input << "\t\t0={ origin=3003 max=179 }\n";
   input << "\t\t1={ origin=3003 max=584 chunks={ { max=584 current=0 } } source=garrison }\n";
   input << "\t\t12403={ type=light_horsemen size=311 owner=34496 source=hired }\n";
   input << "\t\t12404={ type=light_footmen size=311 owner=34496 source=hired }\n";
   input << "\t\t12405={ size=414 owner=34502 source=hired }\n";
   input << "\t\t12406={ type=pikemen_unit size=311 owner=34502 source=hired }\n";
   input << "\t}\n";
   input << "\tarmy_regiments={ 0={ army=0 source=event } }\n";
   input << "}\n";

   const Armies armies(input);

   ASSERT_EQ(2, armies.GetMenAtArms().size());
   EXPECT_EQ(622, armies.GetMenAtArms().at(34496));
   EXPECT_EQ(311, armies.GetMenAtArms().at(34502));
}

TEST(CK3WorldArmiesTests, RegimentsWithLossesCountTheMenTheyHaveLeft)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream input;
   input << "= {\n";
   input << "\tregiments={\n";
   input << "\t\t1={ type=light_footmen origin=10931 max=300 owner=10 chunks={ { max=300 current=298 } } }\n";
   input << "\t\t2={ type=onager max=200 owner=10 chunks={ { max=100 current=49 } { max=100 current=0 } } }\n";
   input << "\t\t3={ type=bowmen size=100 owner=10 source=hired }\n";
   input << "\t\t4={ type=bowmen max=100 owner=20 chunks={ { max=100 current=0 } } }\n";
   input << "\t}\n";
   input << "}\n";

   const Armies armies(input);

   ASSERT_EQ(1, armies.GetMenAtArms().size());
   EXPECT_EQ(447, armies.GetMenAtArms().at(10));
}

TEST(CK3WorldArmiesTests, DisbandedRegimentsDoNotHideTheOnesAfterThem)  // NOLINT : clang-tidy doens't like gtest
{
   std::stringstream input;
   input << "= {\n";
   input << "\tregiments={\n";
   input << "\t\t1={ type=bowmen size=100 owner=10 }\n";
   input << "\t\t2=none\n";
   input << "\t\t3=none\n";
   input << "\t\t4={ type=bowmen origin=1743 size=300 owner=20 }\n";
   input << "\t\t5={ type=light_footmen size=200 owner=20 }\n";
   input << "\t}\n";
   input << "\tarmy_regiments={ 0=none 1={ army=0 source=event } }\n";
   input << "}\n";

   const Armies armies(input);

   ASSERT_EQ(2, armies.GetMenAtArms().size());
   EXPECT_EQ(100, armies.GetMenAtArms().at(10));
   EXPECT_EQ(500, armies.GetMenAtArms().at(20));
   EXPECT_EQ(600, armies.CountMenAtArms());
}

}  // namespace ck3
