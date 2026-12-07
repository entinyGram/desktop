#pragma once

#include "base/basic_types.h"

class HistoryItem;

namespace Ui {
class PopupMenu;
} // namespace Ui

namespace Window {
class SessionController;
} // namespace Window

namespace Entiny::LocalHide {

[[nodiscard]] bool IsFromUserInGroup(not_null<const HistoryItem*> item);
[[nodiscard]] bool IsBlockedInGroup(not_null<const HistoryItem*> item);
[[nodiscard]] bool IsHidden(not_null<const HistoryItem*> item);

void AddAction(
	not_null<Ui::PopupMenu*> menu,
	not_null<Window::SessionController*> controller,
	HistoryItem *item);

} // namespace Entiny::LocalHide
