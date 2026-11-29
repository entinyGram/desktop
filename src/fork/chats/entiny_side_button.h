#pragma once

#include "base/basic_types.h"

class HistoryItem;

namespace Main {
class Session;
}

namespace Ui {
class GenericBox;
}

namespace Window {
class SessionController;
}

namespace Entiny::Chats {

void ChooseSideButtonAction(
	not_null<Ui::GenericBox*> box,
	not_null<Main::Session*> session);
[[nodiscard]] bool RunSideButtonAction(
	not_null<Window::SessionController*> controller,
	not_null<HistoryItem*> item);

}
