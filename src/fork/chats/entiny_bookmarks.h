#pragma once

#include "base/basic_types.h"

class HistoryItem;

namespace Ui {
class GenericBox;
class PopupMenu;
} // namespace Ui

namespace Window {
class SessionController;
} // namespace Window

namespace Entiny::Bookmarks {

void AddAction(
	not_null<Ui::PopupMenu*> menu,
	not_null<Window::SessionController*> controller,
	HistoryItem *item);
void ShowBox(
	not_null<Ui::GenericBox*> box,
	not_null<Window::SessionController*> controller);

} // namespace Entiny::Bookmarks
