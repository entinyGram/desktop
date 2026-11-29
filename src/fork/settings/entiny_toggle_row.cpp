#include "entiny/settings/entiny_toggle_row.h"

#include "base/options.h"
#include "entiny/config/entiny_config.h"
#include "settings/settings_builder.h"
#include "ui/widgets/buttons.h"
#include "styles/style_settings.h"

namespace Settings {

void AddEntinyToggle(
		Builder::SectionBuilder &builder,
		const QString &id,
		rpl::producer<QString> title,
		::Entiny::Toggle &toggle,
		rpl::producer<bool> shown,
		bool inverted) {
	const auto button = builder.addButton({
		.id = id,
		.title = std::move(title),
		.st = &st::settingsButtonNoIcon,
		.toggled = toggle.value() | rpl::map([=](bool value) {
			return value != inverted;
		}),
		.shown = std::move(shown),
	});
	if (button) {
		button->toggledChanges(
		) | rpl::filter([&toggle, inverted](bool value) {
			return (value != inverted) != toggle.current();
		}) | rpl::on_next([&toggle, inverted](bool value) {
			toggle.set(value != inverted);
		}, button->lifetime());
	}
}

void AddEntinyOption(
		Builder::SectionBuilder &builder,
		const QString &id,
		rpl::producer<QString> title,
		const char *option) {
	auto &stored = base::options::lookup<bool>(option);
	const auto button = builder.addButton({
		.id = id,
		.title = std::move(title),
		.st = &st::settingsButtonNoIcon,
		.toggled = rpl::single(
			rpl::empty
		) | rpl::then(
			stored.changes()
		) | rpl::map([&stored] {
			return stored.value();
		}),
	});
	if (button) {
		button->toggledChanges(
		) | rpl::filter([&stored](bool value) {
			return value != stored.value();
		}) | rpl::on_next([&stored](bool value) {
			stored.set(value);
		}, button->lifetime());
	}
}

} // namespace Settings
