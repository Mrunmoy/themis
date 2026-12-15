// SPDX-License-Identifier: MIT
// UG585 §8.3: global timer clock is CPU/2, further divided by its prescaler.
#include <cstdint>
static volatile std::uint32_t& reg(std::uintptr_t a){return *reinterpret_cast<volatile std::uint32_t*>(a);}
static std::uint32_t saved_control, factor;
static std::uint64_t saved_count, origin;
static std::uint64_t read_timer(){std::uint32_t hi,lo,again;do{hi=reg(0xf8f00204);lo=reg(0xf8f00200);again=reg(0xf8f00204);}while(hi!=again);return (std::uint64_t{hi}<<32)|lo;}
extern "C" void timer_start(){saved_control=reg(0xf8f00208);saved_count=read_timer();factor=2*(((saved_control>>8)&255)+1);if(!(saved_control&1)){reg(0xf8f00208)=(saved_control&~14U)|1U;asm volatile("dsb sy\n isb":::"memory");}origin=read_timer();}
extern "C" std::uint64_t timer_cycles(){return (read_timer()-origin)*factor;}
extern "C" void timer_stop(){if(!(saved_control&1)){reg(0xf8f00208)=0;asm volatile("dsb sy":::"memory");reg(0xf8f00204)=static_cast<std::uint32_t>(saved_count>>32);reg(0xf8f00200)=static_cast<std::uint32_t>(saved_count);reg(0xf8f00208)=saved_control;asm volatile("dsb sy\n isb":::"memory");}}
