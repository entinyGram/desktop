#pragma once

#include "data/data_types.h"

#include <vector>

class HistoryItem;
class QWidget;

namespace Main {
class Session;
}

namespace Entiny::ArchiveMedia {

[[nodiscard]] int LimitGiB();
void SetLimitGiB(int limit);
void WatchLimit(not_null<Main::Session*> session);
void Keep(not_null<HistoryItem*> item);
void KeepRemoved(
	not_null<Main::Session*> session,
	const std::vector<not_null<HistoryItem*>> &items);
void Forget(not_null<Main::Session*> session, FullMsgId id, bool removed = false);
[[nodiscard]] bool Has(not_null<Main::Session*> session, FullMsgId id, bool removed = false);
void Save(
	not_null<QWidget*> parent,
	not_null<Main::Session*> session,
	FullMsgId id, bool removed = false);

}
