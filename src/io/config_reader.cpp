#include "eurosim/io/config_reader.hpp"

#include "eurosim/core/input_error.hpp"

#include <fstream>
#include <string_view>

#include "csv.hpp"

namespace eurosim::io {

ConfigValues parseConfig(std::istream& in, const std::string& sourceName) {
    ConfigValues values;
    for (const auto& line : detail::readNonBlankLines(in)) {
        std::string_view text = line.text;
        if (const auto hash = text.find('#'); hash != std::string_view::npos) {
            text = detail::trim(text.substr(0, hash));
        }
        if (text.empty()) {
            continue;
        }
        const auto equals = text.find('=');
        if (equals == std::string_view::npos) {
            throw core::InputError(sourceName, line.number, "expected 'key = value'");
        }
        const std::string key(detail::trim(text.substr(0, equals)));
        const std::string value(detail::trim(text.substr(equals + 1)));
        if (key.empty()) {
            throw core::InputError(sourceName, line.number, "empty key");
        }
        if (!values.emplace(key, value).second) {
            throw core::InputError(sourceName, line.number, "duplicate key '" + key + "'");
        }
    }
    return values;
}

ConfigValues readConfig(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        throw core::InputError(path.string(), 0, "cannot open file");
    }
    return parseConfig(file, path.string());
}

}  // namespace eurosim::io
