#include <cstring>
#include <mc/world/containers/controllers/ItemTransferAmount.h>

ItemTransferAmount::ItemTransferAmount() { std::memset(static_cast<void*>(this), 0, sizeof(ItemTransferAmount)); }

ItemTransferAmount::ItemTransferAmount(ItemTransferAmount const& other) {
    std::memcpy(static_cast<void*>(this), static_cast<void const*>(&other), sizeof(ItemTransferAmount));
}

ItemTransferAmount& ItemTransferAmount::operator=(ItemTransferAmount const& other) {
    if (this != &other) {
        std::memcpy(static_cast<void*>(this), static_cast<void const*>(&other), sizeof(ItemTransferAmount));
    }

    return *this;
}
