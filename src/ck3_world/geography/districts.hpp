#ifndef CK3_DISTRICTS_H
#define CK3_DISTRICTS_H

#include <iostream>
#include <map>
#include <vector>

#include "building.hpp"

namespace ck3
{
// CK3 1.21 split holdings into districts and keeps both them and their buildings apart from the
// holdings: a holding lists its districts by ID, a district lists its buildings by ID, and only the
// building says what it is. Earlier saves write the buildings into the holding and have none of this.
class Districts
{
  public:
   void ParseDistricts(std::istream& input_stream);
   void ParseBuildings(std::istream& input_stream);

   [[nodiscard]] std::size_t CountDistricts() const { return building_ids_.size(); }
   // Everything built in the district. Empty for an ID the save doesn't define, which is also how CK3
   // writes a slot nothing is built in.
   [[nodiscard]] std::vector<Building> GetBuildings(long long district_id) const;

  private:
   std::map<long long, std::vector<long long>> building_ids_;
   std::map<long long, Building> buildings_;
};
}  // namespace ck3

#endif  // CK3_DISTRICTS_H
