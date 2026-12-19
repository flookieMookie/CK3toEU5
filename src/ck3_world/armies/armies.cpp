#include "armies.hpp"

#include <sstream>
#include <string>

#include "CommonRegexes.h"
#include "Parser.h"
#include "ParserHelpers.h"

namespace
{
// The men left in chunks={ { max=300 current=298 } ... }.
int MenInChunks(std::istream& input_stream)
{
   int men = 0;
   for (const auto& chunk: commonItems::blobList(input_stream).getBlobs())
   {
      std::stringstream chunk_stream(chunk);
      commonItems::parser parser;
      parser.registerKeyword("current", [&men](std::istream& value_stream) {
         men += commonItems::getInt(value_stream);
      });
      parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
      parser.parseStream(chunk_stream);
   }
   return men;
}
}  // namespace

ck3::Armies::Armies(std::istream& input_stream)
{
   commonItems::parser parser;
   parser.registerKeyword("regiments", [this](std::istream& regiments_stream) {
      commonItems::parser regiments_parser;
      regiments_parser.registerRegex(commonItems::integerRegex, [this](const std::string&, std::istream& input_stream) {
         // A disbanded regiment is left behind as id=none.
         const auto regiment = commonItems::stringOfItem(input_stream).getString();
         if (!regiment.contains('{'))
         {
            return;
         }
         std::stringstream regiment_stream(regiment);
         std::string type;
         long long owner = 0;
         int size = 0;
         commonItems::parser regiment_parser;
         regiment_parser.registerKeyword("type", [&type](std::istream& value_stream) {
            type = commonItems::getString(value_stream);
         });
         regiment_parser.registerKeyword("owner", [&owner](std::istream& value_stream) {
            owner = commonItems::getLlong(value_stream);
         });
         // A regiment at full strength only gives its size. One that has taken losses, as after any
         // war, lists what is left of it in chunks instead.
         regiment_parser.registerKeyword("size", [&size](std::istream& value_stream) {
            size = commonItems::getInt(value_stream);
         });
         regiment_parser.registerKeyword("chunks", [&size](std::istream& value_stream) {
            size = MenInChunks(value_stream);
         });
         regiment_parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
         regiment_parser.parseStream(regiment_stream);
         if (!type.empty() && owner != 0 && size > 0)
         {
            men_at_arms_[owner] += size;
         }
      });
      regiments_parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
      regiments_parser.parseStream(regiments_stream);
   });
   parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
   parser.parseStream(input_stream);
}

long long ck3::Armies::CountMenAtArms() const
{
   long long men = 0;
   for (const auto& [owner, size]: men_at_arms_)
   {
      men += size;
   }
   return men;
}
