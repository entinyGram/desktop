#pragma once

#include <rpl/producer.h>

namespace Entiny {
class Toggle;
} // namespace Entiny

namespace Settings {
namespace Builder {
class SectionBuilder;
} // namespace Builder

void AddEntinyToggle(
	Builder::SectionBuilder &builder,
	const QString &id,
	rpl::producer<QString> title,
	::Entiny::Toggle &toggle,
	rpl::producer<bool> shown = nullptr,
	bool inverted = false);

void AddEntinyOption(
	Builder::SectionBuilder &builder,
	const QString &id,
	rpl::producer<QString> title,
	const char *option);

} // namespace Settings
