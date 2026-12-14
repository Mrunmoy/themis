// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
#include "themis/device_tree.hpp"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <thread>
#include <vector>
using namespace themis;
#define CHECK(x)                                                                                   \
    do                                                                                             \
    {                                                                                              \
        if (!(x))                                                                                  \
        {                                                                                          \
            std::fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x);                           \
            std::abort();                                                                          \
        }                                                                                          \
    } while (false)
int main(int argc, char** argv)
{
    CHECK(argc == 2);
    std::ifstream input(argv[1], std::ios::binary);
    std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(input)), {});
    auto parsed = device_tree::parse(bytes);
    CHECK(parsed);
    auto tree = parsed.value;
    CHECK(tree.root());
    CHECK(tree.root().value.name().empty());
    CHECK(tree.find("/") && tree.find("/soc/serial@100/child"));
    CHECK(!tree.find("/so"));
    CHECK(!tree.find("relative"));
    auto uart = tree.find("/soc/serial@100").value;
    CHECK(uart.name() == "serial@100" && uart.base_name() == "serial" &&
          uart.unit_address() == "100");
    CHECK(uart.parent().value.name() == "soc");
    CHECK(uart.first_child().value.name() == "child");
    CHECK(uart.next_sibling().value.name() == "serial@300");
    CHECK(!uart.first_child().value.first_child());
    CHECK(uart.property("flag").value.boolean().value);
    CHECK(uart.property("bytes").value.cell_count().status == error::malformed);
    CHECK(uart.property("value64").value.u64().value == 0x123456789abcdef0ULL);
    CHECK(uart.compatible("ns16550").value && !uart.compatible("other").value);
    CHECK(uart.available().value && !uart.next_sibling().value.available().value);
    CHECK(tree.alias("serial0").value.name() == uart.name());
    CHECK(tree.find_compatible("themis,uart", 1).value.name() == "serial@300");
    CHECK(!tree.find_compatible("themis,uart", 2));
    CHECK(uart.reg().value.address == 0x100 && uart.reg(1).value.size == 0x20);
    CHECK(uart.translated_reg().value.address == 0x40000100);
    CHECK(uart.clock().value.arguments.cell(0).value == 7);
    CHECK(uart.gpio().value.arguments.cell(1).value == 1);
    CHECK(uart.dma().value.arguments.cell(0).value == 4);
    CHECK(uart.gpio().value.arguments.name().data() == uart.property("gpios").value.name().data());
    CHECK(uart.interrupt().value.arguments.cell(0).value == 5);
    CHECK(uart.next_sibling().value.interrupt().value.arguments.cell(0).value == 9);
    CHECK(tree.reservation(0).value.address == 0x100000 && !tree.reservation(1));
    for (std::size_t i = 0; i < bytes.size(); ++i)
        CHECK(!device_tree::parse({bytes.data(), i}));
    CHECK(!device_tree{}.root());
    CHECK(!node_view{}.parent());
    CHECK(!property_view{}.u32());
    auto bad = bytes;
    bad[0] = 0;
    CHECK(device_tree::parse(bad).status == error::bad_magic);
    validation_limits limit;
    limit.max_nodes = 1;
    CHECK(device_tree::parse(bytes, limit).status == error::resource_limit);
    limit = {};
    limit.max_work = 1;
    CHECK(device_tree::parse(bytes, limit).status == error::resource_limit);
    // Decode-time semantic failures on structurally valid blobs.
    auto patchCell = [&](const char* path, const char* prop, std::size_t index, std::uint32_t value)
    {
        auto changed = bytes;
        auto pv = tree.find(path).value.property(prop).value.bytes();
        auto offset = static_cast<std::size_t>(pv.data() - bytes.data()) + index * 4;
        for (std::size_t i = 0; i < 4; ++i)
            changed[offset + i] = static_cast<std::uint8_t>(value >> ((3 - i) * 8));
        return changed;
    };
    auto wide = patchCell("/soc", "#address-cells", 0, 3);
    CHECK(device_tree::parse(wide));
    CHECK(device_tree::parse(wide).value.find("/soc/serial@100").value.reg().status ==
          error::unsupported);
    auto brokenReg = patchCell("/soc", "#size-cells", 0, 2);
    CHECK(device_tree::parse(brokenReg).value.find("/soc/serial@100").value.reg().status ==
          error::malformed);
    auto missingProvider = patchCell("/soc/serial@100", "clocks", 0, 0xfffffffe);
    CHECK(device_tree::parse(missingProvider).value.find("/soc/serial@100").value.clock().status ==
          error::malformed);
    auto longArgs = patchCell("/clock-provider", "#clock-cells", 0, 0xffffffff);
    CHECK(device_tree::parse(longArgs).value.find("/soc/serial@100").value.clock().status ==
          error::malformed);
    auto tinyRange = patchCell("/soc", "ranges", 3, 1);
    CHECK(
        device_tree::parse(tinyRange).value.find("/soc/serial@100").value.translated_reg().status ==
        error::unmapped);
    CHECK(tree.find("/soc/serial").status == error::ambiguous);
    CHECK(tree.find("/soc/").status == error::invalid_argument);
    CHECK(uart.property("bytes").value.boolean().status == error::malformed);
    CHECK(uart.reg(2).status == error::not_found);
    CHECK(uart.clock(1).status == error::not_found);
    CHECK(uart.property("compatible").value.string().status == error::malformed);
    std::vector<std::uint8_t> unaligned(bytes.size() + 1);
    std::copy(bytes.begin(), bytes.end(), unaligned.begin() + 1);
    CHECK(device_tree::parse({unaligned.data() + 1, bytes.size()}));
    auto shrinkProperty = [&](const char* path, const char* prop, std::size_t length, bool remove)
    {
        auto changed = bytes;
        auto pv = tree.find(path).value.property(prop).value.bytes();
        auto valueOffset = static_cast<std::size_t>(pv.data() - bytes.data());
        auto write = [&](std::size_t off, std::uint32_t value)
        {
            for (std::size_t i = 0; i < 4; ++i)
                changed[off + i] = static_cast<std::uint8_t>(value >> ((3 - i) * 8));
        };
        if (!remove)
            write(valueOffset - 8, static_cast<std::uint32_t>(length));
        for (std::size_t off = remove ? valueOffset - 12 : valueOffset + length;
             off < valueOffset + pv.size(); off += 4)
            write(off, 4);
        return changed;
    };
    auto emptyRanges = shrinkProperty("/soc", "ranges", 0, false);
    CHECK(device_tree::parse(emptyRanges));
    CHECK(device_tree::parse(emptyRanges)
              .value.find("/soc/serial@100")
              .value.translated_reg()
              .value.address == 0x100);
    auto absentRanges = shrinkProperty("/soc", "ranges", 0, true);
    CHECK(device_tree::parse(absentRanges));
    CHECK(device_tree::parse(absentRanges)
              .value.find("/soc/serial@100")
              .value.translated_reg()
              .status == error::unmapped);
    auto malformedRanges = shrinkProperty("/soc", "ranges", 12, false);
    CHECK(device_tree::parse(malformedRanges));
    CHECK(device_tree::parse(malformedRanges)
              .value.find("/soc/serial@100")
              .value.translated_reg()
              .status == error::malformed);
    auto malformedRegs = shrinkProperty("/soc/serial@100", "reg", 12, false);
    CHECK(device_tree::parse(malformedRegs));
    CHECK(device_tree::parse(malformedRegs).value.find("/soc/serial@100").value.reg().status ==
          error::malformed);
    std::atomic<bool> good{true};
    std::vector<std::thread> threads;
    for (int t = 0; t < 4; ++t)
        threads.emplace_back(
            [&]
            {
                for (int i = 0; i < 1000; ++i)
                    if (tree.find("/soc/serial@100").value.translated_reg().value.address !=
                        0x40000100)
                        good = false;
            });
    for (auto& t : threads)
        t.join();
    CHECK(good);
    std::puts("Themis API, historical traversal, truncation and concurrency checks PASS");
}
