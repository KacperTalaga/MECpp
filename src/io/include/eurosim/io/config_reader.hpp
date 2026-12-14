#pragma once

#include <filesystem>
#include <istream>
#include <map>
#include <string>

namespace eurosim::io {

/// Raw configuration: key -> value, both trimmed. Interpreting the values is up to the
/// consumer (e.g. model::ModelParams::fromConfig), so io does not depend on model.
using ConfigValues = std::map<std::string, std::string>;

/// Parses `key = value` lines. '#' starts a comment (also after a value); blank lines are
/// ignored. A line without '=', an empty key or a repeated key is an error.
/// @throws core::InputError with the offending line number
[[nodiscard]] ConfigValues parseConfig(std::istream& in, const std::string& sourceName);

/// Opens the file and calls parseConfig().
/// @throws core::InputError if the file cannot be opened or is invalid
[[nodiscard]] ConfigValues readConfig(const std::filesystem::path& path);

}  // namespace eurosim::io
