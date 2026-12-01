# Monkey Typer

A typing game in C++17 with SFML 3. Words fly across the screen from left to right; type a word
to remove it before it escapes. Every escaped word costs a life, and the words get faster as you
go.

## Build and run

Requirements: a C++17 compiler and CMake 3.24 or newer. SFML is downloaded and built
automatically by CMake, so there is nothing to install by hand (on Linux, install the SFML build
dependencies listed in [.github/workflows/ci.yml](.github/workflows/ci.yml) first).

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/MonkeyTyper
```

The first build takes a few minutes because it compiles SFML.

## Controls

| Key | Action |
|---|---|
| Letters | Type the word |
| Backspace | Delete the last typed letter |
| Esc | Pause, or leave a finished game |
| Enter | Start, continue, or play again |
| Q (while paused) | End the current game |

The bar at the bottom shows what you have typed, the score, level, typing speed in words per
minute, accuracy and the lives you have left. Words turn orange and then red as they approach
the right edge. The best score is saved to `highscore.txt` in the folder you start the game from.

## Settings

`assets/config.txt` is a plain `key=value` file:

| Key | Meaning | Default | Allowed |
|---|---|---|---|
| `speed` | Word speed in pixels per second | 100 | 20-600 |
| `fontsize` | Size of the words in pixels | 28 | 12-64 |
| `interval` | Seconds between two new words | 2 | 0.3-10 |
| `lives` | Words that may escape before the game ends | 5 | 1-20 |
| `font` | Font file inside `assets/` | `fonts/JetBrainsMono-Regular.ttf` | |
| `words` | Word list inside `assets/`, one word per line | `words.txt` | |

A missing file, an unknown key or a value outside the allowed range does not stop the game: the
default is used and a warning is printed to the terminal.

## How the code is organised

```
src/
  Config.h/.cpp          settings file parser with defaults, validation and warnings
  Storage.h/.cpp         word list and high-score files
  TypingSession.h/.cpp   all rules of one game: spawning, movement, typing, score, lives
  Game.h/.cpp            SFML window: reads the keyboard, draws what TypingSession reports
  main.cpp               finds the assets folder, loads everything, starts the game
tests/
  core_tests.cpp         tests for Config, Storage and TypingSession
assets/                  config, word list, font
```

The main design decision is the split between `TypingSession` and `Game`. `TypingSession` knows
nothing about SFML: it receives elapsed time and typed letters and exposes the words, score and
lives. `Game` only translates keyboard events into calls and draws the state. Because of that
the rules are tested without opening a window, and the random generator takes a seed, so a test
can replay exactly the same game.

A few rules worth knowing when reading the code:

- All words move at one shared speed, so a word can never overtake another one in its lane, and
  a new word is only placed in a lane whose last word has moved clear of the left edge.
- The same word is never on screen twice, so the typed letters always point at one word.
- A letter is accepted only if some word on screen continues with it; otherwise it counts as a
  mistake and the typed text stays as it was.
- Difficulty is a function of the level (ten words per level): speed grows by 8% per level and
  the spawn interval shrinks, down to half a second.

## Tests

```bash
ctest --test-dir build --output-on-failure
```

To build and test only the rules, without downloading SFML:

```bash
cmake -S . -B build -DMONKEYTYPER_BUILD_GAME=OFF
cmake --build build && ctest --test-dir build
```

CI builds the game on Linux and macOS, runs the tests, and on Linux also runs
`MonkeyTyper --self-test`, in which the game plays by itself on a virtual display.

## About

This started in 2025 as a C++ coursework prototype at PJAIT that only opened a window and showed
a title. I finished it in December 2026.

The bundled font is JetBrains Mono, licensed under the SIL Open Font License 1.1
(see [assets/fonts/OFL.txt](assets/fonts/OFL.txt)).
