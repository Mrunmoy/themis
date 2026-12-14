// SPDX-License-Identifier: MIT
#include <cstdint>
static volatile std::uint32_t& reg(std::uintptr_t a)
{
    return *reinterpret_cast<volatile std::uint32_t*>(a);
}
extern "C" void counter_start()
{
    reg(0xe000edfc) = reg(0xe000edfc) | (1U << 24);
    // The M7 DWT lock is unlocked by the debugger during target examination.
    reg(0xe0001004) = 0;
    reg(0xe0001000) = reg(0xe0001000) | 1;
}
extern "C" std::uint32_t cycles()
{
    return reg(0xe0001004);
}
