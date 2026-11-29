#pragma once

class PeerData;

namespace Ui::Menu {
struct MenuCallback;
} // namespace Ui::Menu

namespace Entiny::Chats {

void AddSilentBroadcastAction(
	PeerData *peer,
	const Ui::Menu::MenuCallback &addAction);

} // namespace Entiny::Chats
