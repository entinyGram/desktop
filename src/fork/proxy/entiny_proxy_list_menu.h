#pragma once

#include "base/basic_types.h"

class ProxiesBoxController;

namespace Ui {
class Show;
class PopupMenu;
} // namespace Ui

namespace Entiny::ProxyListMenu {

void Fill(
	not_null<ProxiesBoxController*> controller,
	not_null<Ui::PopupMenu*> menu,
	std::shared_ptr<Ui::Show> show);

} // namespace Entiny::ProxyListMenu
