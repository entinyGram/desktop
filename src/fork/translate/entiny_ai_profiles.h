#pragma once

#include "base/basic_types.h"

namespace Ui {
class GenericBox;
}

namespace Window {
class SessionController;
}

namespace Entiny::AiProfiles {

void Show(
	not_null<Ui::GenericBox*> box,
	not_null<Window::SessionController*> controller);

} // namespace Entiny::AiProfiles
