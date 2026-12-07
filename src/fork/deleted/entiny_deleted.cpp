#include "entiny/deleted/entiny_archive.h"
#include "entiny/deleted/entiny_deleted.h"

#include "core/application.h"
#include "data/data_groups.h"
#include "data/data_media_types.h"
#include "data/data_session.h"
#include "data/data_thread.h"
#include "entiny/config/entiny_config.h"
#include "history/history.h"
#include "history/history_item.h"
#include "history/history_item_helpers.h"
#include "main/main_session.h"
#include "ui/text/custom_emoji_helper.h"
#include "window/notifications_manager.h"
#include "styles/style_basic.h"
#include "styles/style_chat.h"
#include "styles/style_menu_icons.h"

#include <range/v3/algorithm/any_of.hpp>

namespace Entiny::Deleted {
namespace {

[[nodiscard]] bool CanKeep(not_null<HistoryItem*> item) {
	const auto media = item->media();
	return item->isRegular()
		&& IsServerMsgId(item->id)
		&& !item->isService()
		&& !item->isEphemeral()
		&& !item->ttlDestroyAt()
		&& !(media && media->ttlSeconds())
		&& !item->isEditingMedia()
		&& !IsAnchoredEphemeral(item);
}

void Mark(not_null<HistoryItem*> item) {
	::Entiny::Archive::Add(item);
	const auto history = item->history();
	const auto countedUnread = (!item->out() || item->isPost())
		&& item->unread(history)
		&& (history->unreadCount() > 0);
	if (item->isPinned()) {
		item->setIsPinned(false);
	}
	item->removeFromSharedMediaIndex();
	item->entinyDeleted = true;
	if (item->hasUnreadReaction()) {
		item->markReactionsRead();
	}
	if (item->isUnreadMention()) {
		item->markMediaAndMentionRead();
	}
	if (item->hasUnreadPollVote()) {
		item->markPollVotesRead();
	}
	if (history->lastKeyboardId == item->id) {
		history->clearLastKeyboard();
	}
	if (const auto thread = item->maybeNotificationThread()) {
		thread->removeNotification(item);
	}
	Core::App().notifications().clearFromItem(item);
	if (countedUnread) {
		history->setUnreadCount(history->unreadCount() - 1);
	}
}

void Refresh(
		not_null<Main::Session*> session,
		const std::vector<FullMsgId> &ids) {
	auto &owner = session->data();
	for (const auto &id : ids) {
		if (const auto item = owner.message(id)) {
			if (const auto group = owner.groups().find(item)) {
				const auto leader = group->items.front();
				if (leader.get() != item) {
					owner.requestItemViewRefresh(leader);
				}
			}
			owner.requestItemViewRefresh(item);
		}
	}
	owner.sendHistoryChangeNotifications();
}

} // namespace

void Keep(std::vector<not_null<HistoryItem*>> &items) {
	const auto enabled = Config::KeepDeletedMessages.current();
	auto destroy = std::vector<not_null<HistoryItem*>>();
	auto kept = std::vector<FullMsgId>();
	auto session = (Main::Session*)nullptr;
	destroy.reserve(items.size());
	for (const auto &item : items) {
		if (item->entinyDeleted) {
			continue;
		} else if (enabled && CanKeep(item)) {
			Mark(item);
			session = &item->history()->session();
			kept.push_back(item->fullId());
		} else {
			if (enabled) {
				::Entiny::Archive::Forget(item);
			}
			destroy.push_back(item);
		}
	}
	items = std::move(destroy);
	if (session) {
		crl::on_main(session, [=] {
			Refresh(session, kept);
		});
	}
}

void Remember(not_null<HistoryItem*> item) {
	if (!Config::KeepDeletedMessages.current()) {
		return;
	}
	if (!item->entinyDeleted && CanKeep(item)) {
		::Entiny::Archive::Remember(item);
	} else {
		::Entiny::Archive::Forget(item);
	}
}

void ArchiveBeforeLocalDelete(not_null<HistoryItem*> item) {
	if (Config::KeepDeletedMessages.current()
		&& !item->entinyDeleted
		&& CanKeep(item)) {
		::Entiny::Archive::Add(item);
	}
}

bool ShowsMark(not_null<const HistoryItem*> item) {
	if (item->entinyDeleted) {
		return true;
	}
	const auto group = item->history()->owner().groups().find(item);
	return group && ranges::any_of(group->items, [](
			not_null<HistoryItem*> part) {
		return part->entinyDeleted;
	});
}

TextWithEntities TimeMark(::Ui::Text::CustomEmojiHelper &helper) {
	const auto ratio = style::DevicePixelRatio();
	const auto side = st::msgDateFont->height;
	auto image = st::menuIconDelete.instance(QColor(255, 255, 255)).scaled(
		side * ratio,
		side * ratio,
		Qt::IgnoreAspectRatio,
		Qt::SmoothTransformation);
	image.setDevicePixelRatio(ratio);
	return helper.image({
		.image = std::move(image),
		.margin = QMargins(0, (st::emojiSize - side) / 2, 0, 0),
		.textColor = true,
	});
}

} // namespace Entiny::Deleted
