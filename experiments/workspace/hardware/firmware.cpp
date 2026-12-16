// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
#include "fixture.hpp"
#include "themis/device_tree.hpp"
extern "C" void timer_start();
extern "C" std::uint64_t timer_cycles();
extern "C" void timer_stop();
extern "C" void capture_environment(volatile std::uint64_t*);
extern "C" void on_test_stack(void*, void (*)(void*), void*);
extern "C"
{
    volatile std::uint64_t report[128];
    alignas(8) std::uint8_t input_blob[76000];
    volatile std::uint32_t input_size, device_count, command_word, ready_word;
}
alignas(8) static std::uint8_t test_storage[8192 + 16];
static std::uint32_t scratch[2200];
struct Context
{
    std::span<const std::uint8_t> blob;
    unsigned count, errors, strategy;
    std::uintptr_t sp;
    std::uint64_t cycles;
};
static Context context;
static void check(bool ok)
{
    if (!ok)
        report[1] = report[1] + 1;
}
static std::uintptr_t current_sp()
{
    std::uintptr_t x;
    asm volatile("mov %0,sp" : "=r"(x));
    return x;
}
static void empty_callback(void* data)
{
    static_cast<Context*>(data)->sp = current_sp();
}
static void parse_callback(void* data)
{
    auto& c = *static_cast<Context*>(data);
    c.sp = current_sp();
    themis::validation_limits l;
    l.max_work = 1073741824;
    auto start = timer_cycles();
    for (unsigned i = 0; i < c.count; ++i)
    {
        auto p = c.strategy ? themis::device_tree::parse_with_workspace(c.blob, scratch, l)
                            : themis::device_tree::parse(c.blob, l);
        if (!p || p.value.bytes().data() != c.blob.data())
            ++c.errors;
    }
    c.cycles = timer_cycles() - start;
}
static unsigned trial(void (*callback)(void*), std::span<const std::uint8_t> blob, unsigned count,
                      unsigned strategy)
{
    auto bottom = reinterpret_cast<std::uintptr_t>(test_storage + 8), top = bottom + 8192;
    auto sp = current_sp();
    report[36] = sp;
    report[37] = bottom;
    report[38] = top;
    if (sp >= bottom && sp < top)
    {
        check(false);
        return 8192;
    }
    for (unsigned i = 0; i < sizeof(test_storage); ++i)
        test_storage[i] = (i < 8 || i >= 8200) ? 0xd3 : 0xa5;
    context = {blob, count, 0, strategy, 0, 0};
    on_test_stack(reinterpret_cast<void*>(top), callback, &context);
    check(context.sp >= bottom && context.sp <= top && context.sp % 8 == 0);
    if (context.sp % 8)
        report[16] = report[16] + 1;
    for (unsigned i = 0; i < 8; ++i)
        if (test_storage[i] != 0xd3 || test_storage[8200 + i] != 0xd3)
        {
            report[17] = report[17] + 1;
            check(false);
        }
    report[18] = report[18] + context.errors;
    check(context.errors == 0);
    unsigned untouched = 0;
    while (untouched < 8192 && test_storage[8 + untouched] == 0xa5)
        ++untouched;
    return 8192 - untouched;
}
extern "C" void run_qualification()
{
    ready_word = 0x52445931;
    for (;;)
    {
        while (!command_word)
            asm volatile("nop");
        auto mode = command_word;
        command_word = 0;
        for (auto& w : report)
            w = 0;
        capture_environment(report + 20);
        timer_start();
        report[2] = input_size;
        report[3] = device_count;
        if (input_size > sizeof(input_blob))
        {
            check(false);
            timer_stop();
            report[0] = 0x49564e53;
            continue;
        }
        auto blob = std::span<const std::uint8_t>(input_blob, input_size);
        themis::validation_limits l;
        l.max_work = 1073741824;
        auto start = timer_cycles();
        auto size = themis::device_tree::workspace_words(blob, l);
        report[7] = timer_cycles() - start;
        report[4] = size.value;
        check(bool(size) && size.value <= 2200);
        report[8] = trial(parse_callback, blob, 1, 0);
        report[5] = context.cycles;
        report[9] = trial(parse_callback, blob, 1, 1);
        report[6] = context.cycles;
        report[40] = static_cast<unsigned>(themis::device_tree::parse_with_workspace(
                                               blob, std::span(scratch).first(size.value - 1), l)
                                               .status);
        check(report[40] == static_cast<unsigned>(themis::error::insufficient_workspace));
        auto limited = l;
        limited.max_work = 1;
        report[41] = static_cast<unsigned>(
            themis::device_tree::parse_with_workspace(blob, scratch, limited).status);
        check(report[41] == static_cast<unsigned>(themis::error::resource_limit));
        limited = l;
        limited.max_nodes = 1;
        report[42] = static_cast<unsigned>(
            themis::device_tree::parse_with_workspace(blob, scratch, limited).status);
        check(report[42] == static_cast<unsigned>(themis::error::resource_limit));
        auto first = input_blob[0];
        input_blob[0] = 0;
        report[43] = static_cast<unsigned>(
            themis::device_tree::parse_with_workspace(blob, scratch, l).status);
        input_blob[0] = first;
        check(report[43] == static_cast<unsigned>(themis::error::bad_magic));
        report[44] = static_cast<unsigned>(
            themis::device_tree::parse_with_workspace(blob.first(blob.size() - 1), scratch, l)
                .status);
        check(report[44] == static_cast<unsigned>(themis::error::truncated));
        if (mode == 1)
        {
            report[19] = trial(empty_callback, themis_assets::fixture_dtb, 1, 0);
            unsigned counts[] = {1, 100, 1000};
            for (unsigned strategy = 0; strategy < 2; ++strategy)
                for (unsigned j = 0; j < 3; ++j)
                {
                    report[10 + strategy * 3 + j] =
                        trial(parse_callback, themis_assets::fixture_dtb, counts[j], strategy);
                    report[48 + strategy * 3 + j] = context.cycles;
                }
        }
        timer_stop();
        report[0] = 0x49564e53;
    }
}
