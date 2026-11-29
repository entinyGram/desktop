#pragma once

#include "ui/wrap/vertical_blocks.h"

class ChannelData;

namespace Ui {
class VerticalLayout;
} // namespace Ui

namespace Window {
class SessionController;
} // namespace Window

namespace Entiny::Profile {

[[nodiscard]] ::Ui::VerticalBlocks::Part MakeLinkedChannel(
	not_null<::Ui::VerticalLayout*> parent,
	not_null<::Window::SessionController*> window,
	not_null<ChannelData*> group);

} // namespace Entiny::Profile
