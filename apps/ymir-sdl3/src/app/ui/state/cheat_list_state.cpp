#include "cheat_list_state.hpp"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace app::ui {

using namespace ymir;

namespace {

// Trim leading/trailing ASCII whitespace.
std::string_view Trim(std::string_view s) {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) {
        s.remove_prefix(1);
    }
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) {
        s.remove_suffix(1);
    }
    return s;
}

// Parse a hex integer from the entire view. Returns true on success.
bool ParseHex(std::string_view s, uint32 &out) {
    if (s.empty()) {
        return false;
    }
    if (s.size() >= 2 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
        s.remove_prefix(2);
    }
    if (s.empty()) {
        return false;
    }
    uint32 value = 0;
    for (char c : s) {
        uint32 digit;
        if (c >= '0' && c <= '9') {
            digit = static_cast<uint32>(c - '0');
        } else if (c >= 'a' && c <= 'f') {
            digit = static_cast<uint32>(c - 'a' + 10);
        } else if (c >= 'A' && c <= 'F') {
            digit = static_cast<uint32>(c - 'A' + 10);
        } else {
            return false;
        }
        value = (value << 4) | digit;
    }
    out = value;
    return true;
}

bool ParseAddrValPair(std::string_view addrStr, std::string_view valStr, sys::CheatCode &out) {
    if (addrStr.empty() || valStr.empty()) {
        return false;
    }

    uint32 rawAddr = 0;
    uint32 value = 0;
    if (!ParseHex(addrStr, rawAddr) || !ParseHex(valStr, value)) {
        return false;
    }

    // Strip optional "0x" prefix to check the hex digit count.
    if (addrStr.size() >= 2 && addrStr[0] == '0' && (addrStr[1] == 'x' || addrStr[1] == 'X')) {
        addrStr.remove_prefix(2);
    }
    if (valStr.size() >= 2 && valStr[0] == '0' && (valStr[1] == 'x' || valStr[1] == 'X')) {
        valStr.remove_prefix(2);
    }

    // Saturn Action Replay 8-digit code prefixes:
    //   1xxxxxxx YYYY -> 16-bit write to (addr & 0x0FFFFFFF)
    //   3xxxxxxx 00YY ->  8-bit write to (addr & 0x0FFFFFFF)
    //   Dxxxxxxx YYYY -> 16-bit conditional equal (execute next code if [addr] == YYYY)
    //   Exxxxxxx YYYY -> 16-bit conditional not-equal (execute next code if [addr] != YYYY)
    //   Fxxxxxxx / Bxxxxxxx -> Master/enable hook codes (not needed in emulator; skip)
    //   0xxxxxxx / raw -> direct write; width inferred from value hex digits
    if (addrStr.size() == 8) {
        const uint8 type = static_cast<uint8>(rawAddr >> 28u);
        const uint32 busAddr = rawAddr & 0x0FFFFFFFu;
        switch (type) {
        case 0x1:
            out.address = busAddr;
            out.value = value & 0xFFFFu;
            out.width = sys::CheatWidth::Word;
            out.op = sys::CheatOp::Write;
            return true;
        case 0x3:
            out.address = busAddr;
            out.value = value & 0xFFu;
            out.width = sys::CheatWidth::Byte;
            out.op = sys::CheatOp::Write;
            return true;
        case 0xD:
            out.address = busAddr;
            out.value = value & 0xFFFFu;
            out.width = sys::CheatWidth::Word;
            out.op = sys::CheatOp::CondEqual;
            return true;
        case 0xE:
            out.address = busAddr;
            out.value = value & 0xFFFFu;
            out.width = sys::CheatWidth::Word;
            out.op = sys::CheatOp::CondNotEqual;
            return true;
        case 0xF:
        case 0xB:
            // Master / enable code used only on physical Action Replay cartridges.
            return false;
        default: break;
        }
    }

    sys::CheatWidth width;
    if (valStr.size() <= 2) {
        width = sys::CheatWidth::Byte;
    } else if (valStr.size() <= 4) {
        width = sys::CheatWidth::Word;
    } else {
        width = sys::CheatWidth::Long;
    }

    out.address = rawAddr;
    out.value = value;
    out.width = width;
    out.op = sys::CheatOp::Write;
    return true;
}

} // namespace

bool CheatList::ParseLine(std::string_view line, sys::CheatCode &out) {
    // Strip comments.
    if (auto hash = line.find('#'); hash != std::string_view::npos) {
        line = line.substr(0, hash);
    }
    if (auto semi = line.find(';'); semi != std::string_view::npos) {
        line = line.substr(0, semi);
    }
    line = Trim(line);
    if (line.empty()) {
        return false;
    }

    // Find the boundary between address and value. Accept whitespace, ':', '=' or '+' as separator.
    size_t sep = std::string_view::npos;
    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (std::isspace(static_cast<unsigned char>(c)) || c == ':' || c == '=' || c == '+') {
            sep = i;
            break;
        }
    }
    if (sep == std::string_view::npos) {
        return false;
    }

    std::string_view addrStr = Trim(line.substr(0, sep));
    std::string_view valStr = Trim(line.substr(sep + 1));
    // Skip additional separator characters that may run together.
    while (!valStr.empty() && (std::isspace(static_cast<unsigned char>(valStr.front())) || valStr.front() == ':' ||
                               valStr.front() == '=' || valStr.front() == '+')) {
        valStr.remove_prefix(1);
    }

    return ParseAddrValPair(addrStr, valStr, out);
}

bool CheatList::ParseCodes(std::string_view text, std::vector<sys::CheatCode> &out) {
    const size_t initialSize = out.size();

    size_t lineStart = 0;
    while (lineStart <= text.size()) {
        size_t lineEnd = text.find('\n', lineStart);
        if (lineEnd == std::string_view::npos) {
            lineEnd = text.size();
        }
        std::string_view line = text.substr(lineStart, lineEnd - lineStart);
        lineStart = lineEnd + 1;

        if (auto hash = line.find('#'); hash != std::string_view::npos) {
            line = line.substr(0, hash);
        }
        if (auto semi = line.find(';'); semi != std::string_view::npos) {
            line = line.substr(0, semi);
        }
        line = Trim(line);
        if (line.empty()) {
            continue;
        }

        // Tokenize on whitespace, '+', ':', '=' to support both single-line
        // "ADDR VAL" and RetroArch "ADDR1+VAL1+ADDR2+VAL2" strings.
        std::vector<std::string_view> tokens;
        size_t pos = 0;
        while (pos < line.size()) {
            while (pos < line.size() && (std::isspace(static_cast<unsigned char>(line[pos])) || line[pos] == '+' ||
                                         line[pos] == ':' || line[pos] == '=')) {
                ++pos;
            }
            const size_t tokStart = pos;
            while (pos < line.size() && !std::isspace(static_cast<unsigned char>(line[pos])) && line[pos] != '+' &&
                   line[pos] != ':' && line[pos] != '=') {
                ++pos;
            }
            if (pos > tokStart) {
                tokens.push_back(line.substr(tokStart, pos - tokStart));
            }
        }

        for (size_t i = 0; i + 1 < tokens.size(); i += 2) {
            sys::CheatCode code{};
            if (ParseAddrValPair(tokens[i], tokens[i + 1], code)) {
                out.push_back(code);
            }
        }
    }

    return out.size() > initialSize;
}

bool CheatList::AddFromText(std::string name, std::string text, bool enabled) {
    CheatEntry entry;
    entry.name = std::move(name);
    entry.rawText = text;
    entry.enabled = enabled;

    if (!CheatList::ParseCodes(text, entry.codes)) {
        return false;
    }
    m_entries.push_back(std::move(entry));
    return true;
}

void CheatList::RemoveAt(size_t index) {
    if (index < m_entries.size()) {
        m_entries.erase(m_entries.begin() + static_cast<std::ptrdiff_t>(index));
    }
}

void CheatList::Clear() {
    m_entries.clear();
}

void CheatList::SetEntryEnabled(size_t index, bool enabled) {
    if (index < m_entries.size()) {
        m_entries[index].enabled = enabled;
    }
}

void CheatList::DisableAll() {
    for (auto &e : m_entries) {
        e.enabled = false;
    }
}

std::vector<sys::CheatCode> CheatList::BuildActiveCodes() const {
    std::vector<sys::CheatCode> out;
    if (!m_masterEnabled) {
        return out;
    }
    for (const auto &e : m_entries) {
        if (!e.enabled) {
            continue;
        }
        out.insert(out.end(), e.codes.begin(), e.codes.end());
    }
    return out;
}

} // namespace app::ui
