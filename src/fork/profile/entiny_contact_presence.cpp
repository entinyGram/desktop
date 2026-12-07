#include "entiny/profile/entiny_contact_presence.h"

#include "base/unixtime.h"
#include "data/data_user.h"
#include "entiny/config/entiny_config.h"
#include "entiny/vault/entiny_vault_file.h"
#include "lang/lang_keys.h"
#include "ui/layers/generic_box.h"
#include "ui/widgets/labels.h"
#include "window/window_session_controller.h"
#include "styles/style_layers.h"
#include "styles/style_menu_icons.h"

#include <deque>
#include <map>

namespace Entiny::ContactPresence {
namespace {

constexpr auto kMaxContacts = 32;
constexpr auto kMaxEvents = 100;
constexpr auto kToastCooldown = 30;

struct Event {
	TimeId date = 0;
	bool online = false;
};

struct Entry {
	std::deque<Event> events;
	TimeId lastToast = 0;
};

struct Store {
	explicit Store(not_null<Main::Session*> session)
	: file(session, u"contact_presence"_q, [this](QDataStream &stream) {
		stream << quint32(1) << quint32(entries.size());
		for (const auto &[peer, entry] : entries) {
			stream << SerializePeerId(peer) << quint32(entry.events.size());
			for (const auto &event : entry.events) {
				stream << qint32(event.date) << event.online;
			}
		}
	}) {
		if (!Config::ContactPresenceLog.current()) {
			return;
		}
		auto stream = QDataStream(file.read());
		stream.setVersion(QDataStream::Qt_5_1);
		auto schema = quint32();
		auto count = quint32();
		stream >> schema >> count;
		if (schema != 1 || count > kMaxContacts) {
			return;
		}
		for (auto i = quint32(); i != count; ++i) {
			auto peer = quint64();
			auto size = quint32();
			stream >> peer >> size;
			if (!peer || size > kMaxEvents || stream.status() != QDataStream::Ok) {
				return;
			}
			auto entry = Entry();
			for (auto j = quint32(); j != size; ++j) {
				auto event = Event();
				stream >> event.date >> event.online;
				if (stream.status() != QDataStream::Ok) {
					return;
				}
				entry.events.push_back(event);
			}
			entries.emplace(DeserializePeerId(peer), std::move(entry));
		}
	}

	void save() {
		file.save();
	}

	std::map<PeerId, Entry> entries;
	Vault::File file;
};

bool CanWatch(const UserData *user) {
	return Config::ContactPresenceLog.current()
		&& user && user->isContact() && !user->isSelf() && !user->isBot();
}

void PresenceBox(
		not_null<Ui::GenericBox*> box,
		not_null<Window::SessionController*> controller,
		not_null<UserData*> user) {
	box->setTitle(tr::lng_entiny_contact_presence());
	box->setWidth(st::boxWideWidth);
	auto &store = Vault::ForSession<Store>(&user->session());
	const auto i = store.entries.find(user->id);
	auto lines = QStringList();
	if (i != store.entries.end()) {
		for (auto event = i->second.events.rbegin(); event != i->second.events.rend(); ++event) {
			lines.push_back(langDateTime(base::unixtime::parse(event->date))
				+ u"  "_q + (event->online
					? tr::lng_entiny_presence_online(tr::now)
					: tr::lng_entiny_presence_offline(tr::now)));
		}
	}
	box->addRow(object_ptr<Ui::FlatLabel>(box,
		lines.isEmpty() ? tr::lng_entiny_presence_empty(tr::now) : lines.join(u'\n'),
		st::boxLabel));
	box->addButton(tr::lng_close(), [=] { box->closeBox(); });
	const auto watching = i != store.entries.end();
	box->addLeftButton(watching ? tr::lng_entiny_presence_stop() : tr::lng_entiny_presence_start(), [=] {
		if (!Config::ContactPresenceLog.current() || (!watching && !CanWatch(user))) {
			box->closeBox();
			return;
		}
		auto &latest = Vault::ForSession<Store>(&user->session());
		if (watching) {
			latest.entries.erase(user->id);
			if (latest.entries.empty()) {
				latest.file.clear();
			} else {
				latest.file.changed();
				latest.file.save();
			}
			box->closeBox();
			return;
		} else if (latest.entries.size() >= kMaxContacts) {
			controller->showToast(tr::lng_entiny_presence_limit(tr::now));
			return;
		} else {
			latest.entries.try_emplace(user->id);
		}
		latest.file.changed();
		box->closeBox();
	});
}

} // namespace

void WatchSetting(not_null<Main::Session*> session) {
	Config::ContactPresenceLog.value() | rpl::on_next([=](bool enabled) {
		if (!enabled) {
			auto &store = Vault::ForSession<Store>(session);
			store.entries.clear();
			store.file.clear();
		}
	}, session->lifetime());
}

void RecordStatus(not_null<UserData*> user, bool online) {
	if (!CanWatch(user)) {
		return;
	}
	auto &store = Vault::ForSession<Store>(&user->session());
	const auto i = store.entries.find(user->id);
	if (i == store.entries.end()) {
		return;
	}
	auto &entry = i->second;
	if (!entry.events.empty() && entry.events.back().online == online) {
		return;
	}
	const auto now = base::unixtime::now();
	if (entry.events.size() >= kMaxEvents) {
		entry.events.pop_front();
	}
	entry.events.push_back({ now, online });
	store.file.changed();
	if (now - entry.lastToast >= kToastCooldown) {
		if (const auto window = user->session().tryResolveWindow(user)) {
			entry.lastToast = now;
			const auto text = online ? tr::lng_entiny_presence_online(tr::now)
				: tr::lng_entiny_presence_offline(tr::now);
			window->showToast(user->name() + u": "_q + text);
		}
	}
}

void AddAction(
		not_null<Window::SessionController*> controller,
		PeerData *peer,
		const Window::PeerMenuCallback &add) {
	const auto user = peer ? peer->asUser() : nullptr;
	if (Config::ContactPresenceLog.current() && user
		&& (CanWatch(user)
			|| Vault::ForSession<Store>(&user->session()).entries.contains(user->id))) {
		add(tr::lng_entiny_contact_presence(tr::now), [=] {
			controller->show(Box(PresenceBox, controller, user));
		}, &st::menuIconInfo);
	}
}

} // namespace Entiny::ContactPresence
