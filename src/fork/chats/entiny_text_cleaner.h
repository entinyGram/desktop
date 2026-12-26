#pragma once

#include "base/basic_types.h"
#include "ui/text/text_entity.h"

class HistoryItem;

namespace Main {
class Session;
}
namespace Ui {
class GenericBox;
}

class PeerData;
namespace Window {
class SessionController;
}
namespace Ui::Menu {
struct MenuCallback;
}

namespace Entiny::TextCleaner {
void AddRulesAction(
	not_null<Window::SessionController*> controller,
	PeerData *peer,
	const Ui::Menu::MenuCallback &add);
void ShowFromSelected(
	not_null<Window::SessionController*> controller,
	PeerData *peer,
	QString selected);


[[nodiscard]] TextWithEntities Clean(
	const HistoryItem &item,
	TextWithEntities text);
void PatternsBox(not_null<Ui::GenericBox*> box, not_null<Main::Session*> session);

}
