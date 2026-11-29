#pragma once

#include "data/data_msg_id.h"

#include <rpl/producer.h>

class PeerData;

namespace Main {
class Session;
} // namespace Main

namespace HistoryView {
class Element;
} // namespace HistoryView

namespace Entiny::Chats {

[[nodiscard]] FullMsgId PinnedReturnId(
	HistoryView::Element *bottom,
	bool atBottom,
	bool hasReturn);

[[nodiscard]] bool PinnedBarHidden(not_null<PeerData*> peer);
void SetPinnedBarHidden(not_null<PeerData*> peer, bool hidden);
[[nodiscard]] rpl::producer<> PinnedBarHiddenChanges(not_null<Main::Session*> session);

} // namespace Entiny::Chats
