#pragma once

#include "base/basic_types.h"

class HistoryItem;
class History;
struct MsgId;

namespace Main {
class Session;
} // namespace Main

namespace Ui {
class PopupMenu;
} // namespace Ui

namespace Window {
class SessionController;
} // namespace Window

namespace Entiny::MessageDetails {

void WatchObservedReads(not_null<Main::Session*> session);
void ForgetObservedReads(not_null<const History*> history);
void RecordObservedRead(not_null<History*> history, MsgId until);

void Show(
	not_null<::Window::SessionController*> controller,
	not_null<HistoryItem*> item);
void AddAction(
	not_null<::Ui::PopupMenu*> menu,
	not_null<::Window::SessionController*> controller,
	HistoryItem *item);

} // namespace Entiny::MessageDetails
