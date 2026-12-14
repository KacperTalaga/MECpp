#pragma once

#include <istream>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace eurosim::io::detail {

/// Removes leading and trailing spaces, tabs and '\r'.
[[nodiscard]] std::string_view trim(std::string_view text);

/// Removes a UTF-8 byte order mark (EF BB BF) from the start of the text, if present.
[[nodiscard]] std::string_view stripBom(std::string_view text);

/// Splits a line on commas and trims every field. Quoting is not supported:
/// none of EuroSim's input fields may contain a comma.
[[nodiscard]] std::vector<std::string> splitCsvLine(std::string_view line);

/// Parses a whole field as an integer; std::nullopt if it is empty or not a number.
[[nodiscard]] std::optional<int> parseInt(std::string_view text);

/// Parses a whole field as a finite double; std::nullopt if it is empty or not a number.
[[nodiscard]] std::optional<double> parseDouble(std::string_view text);

/// One non-blank line of an input file with its 1-based line number.
struct NumberedLine {
    int number;
    std::string text;  ///< trimmed, BOM removed from the first line
};

/// Reads all lines of a stream; blank (whitespace-only) lines are skipped,
/// but line numbers still count them.
[[nodiscard]] std::vector<NumberedLine> readNonBlankLines(std::istream& in);

}  // namespace eurosim::io::detail
