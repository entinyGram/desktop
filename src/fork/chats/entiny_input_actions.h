#pragma once

#include "base/basic_types.h"

namespace Ui {
class InputField;
} // namespace Ui

namespace Window {
class SessionController;
} // namespace Window

namespace HistoryView::Controls {
class WebpageProcessor;
} // namespace HistoryView::Controls

namespace Entiny::Chats {

void AddInputActions(
	not_null<Window::SessionController*> controller,
	not_null<Ui::InputField*> field,
	Fn<HistoryView::Controls::WebpageProcessor*()> preview,
	Fn<void()> saveDraft);

} // namespace Entiny::Chats
