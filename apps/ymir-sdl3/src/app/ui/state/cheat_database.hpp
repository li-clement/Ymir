#pragma once

/**
@file
@brief Built-in and user Sega Saturn cheats database with automatic game matching.

Loads the embedded cheats database compiled from libretro-database (`cheats/saturn_cheats.txt`)
as well as optional user-provided RetroArch `.cht` files placed in `<profile>/cheats/`.
Matches the currently loaded Saturn disc by product number (serial), disc filename stem,
or Saturn IP.BIN game title.
*/

#include <app/ui/state/cheat_list_state.hpp>

#include <filesystem>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace app::ui {

struct CheatDBEntry {
    std::string name;
    std::string code; ///< '+' or whitespace-delimited Action Replay / raw code pairs
};

struct CheatDBGame {
    std::string title;
    std::vector<std::string> serials;
    std::vector<CheatDBEntry> cheats;
    std::string source; ///< "Built-in" or user filename
    bool isUser = false;
};

class CheatDatabase {
public:
    CheatDatabase() = default;

    /// @brief Loads the embedded cheats database and scans `userCheatsDir` (if it exists) for `.cht` files.
    void Load(const std::filesystem::path &userCheatsDir);

    /// @brief Returns all loaded games (user files followed by built-in database entries).
    const std::vector<CheatDBGame> &Games() const { return m_games; }

    /// @brief Total number of games in the database.
    size_t GameCount() const { return m_games.size(); }

    /// @brief Total number of cheats across all games.
    size_t TotalCheatCount() const { return m_totalCheats; }

    /// @brief Finds the best matching game entry for the currently loaded disc.
    ///
    /// Matching priority:
    /// 1. Normalized product number (handles spaces, hyphens, and optional `MK-` prefix)
    /// 2. Normalized disc filename stem (e.g. `Akumajou Dracula X ...`)
    /// 3. Normalized IP.BIN `gameTitle` (exact or >=6-char prefix match)
    /// User `.cht` entries take precedence over built-in entries at each tier.
    const CheatDBGame *FindGame(std::string_view productNumber, std::string_view gameTitle,
                                std::string_view discStem = {}) const;

    /// @brief Saves the current CheatList to `<userCheatsDir>/<sanitizedSerial>.cht` in RetroArch `.cht` format.
    static bool SaveUserCheatFile(const std::filesystem::path &userCheatsDir, std::string_view productNumber,
                                  const CheatList &list, std::filesystem::path *outPath = nullptr);

    /// @brief Normalizes a Saturn product serial to uppercase alphanumeric (e.g. "MK-81009 " -> "MK81009").
    static std::string NormalizeSerial(std::string_view serial);

    /// @brief Normalizes a game title by stripping parenthetical tags and non-alphanumerics, lowercased.
    static std::string NormalizeTitle(std::string_view title);

private:
    void ParseEmbeddedDB(std::string_view content);
    void LoadUserDirectory(const std::filesystem::path &userCheatsDir);
    bool ParseRetroArchCht(const std::filesystem::path &filePath, CheatDBGame &outGame);
    void IndexGame(size_t gameIndex);

    std::vector<CheatDBGame> m_games;
    std::unordered_map<std::string, size_t> m_serialIndex;
    std::unordered_map<std::string, size_t> m_titleIndex;
    size_t m_totalCheats = 0;
};

} // namespace app::ui
