#pragma once

#include "base/basic_types.h"

class HistoryItem;
enum class HistoryReactionSource : char;

namespace Data {
struct ReactionId;
} // namespace Data

namespace Entiny::Confirm {

[[nodiscard]] bool HoldsReaction(
	not_null<HistoryItem*> item,
	const Data::ReactionId &reaction,
	HistoryReactionSource source);

} // namespace Entiny::Confirm
