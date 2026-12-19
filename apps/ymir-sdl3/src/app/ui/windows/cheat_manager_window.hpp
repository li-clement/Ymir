#pragma once

#include <app/ui/state/cheat_database.hpp>
#include <app/ui/state/cheat_list_state.hpp>
#include <app/ui/window_base.hpp>

#include <ymir/sys/cheat_search.hpp>

#include <array>
#include <filesystem>
#include <string>

namespace app::ui {

/// @brief Cheat code manager + Cheat-Engine-style memory searcher + built-in Saturn cheats DB.
///
/// Owns the frontend cheat list (CheatList) and CheatDatabase. Automatically matches
/// loaded Saturn discs against the built-in database and user `<profile>/cheats/*.cht` files.
/// On every mutation we recompute the active patch list and push it to the emulator via
/// events::emu::SetActiveCheatCodes — the emulator core never sees names,
/// raw text, or disabled cheats, only the flat patch list it applies each frame.
class CheatManagerWindow : public WindowBase {
public:
    CheatManagerWindow(SharedContext &context);

    /// @brief Checks if the loaded Saturn disc has changed and auto-matches cheats from the database.
    /// Cheap (single atomic load) when the disc has not changed; safe to call every GUI frame.
    void SyncWithLoadedDisc(bool force = false);

protected:
    void PrepareWindow() final;
    void DrawContents() final;

private:
    void EnsureDatabaseLoaded();
    void ReloadDatabase();
    void ApplyDatabaseGame(const CheatDBGame &game, bool announce);
    std::filesystem::path GetUserCheatsDir() const;

    void DrawDatabaseSection();
    void DrawSearchSection();
    void DrawAddSection();
    void DrawCheatList();

    /// @brief Recomputes the active flat patch list from m_cheatList and
    /// enqueues SetActiveCheatCodes. Call after every UI mutation.
    void PushActiveCodes();

    // ---- Cheat database & auto-match state ----------------------------------
    CheatDatabase m_cheatDB;
    bool m_dbLoaded = false;
    uint64 m_lastDiscChangeCounter = static_cast<uint64>(-1);
    std::string m_currentProductNumber;
    std::string m_currentGameTitle;
    bool m_hasDisc = false;
    std::string m_matchedGameTitle;
    std::string m_matchedSource;
    std::string m_dbStatusMsg;
    std::array<char, 128> m_dbSearchQuery{};
    std::array<char, 128> m_cheatFilter{};

    // ---- Cheat list (frontend source of truth) ------------------------------
    CheatList m_cheatList;

    // ---- Searcher state (UI-only, no emulator round-trip) -------------------
    ymir::sys::CheatSearch m_search;
    int m_searchWidth = 1;            ///< 0=Byte, 1=Word, 2=Long
    int m_searchOp = 0;               ///< Index into the operator table in .cpp
    std::array<char, 32> m_operand{}; ///< Hex operand text buffer
    bool m_autoRefresh = true;

    // ---- Add-cheat form -----------------------------------------------------
    std::array<char, 64> m_newName{};
    std::array<char, 4096> m_newCode{};
    std::string m_lastError;

    // ---- "Freeze at" override used by per-row Freeze buttons ----------------
    std::array<char, 32> m_freezeValue{};
    bool m_freezeEnabledOnAdd = true;
};

} // namespace app::ui
