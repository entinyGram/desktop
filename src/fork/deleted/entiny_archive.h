#pragma once

#include "base/basic_types.h"

class HistoryItem;
struct FullMsgId;

namespace Main {
class Session;
} // namespace Main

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
[[nodiscard]] int RetentionDays();
void SetRetentionDays(int days);
void ObserveServerTime(TimeId now);
void WatchRecent(not_null<Main::Session*> session);
void ForgetRecent(not_null<PeerData*> peer);
void Remember(not_null<HistoryItem*> item);
void Forget(not_null<HistoryItem*> item);
void Recover(not_null<Main::Session*> session, FullMsgId id);
void CaptureRemovedChat(not_null<PeerData*> peer);
void ForgetRemovedChat(not_null<PeerData*> peer);
void RemovedChatsBox(
	not_null<::Ui::GenericBox*> box,
	not_null<::Window::SessionController*> controller);

void ExportJson(not_null<Window::SessionController*> controller);
void GlobalSearchBox(
	not_null<Ui::GenericBox*> box,
	not_null<Window::SessionController*> controller);

void AddAction(
	not_null<::Window::SessionController*> controller,
	PeerData *peer,
	const ::Ui::Menu::MenuCallback &addAction);

} // namespace Entiny::Archive
