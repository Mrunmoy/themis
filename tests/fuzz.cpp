// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
#include "themis/device_tree.hpp"
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    themis::validation_limits limits;
    limits.max_bytes = 65536;
    limits.max_nodes = 128;
    limits.max_work = 200000;
    limits.max_depth = 32;
    auto tree = themis::device_tree::parse({data, size}, limits);
    if (!tree)
        return 0;
    // Finite query work even for accepted adversarial trees.
    std::size_t nodes = 0;
    for (auto n = tree.value.root(); n && nodes++ < 32; n = n.value.next_node())
    {
        (void)n.value.parent();
        (void)n.value.first_child();
        (void)n.value.next_sibling();
        (void)n.value.reg();
        (void)n.value.translated_reg();
        (void)n.value.clock();
        (void)n.value.gpio();
        (void)n.value.dma();
        (void)n.value.interrupt();
        (void)n.value.available();
        for (std::size_t i = 0; i < 16; ++i)
        {
            auto p = n.value.property_at(i);
            if (!p)
                break;
            (void)p.value.u32();
            (void)p.value.u64();
            (void)p.value.boolean();
            (void)p.value.cell(0);
            (void)p.value.string();
            (void)p.value.string_at(1);
        }
    }
    return 0;
}
