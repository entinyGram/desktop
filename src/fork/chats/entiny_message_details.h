#pragma once

#include "base/basic_types.h"

class HistoryItem;

namespace Ui {
class PopupMenu;
} // namespace Ui

namespace Window {
class SessionController;
} // namespace Window

namespace Entiny::MessageDetails {

void Show(
	not_null<::Window::SessionController*> controller,
	not_null<HistoryItem*> item);
void AddAction(
	not_null<::Ui::PopupMenu*> menu,
	not_null<::Window::SessionController*> controller,
	HistoryItem *item);

} // namespace Entiny::MessageDetails
