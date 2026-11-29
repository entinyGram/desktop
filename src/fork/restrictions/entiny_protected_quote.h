#pragma once

#include "base/basic_types.h"

class HistoryItem;

namespace HistoryView {
struct SelectedQuote;
} // namespace HistoryView

namespace Ui {
class PopupMenu;
} // namespace Ui

namespace Window {
class SessionController;
} // namespace Window

namespace Entiny::ProtectedQuote {

void AddForwardAction(
	not_null<Ui::PopupMenu*> menu,
	not_null<Window::SessionController*> controller,
	HistoryItem *item);
void AddAction(
	not_null<Ui::PopupMenu*> menu,
	not_null<Window::SessionController*> controller,
	HistoryItem *item,
	const HistoryView::SelectedQuote &quote);

} // namespace Entiny::ProtectedQuote
