#include "companion/profile/ProfileTransfer.h"

namespace companion {

bool ProfileTransfer::append(uint32_t total, uint32_t offset, std::string_view data) {
    if (total == 0 || total > kMaxBytes || data.empty() || data.size() > kChunkBytes || offset != mData.size()
        || offset > total || data.size() > total - offset || (mTotal != 0 && mTotal != total)) {
        return false;
    }

    mTotal = total;

    mData.append(data);
    return true;
}

bool ProfileTransfer::isComplete() const { return mTotal != 0 && mData.size() == mTotal; }

std::string const& ProfileTransfer::data() const { return mData; }

} // namespace companion
