// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
#include "themis/device_tree.hpp"

#include <cstdlib>
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    // Differential validation uses sufficient scratch, independent of query limits.
    if (size <= 300000)
    {
        static std::uint32_t scratch[300000];
        themis::validation_limits differential;
        differential.max_bytes = 300000;
        auto minimal = themis::device_tree::parse({data, size}, differential);
        auto indexed =
            themis::device_tree::parse_with_workspace({data, size}, scratch, differential);
        if (minimal.status != themis::error::resource_limit &&
            indexed.status != themis::error::resource_limit && minimal.status != indexed.status)
            std::abort();
        if (indexed.status == themis::error::insufficient_workspace)
            std::abort();
        if (minimal && indexed &&
            (minimal.value.bytes().data() != indexed.value.bytes().data() ||
             minimal.value.bytes().size() != indexed.value.bytes().size() ||
             minimal.value.boot_cpu_id() != indexed.value.boot_cpu_id()))
            std::abort();
    }
    themis::validation_limits limits;
    limits.max_bytes = 65536;
    limits.max_nodes = 128;
    limits.max_work = 200000;
    limits.max_depth = 32;
    auto tree = themis::device_tree::parse({data, size}, limits);
    if (!tree)
        return 0;
    (void)tree.value.find("/");
    (void)tree.value.find("/soc/serial@100");
    (void)tree.value.find("/missing");
    (void)tree.value.alias("serial0");
    (void)tree.value.resolve_phandle(0);
    (void)tree.value.resolve_phandle(0xffffffffU);
    (void)tree.value.find_compatible("simple-bus");
    (void)tree.value.find_compatible("missing", 1);
    for (std::size_t i = 0; i <= size / 16; ++i)
        if (!tree.value.reservation(i))
            break;
    // Finite query work even for accepted adversarial trees.
    std::size_t nodes = 0;
    for (auto n = tree.value.root(); n && nodes++ < limits.max_nodes; n = n.value.next_node())
    {
        auto parent = n.value.parent();
        auto sibling = n.value.next_sibling();
        if (sibling)
        {
            auto sibling_parent = sibling.value.parent();
            if (!parent || !sibling_parent ||
                parent.value.name().data() != sibling_parent.value.name().data())
                std::abort();
        }
        (void)n.value.name();
        (void)n.value.base_name();
        (void)n.value.unit_address();
        (void)n.value.address_cells();
        (void)n.value.size_cells();
        (void)n.value.reference("resets", "#reset-cells");
        (void)n.value.reference("power-domains", "#power-domain-cells", 1);
        (void)n.value.reference("interrupts-extended", "#interrupt-cells");
        (void)n.value.first_child();
        (void)n.value.next_sibling();
        (void)n.value.reg();
        (void)n.value.translated_reg();
        (void)n.value.clock();
        (void)n.value.gpio();
        (void)n.value.dma();
        (void)n.value.interrupt();
        (void)n.value.available();
        for (std::size_t i = 0; i <= size / 12; ++i)
        {
            auto p = n.value.property_at(i);
            if (!p)
                break;
            (void)p.value.u32();
            (void)p.value.u64();
            (void)p.value.boolean();
            (void)p.value.cell(0);
            auto string = p.value.string();
            if (string)
            {
                (void)tree.value.find(string.value);
                (void)tree.value.alias(string.value);
                (void)tree.value.find_compatible(string.value);
                (void)n.value.compatible(string.value);
            }
            auto cell = p.value.cell(0);
            if (cell)
                (void)tree.value.resolve_phandle(cell.value);
            (void)p.value.contains_string("simple-bus");
            (void)p.value.contains_string("");
            (void)p.value.string_count();
            (void)p.value.string_at(1);
        }
    }
    return 0;
}
