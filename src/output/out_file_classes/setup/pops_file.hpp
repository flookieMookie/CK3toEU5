#ifndef OUT_POPS_FILE_H
#define OUT_POPS_FILE_H

#include <filesystem>
#include <string>

#include "src/eu5_world/eu5_location_data.hpp"
#include "src/eu5_world/eu5_world.hpp"
#include "src/output/out_file_classes/output_file.hpp"

namespace out
{

// Rewrites setup/start pops so populations follow the CK3 save's religion and culture.
//
// EU5's own pop types and sizes are kept, as they carry its economic balance. The majority in each
// location takes the faith of its CK3 county, and its culture where CK3 and EU5 disagree.
class PopsFile: public OutputFile
{
  public:
   PopsFile(const std::string& name,
       FileWriter& file_writer,
       const eu5::EU5World& eu5_world,
       const eu5::LocationData& location_data);

   void Create(const std::filesystem::path& folder_path) override;

  private:
   const eu5::EU5World& eu5_world_;
   const eu5::LocationData& location_data_;
};

}  // namespace out

#endif  // OUT_POPS_FILE_H
