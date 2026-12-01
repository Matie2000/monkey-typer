#include "TypingSession.h"

#include <algorithm>
#include <utility>

namespace {

// A new word starts with its right edge at x = 0. A lane is free only when every word
// already in it has moved at least this far, so two words never overlap.
constexpr float laneClearance = 30.f;
constexpr float speedGrowthPerLevel = 0.08f;
constexpr float intervalShrinkPerLevel = 0.10f;
constexpr float shortestInterval = 0.5f;

}  // namespace

TypingSession::TypingSession(const Config& config, std::vector<std::string> dictionary, Field field,
                             unsigned seed)
    : config(config),
      dictionary(std::move(dictionary)),
      field(field),
      random(seed),
      // The first word should appear immediately instead of after a full interval.
      sinceLastSpawn(config.spawnInterval),
      livesLeft(config.lives) {}

float TypingSession::currentSpeed() const {
    return config.wordSpeed * (1.f + speedGrowthPerLevel * static_cast<float>(level()));
}

float TypingSession::currentSpawnInterval() const {
    const float interval =
        config.spawnInterval / (1.f + intervalShrinkPerLevel * static_cast<float>(level()));
    return std::max(interval, shortestInterval);
}

void TypingSession::update(float deltaSeconds) {
    if (isOver() || deltaSeconds <= 0.f) {
        return;
    }
    elapsedSeconds += deltaSeconds;

    // All words share one speed, so a later word can never overtake an earlier one in a lane.
    const float step = currentSpeed() * deltaSeconds;
    for (ActiveWord& word : activeWords) {
        word.x += step;
    }

    // Words that left the field cost one life each.
    const auto firstLost = std::remove_if(activeWords.begin(), activeWords.end(),
                                          [this](const ActiveWord& word) { return word.x > field.width; });
    livesLeft -= static_cast<int>(std::distance(firstLost, activeWords.end()));
    activeWords.erase(firstLost, activeWords.end());
    if (livesLeft < 0) {
        livesLeft = 0;
    }

    // If the word the player was typing has just escaped, the typed letters match nothing.
    if (!typedText.empty() && !anyWordStartsWith(typedText)) {
        typedText.clear();
    }

    sinceLastSpawn += deltaSeconds;
    if (!isOver() && sinceLastSpawn >= currentSpawnInterval()) {
        trySpawn();
    }
}

void TypingSession::trySpawn() {
    if (dictionary.empty() || field.laneCount <= 0) {
        return;
    }

    // Collect the lanes where a new word would not overlap an existing one.
    std::vector<bool> laneBusy(static_cast<std::size_t>(field.laneCount), false);
    for (const ActiveWord& word : activeWords) {
        if (word.x < laneClearance) {
            laneBusy[static_cast<std::size_t>(word.lane)] = true;
        }
    }
    std::vector<int> freeLanes;
    for (int lane = 0; lane < field.laneCount; ++lane) {
        if (!laneBusy[static_cast<std::size_t>(lane)]) {
            freeLanes.push_back(lane);
        }
    }
    if (freeLanes.empty()) {
        return;  // keep the timer as it is and try again on the next update
    }

    // Do not show the same word twice at once: typing it would be ambiguous.
    std::vector<const std::string*> candidates;
    for (const std::string& word : dictionary) {
        if (!isOnField(word)) {
            candidates.push_back(&word);
        }
    }
    if (candidates.empty()) {
        return;
    }

    std::uniform_int_distribution<std::size_t> pickWord(0, candidates.size() - 1);
    std::uniform_int_distribution<std::size_t> pickLane(0, freeLanes.size() - 1);

    ActiveWord word;
    word.text = *candidates[pickWord(random)];
    word.lane = freeLanes[pickLane(random)];
    word.x = -field.charWidth * static_cast<float>(word.text.size());
    activeWords.push_back(word);
    sinceLastSpawn = 0.f;
}

KeyResult TypingSession::type(char letter) {
    if (isOver()) {
        return KeyResult::Ignored;
    }

    const std::string candidate = typedText + letter;
    if (!anyWordStartsWith(candidate)) {
        ++mistakeCount;
        return KeyResult::Mistake;
    }
    ++correctKeys;
    typedText = candidate;

    // When several words are complete matches there is only one, because duplicates are
    // never on the field together; a longer word with the same prefix simply stays.
    const auto finished = std::find_if(activeWords.begin(), activeWords.end(),
                                       [this](const ActiveWord& word) { return word.text == typedText; });
    if (finished == activeWords.end()) {
        return KeyResult::Progress;
    }

    const int letters = static_cast<int>(finished->text.size());
    points += letters * pointsPerLetter;
    completedLetters += letters;
    ++completedWords;
    activeWords.erase(finished);
    typedText.clear();
    return KeyResult::Completed;
}

void TypingSession::backspace() {
    if (!typedText.empty()) {
        typedText.pop_back();
    }
}

float TypingSession::accuracy() const {
    const int total = correctKeys + mistakeCount;
    if (total == 0) {
        return 100.f;
    }
    return 100.f * static_cast<float>(correctKeys) / static_cast<float>(total);
}

float TypingSession::wordsPerMinute() const {
    if (elapsedSeconds < 1.f) {
        return 0.f;  // avoids absurd numbers in the first moments of a game
    }
    const float minutes = elapsedSeconds / 60.f;
    return (static_cast<float>(completedLetters) / 5.f) / minutes;
}

bool TypingSession::anyWordStartsWith(const std::string& prefix) const {
    return std::any_of(activeWords.begin(), activeWords.end(), [&prefix](const ActiveWord& word) {
        return word.text.compare(0, prefix.size(), prefix) == 0;
    });
}

bool TypingSession::isOnField(const std::string& text) const {
    return std::any_of(activeWords.begin(), activeWords.end(),
                       [&text](const ActiveWord& word) { return word.text == text; });
}
