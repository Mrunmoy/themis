// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
#include "extent_checks.hpp"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <vector>
static int failures = 0, checks = 0;
void check(bool b)
{
    ++checks;
    if (!b)
    {
        ++failures;
        std::printf("extent/name check %d failed\n", checks);
    }
}
int main(int argc, char** argv)
{
    check(argc == 2);
    std::ifstream f(argv[1], std::ios::binary);
    std::vector<std::uint8_t> b((std::istreambuf_iterator<char>(f)), {});
    check_extents(b, check);
    auto tree = themis::device_tree::parse(b).value;
    auto name = tree.find("/top").value.name();
    auto off = static_cast<std::size_t>(name.data() - reinterpret_cast<const char*>(b.data()));
    for (char c : {'1', ',', '.', '_', '+', '-', '@'})
    {
        auto changed = b;
        changed[off] = static_cast<std::uint8_t>(c);
        check(themis::device_tree::parse(changed).status == themis::error::malformed);
    }
    for (char c : {'a', 'z', 'A', 'Z'})
    {
        auto changed = b;
        changed[off] = static_cast<std::uint8_t>(c);
        check(bool(themis::device_tree::parse(changed)));
    }
    // Reservation at header offset 40: extend one byte past UINT64_MAX.
    auto changed = b;
    for (std::size_t i = 40; i < 48; ++i)
        changed[i] = 0xff;
    changed[46] = 0xf0;
    changed[47] = 0;
    check(bool(themis::device_tree::parse(changed)));
    changed[55] = 1;
    check(themis::device_tree::parse(changed).status == themis::error::overflow);
    // A direct root register and root-width translation use the same rule.
    auto cells = tree.root().value.property("#address-cells").value.bytes();
    auto celloff = static_cast<std::size_t>(cells.data() - b.data());
    changed = b;
    changed[celloff + 3] = 1;
    // Adjust the root size width to retain a valid tuple shape for /top (4 cells).
    auto sizes = tree.root().value.property("#size-cells").value.bytes();
    changed[static_cast<std::size_t>(sizes.data() - b.data()) + 3] = 1;
    auto narrow = themis::device_tree::parse(changed);
    check(bool(narrow));
    check(narrow.value.find("/top").value.translated_reg().status == themis::error::overflow);
    if (!failures)
        std::puts("address extent and node-name regressions PASS");
    return failures ? 1 : 0;
}
