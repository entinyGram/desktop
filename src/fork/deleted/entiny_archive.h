#pragma once

#include "base/basic_types.h"

class HistoryItem;

namespace Ui {
class GenericBox;
}
class PeerData;

namespace Window {
class SessionController;
} // namespace Window

namespace Ui::Menu {
struct MenuCallback;
} // namespace Ui::Menu

namespace Entiny::Archive {

void Add(not_null<HistoryItem*> item);
void CaptureRemovedChat(not_null<PeerData*> peer);
void ForgetRemovedChat(not_null<PeerData*> peer);
void RemovedChatsBox(
	not_null<::Ui::GenericBox*> box,
	not_null<::Window::SessionController*> controller);

void AddAction(
	not_null<::Window::SessionController*> controller,
	PeerData *peer,
	const ::Ui::Menu::MenuCallback &addAction);

} // namespace Entiny::Archive
