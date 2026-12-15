// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
#pragma once
#include <themis/device_tree.hpp>
template <class Check>
void check_metadata(std::span<const std::uint8_t> bytes, Check check)
{
    auto parsed = themis::device_tree::parse(bytes);
    check(bool(parsed));
    if (!parsed)
        return;
    auto tree = parsed.value;
    check(tree.root().value.address_cells().value == 1);
    auto symbols = tree.find("/__symbols__");
    check(bool(symbols));
    if (!symbols)
        return;
    check(symbols.value.property("endpoint").value.string().value == "/boundary-bus/dev@0");
    auto endpoint = tree.find("/boundary-bus/dev@0").value;
    auto id = endpoint.property("phandle").value.u32();
    check(bool(id));
    check(tree.resolve_phandle(id.value).value.name() == "dev@0");
    auto region = endpoint.translated_reg();
    check(bool(region) && region.value.address == 0xfffff000ULL && region.value.size == 0x1000);
    auto direct = tree.find("/direct").value.translated_reg();
    check(bool(direct) && direct.value.address == 0xfffff000ULL);
    for (auto path : {"/direct-over", "/overflow-bus/dev@1000", "/identity-bus/dev@100000000"})
        check(tree.find(path).value.translated_reg().status == themis::error::overflow);
}
