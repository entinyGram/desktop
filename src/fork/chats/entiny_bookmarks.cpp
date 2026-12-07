#include "entiny/chats/entiny_bookmarks.h"

#include "apiwrap.h"
#include "data/data_peer.h"
#include "data/data_media_types.h"
#include "data/data_session.h"
#include "entiny/config/entiny_config.h"
#include "entiny/restrictions/entiny_restrictions.h"
#include "entiny/vault/entiny_vault_file.h"
#include "history/history.h"
#include "history/history_item.h"
#include "history/history_item_helpers.h"
#include "lang/lang_keys.h"
#include "ui/layers/generic_box.h"
#include "ui/widgets/buttons.h"
#include "ui/widgets/labels.h"
#include "ui/widgets/popup_menu.h"
#include "ui/wrap/vertical_layout.h"
#include "window/window_session_controller.h"
#include "styles/style_layers.h"
#include "styles/style_menu_icons.h"

#include <algorithm>
#include <range/v3/view/reverse.hpp>

namespace Entiny::Bookmarks {
namespace {

constexpr auto kVersion = quint32(2);
constexpr auto kMaxEntries = 1000;
constexpr auto kPageSize = 100;

struct Entry {
	FullMsgId id;
	QString title;
	QString excerpt;
	bool copyRestricted = false;
};

struct Store {
	explicit Store(not_null<Main::Session*> session)
	: file(session, u"bookmarks"_q, [this](QDataStream &stream) {
		stream << kVersion << quint32(entries.size());
		for (const auto &[id, title, excerpt, copyRestricted] : entries) {
			stream << SerializePeerId(id.peer) << qint64(id.msg.bare) << title << excerpt << copyRestricted;
		}
	}) {
		auto stream = QDataStream(file.read());
		stream.setVersion(QDataStream::Qt_5_1);
		auto version = quint32();
		auto count = quint32();
		stream >> version >> count;
		if ((version != 1 && version != kVersion) || count > kMaxEntries) {
			return;
		}
		for (auto i = quint32(); i != count; ++i) {
			auto peer = quint64();
			auto message = qint64();
			auto entry = Entry();
			stream >> peer >> message >> entry.title >> entry.excerpt;
			if (version == kVersion) {
				stream >> entry.copyRestricted;
			} else {
				entry.excerpt.clear();
			}
			if (stream.status() != QDataStream::Ok) {
				break;
			}
			if (peer && IsServerMsgId(MsgId(message))) {
				entry.id = FullMsgId(DeserializePeerId(peer), MsgId(message));
				entries.push_back(std::move(entry));
			}
		}
		if (version == 1) {
			file.changed();
		}
	}

	[[nodiscard]] bool contains(FullMsgId id) const {
		return std::ranges::find(entries, id, &Entry::id) != entries.end();
	}

	void add(not_null<HistoryItem*> item) {
		if (!contains(item->fullId())) {
			if (entries.size() >= kMaxEntries) {
				entries.erase(entries.begin());
			}
			auto excerpt = Restrictions::ForbidsCopy(item)
				? QString()
				: item->originalText().text.simplified().left(80);
			if (!excerpt.isEmpty() && excerpt.at(excerpt.size() - 1).isHighSurrogate()) {
				excerpt.chop(1);
			}
			entries.push_back({
				.id = item->fullId(),
				.title = item->history()->peer->name(),
				.excerpt = std::move(excerpt),
				.copyRestricted = Restrictions::IsCopyRestricted(item),
			});
			changed();
		}
	}

	void remove(FullMsgId id) {
		if (std::erase_if(entries, [&](const Entry &entry) { return entry.id == id; })) {
			changed();
		}
	}

	void changed() {
		file.changed();
		file.save();
		updates.fire({});
	}

	void save() {
		file.save();
	}

	std::vector<Entry> entries;
	Vault::File file;
	rpl::event_stream<> updates;
};

void Open(
		not_null<Ui::GenericBox*> box,
		not_null<Window::SessionController*> controller,
		FullMsgId id) {
	const auto session = &controller->session();
	const auto apply = crl::guard(box, [=] {
		if (!Config::BookmarksEnabled.current()) {
			return;
		} else if (const auto item = session->data().message(id)) {
			box->closeBox();
			controller->showMessage(item, Window::SectionShow::Way::Forward);
		} else {
			controller->showToast(tr::lng_entiny_bookmark_unavailable(tr::now));
		}
	});
	if (session->data().message(id)) {
		apply();
	} else if (const auto peer = session->data().peerLoaded(id.peer)) {
		session->api().requestMessageData(peer, id.msg, apply);
	} else if (!peerIsChannel(id.peer)) {
		session->api().requestMessageData(nullptr, id.msg, apply);
	} else {
		controller->showToast(tr::lng_entiny_bookmark_unavailable(tr::now));
	}
}

} // namespace

void AddAction(
		not_null<Ui::PopupMenu*> menu,
		not_null<Window::SessionController*> controller,
		HistoryItem *item) {
	const auto media = item ? item->media() : nullptr;
	if (!Config::BookmarksEnabled.current() || !item || !IsServerMsgId(item->id)
		|| !item->isRegular() || item->isService() || item->isEphemeral()
		|| item->ttlDestroyAt() || (media && media->ttlSeconds())
		|| IsAnchoredEphemeral(item)) {
		return;
	}
	const auto session = &controller->session();
	const auto id = item->fullId();
	const auto &store = Vault::ForSession<Store>(session);
	menu->addAction((store.contains(id)
		? tr::lng_entiny_bookmark_remove
		: tr::lng_entiny_bookmark_add)(tr::now), [=] {
		if (!Config::BookmarksEnabled.current()) {
			return;
		}
		auto &store = Vault::ForSession<Store>(session);
		if (store.contains(id)) {
			store.remove(id);
		} else if (const auto item = session->data().message(id)) {
			store.add(item);
		}
	}, &st::menuIconFave);
}

void ShowBox(
		not_null<Ui::GenericBox*> box,
		not_null<Window::SessionController*> controller) {
	const auto session = &controller->session();
	auto &store = Vault::ForSession<Store>(session);
	box->setTitle(tr::lng_entiny_bookmarks());
	box->setWidth(st::boxWideWidth);
	const auto rows = box->addRow(object_ptr<Ui::VerticalLayout>(box));
	const auto more = box->addRow(object_ptr<Ui::LinkButton>(
		box, tr::lng_stories_show_more(tr::now)));
	const auto limit = box->lifetime().make_state<int>(kPageSize);
	const auto update = [=, &store] {
		rows->clear();
		auto shown = 0;
		for (const auto &entry : store.entries | ranges::views::reverse) {
			if (shown++ >= *limit) {
				break;
			}
			const auto id = entry.id;
			const auto open = rows->add(object_ptr<Ui::LinkButton>(rows, entry.title));
			open->setClickedCallback([=] { Open(box, controller, id); });
			const auto peer = session->data().peerLoaded(id.peer);
			if (!entry.excerpt.isEmpty()
				&& (Restrictions::CopyBypassed()
					|| (!entry.copyRestricted && (!peer || Restrictions::AllowsCopy(peer))))) {
				rows->add(object_ptr<Ui::FlatLabel>(rows, entry.excerpt, st::boxLabel));
			}
			const auto remove = rows->add(object_ptr<Ui::LinkButton>(
				rows, tr::lng_entiny_bookmark_remove(tr::now)));
			remove->setClickedCallback([=, &store] {
				crl::on_main(box, [=, &store] { store.remove(id); });
			});
		}
		if (store.entries.empty()) {
			rows->add(object_ptr<Ui::FlatLabel>(
				rows, tr::lng_entiny_bookmarks_empty(), st::boxLabel));
		}
		more->setVisible(store.entries.size() > *limit);
	};
	more->setClickedCallback([=] {
		*limit += kPageSize;
		update();
	});
	rpl::merge(
		store.updates.events(),
		Config::AllowProtectedCopy.changes()
	) | rpl::on_next(update, box->lifetime());
	box->addButton(tr::lng_close(), [=] { box->closeBox(); });
	update();
}

} // namespace Entiny::Bookmarks
