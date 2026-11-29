#pragma once

#include <rpl/producer.h>

class HistoryItem;
class PeerData;

namespace Ui::Menu {
struct MenuCallback;
} // namespace Ui::Menu

namespace Entiny::Ghost {

enum class Kind {
	Reads,
	Played,
	StoryViews,
	PostViews,
	Typing,
	Online,
	SendSound,
};

[[nodiscard]] bool Hides(Kind kind, const PeerData *peer = nullptr);
[[nodiscard]] bool HidesContentsRead(const HistoryItem *item);
[[nodiscard]] rpl::producer<> OnlineChanges();
void AddOverridesAction(PeerData *peer, const Ui::Menu::MenuCallback &addAction);

} // namespace Entiny::Ghost
