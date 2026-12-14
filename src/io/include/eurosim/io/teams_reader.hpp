#pragma once

#include "eurosim/core/team.hpp"
#include "eurosim/core/types.hpp"

#include <filesystem>
#include <istream>
#include <map>
#include <string>
#include <vector>

namespace eurosim::io {

/// Parses a teams CSV file with the header
/// `code,name,group,position,elo,host,volatility,penalty_skill`.
/// The result has exactly core::kTeamCount teams sorted by (group, position), with
/// teams[i].id == i (the core::Team invariant). Blank lines are ignored; CRLF line endings
/// and a UTF-8 BOM are accepted.
/// @param sourceName file name used in error messages
/// @throws core::InputError with the offending line number (line 0 for whole-file errors)
[[nodiscard]] std::vector<core::Team> parseTeams(std::istream& in, const std::string& sourceName);

/// Opens the file and calls parseTeams().
/// @throws core::InputError if the file cannot be opened or is invalid
[[nodiscard]] std::vector<core::Team> readTeams(const std::filesystem::path& path);

/// Maps every team code (e.g. "POL") to its TeamId.
[[nodiscard]] std::map<std::string, core::TeamId> indexByCode(const std::vector<core::Team>& teams);

}  // namespace eurosim::io
