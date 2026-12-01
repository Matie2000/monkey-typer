#ifndef MONKEYTYPER_TYPING_SESSION_H
#define MONKEYTYPER_TYPING_SESSION_H

#include <random>
#include <string>
#include <vector>

#include "Config.h"

// A word that is currently flying across the field.
struct ActiveWord {
    std::string text;
    float x = 0.f;   // left edge, in pixels; starts off-screen at a negative value
    int lane = 0;    // index of the horizontal lane the word travels in
};

enum class KeyResult {
    Progress,   // the letter continues at least one word on screen
    Completed,  // the letter finished a word; the word is removed and scored
    Mistake,    // no word on screen continues with this letter
    Ignored     // the game is over, nothing happens
};

// Size of the playing field. Kept separate from Config because it depends on the window
// and on the loaded font, not on the settings file.
struct Field {
    float width = 800.f;     // a word that passes this x coordinate is lost
    int laneCount = 10;      // number of horizontal lanes
    float charWidth = 17.f;  // width of one letter, used to start words fully off-screen
};

// All rules of one game, with no drawing and no keyboard code. The window (Game) feeds it
// elapsed time and typed letters and draws what it reports, so the rules can be unit tested
// without opening a window.
class TypingSession {
public:
    TypingSession(const Config& config, std::vector<std::string> dictionary, Field field, unsigned seed);

    // Moves the words, spawns new ones and removes words that left the field.
    void update(float deltaSeconds);

    KeyResult type(char letter);
    void backspace();

    const std::vector<ActiveWord>& words() const { return activeWords; }
    const std::string& typed() const { return typedText; }
    int score() const { return points; }
    int lives() const { return livesLeft; }
    int level() const { return completedWords / wordsPerLevel; }
    int completed() const { return completedWords; }
    int mistakes() const { return mistakeCount; }
    bool isOver() const { return livesLeft <= 0; }

    // Share of key presses that were correct, 0-100. 100 before the first key press.
    float accuracy() const;
    // Typing speed in "words per minute", counting 5 typed letters as one word.
    float wordsPerMinute() const;
    // Current speed of every word in pixels per second; grows with the level.
    float currentSpeed() const;
    // Current delay between two new words in seconds; shrinks with the level.
    float currentSpawnInterval() const;

    static constexpr int wordsPerLevel = 10;
    static constexpr int pointsPerLetter = 10;

private:
    void trySpawn();
    bool anyWordStartsWith(const std::string& prefix) const;
    bool isOnField(const std::string& word) const;

    Config config;
    std::vector<std::string> dictionary;
    Field field;
    std::mt19937 random;

    std::vector<ActiveWord> activeWords;
    std::string typedText;
    float sinceLastSpawn = 0.f;
    float elapsedSeconds = 0.f;
    int points = 0;
    int livesLeft = 0;
    int completedWords = 0;
    int completedLetters = 0;
    int correctKeys = 0;
    int mistakeCount = 0;
};

#endif  // MONKEYTYPER_TYPING_SESSION_H
