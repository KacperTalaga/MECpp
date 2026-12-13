#pragma once

#include <stdexcept>
#include <string>

namespace eurosim::core {

/// Error in user-supplied input (data file, configuration, CLI, scenario).
/// Thrown by parsers and validators, caught only in main().
/// what() returns "<file>:<line>: <message>", or "<file>: <message>" when line is 0.
class InputError : public std::runtime_error {
public:
    /// @param file   name of the offending file or input source
    /// @param line   1-based line number, or 0 when no line applies
    /// @param message human-readable description of the problem
    InputError(std::string file, int line, std::string message);

    /// Name of the file (or input source) the error refers to.
    [[nodiscard]] const std::string& file() const noexcept { return file_; }

    /// 1-based line number, or 0 when the error is not tied to a line.
    [[nodiscard]] int line() const noexcept { return line_; }

private:
    std::string file_;
    int line_;
};

}  // namespace eurosim::core
