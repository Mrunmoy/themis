// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
#include "../extent_checks.hpp"
#include "../metadata_checks.hpp"
#include "board.hpp"
#include "extents.hpp"
#include "fixture.hpp"
#include "metadata.hpp"
#include "review.hpp"
#include "scale128.hpp"
#include "scale16.hpp"
#include "scale64.hpp"
#include "scaling.hpp"
#include "themis/device_tree.hpp"
extern "C" std::uint32_t cycles();
extern "C" void counter_start();
extern "C" unsigned char stack_bottom[], stack_top[];
struct Report
{
    std::uint32_t magic, checks, failures, parse_cycles, query_cycles, stack_bytes, tree_bytes,
        node_bytes, property_bytes, fixture_bytes, board_bytes;
    ScalingReport scaling[3];
};
extern "C"
{
    volatile Report report;
}
static std::uint32_t stack_usage()
{
    auto* p = stack_bottom;
    while (p < stack_top && *p == 0xa5)
        ++p;
    return static_cast<std::uint32_t>(stack_top - p);
}
static std::uint32_t validation_scratch[2048];
static void check(bool value)
{
    report.checks = report.checks + 1;
    if (!value)
        report.failures = report.failures + 1;
}
extern "C" void run_qualification()
{
    counter_start();
    const auto start = cycles();
    auto parsed = themis::device_tree::parse(themis_assets::fixture_dtb);
    report.parse_cycles = cycles() - start;
    check(bool(parsed));
    auto needed = themis::device_tree::workspace_words(themis_assets::fixture_dtb);
    check(bool(needed) && needed.value <= 2048);
    auto accelerated =
        themis::device_tree::parse_with_workspace(themis_assets::fixture_dtb, validation_scratch);
    check(bool(accelerated));
    check(accelerated.value.bytes().data() == parsed.value.bytes().data());
    check(themis::device_tree::parse_with_workspace(
              themis_assets::fixture_dtb, std::span(validation_scratch).first(needed.value - 1))
              .status == themis::error::insufficient_workspace);
    auto tree = parsed.value;
    check(bool(tree.root()));
    auto uart = tree.find("/soc/serial@100");
    check(bool(uart));
    check(uart.value.translated_reg().value.address == 0x40000100);
    check(uart.value.property("value64").value.u64().value == 0x123456789abcdef0ULL);
    check(uart.value.clock().value.arguments.cell(0).value == 7);
    check(uart.value.gpio().value.arguments.cell(1).value == 1);
    check(uart.value.dma().value.arguments.cell(0).value == 4);
    check(uart.value.interrupt().value.arguments.cell(0).value == 5);
    check(tree.alias("serial0").value.name() == uart.value.name());
    check(tree.find("/soc/serial").status == themis::error::ambiguous);
    check(!uart.value.next_sibling().value.available().value);
    check(tree.reservation(0).value.address == 0x100000);
    for (std::size_t size = 0; size < sizeof(themis_assets::fixture_dtb); size += 13)
        check(!themis::device_tree::parse({themis_assets::fixture_dtb, size}));
    std::uint8_t bad[40]{};
    check(themis::device_tree::parse(bad).status == themis::error::bad_magic);
    themis::validation_limits limits;
    limits.max_work = 1;
    check(themis::device_tree::parse(themis_assets::fixture_dtb, limits).status ==
          themis::error::resource_limit);
    auto board = themis::device_tree::parse(themis_assets::board_dtb);
    check(bool(board));
    check(bool(board.value.find("/memory")));
    check(bool(board.value.alias("serial0")));
    check(bool(board.value.alias("serial0").value.translated_reg()));
    auto reviewed = themis::device_tree::parse(themis_assets::review_dtb);
    check(bool(reviewed));
    for (auto path :
         {"/pic/structural", "/inherited/middle/leaf", "/explicit", "/indirect", "/cascade"})
    {
        auto irq = reviewed.value.find(path).value.interrupt();
        check(bool(irq) && irq.value.provider.name() == "pic");
    }
    check(reviewed.value.find("/inherited/override").value.interrupt().value.provider.name() ==
          "other");
    check(reviewed.value.find("/cascade/child").value.interrupt().value.provider.name() ==
          "cascade");
    check(reviewed.value.find("/extended").value.interrupt(1).value.provider.name() == "pic");
    for (auto path : {"/cyclic", "/self", "/dangling", "/invalid-parent", "/bad-controller-user",
                      "/bad-extended", "/no-cells-user", "/short-args"})
        check(reviewed.value.find(path).value.interrupt().status == themis::error::malformed);
    for (auto path : {"/nexus/child", "/nexus-user", "/extended-nexus"})
        check(reviewed.value.find(path).value.interrupt().status == themis::error::unsupported);
    auto strings = reviewed.value.find("/strings").value;
    check(strings.property("non-ascii").value.string().status == themis::error::malformed);
    check(strings.property("empty").value.string().value.empty());
    check_extents(themis_assets::extents_dtb, check);
    for (auto path : {"/noctl-user", "/noctl-extended", "/zero-user", "/zero-extended"})
        check(reviewed.value.find(path).value.interrupt().status == themis::error::malformed);
    check_metadata(themis_assets::metadata_dtb, check);
    measure_scaling(themis_assets::scale16_dtb, 16, "/soc/device@f00", report.scaling[0], check,
                    cycles, stack_usage);
    measure_scaling(themis_assets::scale64_dtb, 64, "/soc/device@3f00", report.scaling[1], check,
                    cycles, stack_usage);
    measure_scaling(themis_assets::scale128_dtb, 128, "/soc/device@7f00", report.scaling[2], check,
                    cycles, stack_usage);
    const auto before = cycles();
    for (int i = 0; i < 100; ++i)
        check(tree.find("/soc/serial@100").value.translated_reg().value.address == 0x40000100);
    report.query_cycles = (cycles() - before) / 100;
    report.tree_bytes = sizeof(themis::device_tree);
    report.node_bytes = sizeof(themis::node_view);
    report.property_bytes = sizeof(themis::property_view);
    report.fixture_bytes = sizeof(themis_assets::fixture_dtb);
    report.board_bytes = sizeof(themis_assets::board_dtb);
    auto* p = stack_bottom;
    while (p < stack_top && *p == 0xa5)
        ++p;
    report.stack_bytes = static_cast<std::uint32_t>(stack_top - p);
    report.magic = 0x54484d53;
    for (;;)
        asm volatile("nop");
}
