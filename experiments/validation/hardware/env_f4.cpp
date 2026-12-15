// SPDX-License-Identifier: MIT
#include <cstdint>
static std::uint32_t reg(std::uintptr_t a){return *reinterpret_cast<volatile std::uint32_t*>(a);}
extern "C" void capture_environment(volatile std::uint64_t* out){out[0]=reg(0xe000ed00);out[1]=reg(0x40023800);out[2]=reg(0x40023808);out[3]=reg(0x40023804);out[4]=reg(0xe000ed14);out[5]=reg(0xe000ed94);std::uint32_t x;asm volatile("mrs %0,control":"=r"(x));out[6]=x;asm volatile("mrs %0,primask":"=r"(x));out[7]=x;out[8]=reg(0xe000ed08);out[15]=0;}
