// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
#include "themis/device_tree.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>
using namespace themis;
static auto now()
{
    return std::chrono::steady_clock::now();
}
static std::uint64_t elapsed(std::chrono::steady_clock::time_point t)
{
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(now() - t).count());
}
int main(int argc, char** argv)
{
    if (argc != 2)
        return 2;
    std::ifstream f(argv[1], std::ios::binary);
    std::vector<std::uint8_t> b((std::istreambuf_iterator<char>(f)), {});
    validation_limits l;
    l.max_work = 1073741824;
    auto t = now();
    auto size = device_tree::workspace_words(b, l);
    auto sizing = elapsed(t);
    if (!size)
        return 3;
    std::vector<std::uint32_t> w(size.value);
    std::uint64_t samples[2][5]{};
    for (unsigned strategy = 0; strategy < 2; ++strategy)
        for (auto& s : samples[strategy])
        {
            t = now();
            auto p =
                strategy ? device_tree::parse_with_workspace(b, w, l) : device_tree::parse(b, l);
            s = elapsed(t);
            if (!p)
                return 4;
        }
    for (auto& s : samples)
        std::sort(std::begin(s), std::end(s));
    auto a = device_tree::parse(b), c = device_tree::parse_with_workspace(b, w);
    if (size.value &&
        device_tree::parse_with_workspace(b, std::span(w).first(size.value - 1), l).status !=
            error::insufficient_workspace)
        return 5;
    std::printf("{\"dtb_bytes\":%zu,\"workspace_words\":%zu,\"workspace_bytes\":%zu,\"sizing_ns\":%"
                "llu,\"minimal_ns\":%llu,\"accelerated_ns\":%llu,\"minimal_default_status\":\"%s\","
                "\"accelerated_default_status\":\"%s\"}\n",
                b.size(), size.value, size.value * 4, (unsigned long long)sizing,
                (unsigned long long)samples[0][2], (unsigned long long)samples[1][2],
                error_name(a.status), error_name(c.status));
}
