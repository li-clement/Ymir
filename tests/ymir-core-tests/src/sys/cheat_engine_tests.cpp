#include <ymir/sys/bus.hpp>
#include <ymir/sys/cheats.hpp>
#include <ymir/sys/memory.hpp>

#include <catch2/catch_test_macros.hpp>

using namespace ymir;

TEST_CASE("CheatEngine applies unconditional and conditional Action Replay patches", "[cheats][sys]") {
    sys::SystemMemory mem{};
    sys::SH2Bus bus{};
    mem.MapMemory(bus);

    constexpr uint32 kFlagAddr = 0x06001000u;
    constexpr uint32 kTargetAddr = 0x06001004u;
    constexpr uint32 kByteAddr = 0x06001008u;

    sys::CheatEngine engine{};

    // D6001000 0001 + 16001004 270F (if [kFlagAddr] == 1, write 0x270F to kTargetAddr)
    // plus unconditional 36001008 0063 (write byte 0x63 to kByteAddr)
    engine.SetActiveCodes({
        {.address = kFlagAddr, .value = 0x0001u, .width = sys::CheatWidth::Word, .op = sys::CheatOp::CondEqual},
        {.address = kTargetAddr, .value = 0x270Fu, .width = sys::CheatWidth::Word, .op = sys::CheatOp::Write},
        {.address = kByteAddr, .value = 0x63u, .width = sys::CheatWidth::Byte, .op = sys::CheatOp::Write},
    });

    bus.Poke<uint16>(kFlagAddr, 0x0000u);
    bus.Poke<uint16>(kTargetAddr, 0x0010u);
    bus.Poke<uint8>(kByteAddr, 0x00u);

    // Condition false -> kTargetAddr untouched, unconditional kByteAddr still applied.
    engine.ApplyAll(bus);
    CHECK(bus.Peek<uint16>(kTargetAddr) == 0x0010u);
    CHECK(bus.Peek<uint8>(kByteAddr) == 0x63u);

    // Condition true -> kTargetAddr patched.
    bus.Poke<uint16>(kFlagAddr, 0x0001u);
    engine.ApplyAll(bus);
    CHECK(bus.Peek<uint16>(kTargetAddr) == 0x270Fu);

    // E6001000 0001 + 16001004 0099 (if [kFlagAddr] != 1, write 0x0099)
    engine.SetActiveCodes({
        {.address = kFlagAddr, .value = 0x0001u, .width = sys::CheatWidth::Word, .op = sys::CheatOp::CondNotEqual},
        {.address = kTargetAddr, .value = 0x0099u, .width = sys::CheatWidth::Word, .op = sys::CheatOp::Write},
    });

    engine.ApplyAll(bus);
    CHECK(bus.Peek<uint16>(kTargetAddr) == 0x270Fu);

    bus.Poke<uint16>(kFlagAddr, 0x0002u);
    engine.ApplyAll(bus);
    CHECK(bus.Peek<uint16>(kTargetAddr) == 0x0099u);
}
