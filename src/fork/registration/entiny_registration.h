#pragma once

#include "base/basic_types.h"

class PeerData;

namespace Entiny::Registration {

[[nodiscard]] QString EstimateLine(not_null<PeerData*> peer);

} // namespace Entiny::Registration
