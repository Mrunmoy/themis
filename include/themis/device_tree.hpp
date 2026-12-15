// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
#pragma once
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace themis
{
enum class error : std::uint8_t
{
    ok,
    invalid_argument,
    truncated,
    bad_magic,
    unsupported,
    malformed,
    overflow,
    not_found,
    duplicate,
    resource_limit,
    unmapped,
    ambiguous,
    insufficient_workspace
};
const char* error_name(error value) noexcept;
template <class T>
struct result
{
    T value{};
    error status{error::invalid_argument};
    explicit operator bool() const noexcept
    {
        return status == error::ok;
    }
};
struct validation_limits
{
    std::size_t max_bytes{16U * 1024U * 1024U};
    std::uint32_t max_nodes{4096};
    std::uint32_t max_depth{64};
    std::uint64_t max_work{64U * 1024U * 1024U};
};
class node_view;
class property_view;
struct register_region
{
    std::uint64_t address{}, size{};
};
struct provider_reference;
/// Validated zero-copy DTB view. All backing bytes must remain alive and immutable.
/// Copying a view never copies or owns the blob; concurrent read-only queries are safe.
class device_tree
{
public:
    static result<device_tree> parse(std::span<const std::uint8_t> bytes,
                                     validation_limits limits = {}) noexcept;
    /// Required uint32_t elements; structural sizing is not full validation.
    static result<std::size_t> workspace_words(std::span<const std::uint8_t> bytes,
                                               validation_limits limits = {}) noexcept;
    /// Scratch is temporary, writable, and disjoint from bytes; never retained.
    static result<device_tree> parse_with_workspace(std::span<const std::uint8_t> bytes,
                                                    std::span<std::uint32_t> workspace,
                                                    validation_limits limits = {}) noexcept;
    [[nodiscard]] bool valid() const noexcept
    {
        return !m_bytes.empty();
    }
    [[nodiscard]] std::span<const std::uint8_t> bytes() const noexcept
    {
        return m_bytes;
    }
    [[nodiscard]] result<node_view> root() const noexcept;
    [[nodiscard]] result<node_view> find(std::string_view absolute_path) const noexcept;
    [[nodiscard]] result<node_view> alias(std::string_view name) const noexcept;
    [[nodiscard]] result<node_view> resolve_phandle(std::uint32_t value) const noexcept;
    [[nodiscard]] result<node_view> find_compatible(std::string_view compatible,
                                                    std::size_t index = 0) const noexcept;
    [[nodiscard]] result<register_region> reservation(std::size_t index) const noexcept;
    [[nodiscard]] std::uint32_t boot_cpu_id() const noexcept;

private:
    std::span<const std::uint8_t> m_bytes{};
    std::uint32_t m_structure{}, m_structure_size{}, m_strings{}, m_strings_size{},
        m_reservations{};
    friend class node_view;
    friend struct detail_access;
};
/// Borrowed property name/payload. Typed decoders return explicit shape errors.
class property_view
{
public:
    [[nodiscard]] bool valid() const noexcept
    {
        return !m_name.empty();
    }
    [[nodiscard]] std::string_view name() const noexcept
    {
        return m_name;
    }
    [[nodiscard]] std::span<const std::uint8_t> bytes() const noexcept
    {
        return m_bytes;
    }
    [[nodiscard]] result<bool> boolean() const noexcept;
    [[nodiscard]] result<std::uint32_t> u32() const noexcept;
    [[nodiscard]] result<std::uint64_t> u64() const noexcept;
    [[nodiscard]] result<std::size_t> cell_count() const noexcept;
    [[nodiscard]] result<std::uint32_t> cell(std::size_t index) const noexcept;
    [[nodiscard]] result<std::string_view> string() const noexcept;
    [[nodiscard]] result<std::size_t> string_count() const noexcept;
    [[nodiscard]] result<std::string_view> string_at(std::size_t index) const noexcept;
    [[nodiscard]] result<bool> contains_string(std::string_view value) const noexcept;

private:
    std::string_view m_name{};
    std::span<const std::uint8_t> m_bytes{};
    friend class node_view;
    friend struct detail_access;
};
/// Borrowed node with independent tree metadata; see docs/api.md for query costs.
class node_view
{
public:
    [[nodiscard]] bool valid() const noexcept
    {
        return m_tree.valid();
    }
    [[nodiscard]] std::string_view name() const noexcept;
    [[nodiscard]] std::string_view base_name() const noexcept;
    [[nodiscard]] std::string_view unit_address() const noexcept;
    [[nodiscard]] result<node_view> parent() const noexcept;
    [[nodiscard]] result<node_view> first_child() const noexcept;
    [[nodiscard]] result<node_view> next_sibling() const noexcept;
    [[nodiscard]] result<node_view> next_node() const noexcept;
    [[nodiscard]] result<property_view> property(std::string_view name) const noexcept;
    [[nodiscard]] result<property_view> property_at(std::size_t index) const noexcept;
    [[nodiscard]] result<bool> compatible(std::string_view value) const noexcept;
    [[nodiscard]] result<bool> available() const noexcept;
    [[nodiscard]] result<std::uint32_t> address_cells() const noexcept;
    [[nodiscard]] result<std::uint32_t> size_cells() const noexcept;
    [[nodiscard]] result<register_region> reg(std::size_t index = 0) const noexcept;
    [[nodiscard]] result<register_region> translated_reg(std::size_t index = 0) const noexcept;
    [[nodiscard]] result<provider_reference> reference(std::string_view property_name,
                                                       std::string_view cells_name,
                                                       std::size_t index = 0) const noexcept;
    [[nodiscard]] result<provider_reference> clock(std::size_t index = 0) const noexcept;
    [[nodiscard]] result<provider_reference> gpio(std::string_view property_name = "gpios",
                                                  std::size_t index = 0) const noexcept;
    [[nodiscard]] result<provider_reference> dma(std::size_t index = 0) const noexcept;
    [[nodiscard]] result<provider_reference> interrupt(std::size_t index = 0) const noexcept;

private:
    device_tree m_tree{};
    std::uint32_t m_offset{};
    friend class device_tree;
    friend struct detail_access;
};
struct provider_reference
{
    node_view provider{};
    property_view arguments{}; // Borrowed, opaque provider-specific 32-bit cells.
};
} // namespace themis
