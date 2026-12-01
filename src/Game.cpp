#include "Game.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>
#include <stdexcept>
#include <utility>

#include "Storage.h"

namespace {

const sf::Color background(18, 20, 28);
const sf::Color hudBackground(30, 34, 46);
const sf::Color plainText(225, 228, 235);
const sf::Color dimText(140, 146, 160);
const sf::Color typedColor(120, 220, 130);
const sf::Color warningColor(255, 170, 60);
const sf::Color dangerColor(255, 90, 90);
const sf::Color accentColor(250, 210, 90);

std::string formatNumber(float value, int decimals) {
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "%.*f", decimals, static_cast<double>(value));
    return buffer;
}

}  // namespace

Game::Game(const Config& config, std::vector<std::string> dictionary, const std::string& fontPath,
           std::string highScorePath)
    : config(config),
      dictionary(std::move(dictionary)),
      highScorePath(std::move(highScorePath)),
      window(sf::VideoMode({windowWidth, windowHeight}), "Monkey Typer",
             sf::Style::Titlebar | sf::Style::Close) {
    window.setFramerateLimit(60);

    if (!font.openFromFile(fontPath)) {
        throw std::runtime_error("could not load font " + fontPath);
    }

    // The field is everything above the HUD. Lanes are one line of text high.
    const float laneHeight = static_cast<float>(this->config.fontSize) + 14.f;
    const float fieldHeight = static_cast<float>(windowHeight) - hudHeight - topMargin;
    field.width = static_cast<float>(windowWidth);
    field.laneCount = std::max(1, static_cast<int>(fieldHeight / laneHeight));
    field.charWidth = font.getGlyph(U'm', this->config.fontSize, false).advance;

    highScore = loadHighScore(this->highScorePath);
}

void Game::run() {
    sf::Clock clock;
    while (window.isOpen()) {
        // A long pause (dragging the window, a breakpoint) must not teleport the words.
        const float deltaSeconds = std::min(clock.restart().asSeconds(), 0.1f);
        processEvents();
        update(deltaSeconds);
        render();
    }
}

void Game::runSelfTest(int frames, const std::string& screenshotPath) {
    startNewGame();
    for (int frame = 0; frame < frames && window.isOpen(); ++frame) {
        processEvents();
        update(1.f / 60.f);

        // A few times per second type the next letter of the word that is closest to escaping.
        if (frame % 14 == 0 && session && !session->words().empty()) {
            const std::vector<ActiveWord>& words = session->words();
            const std::string& typed = session->typed();
            const ActiveWord* target = nullptr;
            for (const ActiveWord& word : words) {
                const bool matches = word.text.compare(0, typed.size(), typed) == 0;
                if (matches && (target == nullptr || word.x > target->x)) {
                    target = &word;
                }
            }
            if (target != nullptr && target->x > 0.f && typed.size() < target->text.size()) {
                handleText(static_cast<char32_t>(target->text[typed.size()]));
            }
        }
        render();
    }

    if (!screenshotPath.empty()) {
        sf::Texture capture(window.getSize());
        capture.update(window);
        if (!capture.copyToImage().saveToFile(screenshotPath)) {
            std::fprintf(stderr, "could not save screenshot to %s\n", screenshotPath.c_str());
        }
    }
    std::printf("self-test: %d frames, %d words typed, score %d, lives %d\n", frames,
                session ? session->completed() : 0, session ? session->score() : 0,
                session ? session->lives() : 0);
    window.close();
}

void Game::processEvents() {
    while (const std::optional event = window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            window.close();
        } else if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
            handleKey(key->code);
        } else if (const auto* text = event->getIf<sf::Event::TextEntered>()) {
            handleText(text->unicode);
        } else if (event->is<sf::Event::FocusLost>() && state == State::Playing) {
            state = State::Paused;  // do not lose lives while the player is in another window
        }
    }
}

void Game::handleKey(sf::Keyboard::Key key) {
    switch (state) {
        case State::Menu:
            if (key == sf::Keyboard::Key::Enter) {
                startNewGame();
            } else if (key == sf::Keyboard::Key::Escape) {
                window.close();
            }
            break;
        case State::Playing:
            if (key == sf::Keyboard::Key::Escape) {
                state = State::Paused;
            } else if (key == sf::Keyboard::Key::Backspace && session) {
                session->backspace();
            }
            break;
        case State::Paused:
            if (key == sf::Keyboard::Key::Escape || key == sf::Keyboard::Key::Enter) {
                state = State::Playing;
            } else if (key == sf::Keyboard::Key::Q) {
                finishGame();
            }
            break;
        case State::GameOver:
            if (key == sf::Keyboard::Key::Enter) {
                startNewGame();
            } else if (key == sf::Keyboard::Key::Escape) {
                state = State::Menu;
            }
            break;
    }
}

void Game::handleText(char32_t unicode) {
    if (state != State::Playing || !session) {
        return;
    }
    // Only the 26 English letters are part of the game; upper case counts as lower case.
    char letter = 0;
    if (unicode >= U'a' && unicode <= U'z') {
        letter = static_cast<char>(unicode);
    } else if (unicode >= U'A' && unicode <= U'Z') {
        letter = static_cast<char>(unicode - U'A' + U'a');
    } else {
        return;
    }
    if (session->type(letter) == KeyResult::Mistake) {
        mistakeFlash = 0.2f;
    }
}

void Game::update(float deltaSeconds) {
    mistakeFlash = std::max(0.f, mistakeFlash - deltaSeconds);
    if (state != State::Playing || !session) {
        return;
    }
    session->update(deltaSeconds);
    if (session->isOver()) {
        finishGame();
    }
}

void Game::startNewGame() {
    session.emplace(config, dictionary, field, std::random_device{}());
    newRecord = false;
    mistakeFlash = 0.f;
    state = State::Playing;
}

void Game::finishGame() {
    if (session && session->score() > highScore) {
        highScore = session->score();
        newRecord = true;
        if (!saveHighScore(highScorePath, highScore)) {
            std::fprintf(stderr, "could not save the high score to %s\n", highScorePath.c_str());
        }
    }
    state = State::GameOver;
}

void Game::render() {
    window.clear(background);

    if (session) {
        drawWords();
        drawHud();
    }

    switch (state) {
        case State::Menu:
            drawOverlay("MONKEY TYPER",
                        {"Type the words before they leave the screen.", "",
                         "Enter - start     Esc - quit",
                         "Best score: " + std::to_string(highScore)});
            break;
        case State::Paused:
            drawOverlay("PAUSED", {"Enter or Esc - continue", "Q - end this game"});
            break;
        case State::GameOver:
            if (session) {
                drawOverlay(newRecord ? "NEW RECORD" : "GAME OVER",
                            {"Score: " + std::to_string(session->score()) +
                                 "     Best: " + std::to_string(highScore),
                             "Words: " + std::to_string(session->completed()) +
                                 "     Speed: " + formatNumber(session->wordsPerMinute(), 0) + " wpm" +
                                 "     Accuracy: " + formatNumber(session->accuracy(), 0) + "%",
                             "", "Enter - play again     Esc - menu"});
            }
            break;
        case State::Playing:
            break;
    }

    window.display();
}

float Game::laneY(int lane) const {
    const float laneHeight = static_cast<float>(config.fontSize) + 14.f;
    return topMargin + laneHeight * static_cast<float>(lane);
}

void Game::drawWords() {
    const std::string& typed = session->typed();
    for (const ActiveWord& word : session->words()) {
        const sf::Vector2f position(word.x, laneY(word.lane));

        // Words turn orange and then red as they get close to the right edge.
        const float progress = word.x / field.width;
        sf::Color color = plainText;
        if (progress > 0.8f) {
            color = dangerColor;
        } else if (progress > 0.6f) {
            color = warningColor;
        }
        drawText(word.text, config.fontSize, position, color);

        // The letters already typed are drawn again in green on top of the word.
        const bool isTarget = !typed.empty() && word.text.compare(0, typed.size(), typed) == 0;
        if (isTarget) {
            drawText(typed, config.fontSize, position, typedColor);
        }
    }
}

void Game::drawHud() {
    const float top = static_cast<float>(windowHeight) - hudHeight;
    sf::RectangleShape bar({static_cast<float>(windowWidth), hudHeight});
    bar.setPosition({0.f, top});
    bar.setFillColor(hudBackground);
    window.draw(bar);

    // Line 1: what the player has typed so far.
    const sf::Color inputColor = mistakeFlash > 0.f ? dangerColor : typedColor;
    drawText("> " + session->typed() + "_", 26, {20.f, top + 8.f}, inputColor);

    // Line 2: the numbers.
    const std::string stats = "score " + std::to_string(session->score()) +
                              "    level " + std::to_string(session->level() + 1) +
                              "    " + formatNumber(session->wordsPerMinute(), 0) + " wpm" +
                              "    " + formatNumber(session->accuracy(), 0) + "%" +
                              "    best " + std::to_string(std::max(highScore, session->score()));
    drawText(stats, 18, {20.f, top + 48.f}, dimText);

    // Lives on the right, one square per life.
    for (int i = 0; i < config.lives; ++i) {
        sf::RectangleShape life({14.f, 14.f});
        life.setPosition({static_cast<float>(windowWidth) - 30.f - 22.f * static_cast<float>(i), top + 16.f});
        life.setFillColor(i < session->lives() ? dangerColor : sf::Color(70, 74, 88));
        window.draw(life);
    }
}

void Game::drawOverlay(const std::string& title, const std::vector<std::string>& lines) {
    sf::RectangleShape shade({static_cast<float>(windowWidth), static_cast<float>(windowHeight)});
    shade.setFillColor(sf::Color(10, 12, 18, 215));
    window.draw(shade);

    float y = 170.f;
    drawCentered(title, 54, y, accentColor);
    y += 100.f;
    for (const std::string& line : lines) {
        if (!line.empty()) {
            drawCentered(line, 22, y, plainText);
        }
        y += 38.f;
    }
}

void Game::drawText(const std::string& text, unsigned size, sf::Vector2f position, sf::Color color) {
    sf::Text drawable(font, text, size);
    drawable.setFillColor(color);
    // Whole pixels keep the letters sharp while a word moves a fraction of a pixel per frame.
    drawable.setPosition({std::round(position.x), std::round(position.y)});
    window.draw(drawable);
}

void Game::drawCentered(const std::string& text, unsigned size, float y, sf::Color color) {
    const sf::Text measure(font, text, size);
    const float width = measure.getLocalBounds().size.x;
    drawText(text, size, {(static_cast<float>(windowWidth) - width) / 2.f, y}, color);
}
