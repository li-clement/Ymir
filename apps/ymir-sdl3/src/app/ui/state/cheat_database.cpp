#include "cheat_database.hpp"

#include <cmrc/cmrc.hpp>

#include <algorithm>
#include <cctype>
#include <fstream>
#include <map>
#include <sstream>

CMRC_DECLARE(Ymir_sdl3_rc);

namespace app::ui {

namespace {

std::string_view Trim(std::string_view s) {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) {
        s.remove_prefix(1);
    }
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) {
        s.remove_suffix(1);
    }
    return s;
}

std::string StripMKPrefix(std::string_view normSerial) {
    if (normSerial.size() > 2 && normSerial[0] == 'M' && normSerial[1] == 'K') {
        return std::string(normSerial.substr(2));
    }
    return {};
}

std::string SanitizeFilename(std::string_view s) {
    s = Trim(s);
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        if (std::isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_' || c == '.') {
            out.push_back(c);
        }
    }
    return out;
}

std::string EscapeQuoted(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        if (c == '"') {
            out.push_back('\'');
        } else if (c != '\r' && c != '\n') {
            out.push_back(c);
        }
    }
    return out;
}

} // namespace

std::string CheatDatabase::NormalizeSerial(std::string_view serial) {
    serial = Trim(serial);
    // Stop at first space (strips trailing version tags like "V1.000").
    if (auto sp = serial.find(' '); sp != std::string_view::npos) {
        serial = serial.substr(0, sp);
    }
    std::string out;
    out.reserve(serial.size());
    for (char c : serial) {
        if (std::isalnum(static_cast<unsigned char>(c))) {
            out.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(c))));
        }
    }
    return out;
}

std::string CheatDatabase::NormalizeTitle(std::string_view title) {
    std::string out;
    out.reserve(title.size());
    int parenDepth = 0;
    for (char c : title) {
        if (c == '(' || c == '[') {
            ++parenDepth;
            continue;
        }
        if (c == ')' || c == ']') {
            if (parenDepth > 0) {
                --parenDepth;
            }
            continue;
        }
        if (parenDepth == 0 && std::isalnum(static_cast<unsigned char>(c))) {
            out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
        }
    }
    return out;
}

void CheatDatabase::Load(const std::filesystem::path &userCheatsDir) {
    m_games.clear();
    m_serialIndex.clear();
    m_titleIndex.clear();
    m_totalCheats = 0;

    // Load user .cht files first so they take precedence in serial/title indices.
    if (!userCheatsDir.empty()) {
        LoadUserDirectory(userCheatsDir);
    }

    // Load embedded built-in database.
    auto embedfs = cmrc::Ymir_sdl3_rc::get_filesystem();
    if (embedfs.exists("cheats/saturn_cheats.txt")) {
        auto file = embedfs.open("cheats/saturn_cheats.txt");
        ParseEmbeddedDB(std::string_view(file.begin(), file.size()));
    }
}

void CheatDatabase::IndexGame(size_t gameIndex) {
    const auto &game = m_games[gameIndex];
    m_totalCheats += game.cheats.size();

    for (const auto &rawSerial : game.serials) {
        const std::string norm = NormalizeSerial(rawSerial);
        if (!norm.empty()) {
            m_serialIndex.try_emplace(norm, gameIndex);
            const std::string noMK = StripMKPrefix(norm);
            if (!noMK.empty()) {
                m_serialIndex.try_emplace(noMK, gameIndex);
            }
        }
    }

    const std::string normTitle = NormalizeTitle(game.title);
    if (!normTitle.empty()) {
        m_titleIndex.try_emplace(normTitle, gameIndex);
    }
}

void CheatDatabase::ParseEmbeddedDB(std::string_view content) {
    CheatDBGame current{};
    bool inGame = false;

    auto flushGame = [&]() {
        if (inGame && !current.title.empty() && !current.cheats.empty()) {
            current.source = "Built-in";
            current.isUser = false;
            const size_t idx = m_games.size();
            m_games.push_back(std::move(current));
            IndexGame(idx);
        }
        current = {};
        inGame = false;
    };

    size_t pos = 0;
    while (pos <= content.size()) {
        size_t end = content.find('\n', pos);
        if (end == std::string_view::npos) {
            end = content.size();
        }
        std::string_view line = Trim(content.substr(pos, end - pos));
        pos = end + 1;

        if (line.empty() || line.front() == '#') {
            continue;
        }
        if (line == "[GAME]") {
            flushGame();
            inGame = true;
            continue;
        }
        if (!inGame) {
            continue;
        }

        if (line.starts_with("title=")) {
            current.title = std::string(line.substr(6));
        } else if (line.starts_with("serials=")) {
            std::string_view rest = line.substr(8);
            while (!rest.empty()) {
                size_t comma = rest.find(',');
                std::string_view token = (comma == std::string_view::npos) ? rest : rest.substr(0, comma);
                token = Trim(token);
                if (!token.empty()) {
                    current.serials.emplace_back(token);
                }
                if (comma == std::string_view::npos) {
                    break;
                }
                rest.remove_prefix(comma + 1);
            }
        } else if (line.starts_with("cheat=")) {
            std::string_view rest = line.substr(6);
            if (size_t bar = rest.find('|'); bar != std::string_view::npos) {
                std::string_view name = Trim(rest.substr(0, bar));
                std::string_view code = Trim(rest.substr(bar + 1));
                if (!name.empty() && !code.empty()) {
                    current.cheats.push_back({std::string(name), std::string(code)});
                }
            }
        }
    }
    flushGame();
}

void CheatDatabase::LoadUserDirectory(const std::filesystem::path &userCheatsDir) {
    std::error_code ec;
    if (!std::filesystem::is_directory(userCheatsDir, ec)) {
        return;
    }

    std::vector<std::filesystem::path> chtFiles;
    for (const auto &entry : std::filesystem::directory_iterator(userCheatsDir, ec)) {
        if (!entry.is_regular_file(ec)) {
            continue;
        }
        auto ext = entry.path().extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (ext == ".cht") {
            chtFiles.push_back(entry.path());
        }
    }
    std::sort(chtFiles.begin(), chtFiles.end());

    for (const auto &path : chtFiles) {
        CheatDBGame game{};
        if (ParseRetroArchCht(path, game)) {
            const size_t idx = m_games.size();
            m_games.push_back(std::move(game));
            IndexGame(idx);
        }
    }
}

bool CheatDatabase::ParseRetroArchCht(const std::filesystem::path &filePath, CheatDBGame &outGame) {
    std::ifstream in(filePath);
    if (!in) {
        return false;
    }

    std::map<int, std::string> descs;
    std::map<int, std::string> codes;

    std::string line;
    while (std::getline(in, line)) {
        std::string_view sv = Trim(line);
        if (!sv.starts_with("cheat")) {
            continue;
        }
        sv.remove_prefix(5);
        size_t under = sv.find('_');
        if (under == std::string_view::npos || under == 0) {
            continue;
        }
        int idx = 0;
        bool validNum = true;
        for (size_t i = 0; i < under; ++i) {
            if (!std::isdigit(static_cast<unsigned char>(sv[i]))) {
                validNum = false;
                break;
            }
            idx = idx * 10 + (sv[i] - '0');
        }
        if (!validNum) {
            continue;
        }

        std::string_view rest = sv.substr(under + 1);
        size_t eq = rest.find('=');
        if (eq == std::string_view::npos) {
            continue;
        }
        std::string_view key = Trim(rest.substr(0, eq));
        std::string_view val = Trim(rest.substr(eq + 1));
        if (val.size() >= 2 && val.front() == '"' && val.back() == '"') {
            val = val.substr(1, val.size() - 2);
        }

        if (key == "desc") {
            descs[idx] = std::string(val);
        } else if (key == "code") {
            codes[idx] = std::string(val);
        }
    }

    outGame = {};
    const std::string stem = filePath.stem().string();
    outGame.title = stem;
    outGame.source = filePath.filename().string();
    outGame.isUser = true;
    // Also index filename stem as a potential serial (e.g. T-9527G.cht or MK-81009.cht).
    if (!stem.empty() && stem.size() <= 16) {
        outGame.serials.push_back(stem);
    }

    for (const auto &[idx, codeStr] : codes) {
        if (codeStr.empty()) {
            continue;
        }
        std::vector<ymir::sys::CheatCode> parsed;
        if (!CheatList::ParseCodes(codeStr, parsed)) {
            continue;
        }
        std::string name = descs.contains(idx) && !descs[idx].empty() ? descs[idx] : ("Cheat " + std::to_string(idx + 1));
        outGame.cheats.push_back({std::move(name), codeStr});
    }

    return !outGame.cheats.empty();
}

const CheatDBGame *CheatDatabase::FindGame(std::string_view productNumber, std::string_view gameTitle,
                                           std::string_view discStem) const {
    // 1. Product serial match (most reliable).
    const std::string normSerial = NormalizeSerial(productNumber);
    if (!normSerial.empty()) {
        if (auto it = m_serialIndex.find(normSerial); it != m_serialIndex.end()) {
            return &m_games[it->second];
        }
        const std::string noMK = StripMKPrefix(normSerial);
        if (!noMK.empty()) {
            if (auto it = m_serialIndex.find(noMK); it != m_serialIndex.end()) {
                return &m_games[it->second];
            }
        }
    }

    // 2. Disc filename stem match (matches Redump naming).
    const std::string normStem = NormalizeTitle(discStem);
    if (!normStem.empty()) {
        if (auto it = m_titleIndex.find(normStem); it != m_titleIndex.end()) {
            return &m_games[it->second];
        }
    }

    // 3. Saturn IP.BIN gameTitle match (exact, then >=6-char prefix fallback).
    const std::string normTitle = NormalizeTitle(gameTitle);
    if (!normTitle.empty()) {
        if (auto it = m_titleIndex.find(normTitle); it != m_titleIndex.end()) {
            return &m_games[it->second];
        }
        if (normTitle.size() >= 6) {
            for (const auto &[dbTitle, idx] : m_titleIndex) {
                if (dbTitle.size() >= 6 && (dbTitle.starts_with(normTitle) || normTitle.starts_with(dbTitle))) {
                    return &m_games[idx];
                }
            }
        }
    }

    return nullptr;
}

bool CheatDatabase::SaveUserCheatFile(const std::filesystem::path &userCheatsDir, std::string_view productNumber,
                                      const CheatList &list, std::filesystem::path *outPath) {
    std::string stem = SanitizeFilename(productNumber);
    if (stem.empty()) {
        stem = "custom";
    }

    std::error_code ec;
    std::filesystem::create_directories(userCheatsDir, ec);
    if (ec) {
        return false;
    }

    const std::filesystem::path filePath = userCheatsDir / (stem + ".cht");
    std::ofstream out(filePath, std::ios::binary | std::ios::trunc);
    if (!out) {
        return false;
    }

    const auto &entries = list.Entries();
    out << "cheats = " << entries.size() << "\n\n";
    for (size_t i = 0; i < entries.size(); ++i) {
        const auto &e = entries[i];
        // Normalize rawText newlines into '+' so it's valid single-line RetroArch .cht syntax.
        std::string flatCode;
        flatCode.reserve(e.rawText.size());
        bool prevSep = true;
        for (char c : e.rawText) {
            if (c == '\r' || c == '\n' || c == '\t' || c == ' ' || c == '+') {
                if (!prevSep) {
                    flatCode.push_back('+');
                    prevSep = true;
                }
            } else {
                flatCode.push_back(c);
                prevSep = false;
            }
        }
        if (!flatCode.empty() && flatCode.back() == '+') {
            flatCode.pop_back();
        }

        out << "cheat" << i << "_desc = \"" << EscapeQuoted(e.name.empty() ? "Unnamed" : e.name) << "\"\n";
        out << "cheat" << i << "_code = \"" << EscapeQuoted(flatCode) << "\"\n";
        out << "cheat" << i << "_enable = " << (e.enabled ? "true" : "false") << "\n\n";
    }

    if (outPath != nullptr) {
        *outPath = filePath;
    }
    return static_cast<bool>(out);
}

} // namespace app::ui
