#pragma once

#include "base/basic_types.h"
#include "data/data_types.h"

#include <optional>
#include <rpl/producer.h>

class PeerData;

namespace Main {
class Session;
}

namespace Entiny::LocalPremium {

[[nodiscard]] EmojiStatusId EffectiveEmojiStatus(
	not_null<Main::Session*> session,
	EmojiStatusId cloud);
void SetEmojiStatus(
	not_null<Main::Session*> session,
	DocumentId id,
	TimeId until);

[[nodiscard]] bool CanUseFolderTags(not_null<Main::Session*> session);
[[nodiscard]] rpl::producer<bool> CanUseFolderTagsValue(
	not_null<Main::Session*> session);
[[nodiscard]] bool FolderTagsEnabled(
	not_null<Main::Session*> session,
	bool cloud);
[[nodiscard]] bool CanSendLocalEmoji(not_null<PeerData*> peer);
void EncodeLocalEmoji(
	not_null<PeerData*> peer,
	MTPVector<MTPMessageEntity> &entities);
[[nodiscard]] TextWithEntities DecodeLocalEmoji(TextWithEntities text);
void SetFolderTags(
	not_null<Main::Session*> session,
	std::optional<bool> value);

}
