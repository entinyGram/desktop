#pragma once

#include "base/basic_types.h"
#include "ui/text/text_entity.h"

class HistoryItem;

namespace Ui {
class PopupMenu;
} // namespace Ui

namespace Window {
class SessionController;
} // namespace Window

namespace Entiny::LocalEdit {

[[nodiscard]] TextWithEntities Apply(
	not_null<HistoryItem*> item,
	TextWithEntities text);

[[nodiscard]] const TextWithEntities &ServerText(not_null<const HistoryItem*> item);

void AddAction(
	not_null<::Ui::PopupMenu*> menu,
	not_null<::Window::SessionController*> controller,
	HistoryItem *item);

} // namespace Entiny::LocalEdit
