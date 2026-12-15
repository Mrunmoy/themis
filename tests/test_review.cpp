// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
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
            std::fprintf(stderr, "%d: %s\n", __LINE__, #x);                                        \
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
    auto tree = parsed.value;
    auto irq = [&](const char* path)
    {
        auto n = tree.find(path);
        CHECK(n);
        return n.value.interrupt();
    };
    for (auto path :
         {"/pic/structural", "/inherited/middle/leaf", "/explicit", "/indirect", "/cascade"})
    {
        auto r = irq(path);
        CHECK(r);
        CHECK(r.value.provider.name() == "pic");
        CHECK(r.value.arguments.cell_count().value == 2);
    }
    CHECK(irq("/inherited/override").value.provider.name() == "other");
    CHECK(irq("/cascade/child").value.provider.name() == "cascade");
    CHECK(irq("/cascade/child").value.arguments.cell(0).value == 17);
    CHECK(irq("/extended").value.provider.name() == "other");
    CHECK(tree.find("/extended").value.interrupt(1).value.provider.name() == "pic");
    CHECK(tree.find("/extended").value.interrupt(2).status == themis::error::not_found);
    for (auto path : {"/nexus/child", "/nexus-user", "/extended-nexus"})
        CHECK(irq(path).status == themis::error::unsupported);
    for (auto path :
         {"/dangling", "/invalid-parent", "/null-parent", "/reserved-parent", "/short-args",
          "/noctl-user", "/noctl-extended", "/zero-user", "/zero-extended", "/bad-controller-user",
          "/bad-extended", "/no-cells-user", "/cyclic", "/self", "/absent"})
        CHECK(irq(path).status == themis::error::malformed);
    auto zeroReference =
        tree.find("/zero-extended").value.reference("interrupts-extended", "#interrupt-cells");
    CHECK(zeroReference && zeroReference.value.arguments.bytes().empty());
    auto malformedExtended = b;
    auto ep = tree.find("/extended").value.property("interrupts-extended").value.bytes();
    auto epOffset = static_cast<std::size_t>(ep.data() - b.data());
    for (std::size_t i = 0; i < 4; ++i)
        malformedExtended[epOffset + i] = 0xff;
    auto badExtended = themis::device_tree::parse(malformedExtended);
    CHECK(badExtended &&
          badExtended.value.find("/extended").value.interrupt().status == themis::error::malformed);
    auto strings = tree.find("/strings").value;
    CHECK(strings.property("empty").value.string().value.empty());
    CHECK(strings.property("list").value.string_count().value == 3);
    CHECK(strings.property("list").value.string_at(1).value.empty());
    for (auto name : {"controls", "non-ascii", "unterminated"})
        CHECK(strings.property(name).value.string().status == themis::error::malformed);
    CHECK(strings.property("non-ascii").value.bytes().size() == 3);
    CHECK(strings.property("list").value.contains_string("").value);
    auto raw = strings.property("non-ascii").value;
    auto valueOffset = static_cast<std::size_t>(raw.bytes().data() - b.data());
    auto nameOffset =
        static_cast<std::size_t>(raw.name().data() - reinterpret_cast<const char*>(b.data()));
    auto ascii = b;
    ascii[valueOffset] = 0x20;
    ascii[valueOffset + 1] = 0x7e;
    auto printable = themis::device_tree::parse(ascii);
    CHECK(printable &&
          printable.value.find("/strings").value.property("non-ascii").value.string().value ==
              " ~");
    ascii[valueOffset] = 0x7f;
    CHECK(themis::device_tree::parse(ascii)
              .value.find("/strings")
              .value.property("non-ascii")
              .value.string()
              .status == themis::error::malformed);
    auto recognized = b;
    const char model[] = "model";
    for (std::size_t i = 0; i < sizeof(model); ++i)
        recognized[nameOffset + i] = static_cast<std::uint8_t>(model[i]);
    CHECK(themis::device_tree::parse(recognized).status == themis::error::malformed);
    // The ASCII policy is deliberate: raw bytes are preserved, recognized
    // standard string properties must pass the same decoder at parse time.
    std::puts("interrupt-parent graph and property-string subset regressions PASS");
}
