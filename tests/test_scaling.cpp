// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
#include "hardware/scaling.hpp"

#include <chrono>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
int main(int argc, char** argv)
{
    if (argc != 2)
        return 2;
    int failures = 0;
    const char* paths[] = {"/soc/device@f00", "/soc/device@3f00", "/soc/device@7f00"};
    unsigned index = 0;
    for (auto count : {16U, 64U, 128U})
    {
        std::ifstream f(std::string(argv[1]) + "/scale" + std::to_string(count) + ".dtb",
                        std::ios::binary);
        std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(f)), {});
        ScalingReport report{};
        measure_scaling(
            bytes, count, paths[index++], report,
            [&](bool ok)
            {
                if (!ok)
                    ++failures;
            },
            []()
            {
                return static_cast<std::uint32_t>(
                    std::chrono::duration_cast<std::chrono::nanoseconds>(
                        std::chrono::steady_clock::now().time_since_epoch())
                        .count());
            },
            []() { return 0U; });
        std::printf("devices=%u bytes=%u parse_ns=%u discovery_ns=%u work_limit_ns=%u repeats=%u "
                    "repeat_mean_ns=%u failures=%u\n",
                    count, report.blob_bytes, report.parse_cycles, report.discovery_cycles,
                    report.work_cycles, report.repetitions, report.repeat_mean_cycles,
                    report.repeat_failures);
    }
    return failures ? 1 : 0;
}
