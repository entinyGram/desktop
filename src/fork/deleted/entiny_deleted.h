#pragma once

#include "base/basic_types.h"
#include "data/data_msg_id.h"
#include "ui/text/text_entity.h"

#include <rpl/producer.h>

#include <vector>

class History;
class HistoryItem;

namespace Main {
class Session;
} // namespace Main

namespace Ui::Text {
class CustomEmojiHelper;
} // namespace Ui::Text

namespace Entiny::Deleted {

void Keep(std::vector<not_null<HistoryItem*>> &items);
void Remember(not_null<HistoryItem*> item);

void ArchiveBeforeLocalDelete(not_null<HistoryItem*> item);
[[nodiscard]] bool ShowsMark(not_null<const HistoryItem*> item);

[[nodiscard]] bool IsReplyDisabled(const HistoryItem *item);
[[nodiscard]] bool IsReplyDisabled(
	not_null<Main::Session*> session,
	const FullReplyTo &replyTo,
	PeerId targetPeerId = PeerId());
void StripDisabledReply(
	not_null<History*> history,
	FullReplyTo &replyTo);
[[nodiscard]] rpl::producer<FullMsgId> KeptMessageIds(
	not_null<Main::Session*> session);

[[nodiscard]] TextWithEntities TimeMark(::Ui::Text::CustomEmojiHelper &helper);

} // namespace Entiny::Deleted
