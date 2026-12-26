#include "entiny/chats/entiny_local_pins.h"

#include "apiwrap.h"
#include "data/data_channel.h"
#include "data/data_chat_filters.h"
#include "data/data_histories.h"
#include "data/data_session.h"
#include "data/data_user.h"
#include "entiny/config/entiny_config.h"
#include "entiny/vault/entiny_vault_file.h"
#include "history/history.h"

#include <crl/crl_on_main.h>
#include <limits>
#include <map>
#include <set>

namespace Entiny::LocalPins {
namespace {

constexpr auto kVersion = quint32(1);
constexpr auto kArchive = qint64(1) << 32;
using Key = std::pair<qint64, PeerId>;

struct Pin {
	quint64 hash = 0;
	quint32 rank = 0;
	bool active = false;
};

Key KeyFor(not_null<const History*> history, FilterId filter) {
	const auto scope = filter ? qint64(filter) : history->folder() ? kArchive : 0;
	return { scope, history->peer->id };
}

struct Store {
	explicit Store(not_null<Main::Session*> session)
	: file(session, u"local_pins"_q, [this](QDataStream &stream) {
		stream << kVersion;
		for (const auto &[key, pin] : pins) {
			stream << key.first << SerializePeerId(key.second)
				<< pin.hash << pin.rank;
		}
	}) {
		const auto bytes = file.readChecked();
		if (!bytes || bytes->isEmpty()) {
			ready = bytes.has_value();
			return;
		}
		auto stream = QDataStream(*bytes);
		stream.setVersion(QDataStream::Qt_5_1);
		auto version = quint32();
		stream >> version;
		if (version != kVersion) {
			return;
		}
		auto ranks = std::set<quint32>();
		while (!stream.atEnd()) {
			auto scope = qint64();
			auto raw = quint64();
			auto pin = Pin();
			stream >> scope >> raw >> pin.hash >> pin.rank;
			const auto id = DeserializePeerId(raw);
			if (stream.status() != QDataStream::Ok
				|| (scope != kArchive && scope != qint64(FilterId(scope)))
				|| (!peerToUser(id) && !peerToChat(id) && !peerToChannel(id))
				|| !pin.rank || !ranks.insert(pin.rank).second
				|| !pins.emplace(Key(scope, id), pin).second) {
				pins.clear();
				return;
			}
			last = std::max(last, pin.rank);
		}
		ready = true;
	}

	void save() {
		file.save();
	}

	bool erase(Key key) {
		const auto i = pins.find(key);
		if (i == pins.end()) {
			return false;
		}
		const auto active = i->second.active;
		pins.erase(i);
		file.changed();
		return active;
	}

	std::map<Key, Pin> pins;
	quint32 last = 0;
	bool ready = false;
	Vault::File file;
};

void LoadMissing(not_null<Main::Session*> session, const Store &store) {
	auto requested = std::set<PeerId>();
	auto inputs = QVector<MTPInputDialogPeer>();
	const auto send = [&] {
		session->api().request(MTPmessages_GetPeerDialogs(
			MTP_vector(std::move(inputs))
		)).done([=](const MTPmessages_PeerDialogs &result) {
			if (Config::UnlimitedPinnedChats.current()) {
				session->data().histories().applyPeerDialogs(result);
			}
		}).send();
		inputs.clear();
	};
	for (const auto &[key, pin] : store.pins) {
		const auto id = key.second;
		if (!requested.insert(id).second) {
			continue;
		}
		const auto history = session->data().historyLoaded(id);
		if (history && history->folderKnown()) {
			continue;
		}
		const auto bare = peerToBareMTPInt(id);
		const auto hash = MTP_long(pin.hash);
		const auto input = (id == session->userPeerId())
			? MTP_inputPeerSelf()
			: peerIsChat(id)
			? MTP_inputPeerChat(bare)
			: peerIsChannel(id)
			? MTP_inputPeerChannel(bare, hash)
			: MTP_inputPeerUser(bare, hash);
		inputs.push_back(MTP_inputDialogPeer(input));
		if (inputs.size() == 100) {
			send();
		}
	}
	if (!inputs.isEmpty()) {
		send();
	}
}

void PruneFilters(not_null<Main::Session*> session) {
	const auto store = Vault::FindForSession<Store>(session);
	const auto &filters = session->data().chatsFilters();
	if (!store || store->pins.empty() || !filters.loaded()) {
		return;
	}
	auto valid = std::set<qint64>{ 0, kArchive };
	for (const auto &filter : filters.list()) {
		valid.insert(filter.id());
	}
	if (std::erase_if(store->pins, [&](const auto &p) {
			return !valid.contains(p.first.first);
		})) {
		store->file.changed();
	}
}

void Refresh(not_null<Main::Session*> session, bool enabled) {
	const auto store = enabled
		? &Vault::ForSession<Store>(session)
		: Vault::FindForSession<Store>(session);
	if (!store || !store->ready) {
		return;
	}
	PruneFilters(session);
	auto keys = std::vector<Key>();
	keys.reserve(store->pins.size());
	for (const auto &entry : store->pins) {
		keys.push_back(entry.first);
	}
	for (const auto &key : keys) {
		const auto i = store->pins.find(key);
		if (i == store->pins.end()) {
			continue;
		}
		const auto history = session->data().historyLoaded(key.second);
		const auto filter = (key.first == kArchive) ? 0 : FilterId(key.first);
		if (history && (history->isPinnedDialog(filter)
			|| (history->folderKnown() && key != KeyFor(history, filter)))) {
			store->erase(key);
			continue;
		}
		i->second.active = enabled;
		if (history && history->inChatList(filter)) {
			history->entinyRefreshLocalPin(true);
		}
	}
	if (enabled && !store->pins.empty()) {
		crl::on_main(session, [=] {
			if (Config::UnlimitedPinnedChats.current()) {
				LoadMissing(session, *store);
			}
		});
	}
}

} // namespace

void Start(not_null<Main::Session*> session) {
	session->data().chatsFilters().changed() | rpl::on_next([=] {
		PruneFilters(session);
	}, session->lifetime());
	Config::UnlimitedPinnedChats.value() | rpl::on_next([=](bool enabled) {
		Refresh(session, enabled);
	}, session->lifetime());
}

uint32 Rank(const History *history, FilterId filter) {
	if (!history || !history->folderKnown()) {
		return 0;
	}
	const auto store = Vault::FindForSession<Store>(&history->session());
	if (!store || store->pins.empty()) {
		return 0;
	}
	const auto i = store->pins.find(KeyFor(history, filter));
	return (i != store->pins.end() && i->second.active) ? i->second.rank : 0;
}

bool Add(not_null<History*> history, FilterId filter) {
	if (!Config::UnlimitedPinnedChats.current()
		|| !history->inChatList(filter)
		|| history->fixedOnTopIndex()
		|| history->isPinnedDialog(filter)) {
		return false;
	}
	const auto store = Vault::FindForSession<Store>(&history->session());
	if (!store || !store->ready
		|| store->last == std::numeric_limits<quint32>::max()) {
		return false;
	}
	const auto peer = history->peer;
	const auto hash = peer->isUser()
		? peer->asUser()->accessHash()
		: peer->isChannel() ? peer->asChannel()->accessHash() : 0;
	store->pins[KeyFor(history, filter)] = Pin{ hash, ++store->last, true };
	store->file.changed();
	history->entinyRefreshLocalPin(true);
	return true;
}

void Remove(not_null<History*> history, FilterId filter) {
	if (const auto store = Vault::FindForSession<Store>(&history->session())) {
		store->erase(KeyFor(history, filter));
	}
}

bool FolderChanged(not_null<History*> history) {
	const auto store = Vault::FindForSession<Store>(&history->session());
	const auto other = history->folder() ? 0 : kArchive;
	return store && store->erase({ other, history->peer->id });
}

void ForgetChat(not_null<Main::Session*> session, PeerId peer) {
	if (const auto store = Vault::FindForSession<Store>(session)) {
		if (std::erase_if(store->pins, [&](const auto &p) {
				return p.first.second == peer;
			})) {
			store->file.changed();
		}
	}
}

bool Swap(not_null<History*> a, not_null<History*> b, FilterId filter) {
	const auto store = Vault::FindForSession<Store>(&a->session());
	if (!store || !Rank(a, filter) || !Rank(b, filter)) {
		return false;
	}
	std::swap(store->pins.at(KeyFor(a, filter)).rank,
		store->pins.at(KeyFor(b, filter)).rank);
	store->file.changed();
	a->entinyRefreshLocalPin(false);
	b->entinyRefreshLocalPin(false);
	return true;
}

} // namespace Entiny::LocalPins
