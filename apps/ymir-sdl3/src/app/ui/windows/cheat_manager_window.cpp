#include "cheat_manager_window.hpp"

#include <app/events/emu_event_factory.hpp>
#include <app/imgui_data.hpp>
#include <app/profile.hpp>

#include <ymir/media/cd_interface.hpp>
#include <ymir/sys/saturn.hpp>
#include <ymir/util/string.hpp>

#include <SDL3/SDL_misc.h>
#include <fmt/format.h>
#include <fmt/std.h>
#include <imgui.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <mutex>

using namespace ymir;

namespace app::ui {

namespace {

constexpr const char *kWidthLabels[] = {"8-bit", "16-bit", "32-bit"};

struct SearchOpEntry {
    const char *label;
    sys::SearchOp op;
    bool needsOperand;
};

constexpr SearchOpEntry kSearchOps[] = {
    {"= value",          sys::SearchOp::Equal,           true},
    {"!= value",         sys::SearchOp::NotEqual,        true},
    {"> value",          sys::SearchOp::Greater,         true},
    {"< value",          sys::SearchOp::Less,            true},
    {"unchanged",        sys::SearchOp::EqualToLast,     false},
    {"changed",          sys::SearchOp::NotEqualToLast,  false},
    {"> last",           sys::SearchOp::GreaterThanLast, false},
    {"< last",           sys::SearchOp::LessThanLast,    false},
    {"increased by N",   sys::SearchOp::IncreasedBy,     true},
    {"decreased by N",   sys::SearchOp::DecreasedBy,     true},
};

uint32 ParseHex(const char *s) {
    if (s == nullptr || *s == '\0') {
        return 0;
    }
    uint32 v = 0;
    if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
        s += 2;
    }
    for (; *s; ++s) {
        char c = *s;
        uint32 d;
        if (c >= '0' && c <= '9') {
            d = c - '0';
        } else if (c >= 'a' && c <= 'f') {
            d = c - 'a' + 10;
        } else if (c >= 'A' && c <= 'F') {
            d = c - 'A' + 10;
        } else {
            return v;
        }
        v = (v << 4) | d;
    }
    return v;
}

bool ContainsCaseInsensitive(std::string_view haystack, std::string_view needle) {
    if (needle.empty()) {
        return true;
    }
    auto it = std::search(haystack.begin(), haystack.end(), needle.begin(), needle.end(), [](char a, char b) {
        return std::tolower(static_cast<unsigned char>(a)) == std::tolower(static_cast<unsigned char>(b));
    });
    return it != haystack.end();
}

sys::SearchWidth ToSearchWidth(int idx) {
    switch (idx) {
    case 0: return sys::SearchWidth::Byte;
    case 1: return sys::SearchWidth::Word;
    default: return sys::SearchWidth::Long;
    }
}

int DigitsForSearchWidth(sys::SearchWidth w) {
    switch (w) {
    case sys::SearchWidth::Byte: return 2;
    case sys::SearchWidth::Word: return 4;
    case sys::SearchWidth::Long: return 8;
    }
    return 4;
}

const char *SearchWidthName(sys::SearchWidth w) {
    switch (w) {
    case sys::SearchWidth::Byte: return "8 ";
    case sys::SearchWidth::Word: return "16";
    case sys::SearchWidth::Long: return "32";
    }
    return "??";
}

int DigitsForCheatWidth(sys::CheatWidth w) {
    switch (w) {
    case sys::CheatWidth::Byte: return 2;
    case sys::CheatWidth::Word: return 4;
    case sys::CheatWidth::Long: return 8;
    }
    return 4;
}

const char *CheatWidthName(sys::CheatWidth w) {
    switch (w) {
    case sys::CheatWidth::Byte: return "8 ";
    case sys::CheatWidth::Word: return "16";
    case sys::CheatWidth::Long: return "32";
    }
    return "??";
}

} // namespace

CheatManagerWindow::CheatManagerWindow(SharedContext &context)
    : WindowBase(context) {
    m_windowConfig.name = "Cheat manager";
}

void CheatManagerWindow::PrepareWindow() {
    const float displayScale = GetYmirImGuiData()->displayScale;
    ImGui::SetNextWindowSizeConstraints(ImVec2(680.0f * displayScale, 520.0f * displayScale),
                                        ImVec2(FLT_MAX, FLT_MAX));
}

std::filesystem::path CheatManagerWindow::GetUserCheatsDir() const {
    return m_context.profile.GetPath(ProfilePath::Root) / "cheats";
}

void CheatManagerWindow::EnsureDatabaseLoaded() {
    if (!m_dbLoaded) {
        m_cheatDB.Load(GetUserCheatsDir());
        m_dbLoaded = true;
    }
}

void CheatManagerWindow::ReloadDatabase() {
    m_cheatDB.Load(GetUserCheatsDir());
    m_dbLoaded = true;
    SyncWithLoadedDisc(/*force=*/true);
}

void CheatManagerWindow::ApplyDatabaseGame(const CheatDBGame &game, bool announce) {
    m_cheatList.Clear();
    for (const auto &c : game.cheats) {
        m_cheatList.AddFromText(c.name, c.code, /*enabled=*/false);
    }
    m_matchedGameTitle = game.title;
    m_matchedSource = game.source;
    m_dbStatusMsg.clear();
    PushActiveCodes();

    if (announce && m_cheatList.Count() > 0) {
        m_context.DisplayMessage(fmt::format("Cheats matched: {} ({} cheat{})", game.title, m_cheatList.Count(),
                                             m_cheatList.Count() == 1 ? "" : "s"));
    }
}

void CheatManagerWindow::SyncWithLoadedDisc(bool force) {
    if (m_context.saturn.instance == nullptr) {
        return;
    }

    const uint64 counter = m_context.state.discChangeCounter.load(std::memory_order_acquire);
    if (!force && m_dbLoaded && counter == m_lastDiscChangeCounter) {
        return;
    }

    EnsureDatabaseLoaded();
    m_lastDiscChangeCounter = counter;

    std::string productNumber;
    std::string gameTitle;
    std::string discStem;
    bool hasDisc = false;
    {
        std::unique_lock lock{m_context.locks.disc};
        const auto &cdif = m_context.saturn.GetCDInterface();
        hasDisc = cdif.HasDisc();
        if (hasDisc) {
            const auto &header = cdif.GetDiscHeader();
            if (header.IsValid()) {
                productNumber = util::TrimWhitespace(header.productNumber);
                gameTitle = util::TrimWhitespace(util::TranslateSaturnString(header.gameTitle));
            }
        }
        if (!m_context.state.loadedDiscImagePath.empty()) {
            discStem = m_context.state.loadedDiscImagePath.stem().string();
        }
    }

    m_hasDisc = hasDisc;
    m_currentProductNumber = productNumber;
    m_currentGameTitle = gameTitle;
    m_matchedGameTitle.clear();
    m_matchedSource.clear();
    m_dbStatusMsg.clear();
    m_search.Reset();

    if (!hasDisc) {
        m_cheatList.Clear();
        PushActiveCodes();
        return;
    }

    if (const CheatDBGame *match = m_cheatDB.FindGame(productNumber, gameTitle, discStem)) {
        ApplyDatabaseGame(*match, /*announce=*/!force);
    } else {
        m_cheatList.Clear();
        PushActiveCodes();
    }
}

void CheatManagerWindow::PushActiveCodes() {
    m_context.EnqueueEvent(events::emu::SetActiveCheatCodes(m_cheatList.BuildActiveCodes()));
}

void CheatManagerWindow::DrawContents() {
    if (m_context.saturn.instance == nullptr) {
        ImGui::TextUnformatted("Saturn instance not available.");
        return;
    }

    SyncWithLoadedDisc();
    DrawDatabaseSection();
    ImGui::Separator();

    if (ImGui::CollapsingHeader("Active cheats", ImGuiTreeNodeFlags_DefaultOpen)) {
        DrawCheatList();
    }
    if (ImGui::CollapsingHeader("Memory searcher")) {
        DrawSearchSection();
    }
    if (ImGui::CollapsingHeader("Add cheat manually")) {
        DrawAddSection();
    }
}

void CheatManagerWindow::DrawDatabaseSection() {
    const float displayScale = GetYmirImGuiData()->displayScale;

    // Current game identity
    if (!m_hasDisc) {
        ImGui::TextDisabled("Disc: No disc loaded");
    } else {
        if (!m_currentProductNumber.empty() && !m_currentGameTitle.empty()) {
            ImGui::Text("Disc: [%s] %s", m_currentProductNumber.c_str(), m_currentGameTitle.c_str());
        } else if (!m_currentProductNumber.empty()) {
            ImGui::Text("Disc: [%s]", m_currentProductNumber.c_str());
        } else if (!m_currentGameTitle.empty()) {
            ImGui::Text("Disc: %s", m_currentGameTitle.c_str());
        } else {
            ImGui::TextDisabled("Disc: Unknown Saturn disc");
        }
    }

    // Match status
    if (!m_matchedGameTitle.empty()) {
        ImGui::TextColored(ImVec4(0.45f, 0.9f, 0.55f, 1.0f), "Matched: %s (%s)", m_matchedGameTitle.c_str(),
                           m_matchedSource.c_str());
    } else if (m_hasDisc) {
        ImGui::TextDisabled("No automatic match in database (%zu games / %zu cheats available)",
                            m_cheatDB.GameCount(), m_cheatDB.TotalCheatCount());
    } else {
        ImGui::TextDisabled("Database ready: %zu games, %zu cheats", m_cheatDB.GameCount(),
                            m_cheatDB.TotalCheatCount());
    }

    // Action bar
    if (ImGui::SmallButton("Browse database...")) {
        ImGui::OpenPopup("CheatDBBrowser");
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Reload DB")) {
        ReloadDatabase();
        m_dbStatusMsg = "Database reloaded.";
    }
    ImGui::SameLine();
    const bool canSave = m_cheatList.Count() > 0;
    if (!canSave) {
        ImGui::BeginDisabled();
    }
    if (ImGui::SmallButton("Save to .cht")) {
        std::filesystem::path savedPath;
        const std::string key = !m_currentProductNumber.empty() ? m_currentProductNumber : m_currentGameTitle;
        if (CheatDatabase::SaveUserCheatFile(GetUserCheatsDir(), key, m_cheatList, &savedPath)) {
            m_dbStatusMsg = fmt::format("Saved to {}", savedPath.filename());
            m_cheatDB.Load(GetUserCheatsDir());
        } else {
            m_dbStatusMsg = "Failed to save .cht file.";
        }
    }
    if (!canSave) {
        ImGui::EndDisabled();
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Open cheats folder")) {
        const auto dir = GetUserCheatsDir();
        std::error_code ec;
        std::filesystem::create_directories(dir, ec);
        SDL_OpenURL(fmt::format("file:///{}", dir).c_str());
    }

    if (!m_dbStatusMsg.empty()) {
        ImGui::SameLine();
        ImGui::TextDisabled("%s", m_dbStatusMsg.c_str());
    }

    // Searchable database browser popup
    ImGui::SetNextWindowSize(ImVec2(560.0f * displayScale, 420.0f * displayScale), ImGuiCond_Appearing);
    if (ImGui::BeginPopup("CheatDBBrowser")) {
        ImGui::TextUnformatted("Select a game from the cheats database");
        ImGui::SetNextItemWidth(-1);
        ImGui::InputTextWithHint("##db_search", "Filter by title or serial (e.g. Dracula, T-9527G, MK-81009)...",
                                 m_dbSearchQuery.data(), m_dbSearchQuery.size());

        const std::string_view query{m_dbSearchQuery.data()};
        if (ImGui::BeginTable("cheat_db_games", 3,
                              ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders | ImGuiTableFlags_ScrollY |
                                  ImGuiTableFlags_SizingStretchProp,
                              ImVec2(0, 320.0f * displayScale))) {
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn("Game", ImGuiTableColumnFlags_WidthStretch, 2.2f);
            ImGui::TableSetupColumn("Serial(s)", ImGuiTableColumnFlags_WidthStretch, 1.0f);
            ImGui::TableSetupColumn("Cheats", ImGuiTableColumnFlags_WidthFixed, 55.0f * displayScale);
            ImGui::TableHeadersRow();

            const auto &games = m_cheatDB.Games();
            for (size_t i = 0; i < games.size(); ++i) {
                const auto &g = games[i];
                bool match = query.empty() || ContainsCaseInsensitive(g.title, query);
                if (!match) {
                    for (const auto &s : g.serials) {
                        if (ContainsCaseInsensitive(s, query)) {
                            match = true;
                            break;
                        }
                    }
                }
                if (!match) {
                    continue;
                }

                ImGui::PushID(static_cast<int>(i));
                ImGui::TableNextRow();

                ImGui::TableNextColumn();
                if (ImGui::Selectable(g.title.c_str(), false, ImGuiSelectableFlags_SpanAllColumns)) {
                    ApplyDatabaseGame(g, /*announce=*/false);
                    ImGui::CloseCurrentPopup();
                }

                ImGui::TableNextColumn();
                if (!g.serials.empty()) {
                    std::string serialSummary = g.serials[0];
                    if (g.serials.size() > 1) {
                        serialSummary += fmt::format(" (+{})", g.serials.size() - 1);
                    }
                    ImGui::TextDisabled("%s", serialSummary.c_str());
                } else {
                    ImGui::TextDisabled("-");
                }

                ImGui::TableNextColumn();
                ImGui::Text("%zu", g.cheats.size());

                ImGui::PopID();
            }
            ImGui::EndTable();
        }
        ImGui::EndPopup();
    }
}

void CheatManagerWindow::DrawSearchSection() {
    const float displayScale = GetYmirImGuiData()->displayScale;
    // The search algorithm lives in ymir-core because it encodes Saturn WRAM
    // address aliases and endian rules, but the search object itself is owned
    // by this frontend window. This section only performs read-only
    // debugger/probe-style access (same precedent as Memory Viewer reads);
    // every mutation still flows through events::emu.
    auto &mem = m_context.saturn.instance->mem;

    ImGui::TextDisabled(
        "Workflow: pick a value width, scan for the value, change it in-game, then narrow with the buttons below.");

    ImGui::SetNextItemWidth(90.0f * displayScale);
    if (ImGui::Combo("Width##search_w", &m_searchWidth, kWidthLabels, IM_ARRAYSIZE(kWidthLabels))) {
        m_search.Reset();
    }

    ImGui::SameLine();
    ImGui::SetNextItemWidth(160.0f * displayScale);
    if (ImGui::BeginCombo("Compare##search_op", kSearchOps[m_searchOp].label)) {
        for (int i = 0; i < IM_ARRAYSIZE(kSearchOps); ++i) {
            if (ImGui::Selectable(kSearchOps[i].label, m_searchOp == i)) {
                m_searchOp = i;
            }
        }
        ImGui::EndCombo();
    }

    const bool needsOperand = kSearchOps[m_searchOp].needsOperand;
    ImGui::SameLine();
    if (!needsOperand) {
        ImGui::BeginDisabled();
    }
    ImGui::SetNextItemWidth(120.0f * displayScale);
    ImGui::InputTextWithHint("##operand", "value (hex)", m_operand.data(), m_operand.size(),
                             ImGuiInputTextFlags_CharsHexadecimal);
    if (!needsOperand) {
        ImGui::EndDisabled();
    }

    const uint32 operand = needsOperand ? ParseHex(m_operand.data()) : 0u;
    const auto op = kSearchOps[m_searchOp].op;

    if (ImGui::Button("First scan")) {
        m_search.FirstScan(mem, op, ToSearchWidth(m_searchWidth), operand);
    }
    ImGui::SameLine();
    if (!m_search.HasInitialScan()) {
        ImGui::BeginDisabled();
    }
    if (ImGui::Button("Next scan")) {
        m_search.NextScan(mem, op, operand);
    }
    ImGui::SameLine();
    if (ImGui::Button("Refresh values")) {
        m_search.RefreshValues(mem);
    }
    ImGui::SameLine();
    if (ImGui::Button("Reset")) {
        m_search.Reset();
    }
    if (!m_search.HasInitialScan()) {
        ImGui::EndDisabled();
    }

    ImGui::SameLine();
    ImGui::Checkbox("Auto-refresh values", &m_autoRefresh);

    if (m_autoRefresh && m_search.HasInitialScan()) {
        m_search.RefreshValues(mem);
    }

    if (!m_search.HasInitialScan()) {
        ImGui::TextDisabled("No scan performed yet.");
        return;
    }

    const size_t matchCount = m_search.MatchCount();
    if (matchCount == 0) {
        ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f),
                           "No matches. Reset and try again with different criteria.");
        return;
    }
    ImGui::Text("Matches: %zu", matchCount);

    constexpr size_t kMaxRows = 200;
    const size_t rows = matchCount > kMaxRows ? kMaxRows : matchCount;
    if (matchCount > kMaxRows) {
        ImGui::SameLine();
        ImGui::TextDisabled("(showing first %zu — narrow further to see all)", kMaxRows);
    }

    // Freeze-value override row.
    ImGui::SetNextItemWidth(120.0f * displayScale);
    ImGui::InputTextWithHint("Freeze at##fv", "<observed>", m_freezeValue.data(), m_freezeValue.size(),
                             ImGuiInputTextFlags_CharsHexadecimal);
    ImGui::SameLine();
    ImGui::Checkbox("Enable on add", &m_freezeEnabledOnAdd);
    ImGui::SameLine();
    ImGui::TextDisabled("(hex; leave blank to lock the current value)");

    if (ImGui::BeginTable("matches", 3,
                          ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders | ImGuiTableFlags_ScrollY |
                              ImGuiTableFlags_SizingStretchProp,
                          ImVec2(0, 150.0f * displayScale))) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("Address", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 80.0f * displayScale);
        ImGui::TableHeadersRow();

        const auto width = m_search.Width();
        const int digits = DigitsForSearchWidth(width);
        const char *widthName = SearchWidthName(width);
        const auto &matches = m_search.Matches();

        for (size_t i = 0; i < rows; ++i) {
            const auto &m = matches[i];
            ImGui::PushID(static_cast<int>(i));
            ImGui::TableNextRow();

            ImGui::TableNextColumn();
            ImGui::Text("%08X", m.address);

            ImGui::TableNextColumn();
            ImGui::Text("%0*X  [%s]", digits, m.lastValue, widthName);

            ImGui::TableNextColumn();
            if (ImGui::SmallButton("Freeze")) {
                const uint32 freezeVal =
                    m_freezeValue[0] != '\0' ? ParseHex(m_freezeValue.data()) : m.lastValue;
                char buf[64];
                std::snprintf(buf, sizeof(buf), "%08X %0*X", m.address, digits, freezeVal);
                char name[64];
                std::snprintf(name, sizeof(name), "Freeze %08X = %0*X", m.address, digits, freezeVal);
                if (m_cheatList.AddFromText(name, buf, /*enabled=*/m_freezeEnabledOnAdd)) {
                    PushActiveCodes();
                }
            }

            ImGui::PopID();
        }
        ImGui::EndTable();
    }
}

void CheatManagerWindow::DrawCheatList() {
    const float displayScale = GetYmirImGuiData()->displayScale;
    bool master = m_cheatList.MasterEnabled();
    if (ImGui::Checkbox("Master enable", &master)) {
        m_cheatList.SetMasterEnabled(master);
        PushActiveCodes();
    }
    ImGui::SameLine();
    ImGui::TextDisabled("(%zu cheat%s loaded)", m_cheatList.Count(),
                        m_cheatList.Count() == 1 ? "" : "s");
    ImGui::SameLine();
    if (ImGui::SmallButton("Disable all")) {
        m_cheatList.DisableAll();
        PushActiveCodes();
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Clear list")) {
        m_cheatList.Clear();
        PushActiveCodes();
    }

    auto &entries = m_cheatList.Entries();
    size_t removeIndex = static_cast<size_t>(-1);
    bool listChanged = false;

    if (entries.empty()) {
        ImGui::TextDisabled("No cheats loaded. Browse the database above, use the searcher, or add manually below.");
        return;
    }

    ImGui::SetNextItemWidth(220.0f * displayScale);
    ImGui::InputTextWithHint("##cheat_filter", "Filter cheats...", m_cheatFilter.data(), m_cheatFilter.size());
    const std::string_view filter{m_cheatFilter.data()};

    const float tableHeight = std::min(260.0f, std::max(100.0f, static_cast<float>(entries.size()) * 26.0f + 30.0f)) *
                              displayScale;
    if (ImGui::BeginTable("cheat_list", 4,
                          ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders | ImGuiTableFlags_ScrollY |
                              ImGuiTableFlags_SizingStretchProp,
                          ImVec2(0, tableHeight))) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("On", ImGuiTableColumnFlags_WidthFixed, 32.0f * displayScale);
        ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 1.3f);
        ImGui::TableSetupColumn("Codes", ImGuiTableColumnFlags_WidthStretch, 1.7f);
        ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 70.0f * displayScale);
        ImGui::TableHeadersRow();

        for (size_t i = 0; i < entries.size(); ++i) {
            auto &entry = entries[i];
            if (!filter.empty() && !ContainsCaseInsensitive(entry.name, filter) &&
                !ContainsCaseInsensitive(entry.rawText, filter)) {
                continue;
            }

            ImGui::PushID(static_cast<int>(i));
            ImGui::TableNextRow();

            ImGui::TableNextColumn();
            if (ImGui::Checkbox("##en", &entry.enabled)) {
                listChanged = true;
            }

            ImGui::TableNextColumn();
            ImGui::TextUnformatted(entry.name.empty() ? "(unnamed)" : entry.name.c_str());

            ImGui::TableNextColumn();
            for (const auto &c : entry.codes) {
                if (c.op == sys::CheatOp::CondEqual) {
                    ImGui::Text("IF [%08X] == %0*X  [%s]", c.address, DigitsForCheatWidth(c.width), c.value,
                                CheatWidthName(c.width));
                } else if (c.op == sys::CheatOp::CondNotEqual) {
                    ImGui::Text("IF [%08X] != %0*X  [%s]", c.address, DigitsForCheatWidth(c.width), c.value,
                                CheatWidthName(c.width));
                } else {
                    ImGui::Text("%08X = %0*X  [%s]", c.address, DigitsForCheatWidth(c.width), c.value,
                                CheatWidthName(c.width));
                }
            }

            ImGui::TableNextColumn();
            if (ImGui::SmallButton("Remove")) {
                removeIndex = i;
            }

            ImGui::PopID();
        }
        ImGui::EndTable();
    }

    if (removeIndex != static_cast<size_t>(-1)) {
        m_cheatList.RemoveAt(removeIndex);
        listChanged = true;
    }
    if (listChanged) {
        PushActiveCodes();
    }
}

void CheatManagerWindow::DrawAddSection() {
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##name", "Name (e.g. Infinite Lives)", m_newName.data(), m_newName.size());

    ImGui::TextDisabled("Supports Action Replay (1605C942 270F / 3605C99F 0009 / D60xxxxx YYYY / '+') and raw hex.");
    ImGui::TextDisabled("Examples:  1605C942 270F    1605C942+270F    060FFFF8:09    060FFFF8 12345678");
    const float displayScale = GetYmirImGuiData()->displayScale;
    ImGui::InputTextMultiline("##codes", m_newCode.data(), m_newCode.size(),
                              ImVec2(-1, 80.0f * displayScale));

    if (ImGui::Button("Add")) {
        std::string name = m_newName.data();
        std::string text = m_newCode.data();
        if (text.empty()) {
            m_lastError = "Cannot add cheat: code text is empty.";
        } else if (!m_cheatList.AddFromText(name.empty() ? "Unnamed" : name, text, /*enabled=*/false)) {
            m_lastError = "No valid code lines found. Each line should be: ADDR VALUE (hex).";
        } else {
            m_lastError.clear();
            m_newName.fill('\0');
            m_newCode.fill('\0');
            PushActiveCodes();
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Clear form")) {
        m_newName.fill('\0');
        m_newCode.fill('\0');
        m_lastError.clear();
    }

    if (!m_lastError.empty()) {
        ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "%s", m_lastError.c_str());
    }
}

} // namespace app::ui
