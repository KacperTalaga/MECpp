#pragma once

#include "eurosim/core/interfaces.hpp"
#include "eurosim/core/types.hpp"

#include <filesystem>
#include <istream>
#include <map>
#include <string>

namespace eurosim::io {

/// Parses a fixed-results CSV file ("what if" scenario) with the header
/// `match,teamA,teamB,goalsA,goalsB,extra_time,pen_a,pen_b`.
/// Each row is checked on its own (match number 1–51, known and distinct teams, valid goals,
/// extra time and penalties consistent with the stage and the score). Whether the teams match
/// the fixture list or the bracket is NOT checked here: that is ITournament::validate().
/// @param index team code -> TeamId, see indexByCode()
/// @throws core::InputError with the offending line number
[[nodiscard]] core::FixedResults parseResults(std::istream& in, const std::string& sourceName,
                                              const std::map<std::string, core::TeamId>& index);

/// Opens the file and calls parseResults().
/// @throws core::InputError if the file cannot be opened or is invalid
[[nodiscard]] core::FixedResults readResults(const std::filesystem::path& path,
                                             const std::map<std::string, core::TeamId>& index);

}  // namespace eurosim::io
