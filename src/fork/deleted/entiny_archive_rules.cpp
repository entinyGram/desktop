#include "entiny/deleted/entiny_archive_rules.h"

#include "data/data_peer.h"
#include "entiny/config/entiny_config.h"
#include "entiny/vault/entiny_vault.h"
#include "entiny/vault/entiny_vault_file.h"
#include "history/history.h"
#include "history/history_item.h"
#include "lang/lang_keys.h"
#include "ui/widgets/menu/menu_add_action_callback.h"
#include "ui/widgets/popup_menu.h"
#include "styles/style_menu_icons.h"

#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtGui/QAction>

namespace Entiny::ArchiveRules {
namespace {

enum class Choice { Default, Never, Always };

struct Rules {
	explicit Rules(not_null<Main::Session*> session)
	: local(session->local()) {
		const auto bytes = Vault::ReadChecked(local, name);
		if (bytes) {
			const auto doc = QJsonDocument::fromJson(*bytes);
			valid = bytes->isEmpty() || doc.isObject();
			values = doc.object();
		}
	}

	void save() {
		if (dirty && valid) {
			Vault::Write(local, name, QJsonDocument(values).toJson(QJsonDocument::Compact));
			dirty = false;
		}
	}

	const ::Storage::Account &local;
	const QString name = u"archive_rules"_q;
	QJsonObject values;
	bool valid = false;
	bool dirty = false;
};

QString Key(PeerId peer, bool edits) {
	return (edits ? u"e"_q : u"d"_q) + QString::number(SerializePeerId(peer));
}

bool Allows(
		not_null<Main::Session*> session,
		PeerId chat,
		PeerId sender,
		bool edits) {
	if (!Config::ArchiveRulesEnabled.current()) {
		return true;
	} else if (!session->entinyReady()) {
		return false;
	}
	const auto &rules = Vault::ForSession<Rules>(session);
	if (!sender && !peerIsUser(chat)) {
		for (auto i = rules.values.begin(); i != rules.values.end(); ++i) {
			if (i.key().startsWith(u'd') && i.value().toInt() == int(Choice::Never)
				&& peerIsUser(DeserializePeerId(i.key().mid(1).toULongLong()))) {
				return false;
			}
		}
	}
	const auto choice = [&](PeerId id) {
		return Choice(rules.values.value(Key(id, edits)).toInt());
	};
	if (!rules.valid || choice(chat) == Choice::Never
		|| (!peerIsUser(chat) && peerIsUser(sender)
			&& sender != session->userPeerId() && choice(sender) == Choice::Never)) {
		return false;
	}
	return choice(chat) == Choice::Always
		|| !(edits ? Config::OnlySelectedEdits : Config::OnlySelectedDeleted).current();
}

}

bool Allows(not_null<const HistoryItem*> item, bool edits) {
	const auto history = item->history();
	return Allows(&history->session(), history->peer->id, item->from()->id, edits);
}

bool AllowsDeleted(not_null<Main::Session*> session, PeerId chat, PeerId sender) {
	return Allows(session, chat, sender, false);
}

void AddActions(PeerData *peer, const Ui::Menu::MenuCallback &add) {
	if (!peer || !Config::ArchiveRulesEnabled.current() || !peer->session().entinyReady()) {
		return;
	}
	const auto append = [=](bool edits) {
		add({
			.text = (edits ? tr::lng_entiny_edit_rule : tr::lng_entiny_delete_rule)(tr::now),
			.handler = nullptr,
			.icon = &st::menuIconLock,
			.fillSubmenu = [=](not_null<Ui::PopupMenu*> menu) {
				auto &rules = Vault::ForSession<Rules>(&peer->session());
				const auto key = Key(peer->id, edits);
				const auto selected = Choice(rules.values.value(key).toInt());
				const auto option = [&](Choice choice, tr::phrase<> title) {
					const auto action = menu->addAction(title(tr::now), [=] {
						auto &store = Vault::ForSession<Rules>(&peer->session());
						if (choice == Choice::Default) {
							store.values.remove(key);
						} else {
							store.values.insert(key, int(choice));
						}
						store.dirty = true;
						store.save();
					});
					action->setEnabled(rules.valid);
					action->setCheckable(true);
					action->setChecked(selected == choice);
				};
				option(Choice::Default, tr::lng_entiny_archive_default);
				option(Choice::Never, tr::lng_entiny_archive_never);
				option(Choice::Always, tr::lng_entiny_archive_always);
			},
		});
	};
	if (Config::KeepDeletedMessages.current()) {
		append(false);
	}
	if (Config::KeepEditHistory.current()) {
		append(true);
	}
}

}
