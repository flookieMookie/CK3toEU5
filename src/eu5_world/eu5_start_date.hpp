#ifndef EU5_START_DATE_H
#define EU5_START_DATE_H

#include <Date.h>

#include <string>

namespace eu5
{

// The day EU5's own start is on, and the one the whole conversion is written for.
inline const date kEU5StartDate{"1337.4.1"};

// The day the converted game starts on, given start_date in the configuration: "1337" for EU5's own,
// "ck3" for the save's, or a year or date of the player's choosing. EU5's start has things happen up to
// the end of March, so a day before 1 April becomes 1 April of its year. Anything unreadable, or past
// EU5's last day, gives EU5's own start.
[[nodiscard]] date ChooseStartDate(const std::string& choice, const date& save_date);

// Some of EU5's script with every date in it moved by whole years, none before year 1. 9999.1.1, which
// is never, stays.
[[nodiscard]] std::string MoveDates(const std::string& script, int years);

// EU5's bookmarks with the 1337 one starting on another day. EU5 takes the game's first day from its
// bookmark, whatever the setup files say. Empty when there is no such bookmark to change.
[[nodiscard]] std::string BookmarksStartingOn(const std::string& bookmarks, const date& start_date);

}  // namespace eu5

#endif  // EU5_START_DATE_H
