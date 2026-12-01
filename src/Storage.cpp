#include "Storage.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <istream>
#include <unordered_set>

std::vector<std::string> parseWords(std::istream& input) {
    std::vector<std::string> words;
    std::unordered_set<std::string> seen;

    std::string line;
    while (std::getline(input, line)) {
        std::string word;
        bool valid = true;
        for (const char raw : line) {
            const unsigned char c = static_cast<unsigned char>(raw);
            if (std::isspace(c)) {
                continue;  // ignore stray spaces and Windows line endings
            }
            if (!std::isalpha(c)) {
                valid = false;  // '#' comments, digits and punctuation cannot be typed in the game
                break;
            }
            word.push_back(static_cast<char>(std::tolower(c)));
        }
        if (valid && !word.empty() && seen.insert(word).second) {
            words.push_back(word);
        }
    }
    return words;
}

std::vector<std::string> loadWords(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        return {};
    }
    return parseWords(file);
}

int loadHighScore(const std::string& path) {
    std::ifstream file(path);
    int score = 0;
    if (!(file >> score) || score < 0) {
        return 0;
    }
    return score;
}

bool saveHighScore(const std::string& path, int score) {
    std::ofstream file(path, std::ios::trunc);
    if (!file) {
        return false;
    }
    file << std::max(score, 0) << '\n';
    return static_cast<bool>(file);
}
