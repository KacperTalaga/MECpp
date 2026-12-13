#include "eurosim/core/input_error.hpp"

#include <string>
#include <utility>

namespace eurosim::core {

namespace {

std::string formatMessage(const std::string& file, int line, const std::string& message) {
    if (line == 0) {
        return file + ": " + message;
    }
    return file + ":" + std::to_string(line) + ": " + message;
}

}  // namespace

InputError::InputError(std::string file, int line, std::string message)
    : std::runtime_error(formatMessage(file, line, message)), file_(std::move(file)), line_(line) {}

}  // namespace eurosim::core
