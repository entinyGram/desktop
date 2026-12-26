#include "entiny/profile/entiny_local_names.h"

#include "data/data_peer.h"
#include "data/data_session.h"
#include "data/data_user.h"
#include "entiny/config/entiny_config.h"
#include "entiny/vault/entiny_vault_file.h"
#include "lang/lang_keys.h"
#include "styles/style_layers.h"
#include "styles/style_menu_icons.h"
#include "styles/style_widgets.h"
#include "ui/layers/generic_box.h"
#include "ui/emoji_config.h"
#include "ui/widgets/fields/input_field.h"
#include "window/window_session_controller.h"

#include <map>

namespace Entiny::LocalNames {
namespace {

struct Entry {
	QString first;
	QString last;
	QString full;
	QString about;
	QString badge;
	bool hasName = false;
	bool hasAbout = false;
};

constexpr auto kSchema = quint32(2);

struct Store final {
	explicit Store(not_null<Main::Session*> session)
	: file(session, u"local_names"_q, [this](QDataStream &stream) {
		stream << kSchema;
		for (const auto &[id, value] : entries) {
			if (value.hasName || value.hasAbout || !value.badge.isEmpty()) {
				stream << SerializePeerId(id)
					<< value.hasName << value.hasAbout
					<< value.first << value.last << value.about << value.badge;
			}
		}
	}) {
		auto stream = QDataStream(file.read());
		stream.setVersion(QDataStream::Qt_5_1);
		auto schema = quint32();
		stream >> schema;
		if (schema == 1 || schema == kSchema) {
			while (!stream.atEnd()) {
				auto id = quint64();
				auto value = Entry();
				stream >> id >> value.hasName >> value.hasAbout
					>> value.first >> value.last >> value.about;
				if (schema == kSchema) {
					stream >> value.badge;
				}
				if (!id || stream.status() != QDataStream::Ok) {
					break;
				}
				value.full = langFullName(value.first, value.last);
				entries.emplace(DeserializePeerId(id), std::move(value));
			}
		}
		Config::LocalNames.changes() | rpl::on_next([this, session] {
			for (const auto &[id, value] : entries) {
				if (value.hasName || value.hasAbout || !value.badge.isEmpty()) {
					if (const auto peer = session->data().peerLoaded(id)) {
						peer->entinyRefreshLocalName();
					}
				}
			}
		}, lifetime);
	}

	void save() {
		file.save();
	}

	std::map<PeerId, Entry> entries;
	Vault::File file;
	rpl::lifetime lifetime;
};

const Entry *Find(const PeerData &peer) {
	if (!Config::LocalNames.current() || !peer.session().entinyReady()) {
		return nullptr;
	}
	const auto &entries = Vault::ForSession<Store>(&peer.session()).entries;
	const auto i = entries.find(peer.id);
	return (i != end(entries)) ? &i->second : nullptr;
}

void Apply(not_null<PeerData*> peer, Entry entry) {
	auto &store = Vault::ForSession<Store>(&peer->session());
	store.entries[peer->id] = std::move(entry);
	store.file.changed();
	peer->entinyRefreshLocalName();
}

void Editor(
		not_null<Ui::GenericBox*> box,
		not_null<Window::SessionController*> controller,
		not_null<PeerData*> peer) {
	box->setTitle(tr::lng_entiny_local_name());
	box->setWidth(st::boxWideWidth);
	const auto user = peer->asUser();
	const auto previous = Find(*peer);
	const auto add = [&](rpl::producer<QString> label, const QString &value,
			Ui::InputField::Mode mode) {
		return box->addRow(object_ptr<Ui::InputField>(
			box, st::defaultInputField, mode, std::move(label), value));
	};
	using Mode = Ui::InputField::Mode;
	const auto firstOriginal = user ? user->firstName : peer->name();
	const auto lastOriginal = user ? user->lastName : QString();
	const auto currentFirst = (previous && previous->hasName)
		? previous->first : firstOriginal;
	const auto currentLast = (previous && previous->hasName)
		? previous->last : lastOriginal;
	const auto currentAbout = peer->about();
	const auto first = add(
		user ? tr::lng_entiny_local_name_first() : tr::lng_entiny_local_name_title(),
		currentFirst,
		Mode::SingleLine);
	const auto last = user
		? add(tr::lng_entiny_local_name_last(), currentLast, Mode::SingleLine)
		: nullptr;
	const auto about = add(
		tr::lng_entiny_local_name_about(), currentAbout, Mode::MultiLine);
	const auto badge = add(
		tr::lng_entiny_local_badge(),
		previous ? previous->badge : QString(),
		Mode::SingleLine);
	badge->setMaxLength(32);
	const auto hadBadge = previous && !previous->badge.isEmpty();
	const auto hasName = previous && previous->hasName;
	const auto hasAbout = previous && previous->hasAbout;

	box->addButton(tr::lng_settings_save(), [=] {
		if (!Config::LocalNames.current()) {
			box->closeBox();
			return;
		}
		auto result = Entry();
		result.first = first->getLastText().trimmed();
		result.last = last ? last->getLastText().trimmed() : QString();
		result.full = langFullName(result.first, result.last);
		result.about = about->getLastText().trimmed();
		result.badge = badge->getLastText().trimmed();
		if (!result.badge.isEmpty()) {
			auto length = 0;
			if (!Ui::Emoji::Find(QStringView(result.badge), &length)
				|| length != result.badge.size()) {
				badge->showError();
				return;
			}
		}
		result.hasName = !result.full.isEmpty()
			&& (hasName || result.first != firstOriginal.trimmed()
				|| result.last != lastOriginal.trimmed());
		result.hasAbout = hasAbout || result.about != currentAbout.trimmed();
		Apply(peer, std::move(result));
		controller->showToast(tr::lng_entiny_local_name_saved(tr::now));
		box->closeBox();
	});
	box->addButton(tr::lng_cancel(), [=] { box->closeBox(); });
	if (hasName || hasAbout || hadBadge) {
		box->addLeftButton(tr::lng_entiny_order_reset(), [=] {
			Apply(peer, {});
			controller->showToast(tr::lng_entiny_local_name_removed(tr::now));
			box->closeBox();
		});
	}
}

}

QString Badge(const PeerData &peer) {
	const auto entry = Find(peer);
	return entry ? entry->badge : QString();
}

const QString *Name(const PeerData &peer) {
	const auto entry = Find(peer);
	return (entry && entry->hasName) ? &entry->full : nullptr;
}

const QString *ShortName(const PeerData &peer) {
	const auto entry = Find(peer);
	return (entry && entry->hasName)
		? (entry->first.isEmpty() ? &entry->last : &entry->first)
		: nullptr;
}

const QString *About(const PeerData &peer) {
	const auto entry = Find(peer);
	return (entry && entry->hasAbout) ? &entry->about : nullptr;
}

void AddAction(
		not_null<Window::SessionController*> controller,
		PeerData *peer,
		const Window::PeerMenuCallback &add) {
	if (!Config::LocalNames.current()
		|| !peer
		|| !peer->isLoaded()
		|| peer->isSelf()
		|| peer->isRepliesChat()
		|| peer->isVerifyCodes()
		|| peer->migrateTo()
		|| peer->monoforumBroadcast()) {
		return;
	}
	add(tr::lng_entiny_local_name(tr::now), [=] {
		controller->show(Box(Editor, controller, peer));
	}, &st::menuIconEdit);
}

}
