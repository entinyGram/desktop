#include "entiny/chats/entiny_pinned_return.h"

#include "data/data_peer.h"
#include "entiny/config/entiny_config.h"
#include "entiny/vault/entiny_vault.h"
#include "entiny/vault/entiny_vault_file.h"
#include "main/main_session.h"
#include "history/history_item.h"
#include "history/view/history_view_element.h"

namespace Entiny::Chats {
namespace {

[[nodiscard]] QString PinBarKey(PeerId peer) {
	return u"pinned_bar_"_q + QString::number(quint64(peer.value), 16);
}

struct HiddenPinnedBars {
	explicit HiddenPinnedBars(not_null<Main::Session*>) {
	}

	void save() {
	}

	base::flat_map<PeerId, bool> hidden;
	rpl::event_stream<> changes;
};

} // namespace

FullMsgId PinnedReturnId(
		HistoryView::Element *bottom,
		bool atBottom,
		bool hasReturn) {
	if (!Config::PinnedJumpReturn.current()
		|| !bottom
		|| atBottom
		|| hasReturn) {
		return FullMsgId();
	}
	return bottom->data()->fullId();
}

bool PinnedBarHidden(not_null<PeerData*> peer) {
	if (!Config::HidePinnedForever.current()) {
		return false;
	}
	auto &session = peer->session();
	auto &store = Vault::ForSession<HiddenPinnedBars>(&peer->session());
	const auto i = store.hidden.find(peer->id);
	if (i != store.hidden.end()) {
		return i->second;
	}
	const auto entry = Vault::Read(session.local(), PinBarKey(peer->id));
	return store.hidden.emplace(peer->id, !entry.isEmpty()).first->second;
}

void SetPinnedBarHidden(not_null<PeerData*> peer, bool hidden) {
	if (!Config::HidePinnedForever.current()) {
		return;
	}
	const auto &local = peer->session().local();
	const auto key = PinBarKey(peer->id);
	auto &store = Vault::ForSession<HiddenPinnedBars>(&peer->session());
	store.hidden[peer->id] = hidden;
	if (hidden) {
		Vault::Write(local, key, QByteArray("1"));
	} else {
		Vault::Remove(local, key);
	}
	store.changes.fire({});
}

rpl::producer<> PinnedBarHiddenChanges(not_null<Main::Session*> session) {
	return rpl::merge(
		Config::HidePinnedForever.changes(),
		Vault::ForSession<HiddenPinnedBars>(session).changes.events());
}

} // namespace Entiny::Chats
