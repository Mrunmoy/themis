// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
#include "metadata_checks.hpp"

#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>
int main(int argc, char** argv)
{
    if (argc != 2)
        return 2;
    std::ifstream input(argv[1], std::ios::binary);
    std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(input)), {});
    int failures = 0;
    check_metadata(bytes,
                   [&](bool ok)
                   {
                       if (!ok)
                           ++failures;
                   });
    std::printf("DTC metadata and 32-bit root: %d failures\n", failures);
    return failures ? 1 : 0;
}
