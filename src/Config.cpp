#include "Config.h"

#include <fstream>
#include <istream>
#include <stdexcept>

namespace {

std::string trim(const std::string& text) {
    const char* whitespace = " \t\r\n";
    const std::size_t first = text.find_first_not_of(whitespace);
    if (first == std::string::npos) {
        return "";
    }
    const std::size_t last = text.find_last_not_of(whitespace);
    return text.substr(first, last - first + 1);
}

// Converts the whole string to a number; anything left over ("12abc") is an error.
bool parseFloat(const std::string& text, float& out) {
    try {
        std::size_t used = 0;
        const float value = std::stof(text, &used);
        if (used != text.size()) {
            return false;
        }
        out = value;
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool parseInt(const std::string& text, int& out) {
    try {
        std::size_t used = 0;
        const int value = std::stoi(text, &used);
        if (used != text.size()) {
            return false;
        }
        out = value;
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

}  // namespace

ConfigResult parseConfig(std::istream& input) {
    ConfigResult result;
    Config& config = result.config;

    std::string line;
    int lineNumber = 0;
    while (std::getline(input, line)) {
        ++lineNumber;
        const std::string text = trim(line);
        if (text.empty() || text[0] == '#') {
            continue;
        }

        const std::string where = "config line " + std::to_string(lineNumber) + ": ";
        const std::size_t equals = text.find('=');
        if (equals == std::string::npos) {
            result.warnings.push_back(where + "expected key=value, got '" + text + "'");
            continue;
        }
        const std::string key = trim(text.substr(0, equals));
        const std::string value = trim(text.substr(equals + 1));

        float number = 0.f;
        int whole = 0;
        if (key == "speed") {
            if (parseFloat(value, number) && number >= 20.f && number <= 600.f) {
                config.wordSpeed = number;
            } else {
                result.warnings.push_back(where + "speed must be between 20 and 600");
            }
        } else if (key == "fontsize") {
            if (parseInt(value, whole) && whole >= 12 && whole <= 64) {
                config.fontSize = static_cast<unsigned>(whole);
            } else {
                result.warnings.push_back(where + "fontsize must be between 12 and 64");
            }
        } else if (key == "interval") {
            if (parseFloat(value, number) && number >= 0.3f && number <= 10.f) {
                config.spawnInterval = number;
            } else {
                result.warnings.push_back(where + "interval must be between 0.3 and 10");
            }
        } else if (key == "lives") {
            if (parseInt(value, whole) && whole >= 1 && whole <= 20) {
                config.lives = whole;
            } else {
                result.warnings.push_back(where + "lives must be between 1 and 20");
            }
        } else if (key == "font") {
            if (!value.empty()) {
                config.fontFile = value;
            } else {
                result.warnings.push_back(where + "font must not be empty");
            }
        } else if (key == "words") {
            if (!value.empty()) {
                config.wordsFile = value;
            } else {
                result.warnings.push_back(where + "words must not be empty");
            }
        } else {
            result.warnings.push_back(where + "unknown key '" + key + "'");
        }
    }
    return result;
}

ConfigResult loadConfig(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        ConfigResult result;
        result.warnings.push_back("could not open " + path + ", using default settings");
        return result;
    }
    return parseConfig(file);
}
