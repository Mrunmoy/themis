// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
#pragma once
#include "themis/device_tree.hpp"
struct ScalingReport
{
    std::uint32_t devices, blob_bytes, parse_status, parse_cycles, discovery_cycles, work_status,
        work_cycles, node_status, byte_status, repetitions, repeat_mean_cycles, repeat_failures,
        stack_first, stack_last;
};
template <class Check, class Clock, class Stack>
void measure_scaling(std::span<const std::uint8_t> blob, std::uint32_t devices,
                     std::string_view last_path, volatile ScalingReport& out, Check check,
                     Clock clock, Stack stack)
{
    out.devices = devices;
    out.blob_bytes = static_cast<std::uint32_t>(blob.size());
    auto start = clock();
    auto tree = themis::device_tree::parse(blob);
    out.parse_cycles = clock() - start;
    out.parse_status = static_cast<std::uint32_t>(tree.status);
    check(bool(tree));
    if (!tree)
        return;
    start = clock();
    auto last = tree.value.find(last_path);
    auto discovered = tree.value.find_compatible("themis,peripheral", devices - 1);
    auto region = last.value.translated_reg();
    auto irq = last.value.interrupt();
    auto clk = last.value.clock();
    out.discovery_cycles = clock() - start;
    check(bool(last) && bool(discovered) && last.value.name() == discovered.value.name());
    check(bool(region) && region.value.address == 0x40000000ULL + (devices - 1) * 256);
    check(bool(irq) && bool(clk));
    themis::validation_limits limits;
    limits.max_work = 20;
    start = clock();
    auto limited = themis::device_tree::parse(blob, limits);
    out.work_cycles = clock() - start;
    out.work_status = static_cast<std::uint32_t>(limited.status);
    check(limited.status == themis::error::resource_limit);
    limits = {};
    limits.max_nodes = 8;
    out.node_status = static_cast<std::uint32_t>(themis::device_tree::parse(blob, limits).status);
    check(out.node_status == static_cast<std::uint32_t>(themis::error::resource_limit));
    limits = {};
    limits.max_bytes = blob.size() - 1;
    out.byte_status = static_cast<std::uint32_t>(themis::device_tree::parse(blob, limits).status);
    check(out.byte_status == static_cast<std::uint32_t>(themis::error::resource_limit));
    out.repetitions = 8;
    out.repeat_failures = 0;
    std::uint64_t repeat_total = 0;
    for (std::uint32_t i = 0; i < out.repetitions; ++i)
    {
        const auto repeat_start = clock();
        auto repeat = themis::device_tree::parse(blob);
        if (!repeat || repeat.value.bytes().data() != blob.data() ||
            repeat.value.find(last_path).value.name() != last.value.name())
            out.repeat_failures = out.repeat_failures + 1;
        repeat_total += clock() - repeat_start;
        if (i == 0)
            out.stack_first = stack();
    }
    out.repeat_mean_cycles = static_cast<std::uint32_t>(repeat_total / out.repetitions);
    out.stack_last = stack();
    check(out.repeat_failures == 0);
    check(out.stack_last == out.stack_first);
}
