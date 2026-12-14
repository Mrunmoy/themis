// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
#include "themis/device_tree.hpp"

#include <fstream>
#include <iostream>
#include <vector>
int main(int argc, char** argv)
{
    if (argc != 2 && argc != 3)
    {
        std::cerr << "usage: themis-inspect DTB [--validate]\n";
        return 2;
    }
    if (argc == 3 && std::string_view{argv[2]} != "--validate")
        return 2;
    std::ifstream in(argv[1], std::ios::binary | std::ios::ate);
    if (!in)
    {
        std::cerr << "cannot open input\n";
        return 2;
    }
    auto size = in.tellg();
    if (size < 0 || size > 16 * 1024 * 1024)
    {
        std::cerr << "input size limit\n";
        return 2;
    }
    std::vector<std::uint8_t> data(static_cast<std::size_t>(size));
    in.seekg(0);
    if (!in.read(reinterpret_cast<char*>(data.data()), size))
    {
        std::cerr << "input read failed\n";
        return 2;
    }
    auto tree = themis::device_tree::parse(data);
    if (!tree)
    {
        std::cerr << themis::error_name(tree.status) << '\n';
        return 1;
    }
    if (argc == 3)
    {
        std::cout << "valid " << tree.value.bytes().size() << " bytes\n";
        return 0;
    }
    for (auto node = tree.value.root(); node; node = node.value.next_node())
    {
        std::size_t depth = 0;
        for (auto p = node.value.parent(); p; p = p.value.parent())
            ++depth;
        std::cout << std::string(depth * 2, ' ')
                  << (node.value.name().empty() ? "/" : node.value.name()) << '\n';
        for (std::size_t i = 0;; ++i)
        {
            auto prop = node.value.property_at(i);
            if (!prop)
                break;
            std::cout << std::string(depth * 2 + 2, ' ') << prop.value.name() << " ["
                      << prop.value.bytes().size() << " bytes]";
            auto string = prop.value.string();
            if (string)
                std::cout << " = \"" << string.value << '"';
            std::cout << '\n';
        }
    }
}
