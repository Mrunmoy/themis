// SPDX-License-Identifier: MIT
#include <cstdint>
// CP15 PMU cycle counter; private to CPU0. Counter runs at CPU frequency (D=0).
extern "C" void counter_start()
{
    std::uint32_t value = 5;
    asm volatile("mcr p15, 0, %0, c9, c12, 0" ::"r"(value) : "memory");
    value = 1U << 31;
    asm volatile("mcr p15, 0, %0, c9, c12, 1\n isb" ::"r"(value) : "memory");
}
extern "C" std::uint32_t cycles()
{
    std::uint32_t value;
    asm volatile("isb\n mrc p15, 0, %0, c9, c13, 0" : "=r"(value)::"memory");
    return value;
}
