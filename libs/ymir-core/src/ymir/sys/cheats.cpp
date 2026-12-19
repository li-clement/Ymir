#include <ymir/sys/cheats.hpp>

namespace ymir::sys {

void CheatEngine::SetActiveCodes(std::vector<CheatCode> codes) {
    std::lock_guard lock{m_mutex};
    m_codes = std::move(codes);
}

void CheatEngine::Clear() {
    std::lock_guard lock{m_mutex};
    m_codes.clear();
}

size_t CheatEngine::Count() const {
    std::lock_guard lock{m_mutex};
    return m_codes.size();
}

void CheatEngine::ApplyAll(SH2Bus &bus) const {
    std::lock_guard lock{m_mutex};
    for (size_t i = 0; i < m_codes.size(); ++i) {
        const auto &c = m_codes[i];
        if (c.op == CheatOp::Write) {
            switch (c.width) {
            case CheatWidth::Byte: //
                bus.Poke<uint8>(c.address, static_cast<uint8>(c.value));
                break;
            case CheatWidth::Word: //
                bus.Poke<uint16>(c.address, static_cast<uint16>(c.value));
                break;
            case CheatWidth::Long: //
                bus.Poke<uint32>(c.address, c.value);
                break;
            }
        } else {
            uint32 actual = 0;
            uint32 expected = c.value;
            switch (c.width) {
            case CheatWidth::Byte:
                actual = bus.Peek<uint8>(c.address);
                expected &= 0xFFu;
                break;
            case CheatWidth::Word:
                actual = bus.Peek<uint16>(c.address);
                expected &= 0xFFFFu;
                break;
            case CheatWidth::Long:
                actual = bus.Peek<uint32>(c.address);
                break;
            }
            const bool matched = (c.op == CheatOp::CondEqual) ? (actual == expected) : (actual != expected);
            if (!matched) {
                ++i; // Skip the guarded patch immediately following this conditional
            }
        }
    }
}

} // namespace ymir::sys
