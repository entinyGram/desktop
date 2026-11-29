#pragma once

#include "data/data_types.h"

class HistoryItem;
class QWidget;

namespace Main {
class Session;
}

namespace Entiny::ArchiveMedia {

void Keep(not_null<HistoryItem*> item);
void Forget(not_null<Main::Session*> session, FullMsgId id);
[[nodiscard]] bool Has(not_null<Main::Session*> session, FullMsgId id);
void Save(
	not_null<QWidget*> parent,
	not_null<Main::Session*> session,
	FullMsgId id);

}
