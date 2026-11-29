#include "entiny/calendar/entiny_jump_to_beginning.h"

#include "entiny/config/entiny_config.h"
#include "lang/lang_keys.h"

namespace Entiny::Calendar {

Hooks JumpToBeginning(
		::Ui::JumpCallback jump,
		Fn<void(not_null<::Ui::CalendarBox*>, std::optional<int>)> selectionChanged,
		bool available) {
	if (!available || !::Entiny::Config::JumpToBeginning.current()) {
		return { .selectionChanged = std::move(selectionChanged) };
	}
	const auto add = [=](not_null<::Ui::CalendarBox*> box) {
		const auto raw = box.get();
		raw->addButton(tr::lng_entiny_calendar_beginning(), [=] {
			jump(QDate(2013, 8, 1), crl::guard(raw, [=] { raw->closeBox(); }));
		});
	};
	return {
		.finalize = add,
		.selectionChanged = [=](
				not_null<::Ui::CalendarBox*> box,
				std::optional<int> selected) {
			selectionChanged(box, selected);
			if (!selected) {
				const auto raw = box.get();
				crl::on_main(raw, [=] { add(raw); });
			}
		},
	};
}

} // namespace Entiny::Calendar
