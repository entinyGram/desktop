#include "entiny/chats/entiny_local_hide.h"

#include "base/flat_map.h"
#include "base/flat_set.h"
#include "data/data_groups.h"
#include "data/data_session.h"
#include "data/data_user.h"
#include "entiny/config/entiny_config.h"
#include "history/view/history_view_element.h"
#include "history/history.h"
#include "history/history_item.h"
#include "lang/lang_keys.h"
#include "main/main_session.h"
#include "ui/widgets/popup_menu.h"
#include "window/window_session_controller.h"
#include "styles/style_menu_icons.h"

#include <rpl/rpl.h>

namespace Entiny::LocalHide {
namespace {

using Key = std::pair<const Main::Session*, FullMsgId>;

base::flat_map<Key, not_null<Window::SessionController*>> Hidden;
base::flat_set<not_null<Window::SessionController*>> Watched;

void Refresh(
		not_null<Main::Session*> session,
		const std::vector<FullMsgId> &ids) {
	auto &owner = session->data();
	for (const auto &id : ids) {
		if (const auto item = owner.message(id)) {
			owner.requestItemViewRefresh(item);
		}
	}
	for (const auto &id : ids) {
		if (const auto item = owner.message(id)) {
			if (const auto view = item->mainView()) {
				if (const auto next = view->nextDisplayedInBlocks()) {
					next->previousInBlocksChanged();
				}
			}
		}
	}
}

[[nodiscard]] std::vector<FullMsgId> Take(
		not_null<Window::SessionController*> controller) {
	auto result = std::vector<FullMsgId>();
	for (auto i = Hidden.begin(); i != Hidden.end();) {
		if (i->second == controller) {
			result.push_back(i->first.second);
			i = Hidden.erase(i);
		} else {
			++i;
		}
	}
	return result;
}

void Watch(not_null<Window::SessionController*> controller) {
	if (!Watched.emplace(controller).second) {
		return;
	}
	const auto session = &controller->session();
	controller->activeChatValue(
	) | rpl::skip(
		1
	) | rpl::on_next([=] {
		crl::on_main(controller, [=] {
			Refresh(session, Take(controller));
		});
	}, controller->lifetime());

	controller->lifetime().add([=] {
		Watched.remove(controller);
		const auto ids = Take(controller);
		crl::on_main(session, [=] {
			Refresh(session, ids);
		});
	});
}

void Hide(
		not_null<Window::SessionController*> controller,
		not_null<HistoryItem*> item) {
	const auto session = &controller->session();
	const auto group = session->data().groups().find(item);
	const auto items = group ? group->items : HistoryItemsList{ item };
	auto ids = std::vector<FullMsgId>();
	ids.reserve(items.size());
	for (const auto &entry : items) {
		ids.push_back(entry->fullId());
		Hidden.emplace(Key(session, entry->fullId()), controller);
	}
	Watch(controller);
	Refresh(session, ids);
}

} // namespace

bool IsFromUserInGroup(not_null<const HistoryItem*> item) {
	const auto peer = item->history()->peer;
	return item->isRegular() && !item->isService()
		&& (peer->isChat() || peer->isMegagroup())
		&& item->from()->isUser();
}

bool IsBlockedInGroup(not_null<const HistoryItem*> item) {
	return Config::HideBlockedMessages.current()
		&& IsFromUserInGroup(item)
		&& item->from()->asUser()->isBlocked();
}

bool IsHidden(not_null<const HistoryItem*> item) {
	return !Hidden.empty()
		&& Hidden.contains(
			Key(&item->history()->session(), item->fullId()));
}

void AddAction(
		not_null<Ui::PopupMenu*> menu,
		not_null<Window::SessionController*> controller,
		HistoryItem *item) {
	if (!Config::LocalHideMessage.current()
		|| !item
		|| !item->isRegular()
		|| (&item->history()->session() != &controller->session())) {
		return;
	}
	const auto itemId = item->fullId();
	menu->addAction(tr::lng_entiny_local_hide(tr::now), [=] {
		if (const auto item = controller->session().data().message(itemId)) {
			Hide(controller, item);
		}
	}, &st::menuIconStealth);
}

} // namespace Entiny::LocalHide
