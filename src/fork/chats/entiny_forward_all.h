#pragma once

#include "data/data_types.h"

#include <memory>

namespace ChatHelpers {
class Show;
} // namespace ChatHelpers

namespace Entiny::Chats {

void ForwardAll(
	std::shared_ptr<ChatHelpers::Show> show,
	not_null<PeerData*> peer,
	MsgId topicRootId);

} // namespace Entiny::Chats
