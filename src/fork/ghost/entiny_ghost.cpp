#include "entiny/ghost/entiny_ghost.h"

#include "data/data_media_types.h"
#include "data/data_peer.h"
#include "entiny/config/entiny_config.h"
#include "entiny/vault/entiny_vault.h"
#include "entiny/vault/entiny_vault_file.h"
#include "history/history.h"
#include "history/history_item.h"
#include "lang/lang_keys.h"
#include "ui/widgets/menu/menu_add_action_callback.h"
#include "ui/widgets/menu/menu_add_action_callback_factory.h"
#include "ui/widgets/popup_menu.h"
#include "styles/style_menu_icons.h"

#include <QtGui/QAction>

#include <rpl/rpl.h>

namespace Entiny::Ghost {
namespace {

rpl::event_stream<> GhostOverridesChanged;

enum class Choice : char {
	Default,
	Always,
	Never,
};

const auto kPrefix = u"ghost_overrides_"_q;

struct Overrides {
	explicit Overrides(not_null<Main::Session*>) {
	}

	void preload(not_null<Main::Session*> session) {
		if (loading || loaded) {
			return;
		}
		loading = true;
		auto read = Vault::PrepareReadPrefixed(session->local(), kPrefix);
		crl::async([weak = base::make_weak(session), read = std::move(read)] {
			const auto files = read();
			crl::on_main([weak, files] {
				if (const auto session = weak.get()) {
					auto &store = Vault::ForSession<Overrides>(session);
					for (auto i = files.cbegin(); i != files.cend(); ++i) {
						auto ok = false;
						const auto id = i.key().mid(kPrefix.size()).toULongLong(&ok, 16);
						if (ok && id && i.value().size() == 2 && !store.entries.contains(PeerId(id))) {
							store.entries.emplace(PeerId(id), i.value());
						}
					}
					store.loaded = true;
					store.loading = false;
					GhostOverridesChanged.fire({});
				}
			});
		});
	}

	bool loading = false;
	bool loaded = false;

	void save() {
	}

	base::flat_map<PeerId, QByteArray> entries;
};

[[nodiscard]] QString Key(PeerId peer) {
	return kPrefix + QString::number(quint64(peer.value), 16);
}

[[nodiscard]] QByteArray &Choices(const PeerData *peer) {
	auto &session = peer->session();
	auto &entries = Vault::ForSession<Overrides>(&session).entries;
	const auto i = entries.find(peer->id);
	if (i != entries.end()) {
		return i->second;
	}
	auto bytes = Vault::Read(session.local(), Key(peer->id));
	if (bytes.size() != 2) {
		bytes = QByteArray(2, char(Choice::Default));
	}
	return entries.emplace(peer->id, std::move(bytes)).first->second;
}

[[nodiscard]] bool ExcludedFromGlobalScope(const PeerData *peer) {
	if (!peer) {
		return false;
	} else if (peer->isUser()) {
		return Config::GhostExcludeUsers.current();
	} else if (peer->isBroadcast()) {
		return Config::GhostExcludeChannels.current();
	}
	return Config::GhostExcludeGroups.current();
}

[[nodiscard]] bool CanOverride(const PeerData *peer) {
	return peer && !peer->isSelf() && !peer->isBroadcast()
		&& Config::GhostChatOverrides.current();
}

} // namespace

bool Hides(Kind kind, const PeerData *peer) {
	if (CanOverride(peer)
		&& (kind == Kind::Reads || kind == Kind::Played || kind == Kind::Typing)) {
		const auto choice = Choice(Choices(peer).at(kind == Kind::Typing ? 1 : 0));
		if (choice == Choice::Always || choice == Choice::Never) {
			return choice == Choice::Always;
		}
	}
	if (!Config::GhostMode.current() || (peer && peer->isSelf())) {
		return false;
	} else if (kind != Kind::SendSound
		&& kind != Kind::Online
		&& ExcludedFromGlobalScope(peer)) {
		return false;
	}
	switch (kind) {
	case Kind::Reads: return Config::GhostHideReads.current();
	case Kind::Played:
		return Config::GhostHidePlayed.current()
			|| Config::GhostHideReads.current();
	case Kind::StoryViews: return Config::GhostHideStoryViews.current();
	case Kind::PostViews: return Config::GhostHidePostViews.current();
	case Kind::Typing: return Config::GhostHideTyping.current();
	case Kind::Online: return Config::GhostHideOnline.current();
	case Kind::SendSound: return Config::GhostSilentSend.current();
	}
	return false;
}

bool HidesContentsRead(const HistoryItem *item) {
	// entiny: opening one-time media is still reported, as on Android
	const auto media = item->media();
	return (!media || !media->ttlSeconds())
		&& Hides(Kind::Played, item->history()->peer);
}

rpl::producer<> OnlineChanges() {
	return rpl::merge(
		Config::GhostMode.changes(),
		Config::GhostHideOnline.changes());
}

rpl::producer<> TypingChanges() {
	return rpl::merge(
		Config::GhostMode.changes(),
		Config::GhostHideTyping.changes(),
		Config::GhostChatOverrides.changes(),
		Config::GhostExcludeUsers.changes(),
		Config::GhostExcludeGroups.changes(),
		Config::GhostExcludeChannels.changes(),
		GhostOverridesChanged.events());
}

bool ShowsIndicator(const PeerData *peer) {
	if (!Config::GhostChatIndicators.current() || !peer || peer->isSelf()) {
		return false;
	}
	auto reads = Choice::Default;
	auto typing = Choice::Default;
	if (CanOverride(peer)) {
		auto &store = Vault::ForSession<Overrides>(&peer->session());
		store.preload(&peer->session());
		if (const auto i = store.entries.find(peer->id); i != store.entries.end()) {
			reads = Choice(i->second.at(0));
			typing = Choice(i->second.at(1));
		} else if (!store.loaded) {
			return false;
		}
	}
	const auto global = Config::GhostMode.current() && !ExcludedFromGlobalScope(peer);
	return (reads == Choice::Always)
		|| (typing == Choice::Always)
		|| (global && ((reads == Choice::Default
			&& (Config::GhostHideReads.current() || Config::GhostHidePlayed.current()))
			|| (typing == Choice::Default && Config::GhostHideTyping.current())
			|| (peer->isUser() && Config::GhostHideStoryViews.current())
			|| (peer->isBroadcast() && Config::GhostHidePostViews.current())));
}

rpl::producer<> IndicatorChanges() {
	return rpl::merge(
		TypingChanges(),
		Config::GhostChatIndicators.changes(),
		Config::HideGhostHeaderIndicator.changes(),
		Config::GhostHideReads.changes(),
		Config::GhostHidePlayed.changes(),
		Config::GhostHideStoryViews.changes(),
		Config::GhostHidePostViews.changes(),
		Config::GhostHideOnline.changes(),
		Config::GhostSilentSend.changes());
}

void AddOverridesAction(
		PeerData *peer,
		const Ui::Menu::MenuCallback &addAction) {
	if (!CanOverride(peer)) {
		return;
	}
	const auto fill = [=](not_null<Ui::PopupMenu*> menu, int index) {
		const auto selected = Choice(Choices(peer).at(index));
		const auto add = [=](Choice choice, tr::phrase<> title) {
			const auto action = menu->addAction(title(tr::now), [=] {
				auto &bytes = Choices(peer);
				bytes[index] = char(choice);
				GhostOverridesChanged.fire({});
				const auto &local = peer->session().local();
				const auto key = Key(peer->id);
				if (bytes.at(0) == 0 && bytes.at(1) == 0) {
					Vault::Remove(local, key);
				} else {
					Vault::Write(local, key, bytes);
				}
			});
			action->setCheckable(true);
			action->setChecked(selected == choice);
		};
		add(Choice::Default, tr::lng_entiny_ghost_override_default);
		add(Choice::Always, tr::lng_entiny_ghost_override_always);
		add(Choice::Never, tr::lng_entiny_ghost_override_never);
	};
	addAction({
		.text = tr::lng_entiny_ghost_chat_overrides(tr::now),
		.handler = nullptr,
		.icon = &st::menuIconLock,
		.fillSubmenu = [=](not_null<Ui::PopupMenu*> child) {
			const auto add = Ui::Menu::CreateAddActionCallback(child);
			add({
				.text = tr::lng_entiny_ghost_override_reads(tr::now),
				.handler = nullptr,
				.icon = nullptr,
				.fillSubmenu = [=](not_null<Ui::PopupMenu*> menu) { fill(menu, 0); },
			});
			add({
				.text = tr::lng_entiny_ghost_override_typing(tr::now),
				.handler = nullptr,
				.icon = nullptr,
				.fillSubmenu = [=](not_null<Ui::PopupMenu*> menu) { fill(menu, 1); },
			});
		},
	});
}

} // namespace Entiny::Ghost
