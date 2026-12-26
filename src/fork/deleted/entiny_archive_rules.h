#pragma once

#include "base/basic_types.h"
#include "data/data_peer_id.h"

class HistoryItem;
class PeerData;
namespace Main { class Session; }
namespace Ui::Menu { struct MenuCallback; }

namespace Entiny::ArchiveRules {

[[nodiscard]] bool Allows(not_null<const HistoryItem*> item, bool edits);
[[nodiscard]] bool AllowsDeleted(
	not_null<Main::Session*> session,
	PeerId chat,
	PeerId sender);
void AddActions(PeerData *peer, const Ui::Menu::MenuCallback &add);

}
