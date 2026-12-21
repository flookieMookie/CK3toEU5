#ifndef CONFIGURATION_CONFIGURATIONIMPORTER_H
#define CONFIGURATION_CONFIGURATIONIMPORTER_H



#include <external/commonItems/Parser.h>

#include <filesystem>
#include <set>
#include <string>
#include <string_view>

#include "src/configuration/configuration.hpp"



namespace configuration
{

[[nodiscard]] Configuration LoadConfiguration(const std::filesystem::path& configuration_file);

// The title keys in a comma separated list: "e_hre,k_france".
[[nodiscard]] std::set<std::string> SplitKeys(const std::string& list);

}  // namespace configuration



#endif  // CONFIGURATION_CONFIGURATIONIMPORTER_H#pragma once
