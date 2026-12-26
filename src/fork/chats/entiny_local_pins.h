#pragma once

#include "data/data_types.h"

class History;

namespace Main {
class Session;
}

namespace Entiny::LocalPins {

void Start(not_null<Main::Session*> session);
[[nodiscard]] uint32 Rank(const History *history, FilterId filter);
[[nodiscard]] bool Add(not_null<History*> history, FilterId filter);
void Remove(not_null<History*> history, FilterId filter);
[[nodiscard]] bool FolderChanged(not_null<History*> history);
void ForgetChat(not_null<Main::Session*> session, PeerId peer);
[[nodiscard]] bool Swap(
	not_null<History*> a,
	not_null<History*> b,
	FilterId filter);

} // namespace Entiny::LocalPins
