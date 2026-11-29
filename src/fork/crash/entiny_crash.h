#pragma once

#include "base/basic_types.h"

namespace Window {
class Controller;
} // namespace Window

namespace Entiny::Crash {

void WaitPrevious();
void Install();
void ShowPending(not_null<::Window::Controller*> window);

} // namespace Entiny::Crash
