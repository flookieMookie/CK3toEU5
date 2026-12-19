#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <string>

#include "src/ck3_world/save_melter.hpp"

namespace ck3
{

TEST(Ck3WorldSaveMelterTests, TextNeedsNoMelting)  // NOLINT : clang-tidy doens't like gtest
{
   // How CK3 saves in debug mode. The header ends with how long the metadata is, in hexadecimal.
   const std::string save =
       "SAV01001debe8de00000020\n"
       "meta_data={\n\tversion=\"1.21.2\"\n}\n"
       "landed_titles={\n\tlanded_titles={\n\t}\n}\n";
   const auto path = std::filesystem::path("plain_text_save.ck3");
   std::ofstream(path, std::ios::binary) << save;

   SaveMelter::VerifySave(path);
   const auto melted = SaveMelter::MeltSave(path, false);
   std::filesystem::remove(path);

   EXPECT_EQ(save, melted.gamestate);
   EXPECT_TRUE(melted.metadata.contains("version=\"1.21.2\""));
}

}  // namespace ck3
