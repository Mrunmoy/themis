// SPDX-License-Identifier: MIT
#include <cstddef>
extern "C" void* memcpy(void* d, const void* s, std::size_t n)
{
    auto* a = static_cast<unsigned char*>(d);
    auto* b = static_cast<const unsigned char*>(s);
    for (std::size_t i = 0; i < n; ++i)
        a[i] = b[i];
    return d;
}
extern "C" void* memset(void* d, int v, std::size_t n)
{
    auto* a = static_cast<unsigned char*>(d);
    for (std::size_t i = 0; i < n; ++i)
        a[i] = static_cast<unsigned char>(v);
    return d;
}
extern "C" int memcmp(const void* a, const void* b, std::size_t n)
{
    auto* x = static_cast<const unsigned char*>(a);
    auto* y = static_cast<const unsigned char*>(b);
    for (std::size_t i = 0; i < n; ++i)
        if (x[i] != y[i])
            return x[i] - y[i];
    return 0;
}
extern "C" std::size_t strlen(const char* s)
{
    std::size_t n = 0;
    while (s[n])
        ++n;
    return n;
}
extern "C" void* memchr(const void* s, int c, std::size_t n)
{
    auto* b = static_cast<const unsigned char*>(s);
    for (std::size_t i = 0; i < n; ++i)
        if (b[i] == static_cast<unsigned char>(c))
            return const_cast<unsigned char*>(b + i);
    return nullptr;
}
