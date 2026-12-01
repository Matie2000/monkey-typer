#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#include "Config.h"
#include "Game.h"
#include "Storage.h"

namespace {

// The assets folder is looked for in the current directory first (running from the project
// folder) and then next to the executable (running from the build folder or a file manager).
std::filesystem::path findAssets(const char* programPath) {
    const std::filesystem::path local = "assets";
    if (std::filesystem::is_directory(local)) {
        return local;
    }
    std::error_code error;
    const std::filesystem::path program = std::filesystem::absolute(programPath, error);
    if (!error && std::filesystem::is_directory(program.parent_path() / "assets")) {
        return program.parent_path() / "assets";
    }
    return local;
}

}  // namespace

int main(int argc, char* argv[]) {
    // Developer option:  MonkeyTyper --self-test [frames] [screenshot.png]
    bool selfTest = false;
    int selfTestFrames = 600;
    std::string screenshotPath;
    if (argc >= 2 && std::string(argv[1]) == "--self-test") {
        selfTest = true;
        if (argc >= 3) {
            selfTestFrames = std::max(1, std::atoi(argv[2]));
        }
        if (argc >= 4) {
            screenshotPath = argv[3];
        }
    }

    const std::filesystem::path assets = findAssets(argv[0]);

    const ConfigResult loaded = loadConfig((assets / "config.txt").string());
    for (const std::string& warning : loaded.warnings) {
        std::cerr << "warning: " << warning << '\n';
    }
    const Config& config = loaded.config;

    std::vector<std::string> dictionary = loadWords((assets / config.wordsFile).string());
    if (dictionary.empty()) {
        std::cerr << "warning: no usable words in " << (assets / config.wordsFile).string()
                  << ", using a built-in list\n";
        dictionary = {"monkey", "banana", "jungle", "speed", "type", "keyboard", "letter", "word"};
    }

    try {
        Game game(config, dictionary, (assets / config.fontFile).string(), "highscore.txt");
        if (selfTest) {
            game.runSelfTest(selfTestFrames, screenshotPath);
        } else {
            game.run();
        }
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
