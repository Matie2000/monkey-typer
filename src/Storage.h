#ifndef MONKEYTYPER_STORAGE_H
#define MONKEYTYPER_STORAGE_H

#include <iosfwd>
#include <string>
#include <vector>

// Reads one word per line. Words are lower-cased; lines that are empty, start with '#',
// contain anything except the letters a-z, or repeat an earlier word are skipped.
std::vector<std::string> parseWords(std::istream& input);

// Returns an empty list when the file cannot be opened.
std::vector<std::string> loadWords(const std::string& path);

// The best score is kept in a one-line text file. A missing or damaged file counts as 0.
int loadHighScore(const std::string& path);

// Returns false when the file could not be written.
bool saveHighScore(const std::string& path, int score);

#endif  // MONKEYTYPER_STORAGE_H
