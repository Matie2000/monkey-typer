// Tests for the game rules. No test framework: each CHECK prints the failing line and the
// program returns a non-zero exit code if anything failed, which is all CTest needs.

#include <cmath>
#include <cstdio>
#include <iostream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "Config.h"
#include "Storage.h"
#include "TypingSession.h"

namespace {

int checksRun = 0;
int checksFailed = 0;

#define CHECK(condition)                                                              \
    do {                                                                              \
        ++checksRun;                                                                  \
        if (!(condition)) {                                                           \
            ++checksFailed;                                                           \
            std::cerr << "FAILED " << __FILE__ << ":" << __LINE__ << "  " #condition "\n"; \
        }                                                                             \
    } while (false)

bool close(float a, float b, float tolerance = 0.01f) {
    return std::fabs(a - b) <= tolerance;
}

Config fastConfig() {
    Config config;
    config.wordSpeed = 100.f;
    config.spawnInterval = 1.f;
    config.lives = 3;
    return config;
}

Field smallField() {
    Field field;
    field.width = 200.f;
    field.laneCount = 4;
    field.charWidth = 10.f;
    return field;
}

// A session with a one-word dictionary, already holding its first word.
TypingSession sessionWithOneWord(const std::string& word) {
    TypingSession session(fastConfig(), {word}, smallField(), 1);
    session.update(0.01f);
    return session;
}

void typeAll(TypingSession& session, const std::string& text) {
    for (const char letter : text) {
        session.type(letter);
    }
}

// ---------------------------------------------------------------- config

void configUsesDefaultsForEmptyInput() {
    std::istringstream input("");
    const ConfigResult result = parseConfig(input);
    CHECK(result.warnings.empty());
    CHECK(close(result.config.wordSpeed, 100.f));
    CHECK(result.config.fontSize == 28);
    CHECK(result.config.lives == 5);
}

void configReadsValuesCommentsAndSpaces() {
    std::istringstream input("# settings\n\n speed = 150 \nfontsize=32\ninterval=1.5\nlives=7\n"
                             "font=fonts/Other.ttf\nwords=animals.txt\n");
    const ConfigResult result = parseConfig(input);
    CHECK(result.warnings.empty());
    CHECK(close(result.config.wordSpeed, 150.f));
    CHECK(result.config.fontSize == 32);
    CHECK(close(result.config.spawnInterval, 1.5f));
    CHECK(result.config.lives == 7);
    CHECK(result.config.fontFile == "fonts/Other.ttf");
    CHECK(result.config.wordsFile == "animals.txt");
}

void configKeepsDefaultsAndWarnsOnBadLines() {
    std::istringstream input("speed=fast\nfontsize=500\ninterval=0\nlives=12abc\ncolour=red\nnonsense\n");
    const ConfigResult result = parseConfig(input);
    CHECK(result.warnings.size() == 6);
    CHECK(close(result.config.wordSpeed, 100.f));
    CHECK(result.config.fontSize == 28);
    CHECK(close(result.config.spawnInterval, 2.f));
    CHECK(result.config.lives == 5);
}

void configMissingFileFallsBackToDefaults() {
    const ConfigResult result = loadConfig("this-file-does-not-exist.txt");
    CHECK(result.warnings.size() == 1);
    CHECK(result.config.lives == 5);
}

// ---------------------------------------------------------------- storage

void wordsAreCleanedAndDeduplicated() {
    std::istringstream input("Monkey\nbanana\r\n\n# comment\nmonkey\nty pe\nabc123\nhello!\n");
    const std::vector<std::string> words = parseWords(input);
    CHECK(words.size() == 3);
    CHECK(words[0] == "monkey");
    CHECK(words[1] == "banana");
    CHECK(words[2] == "type");
}

void highScoreRoundTrip() {
    const std::string path = "core_tests_highscore.tmp";
    CHECK(loadHighScore("no-such-highscore-file.txt") == 0);
    CHECK(saveHighScore(path, 1230));
    CHECK(loadHighScore(path) == 1230);
    std::remove(path.c_str());
}

// ---------------------------------------------------------------- session

void firstWordSpawnsImmediatelyOffScreen() {
    TypingSession session = sessionWithOneWord("monkey");
    CHECK(session.words().size() == 1);
    CHECK(session.words()[0].text == "monkey");
    CHECK(session.words()[0].x < 0.f);  // 6 letters * 10 px to the left of the field
}

void wordsMoveAtConfiguredSpeed() {
    TypingSession session = sessionWithOneWord("monkey");
    const float before = session.words()[0].x;
    session.update(0.5f);
    CHECK(close(session.words()[0].x - before, 50.f));  // 100 px/s * 0.5 s
}

void typingAWordScoresAndRemovesIt() {
    TypingSession session = sessionWithOneWord("ape");
    CHECK(session.type('a') == KeyResult::Progress);
    CHECK(session.typed() == "a");
    CHECK(session.type('p') == KeyResult::Progress);
    CHECK(session.type('e') == KeyResult::Completed);
    CHECK(session.words().empty());
    CHECK(session.typed().empty());
    CHECK(session.score() == 3 * TypingSession::pointsPerLetter);
    CHECK(session.completed() == 1);
}

void wrongLetterIsAMistakeAndKeepsProgress() {
    TypingSession session = sessionWithOneWord("ape");
    session.type('a');
    CHECK(session.type('x') == KeyResult::Mistake);
    CHECK(session.typed() == "a");
    CHECK(session.mistakes() == 1);
    CHECK(close(session.accuracy(), 50.f));  // one correct key, one wrong key
}

void accuracyIsFullBeforeAnyKey() {
    TypingSession session = sessionWithOneWord("ape");
    CHECK(close(session.accuracy(), 100.f));
}

void backspaceRemovesLastLetter() {
    TypingSession session = sessionWithOneWord("ape");
    typeAll(session, "ap");
    session.backspace();
    CHECK(session.typed() == "a");
    session.backspace();
    session.backspace();  // extra backspace on an empty buffer must be harmless
    CHECK(session.typed().empty());
}

void escapedWordCostsALifeAndClearsTypedText() {
    TypingSession session = sessionWithOneWord("ape");
    session.type('a');
    session.update(2.4f);  // 240 px: from x = -30 past the 200 px wide field
    CHECK(session.lives() == 2);
    CHECK(session.typed().empty());
}

void gameEndsWhenLivesRunOut() {
    Config config = fastConfig();
    config.lives = 1;
    TypingSession session(config, {"ape"}, smallField(), 1);
    session.update(0.01f);
    session.update(2.4f);
    CHECK(session.isOver());
    CHECK(session.lives() == 0);
    CHECK(session.type('a') == KeyResult::Ignored);
    const std::size_t wordsBefore = session.words().size();
    session.update(5.f);  // nothing moves or spawns after the end
    CHECK(session.words().size() == wordsBefore);
}

void sameWordIsNeverOnFieldTwice() {
    // Only one word exists, so the second spawn must wait until the first is gone.
    TypingSession session = sessionWithOneWord("ape");
    session.update(1.2f);
    CHECK(session.words().size() == 1);
}

void wordsInOneLaneNeverOverlap() {
    Config config = fastConfig();
    config.spawnInterval = 0.3f;
    Field field = smallField();
    field.laneCount = 1;
    field.width = 2000.f;
    TypingSession session(config, {"alpha", "bravo", "charlie", "delta", "echo", "foxtrot"}, field, 7);
    for (int frame = 0; frame < 600; ++frame) {
        session.update(1.f / 60.f);
        const std::vector<ActiveWord>& words = session.words();
        for (std::size_t i = 0; i < words.size(); ++i) {
            for (std::size_t j = i + 1; j < words.size(); ++j) {
                // Words are appended in spawn order, so i is ahead of j.
                const float rightEdgeOfLater = words[j].x + 10.f * static_cast<float>(words[j].text.size());
                CHECK(rightEdgeOfLater < words[i].x);
            }
        }
    }
    CHECK(session.words().size() > 1);  // the check above actually compared something
}

void difficultyGrowsWithLevel() {
    TypingSession session(fastConfig(), {"ab"}, smallField(), 3);
    const float startSpeed = session.currentSpeed();
    const float startInterval = session.currentSpawnInterval();
    for (int i = 0; i < TypingSession::wordsPerLevel; ++i) {
        session.update(1.1f);  // long enough for the next word to appear
        typeAll(session, "ab");
    }
    CHECK(session.completed() == TypingSession::wordsPerLevel);
    CHECK(session.level() == 1);
    CHECK(session.currentSpeed() > startSpeed);
    CHECK(session.currentSpawnInterval() < startInterval);
}

void sharedPrefixCompletesTheShorterWordOnly() {
    Config config = fastConfig();
    config.spawnInterval = 0.5f;
    TypingSession session(config, {"type", "typer"}, smallField(), 5);
    session.update(0.01f);
    session.update(0.6f);
    CHECK(session.words().size() == 2);
    typeAll(session, "typ");
    CHECK(session.type('e') == KeyResult::Completed);
    CHECK(session.words().size() == 1);
    CHECK(session.words()[0].text == "typer");
}

void sameSeedGivesSameGame() {
    const std::vector<std::string> dictionary = {"alpha", "bravo", "charlie", "delta", "echo"};
    TypingSession first(fastConfig(), dictionary, smallField(), 42);
    TypingSession second(fastConfig(), dictionary, smallField(), 42);
    for (int frame = 0; frame < 120; ++frame) {
        first.update(1.f / 30.f);
        second.update(1.f / 30.f);
    }
    CHECK(first.words().size() == second.words().size());
    for (std::size_t i = 0; i < first.words().size() && i < second.words().size(); ++i) {
        CHECK(first.words()[i].text == second.words()[i].text);
        CHECK(first.words()[i].lane == second.words()[i].lane);
    }
}

void wordsPerMinuteCountsFiveLettersAsOneWord() {
    TypingSession session(fastConfig(), {"abcde"}, smallField(), 1);
    session.update(0.01f);
    typeAll(session, "abcde");
    session.update(29.99f);  // 30 seconds in total
    CHECK(close(session.wordsPerMinute(), 2.f, 0.05f));  // one "word" in half a minute
}

}  // namespace

int main() {
    configUsesDefaultsForEmptyInput();
    configReadsValuesCommentsAndSpaces();
    configKeepsDefaultsAndWarnsOnBadLines();
    configMissingFileFallsBackToDefaults();
    wordsAreCleanedAndDeduplicated();
    highScoreRoundTrip();
    firstWordSpawnsImmediatelyOffScreen();
    wordsMoveAtConfiguredSpeed();
    typingAWordScoresAndRemovesIt();
    wrongLetterIsAMistakeAndKeepsProgress();
    accuracyIsFullBeforeAnyKey();
    backspaceRemovesLastLetter();
    escapedWordCostsALifeAndClearsTypedText();
    gameEndsWhenLivesRunOut();
    sameWordIsNeverOnFieldTwice();
    wordsInOneLaneNeverOverlap();
    difficultyGrowsWithLevel();
    sharedPrefixCompletesTheShorterWordOnly();
    sameSeedGivesSameGame();
    wordsPerMinuteCountsFiveLettersAsOneWord();

    std::cout << checksRun - checksFailed << " of " << checksRun << " checks passed\n";
    return checksFailed == 0 ? 0 : 1;
}
