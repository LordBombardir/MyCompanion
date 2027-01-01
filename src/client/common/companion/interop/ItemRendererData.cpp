#include <mc/client/gui/screens/ItemRendererData.h>

#include <limits>

// TODO: Request an SDK default constructor for ItemRendererData.
// Match the defaults initialized by the client before setItemRendererBindings.
ItemRendererData::ItemRendererData()
: itemIdAux{-1},
  isEmptyStack{},
  chargedItem{-1},
  itemCustomColor{std::numeric_limits<unsigned int>::max()},
  itemPickupTime{},
  showItemPickup{},
  armorTrimMaterial{},
  bannerPatterns{},
  bannerColors{},
  bannerType{-1},
  decoratedPotSherds{},
  serializedActorPose{-1},
  shieldIsActive{},
  shieldBaseColor{-1},
  shieldBaseColorHovered{-1},
  itemLoadstoneTrackingHandle{},
  showBundleOpenFront{},
  showBundleOpenBack{} {}
