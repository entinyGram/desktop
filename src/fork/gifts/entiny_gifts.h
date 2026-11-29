#pragma once

#include "base/basic_types.h"

class HistoryItem;

namespace Entiny::Gifts {

[[nodiscard]] bool HidesServiceMessage(not_null<const HistoryItem*> item);

} // namespace Entiny::Gifts
