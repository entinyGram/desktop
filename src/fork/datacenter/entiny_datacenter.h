#pragma once

#include "base/basic_types.h"

class PeerData;

namespace Entiny::Datacenter {

[[nodiscard]] int ShownId(not_null<PeerData*> peer);

} // namespace Entiny::Datacenter
