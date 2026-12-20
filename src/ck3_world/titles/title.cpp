#include "title.hpp"

#include <iostream>
#include <regex>
#include <set>
#include <sstream>
#include <string>

#include "../characters/character.hpp"
#include "CommonRegexes.h"
#include "Parser.h"
#include "ParserHelpers.h"
#include "src/ck3_world/id_pointer_pair.hpp"

namespace
{
// The title types CK3 makes landless (common/title_types/00_title_types.txt), which its saves name
// since 1.20. Merchant companies and noble families are counties by rank that stand for no land.
const std::set<std::string> kLandlessTypes = {"title_type_cardinal",
    "title_type_ecclesiastical",
    "title_type_holy_order",
    "title_type_landless_adventurer",
    "title_type_mercenary_company",
    "title_type_merchant_family",
    "title_type_noble_family"};
}  // namespace

ck3::Title::Title(std::istream& input_stream, long long title_id): title_id_(title_id)
{
   ParseTitle(input_stream);
   DetermineLevelAfterParsing();
}

void ck3::Title::ParseTitle(std::istream& input_stream)
{
   commonItems::parser parser;
   parser.registerKeyword("title_name_data", [this](const std::string&, std::istream& input_stream) {
      commonItems::parser name_parser;
      name_parser.registerKeyword("name", [this](const std::string&, std::istream& input_stream) {
         name_ = commonItems::singleString(input_stream).getString();
         // if (display_name.find("\x15") != std::string::npos)
         //{
         //    cleanUpDisplayName();
         // }
      });
      name_parser.registerKeyword("adj", [this](const std::string&, std::istream& input_stream) {
         adjective_ = commonItems::singleString(input_stream).getString();
      });
      // title_history_names = { { date = 751.1.1 name = "cn_amalphi" } }: the last is the name it goes by.
      name_parser.registerKeyword("title_history_names", [this](const std::string&, std::istream& input_stream) {
         for (const auto& entry: commonItems::blobList(input_stream).getBlobs())
         {
            commonItems::parser entry_parser;
            entry_parser.registerKeyword("name", [this](std::istream& value_stream) {
               name_key_ = commonItems::getString(value_stream);
            });
            entry_parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
            auto entry_stream = std::stringstream(entry);
            entry_parser.parseStream(entry_stream);
         }
      });
      name_parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
      name_parser.parseStream(input_stream);
      name_parser.clearRegisteredKeywords();
   });
   parser.registerKeyword("key", [this](const std::string&, std::istream& input_stream) {
      key_ = commonItems::singleString(input_stream).getString();
   });
   parser.registerKeyword("coat_of_arms_id", [this](const std::string&, std::istream& input_stream) {
      coat_of_arms_id_ = commonItems::singleLlong(input_stream).getLlong();
   });
   parser.registerKeyword("date", [this](const std::string&, std::istream& input_stream) {
      last_holder_change_date_ = date(commonItems::singleString(input_stream).getString());
   });
   parser.registerKeyword("claim", [this](const std::string&, std::istream& input_stream) {
      for (auto claimant_id: commonItems::llongList(input_stream).getLlongs())
      {
         claimants_.emplace_back(claimant_id);
      }
   });
   parser.registerKeyword("history_government", [this](const std::string&, std::istream& input_stream) {
      history_government_ = commonItems::singleString(input_stream).getString();
   });
   parser.registerKeyword("theocratic_lease", [this](const std::string&, std::istream& input_stream) {
      theocratic_lease_ = commonItems::singleString(input_stream).getString() == "yes";
   });
   parser.registerKeyword("capital_barony", [this](const std::string&, std::istream& input_stream) {
      county_capital_barony_ = commonItems::singleString(input_stream).getString() == "yes";
   });
   parser.registerKeyword("duchy_capital_barony", [this](const std::string&, std::istream& input_stream) {
      duchy_capital_barony_ = commonItems::singleString(input_stream).getString() == "yes";
   });
   parser.registerKeyword("capital", [this](const std::string&, std::istream& input_stream) {
      capital_county_ = IdPointerPair<Title>(commonItems::singleLlong(input_stream).getLlong());
   });
   parser.registerKeyword("de_facto_liege", [this](const std::string&, std::istream& input_stream) {
      de_facto_liege_ = IdPointerPair<Title>(commonItems::singleLlong(input_stream).getLlong());
   });
   parser.registerKeyword("de_jure_liege", [this](const std::string&, std::istream& input_stream) {
      de_jure_liege_ = IdPointerPair<Title>(commonItems::singleLlong(input_stream).getLlong());
   });
   parser.registerKeyword("de_jure_vassals", [this](const std::string&, std::istream& input_stream) {
      for (auto vassal_id: commonItems::llongList(input_stream).getLlongs())
      {
         de_jure_vassals_.emplace_back(vassal_id);
      }
   });
   parser.registerKeyword("heir", [this](const std::string&, std::istream& input_stream) {
      for (auto heir_id: commonItems::llongList(input_stream).getLlongs())
      {
         heirs_.emplace_back(heir_id);
      }
   });
   parser.registerKeyword("laws", [this](const std::string&, std::istream& input_stream) {
      const auto& laws = commonItems::stringList(input_stream).getStrings();
      laws_ = std::set(laws.begin(), laws.end());
   });
   parser.registerKeyword("holder", [this](const std::string&, std::istream& input_stream) {
      holder_ = IdPointerPair<Character>(commonItems::singleLlong(input_stream).getLlong());
   });
   // history = { 867.1.1 = 123  1066.2.3 = { type = destroyed holder = 456 } }. A plain number is the
   // new holder; a block names one too, except where the title was destroyed.
   parser.registerKeyword("history", [this](const std::string&, std::istream& input_stream) {
      commonItems::parser history_parser;
      history_parser.registerRegex(R"(\d+\.\d+\.\d+)", [this](const std::string& when, std::istream& entry_stream) {
         const auto entry = commonItems::stringOfItem(entry_stream).getString();
         HolderChange change{.when = date(when)};
         if (entry.contains('{'))
         {
            bool destroyed = false;
            commonItems::parser entry_parser;
            entry_parser.registerKeyword("type", [&destroyed](std::istream& value_stream) {
               destroyed = commonItems::getString(value_stream) == "destroyed";
            });
            entry_parser.registerKeyword("holder", [&change](std::istream& value_stream) {
               change.holder = commonItems::getLlong(value_stream);
            });
            entry_parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
            auto blob_stream = std::stringstream(entry);
            entry_parser.parseStream(blob_stream);
            if (destroyed)
            {
               change.holder.reset();
            }
         }
         else if (std::smatch number; std::regex_search(entry, number, std::regex(R"(\d+)")))
         {
            change.holder = std::stoll(number.str());
         }
         holder_history_.push_back(change);
      });
      history_parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
      history_parser.parseStream(input_stream);
      history_parser.clearRegisteredKeywords();
   });
   parser.registerKeyword("succession_election", [this](const std::string&, std::istream& input_stream) {
      commonItems::parser election_parser;
      election_parser.registerKeyword("electors", [this](const std::string&, std::istream& input_stream) {
         for (auto elector_id: commonItems::intList(input_stream).getInts())
         {
            electors_.emplace_back(elector_id);
         }
      });
      election_parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
      election_parser.parseStream(input_stream);
      election_parser.clearRegisteredKeywords();
   });

   // Only titles made during play write this themselves. The rest leave it to their type.
   parser.registerKeyword("landless", [this](const std::string&, std::istream& input_stream) {
      if (commonItems::singleString(input_stream).getString() == "yes")
      {
         landless_ = true;
      }
   });
   parser.registerKeyword("type", [this](const std::string&, std::istream& input_stream) {
      if (kLandlessTypes.contains(commonItems::singleString(input_stream).getString()))
      {
         landless_ = true;
      }
   });
   parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
   parser.parseStream(input_stream);
   parser.clearRegisteredKeywords();
}

void ck3::Title::DetermineLevelAfterParsing()
{
   if (key_.starts_with("b_"))
   {
      level_ = Level::kBarony;
      return;
   }
   if (key_.starts_with("c_"))
   {
      level_ = Level::kCounty;
      // Saves from before CK3 1.21 mark a noble family by nothing but its prefix.
      if (key_.starts_with("c_nf_"))
      {
         landless_ = true;
      }
      return;
   }
   if (key_.starts_with("d_"))
   {
      level_ = Level::kDuchy;
      return;
   }
   if (key_.starts_with("k_"))
   {
      level_ = Level::kKingdom;
      return;
   }
   if (key_.starts_with("e_"))
   {
      level_ = Level::kEmpire;
      return;
   }
   if (key_.starts_with("h_"))
   {
      level_ = Level::kHegemony;
      return;
   }
   level_ = Level::kUnknown;
}