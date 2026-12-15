// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
#include "themis/device_tree.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <vector>
using namespace themis;
#define CHECK(x)                                                                                   \
    do                                                                                             \
    {                                                                                              \
        if (!(x))                                                                                  \
        {                                                                                          \
            std::fprintf(stderr, "%d: %s\n", __LINE__, #x);                                        \
            std::abort();                                                                          \
        }                                                                                          \
    } while (false)
static void compare(const std::vector<std::uint8_t>& bytes)
{
    validation_limits limits;
    limits.max_work = 1ULL << 40;
    std::vector<std::uint32_t> scratch(bytes.size() * 3 + 8, 0xdeadbeef);
    auto a = device_tree::parse(bytes, limits),
         b = device_tree::parse_with_workspace(bytes, scratch, limits);
    CHECK(a.status == b.status);
    CHECK(a.value.valid() == b.value.valid());
    if (a)
    {
        CHECK(b.value.bytes().data() == bytes.data());
        CHECK(a.value.bytes().size() == b.value.bytes().size());
        auto x = a.value.root(), y = b.value.root();
        while (x || y)
        {
            CHECK(bool(x) == bool(y));
            CHECK(x.value.name() == y.value.name());
            for (unsigned i = 0;; ++i)
            {
                auto p = x.value.property_at(i), q = y.value.property_at(i);
                CHECK(p.status == q.status);
                if (!p)
                    break;
                CHECK(p.value.name() == q.value.name());
                CHECK(p.value.bytes().data() == q.value.bytes().data());
            }
            x = x.value.next_node();
            y = y.value.next_node();
        }
    }
}
int main(int argc, char** argv)
{
    CHECK(argc == 2 || argc == 3);
    std::ifstream f(argv[1], std::ios::binary);
    std::vector<std::uint8_t> b((std::istreambuf_iterator<char>(f)), {});
    auto original = b;
    if (argc == 3)
    {
        // Exact work threshold must fail explicitly, including collection/sort work.
        std::uint64_t low = 0, high = 1U << 24;
        while (low + 1 < high)
        {
            auto mid = low + (high - low) / 2;
            validation_limits limits;
            limits.max_work = mid;
            auto r = device_tree::parse_with_workspace(b, w, limits);
            if (r)
                high = mid;
            else
            {
                CHECK(r.status == error::resource_limit);
                low = mid;
            }
        }
        validation_limits threshold;
        threshold.max_work = high;
        CHECK(device_tree::parse_with_workspace(b, w, threshold));
        threshold.max_work = high - 1;
        CHECK(device_tree::parse_with_workspace(b, w, threshold).status == error::resource_limit);
        std::vector<std::uint32_t> guarded(size.value + 2, 0xdeadbeef);
        CHECK(device_tree::parse_with_workspace(b, std::span(guarded).subspan(1, size.value)));
        CHECK(guarded.front() == 0xdeadbeef && guarded.back() == 0xdeadbeef);
        compare(b);
        validation_limits generous;
        generous.max_work = 1ULL << 40;
        auto sized = device_tree::workspace_words(b, generous);
        if (sized)
        {
            std::vector<std::uint32_t> exact(sized.value);
            CHECK(device_tree::parse_with_workspace(b, exact, generous).status ==
                  device_tree::parse(b, generous).status);
        }
        auto r = device_tree::parse(b);
        std::puts(error_name(r.status));
        return r ? 0 : 1;
    }
    auto size = device_tree::workspace_words(b);
    CHECK(size && size.value);
    std::vector<std::uint32_t> w(size.value);
    CHECK(device_tree::parse(b, {}));
    CHECK(device_tree::parse_with_workspace(b, w));
    CHECK(b == original);
    CHECK(device_tree::parse_with_workspace(b, std::span(w).first(w.size() - 1)).status ==
          error::insufficient_workspace);
    CHECK(device_tree::parse_with_workspace(b, {}).status == error::insufficient_workspace);
    auto p = device_tree::parse_with_workspace(b, w);
    std::fill(w.begin(), w.end(), 0xffffffff);
    CHECK(p.value.find("/soc"));
    std::vector<std::uint32_t> aliased((b.size() + 3) / 4);
    std::copy(b.begin(), b.end(), reinterpret_cast<std::uint8_t*>(aliased.data()));
    CHECK(device_tree::parse_with_workspace(
              {reinterpret_cast<const std::uint8_t*>(aliased.data()), b.size()}, aliased)
              .status == error::invalid_argument);
    for (auto budget : {0ULL, 1ULL, 40ULL, 256ULL})
    {
        validation_limits l;
        l.max_work = budget;
        CHECK(device_tree::parse_with_workspace(b, w, l).status == error::resource_limit);
    }
    compare(b);
    for (std::size_t i = 0; i < b.size(); ++i)
    {
        auto m = b;
        m[i] ^= 0xff;
        compare(m);
    }
    for (std::size_t n = 0; n < b.size(); ++n)
    {
        auto m = b;
        m.resize(n);
        compare(m);
    }
    std::puts("Workspace capacity, overlap, lifetime, views and differential mutations PASS");
}
