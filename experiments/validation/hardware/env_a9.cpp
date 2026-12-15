// SPDX-License-Identifier: MIT
#include <cstdint>
static std::uint32_t reg(std::uintptr_t a){return *reinterpret_cast<volatile std::uint32_t*>(a);}
extern "C" void capture_environment(volatile std::uint64_t* out){std::uint32_t x;asm volatile("mrc p15,0,%0,c1,c0,0":"=r"(x));out[0]=x;out[1]=reg(0xf8000100);out[2]=reg(0xf8000104);out[3]=reg(0xf8000108);out[4]=reg(0xf8000120);out[5]=reg(0xf8f00208);out[6]=reg(0xf8f02100);asm volatile("mrs %0,cpsr":"=r"(x));out[7]=x;out[15]=2;}
