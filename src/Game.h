#ifndef MONKEYTYPER_GAME_H
#define MONKEYTYPER_GAME_H

#include <optional>
#include <string>
#include <vector>

#include <SFML/Graphics.hpp>

#include "Config.h"
#include "TypingSession.h"

// The window: reads the keyboard, asks TypingSession what happened and draws the result.
// It contains no game rules of its own.
class Game {
public:
    // Throws std::runtime_error when the font cannot be loaded, because nothing can be drawn then.
    Game(const Config& config, std::vector<std::string> dictionary, const std::string& fontPath,
         std::string highScorePath);

    // Runs until the window is closed.
    void run();

    // Plays the given number of frames by itself, typing the words automatically, optionally
    // saves a screenshot, and closes. Used to check the build without a person at the keyboard.
    void runSelfTest(int frames, const std::string& screenshotPath);

private:
    enum class State { Menu, Playing, Paused, GameOver };

    void processEvents();
    void handleKey(sf::Keyboard::Key key);
    void handleText(char32_t unicode);
    void update(float deltaSeconds);
    void render();

    void startNewGame();
    void finishGame();

    void drawWords();
    void drawHud();
    void drawOverlay(const std::string& title, const std::vector<std::string>& lines);
    void drawText(const std::string& text, unsigned size, sf::Vector2f position, sf::Color color);
    void drawCentered(const std::string& text, unsigned size, float y, sf::Color color);
    float laneY(int lane) const;

    static constexpr unsigned windowWidth = 800;
    static constexpr unsigned windowHeight = 600;
    static constexpr float hudHeight = 80.f;
    static constexpr float topMargin = 20.f;

    Config config;
    std::vector<std::string> dictionary;
    std::string highScorePath;

    sf::RenderWindow window;
    sf::Font font;
    Field field;

    State state = State::Menu;
    std::optional<TypingSession> session;
    int highScore = 0;
    bool newRecord = false;
    float mistakeFlash = 0.f;  // seconds the input line stays red after a wrong key
};

#endif  // MONKEYTYPER_GAME_H
