#ifndef MONKEYTYPER_CONFIG_H
#define MONKEYTYPER_CONFIG_H

#include <iosfwd>
#include <string>
#include <vector>

// Game settings. Every field has a sensible default, so the game still starts
// when config.txt is missing or partly wrong.
struct Config {
    float wordSpeed = 100.f;      // pixels per second at level 0
    unsigned fontSize = 28;       // size of the falling words, in pixels
    float spawnInterval = 2.f;    // seconds between new words at level 0
    int lives = 5;                // how many words may escape before the game ends
    std::string fontFile = "fonts/JetBrainsMono-Regular.ttf";  // relative to the assets folder
    std::string wordsFile = "words.txt";                       // relative to the assets folder
};

struct ConfigResult {
    Config config;
    std::vector<std::string> warnings;  // one message per line that was ignored
};

// Reads "key=value" lines. Blank lines and lines starting with '#' are skipped.
// An unknown key or an out-of-range value keeps the default and adds a warning.
ConfigResult parseConfig(std::istream& input);

// Same as parseConfig, but from a file. A missing file is not an error: defaults are used.
ConfigResult loadConfig(const std::string& path);

#endif  // MONKEYTYPER_CONFIG_H
