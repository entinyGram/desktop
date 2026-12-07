#pragma once

#include "base/basic_types.h"

class PeerData;
struct MsgId;
namespace Dialogs {
class Key;
}

namespace Main {
class Session;
} // namespace Main

namespace Window {
class SessionController;
} // namespace Window

namespace Ui::Menu {
struct MenuCallback;
} // namespace Ui::Menu

namespace Entiny::TypingSpoof {

[[nodiscard]] bool ActiveFor(not_null<PeerData*> peer, MsgId top);
void Stop(not_null<Main::Session*> session);
void AddAction(
	not_null<Window::SessionController*> controller,
	Dialogs::Key target,
	const Ui::Menu::MenuCallback &add);

} // namespace Entiny::TypingSpoof
