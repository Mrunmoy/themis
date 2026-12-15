// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <themis/device_tree.hpp>
#include <vector>
int main(int argc, char** argv)
{
    if (argc < 2)
        return 2;
    std::ifstream f(argv[1], std::ios::binary);
    std::vector<std::uint8_t> b((std::istreambuf_iterator<char>(f)), {});
    themis::validation_limits limits;
    if (argc > 2)
        limits.max_work = std::strtoull(argv[2], nullptr, 10);
    auto start = std::chrono::steady_clock::now();
    auto parsed = themis::device_tree::parse(b, limits);
    auto elapsed = [&]()
    {
        return std::chrono::duration_cast<std::chrono::nanoseconds>(
                   std::chrono::steady_clock::now() - start)
            .count();
    };
    auto parse_ns = elapsed();
    std::printf("{\"bytes\":%zu,\"budget\":%llu,\"status\":\"%s\",\"parse_ns\":%lld", b.size(),
                static_cast<unsigned long long>(limits.max_work), themis::error_name(parsed.status),
                static_cast<long long>(parse_ns));
    if (parsed)
    {
        auto tree = parsed.value;
        start = std::chrono::steady_clock::now();
        auto missing = tree.find_compatible("missing,device");
        auto compatible_ns = elapsed();
        start = std::chrono::steady_clock::now();
        auto ph = tree.resolve_phandle(0xfffffffe);
        auto phandle_ns = elapsed();
        start = std::chrono::steady_clock::now();
        auto leaf = tree.find("/soc/consumer");
        auto path_ns = elapsed();
        start = std::chrono::steady_clock::now();
        auto clock = leaf.value.clock();
        auto reference_ns = elapsed();
        start = std::chrono::steady_clock::now();
        auto irq = leaf.value.interrupt();
        auto interrupt_ns = elapsed();
        std::printf(
            ",\"compatible_ns\":%lld,\"phandle_ns\":%lld,\"path_ns\":%lld,\"reference_ns\":%lld,"
            "\"interrupt_ns\":%lld,\"interrupt_status\":\"%s\",\"reference_status\":\"%s\"",
            (long long)compatible_ns, (long long)phandle_ns, (long long)path_ns,
            (long long)reference_ns, (long long)interrupt_ns, themis::error_name(irq.status),
            themis::error_name(clock.status));
        if (missing || ph)
            return 3;
    }
    std::puts("}");
}
