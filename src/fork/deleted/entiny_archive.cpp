#include "entiny/deleted/entiny_archive.h"

#include "entiny/deleted/entiny_archive_media.h"

#include "base/unixtime.h"
#include "data/data_document.h"
#include "data/data_media_types.h"
#include "data/data_peer.h"
#include "data/data_session.h"
#include "entiny/vault/entiny_vault.h"
#include "entiny/config/entiny_config.h"
#include "entiny/edits/entiny_local_edit.h"
#include "entiny/vault/entiny_vault_file.h"
#include "history/history.h"
#include "history/history_item.h"
#include "history/view/history_view_element.h"
#include "lang/lang_keys.h"
#include "ui/boxes/confirm_box.h"
#include "ui/layers/generic_box.h"
#include "ui/text/format_values.h"
#include "ui/widgets/buttons.h"
#include "ui/widgets/labels.h"
#include "ui/wrap/vertical_layout.h"
#include "ui/widgets/menu/menu_add_action_callback.h"
#include "window/window_session_controller.h"
#include "styles/style_layers.h"
#include "styles/style_menu_icons.h"
#include "styles/style_settings.h"

#include <algorithm>

#include <range/v3/view/reverse.hpp>
#include <range/v3/view/take.hpp>

namespace Entiny::Archive {
namespace {

constexpr auto kVersion = quint32(1);
constexpr auto kMaxStored = 2000;
constexpr auto kPageSize = 200;

struct Record {
	MsgId id = 0;
	TimeId date = 0;
	TimeId deleted = 0;
	QString author;
	QString media;
	TextWithEntities text;
};

class Chat final {
public:
	Chat(not_null<::Main::Session*> session, PeerId peer, bool removed);

	[[nodiscard]] const std::vector<Record> &records() const;
	void add(Record record);
	void erase(MsgId id);
	void clear();
	void save();
	[[nodiscard]] bool hasMedia(MsgId id) const;
	void saveMedia(not_null<QWidget*> parent, MsgId id) const;

private:
	void load();
	void forgetMedia(MsgId id);

	const not_null<Main::Session*> _session;
	const PeerId _peer;
	const bool _removed;

	std::vector<Record> _records;
	::Entiny::Vault::File _file;

};

Chat::Chat(
		not_null<::Main::Session*> session,
		PeerId peer,
		bool removed)
: _session(session)
, _peer(peer)
, _removed(removed)
, _file(
	session,
	((removed ? u"removed_"_q : u"deleted_"_q)
		+ QString::number(quint64(peer.value), 16)),
	[=](QDataStream &stream) {
		stream << kVersion << quint32(_records.size());
		for (const auto &record : _records) {
			stream
				<< qint64(record.id.bare)
				<< qint32(record.date)
				<< qint32(record.deleted)
				<< record.author
				<< record.media;
			::Entiny::Vault::WriteText(stream, record.text);
		}
	}) {
	load();
}

const std::vector<Record> &Chat::records() const {
	return _records;
}

void Chat::add(Record record) {
	if (_records.size() >= kMaxStored) {
		forgetMedia(_records.front().id);
		_records.erase(_records.begin());
	}
	_records.push_back(std::move(record));
	_file.changed();
}

void Chat::erase(MsgId id) {
	forgetMedia(id);
	if (std::erase_if(_records, [=](const Record &record) {
		return record.id == id;
	})) {
		_file.changed();
	}
}

void Chat::clear() {
	for (const auto &record : _records) {
		forgetMedia(record.id);
	}
	_records.clear();
	_file.changed();
}

void Chat::save() {
	_file.save();
}

bool Chat::hasMedia(MsgId id) const {
	return !_removed && ArchiveMedia::Has(_session, FullMsgId(_peer, id));
}

void Chat::saveMedia(not_null<QWidget*> parent, MsgId id) const {
	ArchiveMedia::Save(parent, _session, FullMsgId(_peer, id));
}

void Chat::forgetMedia(MsgId id) {
	if (!_removed) {
		ArchiveMedia::Forget(_session, FullMsgId(_peer, id));
	}
}

void Chat::load() {
	const auto bytes = _file.read();
	if (bytes.isEmpty()) {
		return;
	}
	auto stream = QDataStream(bytes);
	stream.setVersion(QDataStream::Qt_5_1);
	auto version = quint32();
	auto count = quint32();
	stream >> version >> count;
	if (version != kVersion) {
		return;
	}
	for (auto i = quint32(); i != count; ++i) {
		auto id = qint64();
		auto date = qint32();
		auto deleted = qint32();
		auto record = Record();
		stream >> id >> date >> deleted >> record.author >> record.media;
		record.text = ::Entiny::Vault::ReadText(stream);
		if (stream.status() != QDataStream::Ok) {
			return;
		}
		record.id = id;
		record.date = date;
		record.deleted = deleted;
		_records.push_back(std::move(record));
	}
}

class Store final {
public:
	explicit Store(not_null<::Main::Session*> session, bool removed = false);

	[[nodiscard]] Chat &chat(PeerId peer);
	void save();

private:
	const not_null<::Main::Session*> _session;
	const bool _removed;
	base::flat_map<PeerId, std::unique_ptr<Chat>> _chats;

};

Store::Store(not_null<::Main::Session*> session, bool removed)
: _session(session)
, _removed(removed) {
}

Chat &Store::chat(PeerId peer) {
	auto i = _chats.find(peer);
	if (i == end(_chats)) {
		i = _chats.emplace(
			peer,
			std::make_unique<Chat>(_session, peer, _removed)).first;
	}
	return *i->second;
}

void Store::save() {
	for (const auto &[peer, chat] : _chats) {
		chat->save();
	}
}

struct RemovedStore {
	explicit RemovedStore(not_null<Main::Session*> session)
	: records(session, true)
	, index(session, u"removed_chats"_q, [this](QDataStream &stream) {
		stream << kVersion;
		for (const auto &[id, title] : names) {
			stream << SerializePeerId(id) << title;
		}
	}) {
		auto stream = QDataStream(index.read());
		stream.setVersion(QDataStream::Qt_5_1);
		auto version = quint32();
		stream >> version;
		while (version == kVersion && !stream.atEnd()) {
			auto id = quint64();
			auto title = QString();
			stream >> id >> title;
			if (!id || stream.status() != QDataStream::Ok) {
				break;
			}
			names.emplace(DeserializePeerId(id), std::move(title));
		}
	}

	void save() {
		records.save();
		index.save();
	}

	base::flat_map<PeerId, QString> names;
	Store records;
	Vault::File index;
};

[[nodiscard]] Chat &For(not_null<PeerData*> peer) {
	return ::Entiny::Vault::ForSession<Store>(&peer->session()).chat(
		peer->id);
}

[[nodiscard]] QString Describe(not_null<HistoryItem*> item) {
	const auto media = item->media();
	if (!media) {
		return QString();
	}
	const auto document = media->webpage() ? nullptr : media->document();
	if (document && !document->filename().isEmpty()) {
		return document->filename()
			+ u", "_q
			+ ::Ui::FormatSizeText(document->size);
	} else if (item->originalText().empty()) {
		return media->notificationText().text;
	}
	return media->photo() ? tr::lng_in_dlg_photo(tr::now) : QString();
}

void ArchiveBox(
		not_null<::Ui::GenericBox*> box,
		not_null<::Window::SessionController*> controller,
		not_null<Chat*> chat,
		QString removedTitle,
		Fn<void()> onClear) {
	box->setTitle(removedTitle.isEmpty()
		? tr::lng_entiny_deleted_archive()
		: rpl::single(removedTitle));
	box->setWidth(st::boxWideWidth);
	if (!removedTitle.isEmpty()) {
		box->addRow(object_ptr<::Ui::FlatLabel>(
			box,
			tr::lng_entiny_keep_removed_chats_opened(),
			st::boxLabel));
	}
	const auto rows = box->addRow(object_ptr<::Ui::VerticalLayout>(box));
	const auto more = box->addRow(object_ptr<::Ui::LinkButton>(
		box,
		tr::lng_stories_show_more(tr::now)));
	struct State {
		int limit = kPageSize;
		Fn<void()> update;
	};
	const auto state = box->lifetime().make_state<State>();
	state->update = [=] {
		rows->clear();
		const auto &records = chat->records();
		for (const auto &record : records
			| ranges::views::reverse
			| ranges::views::take(state->limit)) {
			rows->add(object_ptr<::Ui::FlatLabel>(
				rows,
				(record.author
					+ u", "_q
					+ langDateTime(base::unixtime::parse(record.date))),
				st::defaultSubsectionTitle));
			const auto label = [&](TextWithEntities text) {
				const auto shown = rows->add(object_ptr<::Ui::FlatLabel>(
					rows,
					rpl::single(std::move(text)),
					st::boxLabel));
				shown->setBreakEverywhere(true);
				shown->setSelectable(true);
			};
			if (!record.media.isEmpty()) {
				label({ record.media });
			}
			if (!record.text.empty()) {
				label(record.text);
			}
			if (chat->hasMedia(record.id)) {
				const auto save = rows->add(object_ptr<::Ui::LinkButton>(
					rows,
					tr::lng_save_file(tr::now)));
				save->setClickedCallback([=, id = record.id] {
					chat->saveMedia(box, id);
				});
			}
			const auto remove = rows->add(object_ptr<::Ui::LinkButton>(
				rows,
				tr::lng_entiny_archive_delete_entry(tr::now)));
			remove->setClickedCallback([=, id = record.id] {
				crl::on_main(box, [=] {
					chat->erase(id);
					if (chat->records().empty()) {
						box->closeBox();
					} else {
						state->update();
					}
				});
			});
		}
		more->setVisible(records.size() > state->limit);
	};
	more->setClickedCallback([=] {
		state->limit += kPageSize;
		state->update();
	});
	state->update();
	box->addButton(tr::lng_close(), [=] {
		box->closeBox();
	});
	box->addLeftButton(tr::lng_entiny_deleted_clear(), [=] {
		const auto weak = base::make_weak(box.get());
		controller->show(::Ui::MakeConfirmBox({
			.text = tr::lng_entiny_deleted_clear_sure(),
			.confirmed = [=](Fn<void()> close) {
				chat->clear();
				if (onClear) {
					onClear();
				}
				close();
				if (const auto strong = weak.get()) {
					strong->closeBox();
				}
			},
			.confirmText = tr::lng_box_delete(),
		}));
	});
}

} // namespace

static Record FromItem(not_null<HistoryItem*> item) {
	return {
		.id = item->id,
		.date = item->date(),
		.deleted = base::unixtime::now(),
		.author = item->from()->name(),
		.media = Describe(item),
		.text = ::Entiny::LocalEdit::ServerText(item),
	};
}

void Add(not_null<HistoryItem*> item) {
	For(item->history()->peer).add(FromItem(item));
	ArchiveMedia::Keep(item);
}

void CaptureRemovedChat(not_null<PeerData*> peer) {
	if (!Config::KeepRemovedChats.current() || peer->migrateTo()) {
		return;
	}
	const auto history = peer->owner().historyLoaded(peer);
	if (!history || history->blocks.empty()) {
		return;
	}
	auto &store = Vault::ForSession<RemovedStore>(&peer->session());
	auto &chat = store.records.chat(peer->id);
	auto records = std::vector<Record>();
	for (const auto &block : history->blocks | ranges::views::reverse) {
		for (const auto &view : block->messages | ranges::views::reverse) {
			const auto item = view->data();
			if (item->isRegular() && !item->isService() && !item->isEphemeral()
				&& IsServerMsgId(item->id)) {
				records.push_back(FromItem(item));
				if (records.size() == kMaxStored) {
					break;
				}
			}
		}
		if (records.size() == kMaxStored) {
			break;
		}
	}
	if (records.empty()) {
		return;
	}
	chat.clear();
	for (auto &record : records | ranges::views::reverse) {
		chat.add(std::move(record));
	}
	store.names[peer->id] = peer->name();
	chat.save();
	store.index.changed();
	store.index.save();
}

void ForgetRemovedChat(not_null<PeerData*> peer) {
	if (!Config::KeepRemovedChats.current()) {
		return;
	}
	auto &store = Vault::ForSession<RemovedStore>(&peer->session());
	if (store.names.remove(peer->id)) {
		auto &chat = store.records.chat(peer->id);
		chat.clear();
		chat.save();
		store.index.changed();
		store.index.save();
	}
}

void RemovedChatsBox(
		not_null<::Ui::GenericBox*> box,
		not_null<::Window::SessionController*> controller) {
	box->setTitle(tr::lng_entiny_keep_removed_chats());
	box->setWidth(st::boxWideWidth);
	auto &store = Vault::ForSession<RemovedStore>(&controller->session());
	for (const auto &[id, title] : store.names) {
		const auto chat = &store.records.chat(id);
		if (chat->records().empty()) {
			continue;
		}
		const auto name = title.isEmpty() ? QString::number(id.value) : title;
		const auto row = box->addRow(object_ptr<::Ui::LinkButton>(box, name));
		row->setClickedCallback([=, &store] {
			controller->show(Box(
				ArchiveBox,
				controller,
				chat,
				name,
				Fn<void()>([=, &store] {
					store.names.remove(id);
					store.index.changed();
				})));
		});
	}
	box->addButton(tr::lng_close(), [=] { box->closeBox(); });
}

void AddAction(
		not_null<::Window::SessionController*> controller,
		PeerData *peer,
		const ::Ui::Menu::MenuCallback &addAction) {
	if (!Config::KeepDeletedMessages.current()
		|| !peer
		|| For(peer).records().empty()) {
		return;
	}
	addAction(tr::lng_entiny_deleted_archive(tr::now), [=] {
		controller->show(Box(ArchiveBox, controller, &For(peer), QString(), nullptr));
	}, &st::menuIconDelete);
}

} // namespace Entiny::Archive
