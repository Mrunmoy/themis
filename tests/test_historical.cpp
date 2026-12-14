// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
// Behavioral cases retained from historical test_fdt.cpp at
// 9ae32b8c826d7854fcff3e7eb845bcb14b21c2bb.
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <themis/device_tree.hpp>
#include <vector>
#define CHECK(x)                                                                                   \
    do                                                                                             \
    {                                                                                              \
        if (!(x))                                                                                  \
        {                                                                                          \
            std::fprintf(stderr, "line %d: %s\n", __LINE__, #x);                                   \
            std::abort();                                                                          \
        }                                                                                          \
    } while (false)
int main(int argc, char** argv)
{
    CHECK(argc == 2);
    std::ifstream f(argv[1], std::ios::binary);
    std::vector<std::uint8_t> b((std::istreambuf_iterator<char>(f)), {});
    auto parsed = themis::device_tree::parse(b);
    CHECK(parsed);
    auto t = parsed.value;
    CHECK(t.root().value.name().empty());
    CHECK(t.root().value.first_child().value.name() == "board");
    CHECK(t.find("/board").value.next_sibling().value.name() == "clocks");
    CHECK(t.find("/board").value.property("name").value.string().value == "STM32F407ZGT6");
    CHECK(t.find("/board").value.property("arch").value.string().value == "cortex-m4");
    CHECK(t.find("/clocks").value.property("system-clock").value.u32().value == 168000000);
    CHECK(t.find("/clocks").value.property("apb1-clock").value.u32().value == 42000000);
    CHECK(t.find("/clocks").value.property("hse-clock").value.u32().value == 8000000);
    CHECK(t.find("/console").value.property("uart").value.string().value == "usart1");
    CHECK(t.find("/console").value.property("baud").value.u32().value == 115200);
    CHECK(t.find("/console/tx").value.property("pin").value.u32().value == 9);
    CHECK(t.find("/led").value.property("pin").value.u32().value == 13);
    CHECK(t.find("/features").value.property("fpu").value.boolean().value);
    CHECK(!t.find("/features").value.property("dsp"));
    CHECK(!t.find("/board").value.property("missing"));
    CHECK(!t.find("/boards"));
    CHECK(!t.find("/led").value.first_child());
    unsigned count = 0;
    for (auto n = t.find("/memory").value.first_child(); n; n = n.value.next_sibling())
        ++count;
    CHECK(count == 3);
    const char* names[] = {"/memory/flash", "/memory/sram", "/memory/ccm"};
    std::uint32_t addresses[] = {0x08000000, 0x20000000, 0x10000000},
                  sizes[] = {0x100000, 0x20000, 0x10000};
    for (unsigned i = 0; i < 3; ++i)
    {
        auto n = t.find(names[i]).value;
        auto r = n.property("reg").value;
        CHECK(r.cell(0).value == addresses[i]);
        CHECK(r.cell(1).value == sizes[i]);
        CHECK(n.reg().status == themis::error::malformed);
    }
    // Historical blob omitted cell declarations; standard defaults 2/1 deliberately
    // reject its two-cell reg tuples instead of silently assuming 1/1.
    std::puts("historical behavioral regressions PASS");
}
