#pragma once

#include "base/basic_types.h"
#include "ui/text/text_entity.h"

#include <optional>
#include <vector>

class HistoryItem;
struct FullMsgId;

namespace Main {
class Session;
} // namespace Main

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
void PruneArchive(
	not_null<Main::Session*> session,
	TimeId cutoff,
	Fn<bool()> current,
	Fn<void()> done);
void VisitArchive(
	not_null<Main::Session*> session,
	Fn<void(FullMsgId, const Version&)> visit,
	Fn<void()> done);

void AddAction(
	not_null<::Ui::PopupMenu*> menu,
	not_null<::Window::SessionController*> controller,
	HistoryItem *item);

} // namespace Entiny::Edits
