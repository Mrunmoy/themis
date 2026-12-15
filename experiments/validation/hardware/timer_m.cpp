// SPDX-License-Identifier: MIT
#include <cstdint>
static volatile std::uint32_t& reg(std::uintptr_t a){return *reinterpret_cast<volatile std::uint32_t*>(a);}
static std::uint32_t last;
static std::uint64_t high;
extern "C" void timer_start(){reg(0xe000edfc)|=1U<<24;reg(0xe0001004)=0;reg(0xe0001000)|=1;last=0;high=0;}
extern "C" std::uint64_t timer_cycles(){auto now=reg(0xe0001004);if(now<last)high+=1ULL<<32;last=now;return high+now;}
extern "C" void timer_stop(){}
