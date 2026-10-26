#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace companion {

// Reassembles a bounded, reliable ordered response without accepting gaps,
// overlaps, changed lengths, or duplicate chunks.
class ProfileTransfer final {
public:
    static constexpr uint32_t kMaxBytes   = 9 * 1024 * 1024;
    static constexpr uint32_t kChunkBytes = 32768;

    bool append(uint32_t total, uint32_t offset, std::string_view data);

    bool isComplete() const;

    std::string const& data() const;

private:
    uint32_t    mTotal = 0;
    std::string mData;
};

} // namespace companion
