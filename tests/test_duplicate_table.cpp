// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
// White-box boundary test: no production hook or mutable-input race is needed.
#include "../src/device_tree.cpp"
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <vector>

static void require(bool condition)
{
    if (!condition)
        std::abort();
}
int main(int argc, char** argv)
{
    using namespace themis;
    for (auto kind : {duplicate_table::kind::node, duplicate_table::kind::phandle,
                      duplicate_table::kind::property})
    {
        const std::size_t stride = kind == duplicate_table::kind::property ? 1 : 2;
        for (std::size_t capacity = 0; capacity <= 7; ++capacity)
        {
            std::array<std::uint32_t, 9> storage;
            storage.fill(0xdeadbeef);
            std::uint64_t budget = 1024;
            duplicate_table table{std::span(storage).subspan(1, capacity), kind, {}, {}, budget};
            const auto records = capacity / stride;
            for (std::size_t i = 0; i < records; ++i)
                require(table.append(17, 23) == error::ok);
            const auto full = storage;
            // Repeated exhaustion must neither write a partial record nor advance count.
            for (int attempt = 0; attempt < 3; ++attempt)
            {
                require(table.append(31, 37) == error::insufficient_workspace);
                require(storage == full);
            }
            require(storage.front() == 0xdeadbeef && storage[capacity + 1] == 0xdeadbeef);
            if (capacity % stride)
                require(storage[capacity] == 0xdeadbeef);
            table.clear();
            require(table.append(41, 43) ==
                    (records ? error::ok : error::insufficient_workspace));
        }
    }
    require(argc == 2);
    std::ifstream input(argv[1], std::ios::binary);
    const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(input)), {});
    const auto original = bytes;
    validation_limits limits;
    validation_survey survey;
    auto budget = limits.max_work;
    require(bool(detail_access::validate(bytes, limits, validation_mode::survey, survey, {}, budget)));
    // Deliberately undersize internal survey partitions, never the immutable DTB.
    // Each append caller must propagate the defensive error without writing out of bounds.
    for (int partition = 0; partition < 3; ++partition)
    {
        auto shortened = survey;
        if (partition == 0)
            shortened.non_root_nodes = 0;
        else if (partition == 1)
            shortened.phandles = 0;
        else
            shortened.max_properties = 0;
        std::vector<std::uint32_t> storage(shortened.words() + 2, 0xdeadbeef);
        budget = limits.max_work;
        const auto result = detail_access::index(
            shortened, std::span(storage).subspan(1, shortened.words()), budget);
        require(result.status == error::insufficient_workspace);
        require(storage.front() == 0xdeadbeef && storage.back() == 0xdeadbeef);
        require(bytes == original);
    }

}
