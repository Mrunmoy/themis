#include <array>
#include <themis/device_tree.hpp>
int main()
{
    std::array<std::uint8_t, 40> invalid{};
    return themis::device_tree::parse(invalid).status == themis::error::bad_magic ? 0 : 1;
}
