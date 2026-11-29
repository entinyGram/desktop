#pragma once

#include "ui/text/text_entity.h"

class PeerData;
class QWidget;

namespace Entiny::Chats {

[[nodiscard]] TextWithEntities MarkMutualContact(
	not_null<PeerData*> peer,
	TextWithEntities status);
void ShowMutualContactDescription(not_null<QWidget*> parent);

} // namespace Entiny::Chats
