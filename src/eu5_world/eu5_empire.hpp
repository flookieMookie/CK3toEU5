#ifndef EU5_EMPIRE_H
#define EU5_EMPIRE_H

#include <Date.h>

#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "src/ck3_world/titles/title.hpp"

namespace eu5
{

// The Holy Roman Empire is one great realm in CK3. In EU5 it is an organisation of countries, whose
// emperor is a prince like the others and elected by the greatest of them. So everyone who answers to
// CK3's emperor directly becomes a country in it, and the land he holds himself becomes another.
inline constexpr const char* kHolyRomanEmpireTitle = "e_hre";

// Takes those who answer to the emperor directly out of the tree of de facto lieges and vassals, which
// leaves him his own land, and returns their titles by who holds them.
[[nodiscard]] std::map<long long, std::vector<std::shared_ptr<ck3::Title>>> TakePrinces(
    const std::vector<std::shared_ptr<ck3::Title>>& emperors_titles,
    long long emperor,
    std::map<long long, std::vector<std::shared_ptr<ck3::Title>>>& de_facto_children);

// The title the emperor's own country is named after, since the Empire's name is the organisation's.
// It is the highest he holds with land of his own in it - for a kingdom half of its land, as the crown
// of Germany alone makes nobody's country Germany - or else his capital county. Between two of a rank
// it is the one with his capital, then the one with more of his land. Null when he holds no land.
[[nodiscard]] std::shared_ptr<ck3::Title> EmperorsOwnTitle(const std::vector<std::shared_ptr<ck3::Title>>& domain,
    const std::shared_ptr<ck3::Title>& capital_county,
    const std::map<long long, std::shared_ptr<ck3::Title>>& id_title_map,
    const std::string& crown = kHolyRomanEmpireTitle);

// A country in the Empire, as far as its place there goes.
struct ImperialCountry
{
   std::string tag;
   std::string government;
   std::string religion;
   ck3::Level tier = ck3::Level::kCounty;
   std::size_t locations = 0;
   bool is_subject = false;
   // Whether its ruler had a vote on who is CK3's next emperor.
   bool is_elector = false;
};

// EU5's Holy Roman Empire: who is in it, and as what.
struct HolyRomanEmpire
{
   std::string emperor;
   std::string religion;              // the emperor's
   std::vector<std::string> members;  // the emperor first, then by size
   std::vector<std::string> electors;
   std::vector<std::string> archbishop_electors;
   std::vector<std::string> prelates;
   std::vector<std::string> princes;
   // When the emperor was crowned, on EU5's calendar.
   std::optional<date> reign_start;
};

// Gives every country in the Empire its place. EU5 has four princes and three archbishops elect the
// emperor, who have to rule themselves and share his faith: those who did in CK3 come first, then the
// greatest. Any other bishop is a prelate, and any other prince or city a prince of the Empire.
[[nodiscard]] HolyRomanEmpire ArrangeEmpire(const std::string& emperor, std::vector<ImperialCountry> countries);

// EU5's Middle Kingdom: who holds the Mandate of Heaven, and those subject to them.
struct MiddleKingdom
{
   std::string emperor;
   std::vector<std::string> members;  // the emperor first
   // Whether the emperor holds China in CK3, or only the most of it.
   bool holds_china = false;
   std::optional<date> reign_start;
};

}  // namespace eu5

#endif  // EU5_EMPIRE_H
