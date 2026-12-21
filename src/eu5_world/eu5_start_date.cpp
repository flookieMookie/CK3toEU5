#include "eu5_start_date.hpp"

#include <algorithm>
#include <array>
#include <regex>
#include <string>

#include "Log.h"

namespace
{
constexpr int kLastYear = 1836;

bool IsDigit(const char character)
{
   return character >= '0' && character <= '9';
}

bool IsPartOfWord(const char character)
{
   return IsDigit(character) || character == '.' || character == '_' || (character >= 'a' && character <= 'z') ||
          (character >= 'A' && character <= 'Z');
}
}  // namespace

date eu5::ChooseStartDate(const std::string& choice, const date& save_date)
{
   if (choice == "1337")
   {
      return kEU5StartDate;
   }
   int year = save_date.getYear();
   int month = save_date.getMonth();
   int day = save_date.getDay();
   if (choice != "ck3")
   {
      static const std::regex kDate(R"((\d{1,4})(?:\.(\d{1,2})\.(\d{1,2}))?)");
      // Neither game has leap years.
      static const std::array<int, 12> kDays = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
      std::smatch match;
      const bool readable = std::regex_match(choice, match, kDate);
      year = readable ? std::stoi(match[1].str()) : 0;
      month = readable && match[2].matched ? std::stoi(match[2].str()) : 1;
      day = readable && match[3].matched ? std::stoi(match[3].str()) : 1;
      if (year < 1 || month < 1 || month > 12 || day < 1 || day > kDays.at(static_cast<std::size_t>(month) - 1))
      {
         Log(LogLevel::Warning) << "start_date \"" << choice << "\" is no date; starting in 1337.";
         return kEU5StartDate;
      }
   }
   if (year < 1 || year >= kLastYear)
   {
      Log(LogLevel::Warning) << "EU5 can't start in " << year << "; starting in 1337.";
      return kEU5StartDate;
   }
   if (month < kEU5StartDate.getMonth())
   {
      month = kEU5StartDate.getMonth();
      day = kEU5StartDate.getDay();
   }
   return date(year, month, day);
}

std::string eu5::MoveDates(const std::string& script, const int years)
{
   std::string moved;
   moved.reserve(script.size());
   std::size_t position = 0;
   while (position < script.size())
   {
      if (!IsPartOfWord(script[position]))
      {
         moved += script[position++];
         continue;
      }
      // A date is a word of three numbers, 1290.5.2: a 0.25 has two, and a name isn't all numbers.
      auto end = position;
      auto year_end = std::string::npos;
      int dots = 0;
      bool numbers = IsDigit(script[position]);
      for (; end < script.size() && IsPartOfWord(script[end]); ++end)
      {
         if (script[end] == '.')
         {
            if (dots++ == 0)
            {
               year_end = end;
            }
            numbers = numbers && IsDigit(script[end - 1]);
         }
         else if (!IsDigit(script[end]))
         {
            numbers = false;
         }
      }
      if (numbers && dots == 2 && IsDigit(script[end - 1]) && year_end - position <= 4)
      {
         // A year past EU5's last stands for never, as 9999.1.1 does, whenever the game starts.
         const auto year = std::stoi(script.substr(position, year_end - position));
         moved += std::to_string(year > kLastYear ? year : std::max(1, year + years));
         moved.append(script, year_end, end - year_end);
      }
      else
      {
         moved.append(script, position, end - position);
      }
      position = end;
   }
   return moved;
}

std::string eu5::BookmarksStartingOn(const std::string& bookmarks, const date& start_date)
{
   static const std::regex kStart(R"((bookmark_1337\s*=\s*\{[^}]*?\bstart_date\s*=\s*)\d+\.\d+\.\d+)");
   std::smatch match;
   if (!std::regex_search(bookmarks, match, kStart))
   {
      return {};
   }
   return match.prefix().str() + match[1].str() + start_date.toString() + match.suffix().str();
}
