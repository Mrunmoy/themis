// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
#pragma once
#include <themis/device_tree.hpp>
template <class Check>
void check_extents(std::span<const std::uint8_t> bytes, Check check)
{
    auto parsed = themis::device_tree::parse(bytes);
    check(bool(parsed));
    if (!parsed)
        return;
    auto tree = parsed.value;
    check(tree.reservation(0).value.size == 0x1000);
    for (auto path : {"/top", "/empty", "/wide/exact", "/narrow/exact", "/narrow/boundary/dev",
                      "/zero/exact", "/zero/empty"})
        check(bool(tree.find(path).value.translated_reg()));
    check(tree.find("/top").value.translated_reg().value.address == 0xfffffffffffff000ULL);
    check(tree.find("/wide/exact").value.translated_reg().value.address == 0xfffffffffffff000ULL);
    check(tree.find("/narrow/boundary/dev").value.translated_reg().value.address == 0xfffff000ULL);
    for (auto path : {"/past", "/child-over/dev", "/narrow/past", "/narrow/mapped/dev",
                      "/narrow/identity/dev", "/zero/past"})
        check(tree.find(path).value.translated_reg().status == themis::error::overflow);
}
