// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
// Byte decoding and iterative token/subtree traversal adapted from ms-os fdt.cpp
// at 9ae32b8c826d7854fcff3e7eb845bcb14b21c2bb. Validation and view API are new.
#include "themis/device_tree.hpp"

#include <array>
#include <limits>

namespace themis
{
namespace
{
constexpr std::uint32_t k_begin = 1, k_close = 2, k_property = 3, k_nop = 4, k_end = 9;
constexpr std::uint32_t k_depth = 64;
std::uint32_t be32(const std::uint8_t* p) noexcept
{
    return (std::uint32_t{p[0]} << 24) | (std::uint32_t{p[1]} << 16) | (std::uint32_t{p[2]} << 8) |
           p[3];
}
std::uint64_t be64(const std::uint8_t* p) noexcept
{
    return (std::uint64_t{be32(p)} << 32) | be32(p + 4);
}
bool fits(std::size_t off, std::size_t size, std::size_t end) noexcept
{
    return off <= end && size <= end - off;
}
bool overlaps(std::uint64_t a, std::uint64_t an, std::uint64_t b, std::uint64_t bn) noexcept
{
    return an && bn && (a <= b ? b - a < an : a - b < bn);
}
std::uint64_t address_maximum(std::uint32_t cells) noexcept
{
    return cells == 0   ? std::uint64_t{0}
           : cells == 1 ? std::uint64_t{0xffffffffU}
                        : std::numeric_limits<std::uint64_t>::max();
}
bool extent_fits(std::uint64_t address, std::uint64_t size,
                 std::uint64_t maximum = std::numeric_limits<std::uint64_t>::max()) noexcept
{
    return address <= maximum && (!size || size - 1 <= maximum - address);
}
std::string_view slice(std::string_view s, std::size_t first,
                       std::size_t count = std::string_view::npos) noexcept
{
    if (first > s.size())
        return {};
    const auto remaining = s.size() - first;
    return {s.data() + first, count < remaining ? count : remaining};
}
bool name_char(char c, bool property) noexcept
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ',' ||
           c == '.' || c == '_' || c == '+' || c == '-' || (property && (c == '#' || c == '?'));
}
bool valid_name(std::string_view s, bool property) noexcept
{
    if (s.empty())
        return false;
    if (!property &&
        !((s.front() >= 'a' && s.front() <= 'z') || (s.front() >= 'A' && s.front() <= 'Z')))
        return false;
    const auto at = s.find('@');
    const auto base = property ? s : slice(s, 0, at);
    if (base.empty() || base.size() > 31)
        return false;
    if (!property && at != s.npos && (at + 1 == s.size() || s.find('@', at + 1) != s.npos))
        return false;
    for (char c : s)
        if (!name_char(c, property) && !(c == '@' && !property))
            return false;
    return true;
}
bool charge(std::uint64_t* budget, std::uint64_t count) noexcept;
result<std::string_view> terminated(std::span<const std::uint8_t> bytes, std::size_t start,
                                    std::uint64_t* budget = nullptr) noexcept
{
    if (start >= bytes.size())
        return {{}, error::truncated};
    std::size_t end = start;
    while (end < bytes.size())
    {
        if (!charge(budget, 1))
            return {{}, error::resource_limit};
        if (!bytes[end])
            break;
        ++end;
    }
    if (end == bytes.size())
        return {{}, error::malformed};
    return {{reinterpret_cast<const char*>(bytes.data() + start), end - start}, error::ok};
}
struct token
{
    std::uint32_t kind{}, offset{}, next{};
    std::string_view name{};
    std::span<const std::uint8_t> value{};
};
bool charge(std::uint64_t* budget, std::uint64_t count) noexcept
{
    if (!budget)
        return true;
    if (count > *budget)
        return false;
    *budget -= count;
    return true;
}
enum class validation_mode
{
    minimal,
    survey,
    indexed
};
struct duplicate_failure
{
    std::uint32_t offset{0xffffffffU}, phase{3};
    error status{error::ok};
    void record(std::uint32_t off, std::uint32_t stage, error value) noexcept
    {
        if (off < offset ||
            (off == offset && (stage < phase || (stage == phase && value == error::duplicate))))
            *this = {off, stage, value};
    }
    error at(std::uint32_t off, std::uint32_t stage) const noexcept
    {
        return off == offset && stage == phase ? status : error::ok;
    }
};
struct validation_survey
{
    device_tree tree{};
    std::uint32_t prefix{}, non_root_nodes{}, phandles{}, max_properties{}, properties{};
    std::uint64_t words() const noexcept
    {
        return 2ULL * non_root_nodes + 2ULL * phandles + max_properties;
    }
};
} // namespace
struct detail_access
{
    static result<device_tree> validate(std::span<const std::uint8_t>, validation_limits,
                                        validation_mode, validation_survey&,
                                        const duplicate_failure&, std::uint64_t&) noexcept;
    static result<duplicate_failure> index(const validation_survey&, std::span<std::uint32_t>,
                                           std::uint64_t&) noexcept;

    static node_view node(const device_tree& tree, std::uint32_t off) noexcept
    {
        node_view n;
        n.m_tree = tree;
        n.m_offset = off;
        return n;
    }
    static property_view prop(std::string_view name, std::span<const std::uint8_t> value) noexcept
    {
        property_view p;
        p.m_name = name;
        p.m_bytes = value;
        return p;
    }
    static result<token> read(const device_tree& tree, std::uint32_t off,
                              std::uint64_t* budget = nullptr) noexcept
    {
        if (!tree.valid())
            return {{}, error::invalid_argument};
        auto s = tree.m_bytes.subspan(tree.m_structure, tree.m_structure_size);
        if (!fits(off, 4, s.size()))
            return {{}, error::truncated};
        if (!charge(budget, 4))
            return {{}, error::resource_limit};
        token t;
        t.kind = be32(s.data() + off);
        t.offset = off;
        std::size_t pos = std::size_t{off} + 4;
        if (t.kind == k_begin)
        {
            auto name = terminated(s, pos, budget);
            if (!name)
                return {{}, name.status};
            t.name = name.value;
            pos += t.name.size() + 1;
        }
        else if (t.kind == k_property)
        {
            if (!fits(pos, 8, s.size()))
                return {{}, error::truncated};
            if (!charge(budget, 8))
                return {{}, error::resource_limit};
            const auto len = be32(s.data() + pos), nameoff = be32(s.data() + pos + 4);
            pos += 8;
            if (!fits(pos, len, s.size()))
                return {{}, error::truncated};
            auto name = terminated(tree.m_bytes.subspan(tree.m_strings, tree.m_strings_size),
                                   nameoff, budget);
            if (!name)
                return {{}, name.status};
            if (!charge(budget, len))
                return {{}, error::resource_limit};
            t.name = name.value;
            t.value = s.subspan(pos, len);
            pos += len;
        }
        else if (t.kind != k_close && t.kind != k_nop && t.kind != k_end)
            return {{}, error::malformed};
        const auto pad = (4 - pos % 4) % 4;
        if (!fits(pos, pad, s.size()))
            return {{}, error::truncated};
        if (!charge(budget, pad))
            return {{}, error::resource_limit};
        for (std::size_t i = 0; i < pad; ++i)
            if (s[pos + i])
                return {{}, error::malformed};
        pos += pad;
        t.next = static_cast<std::uint32_t>(pos);
        return {t, error::ok};
    }
    static std::uint32_t offset(const node_view& n) noexcept
    {
        return n.m_offset;
    }
    static result<std::uint32_t> after(const node_view& n) noexcept
    {
        auto t = read(n.m_tree, n.m_offset);
        if (!t)
            return {{}, t.status};
        std::uint32_t pos = t.value.next, depth = 1;
        while (pos < n.m_tree.m_structure_size)
        {
            t = read(n.m_tree, pos);
            if (!t)
                return {{}, t.status};
            pos = t.value.next;
            if (t.value.kind == k_begin)
                ++depth;
            if (t.value.kind == k_close && --depth == 0)
                return {pos, error::ok};
        }
        return {{}, error::malformed};
    }
};
const char* error_name(error e) noexcept
{
    switch (e)
    {
        case error::ok: return "ok";
        case error::invalid_argument: return "invalid_argument";
        case error::truncated: return "truncated";
        case error::bad_magic: return "bad_magic";
        case error::unsupported: return "unsupported";
        case error::malformed: return "malformed";
        case error::overflow: return "overflow";
        case error::not_found: return "not_found";
        case error::duplicate: return "duplicate";
        case error::resource_limit: return "resource_limit";
        case error::unmapped: return "unmapped";
        case error::ambiguous: return "ambiguous";
        case error::insufficient_workspace: return "insufficient_workspace";
    }
    return "unknown";
}
result<device_tree> detail_access::validate(std::span<const std::uint8_t> bytes,
                                            validation_limits limits, validation_mode mode,
                                            validation_survey& survey,
                                            const duplicate_failure& duplicate,
                                            std::uint64_t& budget) noexcept
{
    if (!limits.max_depth || limits.max_depth > k_depth || !limits.max_nodes)
        return {{}, error::invalid_argument};
    if (bytes.size() < 40)
        return {{}, error::truncated};
    if (bytes.size() > limits.max_bytes)
        return {{}, error::resource_limit};
    if (be32(bytes.data()) != 0xd00dfeed)
        return {{}, error::bad_magic};
    const auto total = be32(bytes.data() + 4), version = be32(bytes.data() + 20),
               last = be32(bytes.data() + 24);
    if (version < 17 || last > 17)
        return {{}, error::unsupported};
    if (last < 16 || last > version)
        return {{}, error::malformed};
    if (total < 40)
        return {{}, error::malformed};
    if (total > bytes.size())
        return {{}, error::truncated};
    device_tree tree;
    tree.m_bytes = bytes.first(total);
    tree.m_structure = be32(bytes.data() + 8);
    tree.m_strings = be32(bytes.data() + 12);
    tree.m_reservations = be32(bytes.data() + 16);
    tree.m_strings_size = be32(bytes.data() + 32);
    tree.m_structure_size = be32(bytes.data() + 36);
    if (tree.m_structure < 40 || tree.m_strings < 40 || tree.m_reservations < 40 ||
        tree.m_structure % 4 || tree.m_structure_size % 4 || tree.m_reservations % 8)
        return {{}, error::malformed};
    if (!fits(tree.m_structure, tree.m_structure_size, total) ||
        !fits(tree.m_strings, tree.m_strings_size, total))
        return {{}, error::truncated};
    if (overlaps(tree.m_structure, tree.m_structure_size, tree.m_strings, tree.m_strings_size))
        return {{}, error::malformed};
    if (tree.m_strings_size && bytes[tree.m_strings + tree.m_strings_size - 1] != 0)
        return {{}, error::malformed};
    survey.tree = tree;
    std::size_t pos = tree.m_reservations;
    while (true)
    {
        if (!fits(pos, 16, total))
            return {{}, error::truncated};
        if (!charge(&budget, 16))
            return {{}, error::resource_limit};
        if (overlaps(pos, 16, tree.m_structure, tree.m_structure_size) ||
            overlaps(pos, 16, tree.m_strings, tree.m_strings_size))
            return {{}, error::malformed};
        const auto addr = be64(bytes.data() + pos), size = be64(bytes.data() + pos + 8);
        if (!extent_fits(addr, size))
            return {{}, error::overflow};
        if (!addr && !size)
            break;
        for (std::size_t p = tree.m_reservations; p < pos; p += 16)
        {
            if (!charge(&budget, 16))
                return {{}, error::resource_limit};
            if (overlaps(addr, size, be64(bytes.data() + p), be64(bytes.data() + p + 8)))
                return {{}, error::malformed};
        }
        pos += 16;
    }
    std::array<std::uint32_t, k_depth> stack{};
    std::array<bool, k_depth> children{};
    std::uint32_t depth = 0, nodes = 0, off = 0;
    bool root_seen = false, closed = false, ended = false;
    while (off < tree.m_structure_size)
    {
        auto r = detail_access::read(tree, off, &budget);
        if (!r)
            return {{}, r.status};
        const auto t = r.value;
        if (t.kind == k_begin)
        {
            if (closed)
                return {{}, error::malformed};
            if (depth == limits.max_depth || nodes == limits.max_nodes)
                return {{}, error::resource_limit};
            if (!depth)
            {
                if (root_seen || !t.name.empty())
                    return {{}, error::malformed};
                root_seen = true;
            }
            else
            {
                // DTC metadata names are reserved root children, not ordinary device names.
                const bool metadata =
                    depth == 1 && (t.name == "__symbols__" || t.name == "__fixups__" ||
                                   t.name == "__local_fixups__");
                if (!valid_name(t.name, false) && !metadata)
                    return {{}, error::malformed};
                children[depth - 1] = true;
                if (mode == validation_mode::indexed && duplicate.at(off, 0) != error::ok)
                    return {{}, duplicate.at(off, 0)};
                if (mode == validation_mode::minimal)
                {
                    // Compare direct siblings already visited, without constructing an index.
                    auto begin = detail_access::read(tree, stack[depth - 1], &budget);
                    if (!begin)
                        return {{}, begin.status};
                    std::uint32_t scan = begin.value.next, nested = 0;
                    while (scan < off)
                    {
                        auto q = detail_access::read(tree, scan, &budget);
                        if (!q)
                            return {{}, q.status};
                        if (q.value.kind == k_begin)
                        {
                            if (nested == 0 && q.value.name == t.name)
                                return {{}, error::duplicate};
                            ++nested;
                        }
                        else if (q.value.kind == k_close)
                            --nested;
                        scan = q.value.next;
                    }
                }
                if (mode == validation_mode::survey)
                    ++survey.non_root_nodes;
            }
            survey.properties = 0;
            stack[depth] = off;
            children[depth] = false;
            ++depth;
            ++nodes;
        }
        else if (t.kind == k_close)
        {
            if (!depth)
                return {{}, error::malformed};
            --depth;
            if (!depth)
                closed = true;
        }
        else if (t.kind == k_property)
        {
            if (!depth || children[depth - 1] || !valid_name(t.name, true))
                return {{}, error::malformed};
            if (mode == validation_mode::indexed && duplicate.at(off, 1) != error::ok)
                return {{}, duplicate.at(off, 1)};
            if (mode == validation_mode::minimal)
            {
                auto begin = detail_access::read(tree, stack[depth - 1], &budget);
                if (!begin)
                    return {{}, begin.status};
                for (std::uint32_t scan = begin.value.next; scan < off;)
                {
                    auto q = detail_access::read(tree, scan, &budget);
                    if (!q)
                        return {{}, q.status};
                    if (q.value.kind == k_property && q.value.name == t.name)
                        return {{}, error::duplicate};
                    scan = q.value.next;
                }
            }
            if (mode == validation_mode::survey)
            {
                ++survey.properties;
                if (survey.properties > survey.max_properties)
                    survey.max_properties = survey.properties;
                if (t.name == "phandle" || t.name == "linux,phandle")
                    ++survey.phandles;
            }
            else
            {
                auto p = detail_access::prop(t.name, t.value);
                if (t.name == "compatible")
                {
                    auto count = p.string_count();
                    if (!count || !count.value)
                        return {{}, error::malformed};
                    for (std::size_t i = 0; i < t.value.size(); ++i)
                        if (!t.value[i] && (i == 0 || !t.value[i - 1]))
                            return {{}, error::malformed};
                }
                if (t.name == "model" || t.name == "status" || t.name == "device_type")
                    if (!p.string())
                        return {{}, error::malformed};
                if (t.name.front() == '#' && t.name.size() >= 6 &&
                    slice(t.name, t.name.size() - 6) == "-cells")
                    if (!p.u32())
                        return {{}, error::malformed};
                if (t.name == "phandle" || t.name == "linux,phandle")
                {
                    auto ph = p.u32();
                    if (!ph || ph.value == 0 || ph.value == 0xffffffffU)
                        return {{}, error::malformed};
                    if (mode == validation_mode::indexed && duplicate.at(off, 2) != error::ok)
                        return {{}, duplicate.at(off, 2)};
                    if (mode == validation_mode::minimal)
                    {
                        // Duplicate identifiers across nodes; both spellings on one node must
                        // agree.
                        std::uint32_t scan = 0, owner = 0;
                        while (scan < off)
                        {
                            auto q = detail_access::read(tree, scan, &budget);
                            if (!q)
                                return {{}, q.status};
                            if (q.value.kind == k_begin)
                                owner = q.value.offset;
                            if (q.value.kind == k_property &&
                                (q.value.name == "phandle" || q.value.name == "linux,phandle"))
                            {
                                auto prior = be32(q.value.value.data());
                                if (owner == stack[depth - 1] && prior != ph.value)
                                    return {{}, error::malformed};
                                if (owner != stack[depth - 1] && prior == ph.value)
                                    return {{}, error::duplicate};
                            }
                            scan = q.value.next;
                        }
                    }
                }
            }
        }
        else if (t.kind == k_end)
        {
            if (depth || !closed || !root_seen || t.next != tree.m_structure_size)
                return {{}, error::malformed};
            ended = true;
        }
        survey.prefix = t.next;
        off = t.next;
    }
    if (!ended)
        return {{}, error::malformed};
    return {tree, error::ok};
}
namespace
{
// Scratch stores uint32_t objects directly: no alignment or object-lifetime casts.
// Nodes: (parent offset, node offset); phandles: (owner offset, property offset).
class duplicate_table
{
public:
    enum class kind
    {
        node,
        property,
        phandle
    };
    duplicate_table(std::span<std::uint32_t> words, kind type,
                    std::span<const std::uint8_t> structure, std::span<const std::uint8_t> strings,
                    std::uint64_t& budget) noexcept
        : m_words(words)
        , m_kind(type)
        , m_structure(structure)
        , m_strings(strings)
        , m_budget(budget)
        , m_stride(type == kind::property ? 1U : 2U)
    {
    }
    error append(std::uint32_t first, std::uint32_t second = 0) noexcept
    {
        // Records are one or two words. Bound the count before multiplying;
        // fixed-width division avoids a software divide on Cortex-A9.
        const auto capacity = m_stride == 1 ? m_words.size() : m_words.size() / 2;
        if (m_count >= capacity)
            return error::insufficient_workspace;
        m_words[m_count * m_stride] = first;
        if (m_stride == 2)
            m_words[m_count * m_stride + 1] = second;
        ++m_count;
        return error::ok;
    }
    void clear() noexcept
    {
        m_count = 0;
    }
    bool check(duplicate_failure& failure) noexcept
    {
        for (std::size_t i = m_count / 2; i && !m_exhausted; --i)
            sift(i - 1, m_count);
        for (std::size_t n = m_count; n > 1 && !m_exhausted; --n)
        {
            swap(0, n - 1);
            sift(0, n - 1);
        }
        for (std::size_t i = 1; i < m_count && !m_exhausted; ++i)
        {
            if (compare(i - 1, i, false) != 0)
                continue;
            if (m_kind == kind::phandle && word(i - 1, 0) == word(i, 0))
                continue;
            failure.record(offset(i),
                           m_kind == kind::node       ? 0U
                           : m_kind == kind::property ? 1U
                                                      : 2U,
                           error::duplicate);
        }
        return !m_exhausted;
    }

private:
    std::span<std::uint32_t> m_words;
    kind m_kind;
    std::span<const std::uint8_t> m_structure, m_strings;
    std::uint64_t& m_budget;
    std::size_t m_stride, m_count{};
    bool m_exhausted{};
    bool spend(std::uint64_t amount) noexcept
    {
        if (!charge(&m_budget, amount))
            m_exhausted = true;
        return !m_exhausted;
    }
    std::uint32_t word(std::size_t i, std::size_t j) const noexcept
    {
        return m_words[i * m_stride + j];
    }
    std::uint32_t offset(std::size_t i) const noexcept
    {
        return word(i, m_stride - 1);
    }
    static int order(std::uint32_t a, std::uint32_t b) noexcept
    {
        return a < b ? -1 : a > b ? 1 : 0;
    }
    int compare(std::size_t a, std::size_t b, bool tie) noexcept
    {
        if (!spend(4))
            return 0;
        if (m_kind == kind::node)
            if (auto c = order(word(a, 0), word(b, 0)); c)
                return c;
        if (m_kind == kind::phandle)
        {
            auto c = order(be32(m_structure.data() + offset(a) + 12),
                           be32(m_structure.data() + offset(b) + 12));
            if (c)
                return c;
        }
        else
        {
            const auto data = m_kind == kind::node ? m_structure : m_strings;
            std::size_t x =
                m_kind == kind::node ? offset(a) + 4 : be32(m_structure.data() + offset(a) + 8);
            std::size_t y =
                m_kind == kind::node ? offset(b) + 4 : be32(m_structure.data() + offset(b) + 8);
            // Only offsets from the structurally checked prefix enter this table.
            for (;; ++x, ++y)
            {
                if (!spend(2))
                    return 0;
                if (auto c = order(data[x], data[y]); c)
                    return c;
                if (!data[x])
                    break;
            }
        }
        return tie ? order(offset(a), offset(b)) : 0;
    }
    void swap(std::size_t a, std::size_t b) noexcept
    {
        if (!spend(8 * m_stride))
            return;
        for (std::size_t j = 0; j < m_stride; ++j)
        {
            auto t = m_words[a * m_stride + j];
            m_words[a * m_stride + j] = m_words[b * m_stride + j];
            m_words[b * m_stride + j] = t;
        }
    }
    void sift(std::size_t root, std::size_t count) noexcept
    {
        while (root < count / 2 && !m_exhausted)
        {
            auto child = root * 2 + 1;
            if (child + 1 < count && compare(child, child + 1, true) < 0)
                ++child;
            if (m_exhausted || compare(root, child, true) >= 0)
                return;
            swap(root, child);
            root = child;
        }
    }
};
} // namespace
result<duplicate_failure> detail_access::index(const validation_survey& survey,
                                               std::span<std::uint32_t> workspace,
                                               std::uint64_t& budget) noexcept
{
    const auto& tree = survey.tree;
    auto structure = tree.m_bytes.subspan(tree.m_structure, tree.m_structure_size);
    auto strings = tree.m_bytes.subspan(tree.m_strings, tree.m_strings_size);
    auto node_words = std::size_t{survey.non_root_nodes} * 2;
    auto phandle_words = std::size_t{survey.phandles} * 2;
    duplicate_table nodes(workspace.first(node_words), duplicate_table::kind::node, structure,
                          strings, budget);
    duplicate_table phandles(workspace.subspan(node_words, phandle_words),
                             duplicate_table::kind::phandle, structure, strings, budget);
    duplicate_table properties(workspace.subspan(node_words + phandle_words),
                               duplicate_table::kind::property, structure, strings, budget);
    duplicate_failure failure;
    std::array<std::uint32_t, k_depth> parents{};
    std::uint32_t depth = 0, owner = 0, prior_phandle = 0;
    for (std::uint32_t off = 0; off < survey.prefix;)
    {
        auto r = read(tree, off, &budget);
        if (!r)
            return {{}, r.status};
        const auto& t = r.value;
        if (t.kind == k_begin || t.kind == k_close)
        {
            if (!properties.check(failure))
                return {{}, error::resource_limit};
            properties.clear();
            prior_phandle = 0;
            if (t.kind == k_begin)
            {
                if (depth)
                {
                    if (!charge(&budget, 8))
                        return {{}, error::resource_limit};
                    if (auto status = nodes.append(parents[depth - 1], off); status != error::ok)
                        return {{}, status};
                }
                parents[depth++] = off;
                owner = off;
            }
            else
                --depth;
        }
        else if (t.kind == k_property)
        {
            if (!charge(&budget, 4))
                return {{}, error::resource_limit};
            if (auto status = properties.append(off); status != error::ok)
                return {{}, status};
            if ((t.name == "phandle" || t.name == "linux,phandle") && t.value.size() == 4)
            {
                auto value = be32(t.value.data());
                if (value && value != 0xffffffffU)
                {
                    if (prior_phandle && prior_phandle != value)
                        failure.record(off, 2, error::malformed);
                    prior_phandle = value;
                    if (!charge(&budget, 8))
                        return {{}, error::resource_limit};
                    if (auto status = phandles.append(owner, off); status != error::ok)
                        return {{}, status};
                }
            }
        }
        off = t.next;
    }
    if (!properties.check(failure) || !nodes.check(failure) || !phandles.check(failure))
        return {{}, error::resource_limit};
    return {failure, error::ok};
}
result<device_tree> device_tree::parse(std::span<const std::uint8_t> bytes,
                                       validation_limits limits) noexcept
{
    validation_survey survey;
    auto budget = limits.max_work;
    return detail_access::validate(bytes, limits, validation_mode::minimal, survey, {}, budget);
}
result<std::size_t> device_tree::workspace_words(std::span<const std::uint8_t> bytes,
                                                 validation_limits limits) noexcept
{
    validation_survey survey;
    auto budget = limits.max_work;
    auto parsed =
        detail_access::validate(bytes, limits, validation_mode::survey, survey, {}, budget);
    if (!parsed)
        return {{}, parsed.status};
    if (survey.words() > std::numeric_limits<std::size_t>::max() / sizeof(std::uint32_t))
        return {{}, error::overflow};
    return {static_cast<std::size_t>(survey.words()), error::ok};
}
result<device_tree> device_tree::parse_with_workspace(std::span<const std::uint8_t> bytes,
                                                      std::span<std::uint32_t> workspace,
                                                      validation_limits limits) noexcept
{
    if (workspace.size() > std::numeric_limits<std::size_t>::max() / sizeof(std::uint32_t) ||
        overlaps(reinterpret_cast<std::uintptr_t>(bytes.data()), bytes.size(),
                 reinterpret_cast<std::uintptr_t>(workspace.data()), workspace.size_bytes()))
        return {{}, error::invalid_argument};
    validation_survey survey;
    auto budget = limits.max_work;
    auto parsed =
        detail_access::validate(bytes, limits, validation_mode::survey, survey, {}, budget);
    // A malformed suffix must not hide an earlier duplicate in the decoded prefix.
    if (!parsed && (!survey.prefix || parsed.status == error::resource_limit))
        return parsed;
    if (survey.words() > workspace.size())
        return {{}, error::insufficient_workspace};
    auto duplicates = detail_access::index(survey, workspace, budget);
    if (!duplicates)
        return {{}, duplicates.status};
    return detail_access::validate(bytes, limits, validation_mode::indexed, survey,
                                   duplicates.value, budget);
}
result<node_view> device_tree::root() const noexcept
{
    if (!valid())
        return {{}, error::invalid_argument};
    std::uint32_t off = 0;
    while (off < m_structure_size)
    {
        auto t = detail_access::read(*this, off);
        if (!t)
            return {{}, t.status};
        if (t.value.kind == k_begin)
            return {detail_access::node(*this, off), error::ok};
        off = t.value.next;
    }
    return {{}, error::malformed};
}
std::string_view node_view::name() const noexcept
{
    auto t = detail_access::read(m_tree, m_offset);
    return t ? t.value.name : std::string_view{};
}
std::string_view node_view::base_name() const noexcept
{
    auto n = name();
    return slice(n, 0, n.find('@'));
}
std::string_view node_view::unit_address() const noexcept
{
    auto n = name();
    const auto at = n.find('@');
    return at == n.npos ? std::string_view{} : slice(n, at + 1);
}
result<node_view> node_view::first_child() const noexcept
{
    auto t = detail_access::read(m_tree, m_offset);
    if (!t)
        return {{}, t.status};
    for (auto off = t.value.next; off < m_tree.m_structure_size;)
    {
        t = detail_access::read(m_tree, off);
        if (!t)
            return {{}, t.status};
        if (t.value.kind == k_begin)
            return {detail_access::node(m_tree, off), error::ok};
        if (t.value.kind == k_close)
            break;
        off = t.value.next;
    }
    return {{}, error::not_found};
}
result<node_view> node_view::next_sibling() const noexcept
{
    auto after = detail_access::after(*this);
    if (!after)
        return {{}, after.status};
    for (auto off = after.value; off < m_tree.m_structure_size;)
    {
        auto t = detail_access::read(m_tree, off);
        if (!t)
            return {{}, t.status};
        if (t.value.kind == k_begin)
            return {detail_access::node(m_tree, off), error::ok};
        if (t.value.kind != k_nop)
            break;
        off = t.value.next;
    }
    return {{}, error::not_found};
}
result<node_view> node_view::next_node() const noexcept
{
    auto begin = detail_access::read(m_tree, m_offset);
    if (!begin)
        return {{}, begin.status};
    for (auto off = begin.value.next; off < m_tree.m_structure_size;)
    {
        auto t = detail_access::read(m_tree, off);
        if (!t)
            return {{}, t.status};
        if (t.value.kind == k_begin)
            return {detail_access::node(m_tree, off), error::ok};
        off = t.value.next;
    }
    return {{}, error::not_found};
}
result<node_view> node_view::parent() const noexcept
{
    if (!valid())
        return {{}, error::invalid_argument};
    // Last enclosing begin, found by a forward scan; fixed bounded traversal stack.
    std::array<std::uint32_t, k_depth> stack{};
    std::uint32_t depth = 0;
    for (std::uint32_t off = 0; off <= m_offset;)
    {
        auto t = detail_access::read(m_tree, off);
        if (!t)
            return {{}, t.status};
        if (off == m_offset)
            return depth
                       ? result<node_view>{detail_access::node(m_tree, stack[depth - 1]), error::ok}
                       : result<node_view>{{}, error::not_found};
        if (t.value.kind == k_begin)
            stack[depth++] = off;
        else if (t.value.kind == k_close)
            --depth;
        off = t.value.next;
    }
    return {{}, error::not_found};
}
result<property_view> node_view::property_at(std::size_t index) const noexcept
{
    auto begin = detail_access::read(m_tree, m_offset);
    if (!begin)
        return {{}, begin.status};
    for (auto off = begin.value.next; off < m_tree.m_structure_size;)
    {
        auto t = detail_access::read(m_tree, off);
        if (!t)
            return {{}, t.status};
        if (t.value.kind == k_property)
        {
            if (!index)
                return {detail_access::prop(t.value.name, t.value.value), error::ok};
            --index;
        }
        else if (t.value.kind != k_nop)
            break;
        off = t.value.next;
    }
    return {{}, error::not_found};
}
result<property_view> node_view::property(std::string_view wanted) const noexcept
{
    auto begin = detail_access::read(m_tree, m_offset);
    if (!begin)
        return {{}, begin.status};
    for (auto off = begin.value.next; off < m_tree.m_structure_size;)
    {
        auto t = detail_access::read(m_tree, off);
        if (!t)
            return {{}, t.status};
        if (t.value.kind == k_property)
        {
            if (t.value.name == wanted)
                return {detail_access::prop(t.value.name, t.value.value), error::ok};
        }
        else if (t.value.kind != k_nop)
            break;
        off = t.value.next;
    }
    return {{}, error::not_found};
}
result<node_view> device_tree::find(std::string_view path) const noexcept
{
    if (path.empty() || path[0] != '/')
        return {{}, error::invalid_argument};
    auto current = root();
    if (!current || path == "/")
        return current;
    std::size_t start = 1;
    while (start < path.size())
    {
        auto end = path.find('/', start);
        if (end == path.npos)
            end = path.size();
        auto component = slice(path, start, end - start);
        if (component.empty())
            return {{}, error::invalid_argument};
        result<node_view> found{{}, error::not_found};
        for (auto child = current.value.first_child(); child; child = child.value.next_sibling())
        {
            const bool match = component.find('@') == component.npos
                                   ? child.value.base_name() == component
                                   : child.value.name() == component;
            if (match)
            {
                if (found)
                    return {{}, error::ambiguous};
                found = child;
            }
        }
        if (!found)
            return found;
        current = found;
        if (end == path.size())
            return current;
        start = end + 1;
        if (start == path.size())
            return {{}, error::invalid_argument};
    }
    return {{}, error::invalid_argument};
}
result<node_view> device_tree::alias(std::string_view name) const noexcept
{
    if (name.empty() || name.find('/') != name.npos)
        return {{}, error::invalid_argument};
    auto aliases = find("/aliases");
    if (!aliases)
        return aliases;
    auto p = aliases.value.property(name);
    if (!p)
        return {{}, p.status};
    auto s = p.value.string();
    if (!s)
        return {{}, s.status};
    return find(s.value);
}
result<node_view> device_tree::resolve_phandle(std::uint32_t value) const noexcept
{
    if (!value || value == 0xffffffffU)
        return {{}, error::invalid_argument};
    auto n = root();
    if (!n)
        return n;
    for (; n; n = n.value.next_node())
    {
        auto p = n.value.property("phandle");
        if (!p)
            p = n.value.property("linux,phandle");
        if (p && p.value.u32().value == value)
            return n;
    }
    return {{}, error::not_found};
}
result<node_view> device_tree::find_compatible(std::string_view value,
                                               std::size_t index) const noexcept
{
    auto n = root();
    if (!n)
        return n;
    for (; n; n = n.value.next_node())
    {
        auto match = n.value.compatible(value);
        if (!match)
            return {{}, match.status};
        if (match.value)
        {
            if (!index)
                return n;
            --index;
        }
    }
    return {{}, error::not_found};
}
result<register_region> device_tree::reservation(std::size_t index) const noexcept
{
    if (!valid())
        return {{}, error::invalid_argument};
    for (std::size_t off = m_reservations; fits(off, 16, m_bytes.size()); off += 16)
    {
        register_region r{be64(m_bytes.data() + off), be64(m_bytes.data() + off + 8)};
        if (!r.address && !r.size)
            break;
        if (!index)
            return {r, error::ok};
        --index;
    }
    return {{}, error::not_found};
}
std::uint32_t device_tree::boot_cpu_id() const noexcept
{
    return valid() ? be32(m_bytes.data() + 28) : 0;
}
result<bool> property_view::boolean() const noexcept
{
    if (!valid())
        return {{}, error::invalid_argument};
    return m_bytes.empty() ? result<bool>{true, error::ok} : result<bool>{{}, error::malformed};
}
result<std::size_t> property_view::cell_count() const noexcept
{
    if (!valid())
        return {{}, error::invalid_argument};
    if (m_bytes.size() % 4)
        return {{}, error::malformed};
    return {m_bytes.size() / 4, error::ok};
}
result<std::uint32_t> property_view::cell(std::size_t index) const noexcept
{
    auto count = cell_count();
    if (!count)
        return {{}, count.status};
    if (index >= count.value)
        return {{}, error::not_found};
    return {be32(m_bytes.data() + index * 4), error::ok};
}
result<std::uint32_t> property_view::u32() const noexcept
{
    if (!valid())
        return {{}, error::invalid_argument};
    if (m_bytes.size() != 4)
        return {{}, error::malformed};
    return {be32(m_bytes.data()), error::ok};
}
result<std::uint64_t> property_view::u64() const noexcept
{
    if (!valid())
        return {{}, error::invalid_argument};
    if (m_bytes.size() != 8)
        return {{}, error::malformed};
    return {be64(m_bytes.data()), error::ok};
}
result<std::size_t> property_view::string_count() const noexcept
{
    if (!valid())
        return {{}, error::invalid_argument};
    if (m_bytes.empty() || m_bytes.back() != 0)
        return {{}, error::malformed};
    std::size_t count = 0;
    for (auto c : m_bytes)
    {
        if (!c)
            ++count;
        else if (c < 32 || c > 126)
            return {{}, error::malformed};
    }
    return {count, error::ok};
}
result<std::string_view> property_view::string_at(std::size_t index) const noexcept
{
    auto count = string_count();
    if (!count)
        return {{}, count.status};
    if (index >= count.value)
        return {{}, error::not_found};
    std::size_t off = 0;
    while (index)
    {
        while (m_bytes[off])
            ++off;
        ++off;
        --index;
    }
    return terminated(m_bytes, off);
}
result<std::string_view> property_view::string() const noexcept
{
    auto count = string_count();
    if (!count)
        return {{}, count.status};
    if (count.value != 1)
        return {{}, error::malformed};
    return string_at(0);
}
result<bool> property_view::contains_string(std::string_view wanted) const noexcept
{
    auto count = string_count();
    if (!count)
        return {{}, count.status};
    std::size_t off = 0;
    for (std::size_t i = 0; i < count.value; ++i)
    {
        auto s = terminated(m_bytes, off);
        if (s.value == wanted)
            return {true, error::ok};
        off += s.value.size() + 1;
    }
    return {false, error::ok};
}
result<bool> node_view::compatible(std::string_view value) const noexcept
{
    auto p = property("compatible");
    if (!p)
        return {false, p.status == error::not_found ? error::ok : p.status};
    return p.value.contains_string(value);
}
result<bool> node_view::available() const noexcept
{
    auto p = property("status");
    if (!p)
        return {p.status == error::not_found, p.status == error::not_found ? error::ok : p.status};
    auto s = p.value.string();
    if (!s)
        return {{}, s.status};
    if (s.value == "okay" || s.value == "ok")
        return {true, error::ok};
    if (s.value == "disabled" || s.value == "reserved" || s.value == "fail" ||
        slice(s.value, 0, 5) == "fail-")
        return {false, error::ok};
    return {{}, error::unsupported};
}
namespace
{
result<std::uint32_t> count_property(const node_view& n, std::string_view name,
                                     std::uint32_t fallback) noexcept
{
    auto p = n.property(name);
    if (!p)
        return {fallback, p.status == error::not_found ? error::ok : p.status};
    return p.value.u32();
}
result<std::uint64_t> number(const property_view& p, std::size_t start,
                             std::uint32_t cells) noexcept
{
    if (cells > 2)
        return {{}, error::unsupported};
    std::uint64_t value = 0;
    for (std::uint32_t i = 0; i < cells; ++i)
    {
        auto c = p.cell(start + i);
        if (!c)
            return {{}, c.status};
        value = (value << 32) | c.value;
    }
    return {value, error::ok};
}
} // namespace
result<std::uint32_t> node_view::address_cells() const noexcept
{
    return count_property(*this, "#address-cells", 2);
}
result<std::uint32_t> node_view::size_cells() const noexcept
{
    return count_property(*this, "#size-cells", 1);
}
result<register_region> node_view::reg(std::size_t index) const noexcept
{
    auto par = parent();
    if (!par)
        return {{}, par.status};
    auto a = par.value.address_cells(), s = par.value.size_cells();
    if (!a || !s)
        return {{}, error::malformed};
    if (a.value > 2 || s.value > 2)
        return {{}, error::unsupported};
    const std::size_t width = a.value + s.value;
    if (!width)
        return {{}, error::malformed};
    auto p = property("reg");
    if (!p)
        return {{}, p.status};
    auto count = p.value.cell_count();
    if (!count || count.value % width)
        return {{}, error::malformed};
    if (index >= count.value / width)
        return {{}, error::not_found};
    auto addr = number(p.value, index * width, a.value),
         size = number(p.value, index * width + a.value, s.value);
    if (!addr || !size)
        return {{}, error::malformed};
    if (!extent_fits(addr.value, size.value, address_maximum(a.value)))
        return {{}, error::overflow};
    return {{addr.value, size.value}, error::ok};
}
result<register_region> node_view::translated_reg(std::size_t index) const noexcept
{
    auto r = reg(index);
    if (!r)
        return r;
    auto bus = parent();
    while (bus)
    {
        auto up = bus.value.parent();
        if (!up)
        {
            if (up.status == error::not_found)
            {
                auto cells = bus.value.address_cells();
                if (!cells)
                    return {{}, cells.status};
                if (cells.value > 2)
                    return {{}, error::unsupported};
                if (!extent_fits(r.value.address, r.value.size, address_maximum(cells.value)))
                    return {{}, error::overflow};
                return r;
            }
            return {{}, up.status};
        }
        auto simple = bus.value.compatible("simple-bus");
        if (!simple || !simple.value)
            return {{}, error::unsupported};
        auto a = bus.value.address_cells(), p = up.value.address_cells(),
             s = bus.value.size_cells();
        if (!a || !p || !s)
            return {{}, error::malformed};
        if (a.value > 2 || p.value > 2 || s.value > 2)
            return {{}, error::unsupported};
        auto ranges = bus.value.property("ranges");
        if (!ranges)
            return {{}, ranges.status == error::not_found ? error::unmapped : ranges.status};
        auto count = ranges.value.cell_count();
        if (!count)
            return {{}, count.status};
        if (!count.value)
        {
            if (!extent_fits(r.value.address, r.value.size, address_maximum(p.value)))
                return {{}, error::overflow};
            bus = up;
            continue;
        }
        const std::size_t width = a.value + p.value + s.value;
        if (!width || !s.value || count.value % width)
            return {{}, error::malformed};
        bool matched = false;
        register_region translated{};
        for (std::size_t off = 0; off < count.value; off += width)
        {
            const auto child = number(ranges.value, off, a.value),
                       host = number(ranges.value, off + a.value, p.value),
                       size = number(ranges.value, off + a.value + p.value, s.value);
            if (!child || !host || !size)
                return {{}, error::malformed};
            if (!extent_fits(child.value, size.value, address_maximum(a.value)) ||
                !extent_fits(host.value, size.value, address_maximum(p.value)))
                return {{}, error::overflow};
            if (r.value.address >= child.value && r.value.address - child.value < size.value &&
                r.value.size <= size.value - (r.value.address - child.value))
            {
                if (matched)
                    return {{}, error::ambiguous};
                matched = true;
                translated = {host.value + (r.value.address - child.value), r.value.size};
                if (!extent_fits(translated.address, translated.size, address_maximum(p.value)))
                    return {{}, error::overflow};
            }
        }
        if (!matched)
            return {{}, error::unmapped};
        r.value = translated;
        bus = up;
    }
    return r;
}
result<provider_reference> node_view::reference(std::string_view prop_name,
                                                std::string_view cells_name,
                                                std::size_t index) const noexcept
{
    if (cells_name.empty())
        return {{}, error::invalid_argument};
    auto p = property(prop_name);
    if (!p)
        return {{}, p.status};
    auto count = p.value.cell_count();
    if (!count)
        return {{}, count.status};
    result<provider_reference> selected{{}, error::not_found};
    std::size_t item = 0;
    for (std::size_t off = 0; off < count.value;)
    {
        auto provider = m_tree.resolve_phandle(p.value.cell(off).value);
        if (!provider)
            return {{}, error::malformed};
        auto cp = provider.value.property(cells_name);
        if (!cp)
            return {{}, error::malformed};
        auto cells = cp.value.u32();
        if (!cells || cells.value > count.value - off - 1)
            return {{}, error::malformed};
        if (item == index)
            selected = {{provider.value,
                         detail_access::prop(
                             p.value.name(),
                             p.value.bytes().subspan((off + 1) * 4, std::size_t{cells.value} * 4))},
                        error::ok};
        off += 1 + cells.value;
        ++item;
    }
    return selected;
}
result<provider_reference> node_view::clock(std::size_t index) const noexcept
{
    return reference("clocks", "#clock-cells", index);
}
result<provider_reference> node_view::gpio(std::string_view property_name,
                                           std::size_t index) const noexcept
{
    return reference(property_name, "#gpio-cells", index);
}
result<provider_reference> node_view::dma(std::size_t index) const noexcept
{
    return reference("dmas", "#dma-cells", index);
}
result<provider_reference> node_view::interrupt(std::size_t index) const noexcept
{
    auto extended = property("interrupts-extended");
    if (extended)
    {
        auto ref = reference("interrupts-extended", "#interrupt-cells", index);
        if (!ref)
            return ref;
        if (ref.value.provider.property("interrupt-map"))
            return {{}, error::unsupported};
        auto controller = ref.value.provider.property("interrupt-controller");
        if (!controller || ref.value.arguments.bytes().empty())
            return {{}, error::malformed};
        if (!controller.value.boolean())
            return {{}, error::malformed};
        return ref;
    }
    if (extended.status != error::not_found)
        return {{}, extended.status};
    auto ints = property("interrupts");
    if (!ints)
        return {{}, ints.status};
    result<node_view> provider{{}, error::not_found};
    auto current = *this;
    auto checkpoint = current;
    std::uint64_t power = 1, distance = 0;
    // DTSpec v0.4 §2.4: each edge is explicit interrupt-parent or structural
    // parent. Follow intermediate nodes until the first interrupt domain.
    // Brent cycle detection is allocation-free and bounded by the node count.
    while (true)
    {
        auto explicit_parent = current.property("interrupt-parent");
        if (explicit_parent)
        {
            auto id = explicit_parent.value.u32();
            if (!id)
                return {{}, error::malformed};
            provider = m_tree.resolve_phandle(id.value);
        }
        else if (explicit_parent.status == error::not_found)
            provider = current.parent();
        else
            return {{}, explicit_parent.status};
        if (!provider)
            return {{}, error::malformed};
        current = provider.value;
        ++distance;
        if (current.m_offset == checkpoint.m_offset)
            return {{}, error::malformed};
        if (current.property("#interrupt-cells"))
            break;
        if (current.property("interrupt-controller") || current.property("interrupt-map"))
            return {{}, error::malformed};
        if (distance == power)
        {
            checkpoint = current;
            power *= 2;
            distance = 0;
        }
    }
    if (provider.value.property("interrupt-map"))
        return {{}, error::unsupported};
    auto controller = provider.value.property("interrupt-controller");
    if (!controller)
        return {{}, error::malformed};
    if (!controller.value.boolean())
        return {{}, error::malformed};
    auto cp = provider.value.property("#interrupt-cells");
    if (!cp)
        return {{}, error::malformed};
    auto cells = cp.value.u32();
    auto count = ints.value.cell_count();
    if (!cells || !cells.value || !count || count.value % cells.value)
        return {{}, error::malformed};
    if (index >= count.value / cells.value)
        return {{}, error::not_found};
    return {{provider.value, detail_access::prop("interrupts", ints.value.bytes().subspan(
                                                                   index * cells.value * 4,
                                                                   std::size_t{cells.value} * 4))},
            error::ok};
}
} // namespace themis
