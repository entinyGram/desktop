#pragma once

#include "base/basic_types.h"
#include "ui/chat/attach/attach_prepare.h"

#include <optional>

class DocumentData;
class PeerData;

namespace Entiny::Restrictions {

[[nodiscard]] bool CanSendGifAsVideo(not_null<PeerData*> peer);
[[nodiscard]] std::optional<Ui::PreparedList> PrepareGifAsVideo(
	not_null<PeerData*> peer,
	not_null<DocumentData*> document,
	const TextWithTags &caption);

}
