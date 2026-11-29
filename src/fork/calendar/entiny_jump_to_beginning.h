#pragma once

#include "ui/boxes/calendar_box.h"

#include <optional>

namespace Entiny::Calendar {

struct Hooks {
	FnMut<void(not_null<::Ui::CalendarBox*>)> finalize;
	Fn<void(not_null<::Ui::CalendarBox*>, std::optional<int>)> selectionChanged;
};

[[nodiscard]] Hooks JumpToBeginning(
	::Ui::JumpCallback jump,
	Fn<void(not_null<::Ui::CalendarBox*>, std::optional<int>)> selectionChanged,
	bool available);

} // namespace Entiny::Calendar
