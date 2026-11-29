#pragma once

#include "base/basic_types.h"
#include "ui/text/text_entity.h"

#include <optional>
#include <vector>

class HistoryItem;

namespace Ui {
class PopupMenu;
} // namespace Ui

namespace Window {
class SessionController;
} // namespace Window

namespace Entiny::Edits {

struct Version {
	TimeId date = 0;
	TextWithEntities text;
};

struct Versions {
	std::vector<Version> list;
};

[[nodiscard]] std::optional<Version> Snapshot(
	not_null<const HistoryItem*> item);
void Remember(not_null<HistoryItem*> item, std::optional<Version> &&was);
void Restored(not_null<HistoryItem*> item);

void AddAction(
	not_null<::Ui::PopupMenu*> menu,
	not_null<::Window::SessionController*> controller,
	HistoryItem *item);

} // namespace Entiny::Edits
