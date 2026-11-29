#include "entiny/chats/entiny_unread_sort.h"

#include "dialogs/dialogs_entry.h"
#include "dialogs/dialogs_row.h"

#include <QtCore/QCollator>

namespace Entiny::Chats {

bool DialogComesBefore(
		const Dialogs::Row *first,
		const Dialogs::Row *second,
		FilterId filterId) {
	const auto firstByName = first->entry()->entinySortUnreadByName(filterId);
	const auto secondByName = second->entry()->entinySortUnreadByName(filterId);
	const auto firstKey = first->sortKey(filterId);
	const auto secondKey = second->sortKey(filterId);
	if (firstByName && secondByName) {
		static const auto collator = [] {
			auto result = QCollator();
			result.setCaseSensitivity(Qt::CaseInsensitive);
			return result;
		}();
		const auto byName = collator.compare(
			first->entry()->chatListName(),
			second->entry()->chatListName());
		if (byName) {
			return byName < 0;
		}
	} else if (firstByName != secondByName) {
		constexpr auto unreadByNameRank = uint64(1) << 63;
		const auto firstRank = firstByName ? unreadByNameRank : firstKey;
		const auto secondRank = secondByName ? unreadByNameRank : secondKey;
		return firstRank == secondRank ? firstByName : firstRank > secondRank;
	}
	return firstKey > secondKey;
}

}
