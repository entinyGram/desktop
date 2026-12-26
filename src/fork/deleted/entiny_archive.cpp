#include "entiny/deleted/entiny_archive.h"

#include "entiny/deleted/entiny_archive_media.h"

#include "base/timer.h"
#include "base/unixtime.h"
#include "core/file_utilities.h"
#include "mainwindow.h"
#include "data/data_document.h"
#include "data/data_media_types.h"
#include "data/data_peer.h"
#include "data/data_session.h"
#include "entiny/vault/entiny_vault.h"
#include "entiny/config/entiny_config.h"
#include "entiny/deleted/entiny_archive_rules.h"
#include "entiny/edits/entiny_local_edit.h"
#include "entiny/edits/entiny_edits.h"
#include "entiny/restrictions/entiny_restrictions.h"
#include "entiny/vault/entiny_vault_file.h"
#include "history/history.h"
#include "history/history_item.h"
#include "history/view/history_view_element.h"
#include "lang/lang_keys.h"
#include "ui/boxes/confirm_box.h"
#include "ui/layers/generic_box.h"
#include "ui/text/format_values.h"
#include "ui/widgets/buttons.h"
#include "ui/widgets/fields/input_field.h"
#include "ui/widgets/labels.h"
#include "ui/wrap/vertical_layout.h"
#include "ui/widgets/menu/menu_add_action_callback.h"
#include "window/window_session_controller.h"
#include "styles/style_layers.h"
#include "styles/style_menu_icons.h"
#include "styles/style_settings.h"
#include "styles/style_widgets.h"

#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QSaveFile>

#include <algorithm>
#include <optional>
#include <map>
#include <mutex>
#include <chrono>
#include <set>

#include <range/v3/view/reverse.hpp>
#include <rpl/event_stream.h>

namespace Entiny::Archive {
namespace {

constexpr auto kVersion = quint32(2);
const auto kRecentName = u"deleted_recent"_q;
const auto kRetentionKey = u"archive_retention_days"_q;
rpl::event_stream<> RetentionChanged;
std::mutex ClockMutex;
TimeId ServerSample = 0;
std::chrono::steady_clock::time_point SampleTaken;

TimeId ServerNow() {
	const auto lock = std::lock_guard(ClockMutex);
	const auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
		std::chrono::steady_clock::now() - SampleTaken);
	return (ServerSample > 0 && elapsed >= std::chrono::seconds(0)
		&& elapsed < std::chrono::minutes(15))
		? ServerSample + TimeId(elapsed.count())
		: 0;
}
constexpr auto kRecentWriteDelay = 60 * crl::time(1000);
constexpr auto kMaxStored = 2000;
constexpr auto kMaxRecent = 1024;
constexpr auto kRecentAge = 7 * 24 * 60 * 60;
constexpr auto kMaxRecentText = 4096;
constexpr auto kPageSize = 200;
constexpr auto kSearchDelay = crl::time(200);

struct Record {
	MsgId id = 0;
	TimeId date = 0;
	TimeId deleted = 0;
	QString author;
	QString media;
	TextWithEntities text;
	bool copyRestricted = false;
};

class Chat final {
public:
	Chat(not_null<::Main::Session*> session, PeerId peer, bool removed,
		Fn<std::optional<std::vector<Record>>()> read = nullptr);
	static std::optional<std::vector<Record>> Decode(const std::optional<QByteArray> &bytes);

	[[nodiscard]] bool valid() const { return _valid; }

	[[nodiscard]] const std::vector<Record> &records() const;
	void add(Record record);
	void erase(MsgId id);
	void clear();
	void prune(TimeId cutoff);
	void save();
	[[nodiscard]] bool copyRestricted(const Record &record) const;
	[[nodiscard]] bool canCopy(const Record &record) const;
	[[nodiscard]] bool hasMedia(MsgId id) const;
	void saveMedia(not_null<QWidget*> parent, MsgId id) const;

private:
	void forgetMedia(MsgId id);

	const not_null<Main::Session*> _session;
	const PeerId _peer;
	const bool _removed;

	bool _valid = false;
	std::vector<Record> _records;
	::Entiny::Vault::File _file;

};

Chat::Chat(
		not_null<::Main::Session*> session,
		PeerId peer,
		bool removed,
		Fn<std::optional<std::vector<Record>>()> read)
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
			stream << record.copyRestricted;
		}
	}) {
	auto parsed = read ? read() : Decode(_file.readChecked());
	_valid = parsed.has_value();
	if (parsed) {
		_records = std::move(*parsed);
	}
}

const std::vector<Record> &Chat::records() const {
	return _records;
}

void Chat::add(Record record) {
	if (!_valid) {
		return;
	}
	std::erase_if(_records, [&](const Record &old) {
		return old.id == record.id;
	});
	if (_records.size() >= kMaxStored) {
		forgetMedia(_records.front().id);
		_records.erase(_records.begin());
	}
	_records.push_back(std::move(record));
	_file.changed();
}

void Chat::erase(MsgId id) {
	if (!_valid) {
		return;
	}
	forgetMedia(id);
	if (std::erase_if(_records, [=](const Record &record) {
		return record.id == id;
	})) {
		_file.changed();
	}
}

void Chat::clear() {
	if (!_valid) {
		return;
	}
	for (const auto &record : _records) {
		forgetMedia(record.id);
	}
	_records.clear();
	_file.changed();
}

void Chat::prune(TimeId cutoff) {
	if (!_valid) {
		return;
	}
	const auto removed = std::erase_if(_records, [&](const Record &record) {
		if (!record.deleted || record.deleted >= cutoff) {
			return false;
		}
		forgetMedia(record.id);
		return true;
	});
	if (!removed) {
		return;
	}
	if (_records.empty()) {
		_file.clear(true);
	} else {
		_file.changed();
		_file.save();
	}
}

void Chat::save() {
	_file.save();
}

bool Chat::copyRestricted(const Record &record) const {
	const auto peer = _session->data().peerLoaded(_peer);
	return record.copyRestricted || !peer || !peer->allowsForwarding();
}

bool Chat::canCopy(const Record &record) const {
	return Restrictions::CopyBypassed() || !copyRestricted(record);
}

bool Chat::hasMedia(MsgId id) const {
	return ArchiveMedia::Has(_session, FullMsgId(_peer, id), _removed);
}

void Chat::saveMedia(not_null<QWidget*> parent, MsgId id) const {
	ArchiveMedia::Save(parent, _session, FullMsgId(_peer, id), _removed);
}

void Chat::forgetMedia(MsgId id) {
	ArchiveMedia::Forget(_session, FullMsgId(_peer, id), _removed);
}

std::optional<std::vector<Record>> Chat::Decode(const std::optional<QByteArray> &bytes) {
	if (!bytes) {
		return std::nullopt;
	} else if (bytes->isEmpty()) {
		return std::vector<Record>();
	}
	auto stream = QDataStream(*bytes);
	stream.setVersion(QDataStream::Qt_5_1);
	auto version = quint32();
	auto count = quint32();
	stream >> version >> count;
	if ((version != 1 && version != kVersion) || count > kMaxStored) {
		return std::nullopt;
	}
	auto records = std::vector<Record>();
	auto ids = std::set<MsgId>();
	for (auto i = quint32(); i != count; ++i) {
		auto id = qint64();
		auto record = Record();
		stream >> id >> record.date >> record.deleted >> record.author >> record.media;
		record.text = Vault::ReadText(stream);
		if (version == kVersion) {
			stream >> record.copyRestricted;
		} else {
			record.copyRestricted = true;
		}
		record.id = id;
		if (stream.status() != QDataStream::Ok || !IsServerMsgId(record.id)
			|| !ids.insert(record.id).second) {
			return std::nullopt;
		}
		records.push_back(std::move(record));
	}
	if (stream.status() != QDataStream::Ok || !stream.atEnd()) {
		return std::nullopt;
	}
	return records;
}

class Store final {
public:
	explicit Store(not_null<::Main::Session*> session, bool removed = false);

	[[nodiscard]] Chat &chat(PeerId peer);
	void visit(Fn<void(PeerId, Chat&)> callback, Fn<void()> done);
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

void Store::visit(Fn<void(PeerId, Chat&)> callback, Fn<void()> done) {
	auto cached = std::vector<PeerId>();
	for (const auto &[peer, chat] : _chats) {
		cached.push_back(peer);
	}
	Vault::WalkPeerFiles(_session, _removed ? u"removed_"_q : u"deleted_"_q, std::move(cached),
		[this, callback = std::move(callback)](PeerId peer, std::optional<QByteArray> bytes) -> Fn<void()> {
			return [this, callback, peer, parsed = Chat::Decode(bytes)]() mutable {
				if (const auto i = _chats.find(peer); i != _chats.end()) {
					callback(peer, *i->second);
				} else if (parsed && !parsed->empty()) {
					auto archived = Chat(_session, peer, _removed, [&] { return std::move(parsed); });
					callback(peer, archived);
				}
			};
		}, std::move(done));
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
		const auto bytes = index.readChecked();
		if (!bytes || bytes->isEmpty()) {
			indexValid = bytes.has_value();
			return;
		}
		auto stream = QDataStream(*bytes);
		stream.setVersion(QDataStream::Qt_5_1);
		auto version = quint32();
		stream >> version;
		auto loaded = base::flat_map<PeerId, QString>();
		while (version == kVersion && !stream.atEnd()) {
			auto id = quint64();
			auto title = QString();
			stream >> id >> title;
			if (!id || stream.status() != QDataStream::Ok
				|| !loaded.emplace(DeserializePeerId(id), std::move(title)).second) {
				return;
			}
		}
		indexValid = (version == kVersion) && stream.status() == QDataStream::Ok && stream.atEnd();
		if (indexValid) {
			names = std::move(loaded);
		}
	}

	void save() {
		records.save();
		index.save();
	}

	bool indexValid = false;
	base::flat_map<PeerId, QString> names;
	Store records;
	Vault::File index;
};

enum class EntryType {
	Deleted,
	Removed,
	Edit,
};

struct ArchiveEntry {
	EntryType type;
	FullMsgId id;
	QString chat;
	const Record &record;
	bool copyRestricted;
};

void VisitArchive(
		not_null<Main::Session*> session,
		Fn<void(const ArchiveEntry&)> callback,
		Fn<void()> done) {
	const auto name = [=](PeerId id) {
		const auto peer = session->data().peerLoaded(id);
		return peer ? peer->name() : QString::number(quint64(id.value));
	};
	auto &removed = Vault::ForSession<RemovedStore>(session);
	const auto visit = [=, &removed](EntryType type) {
		return [=, &removed](PeerId peer, const Chat &chat) {
			const auto title = removed.names.find(peer);
			const auto label = (type == EntryType::Removed && title != removed.names.end())
				? title->second : name(peer);
			for (const auto &record : chat.records()) {
				callback({ type, FullMsgId(peer, record.id), label, record, chat.copyRestricted(record) });
			}
		};
	};
	const auto visitEdits = [=] {
		Edits::VisitArchive(session, [=](FullMsgId id, const Edits::Version &version) {
			const auto item = session->data().message(id);
			const auto restricted = !item || Restrictions::IsCopyRestricted(item);
			const auto record = Record{
				.id = id.msg,
				.date = version.date,
				.author = item ? item->from()->name() : QString(),
				.text = version.text,
				.copyRestricted = restricted,
			};
			callback({ EntryType::Edit, id, name(id.peer), record, restricted });
		}, done);
	};
	Vault::ForSession<Store>(session).visit(visit(EntryType::Deleted), [=, &removed] {
		removed.records.visit(visit(EntryType::Removed), visitEdits);
	});
}

[[nodiscard]] FullMsgId RecentKey(FullMsgId id) {
	return peerIsChannel(id.peer) ? id : FullMsgId(PeerId(), id.msg);
}

constexpr auto kRecentVersion = quint32(3);

struct RecentEntry {
	FullMsgId id;
	PeerId sender;
	Record record;
};

class Recent final : public base::has_weak_ptr {
public:
	explicit Recent(not_null<Main::Session*> session);

	[[nodiscard]] bool accepts(FullMsgId id, TimeId date) const;
	void remember(RecentEntry entry);
	void forget(FullMsgId id);
	void forgetPeer(PeerId peer);
	[[nodiscard]] std::optional<RecentEntry> take(FullMsgId id);
	void save();

private:
	using Entries = std::map<FullMsgId, RecentEntry>;
	using DateKey = std::pair<TimeId, FullMsgId>;

	void insert(RecentEntry entry);
	void erase(Entries::iterator i, bool invalidate = true);
	void flushAsync();
	[[nodiscard]] static QByteArray Serialize(const Entries &entries);

	const Storage::Account &_local;
	Entries _entries;
	std::set<DateKey> _dates;
	base::Timer _timer;
	uint64 _revision = 0;
	bool _dirty = false;
	bool _pending = false;
	bool _valid = false;
	rpl::lifetime _lifetime;
};

Recent::Recent(not_null<Main::Session*> session)
: _local(session->local())
, _timer([this] { flushAsync(); }) {
	const auto bytes = Vault::ReadChecked(_local, kRecentName);
	if (bytes && bytes->isEmpty()) {
		_valid = true;
	} else if (bytes) {
		auto stream = QDataStream(*bytes);
		stream.setVersion(QDataStream::Qt_5_1);
		auto version = quint32();
		auto count = quint32();
		stream >> version >> count;
		if ((version >= 1 && version <= kRecentVersion) && count <= kMaxRecent) {
			auto loaded = std::vector<RecentEntry>();
			auto ids = std::set<FullMsgId>();
			for (auto i = quint32(); i != count; ++i) {
				auto peer = quint64();
				auto message = qint64();
				auto entry = RecentEntry();
				stream >> peer >> message >> entry.record.date
					>> entry.record.author >> entry.record.media >> entry.record.text.text;
				if (version >= kVersion) {
					stream >> entry.record.copyRestricted;
				} else {
					entry.record.copyRestricted = true;
				}
				if (version >= kRecentVersion) {
					auto sender = quint64();
					stream >> sender;
					entry.sender = DeserializePeerId(sender);
				}
				if (stream.status() != QDataStream::Ok || !peer || !IsServerMsgId(MsgId(message))) {
					break;
				}
				entry.id = FullMsgId(DeserializePeerId(peer), MsgId(message));
				entry.record.id = entry.id.msg;
				if (!ids.insert(RecentKey(entry.id)).second) {
					break;
				}
				loaded.push_back(std::move(entry));
			}
			_valid = loaded.size() == count && stream.status() == QDataStream::Ok && stream.atEnd();
			if (_valid) {
				const auto now = ServerNow();
				for (auto &entry : loaded) {
					if (!now || entry.record.date >= now - kRecentAge) {
						insert(std::move(entry));
					}
				}
			}
		}
	}
	Config::KeepDeletedMessages.changes() | rpl::on_next([=] {
		if (!Config::KeepDeletedMessages.current()) {
			_entries.clear();
			_dates.clear();
			_timer.cancel();
			++_revision;
			_dirty = false;
			_pending = false;
			_valid = true;
		}
	}, _lifetime);
}

QByteArray Recent::Serialize(const Entries &entries) {
	auto bytes = QByteArray();
	auto stream = QDataStream(&bytes, QIODevice::WriteOnly);
	stream.setVersion(QDataStream::Qt_5_1);
	const auto withSender = std::any_of(entries.begin(), entries.end(), [](const auto &pair) {
		return pair.second.sender != PeerId();
	});
	stream << (withSender ? kRecentVersion : kVersion) << quint32(entries.size());
	for (const auto &[key, entry] : entries) {
		const auto &[id, sender, record] = entry;
		stream
			<< SerializePeerId(id.peer)
			<< qint64(id.msg.bare)
			<< qint32(record.date)
			<< record.author
			<< record.media
			<< record.text.text
			<< record.copyRestricted;
		if (withSender) {
			stream << SerializePeerId(sender);
		}
	}
	return bytes;
}

void Recent::insert(RecentEntry entry) {
	const auto key = RecentKey(entry.id);
	if (const auto i = _entries.find(key); i != _entries.end()) {
		_dates.erase(DateKey(i->second.record.date, key));
	}
	_dates.emplace(entry.record.date, key);
	_entries.insert_or_assign(key, std::move(entry));
}

bool Recent::accepts(FullMsgId id, TimeId date) const {
	const auto key = RecentKey(id);
	return _valid && (_entries.size() < kMaxRecent
		|| _entries.contains(key)
		|| DateKey(date, key) > *_dates.begin());
}

void Recent::remember(RecentEntry entry) {
	if (_entries.size() == kMaxRecent && !_entries.contains(RecentKey(entry.id))) {
		erase(_entries.find(_dates.begin()->second), false);
	}
	insert(std::move(entry));
	_dirty = true;
	if (!_timer.isActive()) {
		_timer.callOnce(kRecentWriteDelay);
	}
}

void Recent::erase(Entries::iterator i, bool invalidate) {
	_dates.erase(DateKey(i->second.record.date, i->first));
	_entries.erase(i);
	if (invalidate) {
		++_revision;
	}
	_dirty = true;
	if (!_timer.isActive()) {
		_timer.callOnce(kRecentWriteDelay);
	}
}

void Recent::forget(FullMsgId id) {
	if (const auto i = _entries.find(RecentKey(id)); i != _entries.end()) {
		erase(i);
	}
}

void Recent::forgetPeer(PeerId peer) {
	for (auto i = _entries.begin(); i != _entries.end();) {
		if (i->second.id.peer == peer) {
			erase(i++);
		} else {
			++i;
		}
	}
	if (_dirty) {
		flushAsync();
	}
}

std::optional<RecentEntry> Recent::take(FullMsgId id) {
	const auto i = _entries.find(RecentKey(id));
	if (i == _entries.end()) {
		return std::nullopt;
	}
	auto result = i->second;
	erase(i);
	return result;
}

void Recent::flushAsync() {
	if (!_dirty) {
		return;
	}
	_dirty = false;
	_pending = true;
	const auto revision = ++_revision;
	auto prepare = Vault::PrepareWrite(_local, kRecentName);
	crl::async([weak = base::make_weak(this), entries = _entries,
			revision, prepare = std::move(prepare)] {
		auto publish = prepare(Serialize(entries));
		crl::on_main([weak, revision, publish = std::move(publish)] {
			if (const auto strong = weak.get(); strong && strong->_revision == revision) {
				publish();
				strong->_pending = false;
			}
		});
	});
}

void Recent::save() {
	if (_dirty || _pending) {
		Vault::Write(_local, kRecentName, Serialize(_entries));
	}
}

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
	::Ui::InputField *search = nullptr;
	if (removedTitle.isEmpty()) {
		const auto top = box->setPinnedToTopContent(
			object_ptr<::Ui::VerticalLayout>(box));
		search = top->add(object_ptr<::Ui::InputField>(
			top,
			st::defaultInputField,
			tr::lng_entiny_deleted_search()),
			st::boxRowPadding);
		box->setFocusCallback([field = search] {
			field->setFocusFast();
		});
	} else {
		box->addRow(object_ptr<::Ui::FlatLabel>(
			box,
			tr::lng_entiny_keep_removed_chats_opened(),
			st::boxLabel));
	}
	const auto rows = box->addRow(object_ptr<::Ui::VerticalLayout>(box));
	const auto empty = search
		? box->addRow(object_ptr<::Ui::FlatLabel>(
			box,
			tr::lng_entiny_deleted_search_empty(),
			st::boxLabel))
		: nullptr;
	const auto noRecords = search
		? box->addRow(object_ptr<::Ui::FlatLabel>(
			box, tr::lng_entiny_deleted_archive_empty(), st::boxLabel))
		: nullptr;
	const auto more = box->addRow(object_ptr<::Ui::LinkButton>(
		box,
		tr::lng_stories_show_more(tr::now)));
	struct State {
		int limit = kPageSize;
		QString query;
		base::Timer searchTimer;
		Fn<void()> update;
	};
	const auto state = box->lifetime().make_state<State>();
	state->update = [=] {
		rows->clear();
		const auto &query = state->query;
		auto matches = 0;
		for (const auto &record : chat->records() | ranges::views::reverse) {
			if (!query.isEmpty()
				&& !record.text.text.contains(query, Qt::CaseInsensitive)
				&& !record.author.contains(query, Qt::CaseInsensitive)
				&& !record.media.contains(query, Qt::CaseInsensitive)) {
				continue;
			}
			if (++matches > state->limit) {
				break;
			}
			rows->add(object_ptr<::Ui::FlatLabel>(
				rows,
				(record.author
					+ u", "_q
					+ langDateTime(base::unixtime::parse(record.date))),
				st::defaultSubsectionTitle));
			const auto canCopy = chat->canCopy(record);
			const auto label = [&](TextWithEntities text) {
				const auto shown = rows->add(object_ptr<::Ui::FlatLabel>(
					rows,
					rpl::single(std::move(text)),
					st::boxLabel));
				shown->setBreakEverywhere(true);
				shown->setSelectable(canCopy);
				if (!canCopy) {
					shown->setContextMenuHook([](Ui::FlatLabel::ContextMenuRequest) {});
				}
			};
			if (!record.media.isEmpty()) {
				label({ record.media });
			}
			if (!record.text.empty()) {
				label(record.text);
			}
			if (canCopy && chat->hasMedia(record.id)) {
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
		if (empty) {
			const auto hasRecords = !chat->records().empty();
			empty->setVisible(hasRecords && matches == 0);
			noRecords->setVisible(!hasRecords);
		}
		more->setVisible(matches > state->limit);
	};
	Config::AllowProtectedCopy.changes() | rpl::on_next([=] {
		state->update();
	}, box->lifetime());
	if (search) {
		const auto applySearch = [=] {
			state->searchTimer.cancel();
			const auto query = search->getLastText().trimmed();
			if (state->query != query) {
				state->query = query;
				state->limit = kPageSize;
				state->update();
				if (rows->count()) {
					box->scrollToWidget(rows->widgetAt(0));
				}
			}
		};
		state->searchTimer.setCallback(applySearch);
		search->changes() | rpl::on_next([=] {
			if (search->getLastText().trimmed().isEmpty()) {
				applySearch();
			} else {
				state->searchTimer.callOnce(kSearchDelay);
			}
		}, box->lifetime());
		search->submits() | rpl::on_next(applySearch, box->lifetime());
	}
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
		.deleted = ServerNow(),
		.author = item->from()->name(),
		.media = Describe(item),
		.text = ::Entiny::LocalEdit::ServerText(item),
		.copyRestricted = Restrictions::IsCopyRestricted(item),
	};
}

void Add(not_null<HistoryItem*> item) {
	auto &chat = For(item->history()->peer);
	if (!chat.valid()) {
		return;
	}
	chat.add(FromItem(item));
	ArchiveMedia::Keep(item);
	Forget(item);
}

int RetentionDays() {
	const auto stored = StoredList(kRetentionKey);
	const auto days = stored.isEmpty() ? 0 : stored.first().toInt();
	return (days == 7 || days == 30 || days == 90) ? days : 0;
}

void SetRetentionDays(int days) {
	StoreList(kRetentionKey, QJsonArray{ days });
	RetentionChanged.fire({});
}

void ObserveServerTime(TimeId now) {
	const auto lock = std::lock_guard(ClockMutex);
	if (now > ServerSample) {
		ServerSample = now;
		SampleTaken = std::chrono::steady_clock::now();
	}
}

void WatchRecent(not_null<Main::Session*> session) {
	ArchiveMedia::WatchLimit(session);
	const auto timer = session->lifetime().make_state<base::Timer>();
	const auto generation = session->lifetime().make_state<uint64>();
	timer->setCallback([=] {
		const auto days = RetentionDays();
		if (!days) {
			return;
		}
		const auto now = ServerNow();
		if (!now) {
			timer->callOnce(30 * crl::time(1000));
			return;
		}
		const auto cutoff = now - days * 24 * 60 * 60;
		const auto token = ++*generation;
		const auto current = [=] { return *generation == token && ServerNow(); };
		const auto prune = [=](PeerId, Chat &chat) {
			if (current()) {
				chat.prune(cutoff);
			}
		};
		const auto finish = [=] {
			if (*generation == token) {
				timer->callOnce(60 * 60 * crl::time(1000));
			}
		};
		Vault::ForSession<Store>(session).visit(prune, [=] {
			if (!current()) {
				finish();
				return;
			}
			Vault::ForSession<RemovedStore>(session).records.visit(prune, [=] {
				if (current()) {
					Edits::PruneArchive(session, cutoff, current, finish);
				} else {
					finish();
				}
			});
		});
	});
	const auto schedule = [=] {
		++*generation;
		timer->cancel();
		if (RetentionDays()) {
			timer->callOnce(1);
		}
	};
	RetentionChanged.events() | rpl::on_next(schedule, session->lifetime());
	schedule();
	Config::KeepDeletedMessages.value() | rpl::on_next([=](bool keep) {
		if (!keep) {
			Vault::Remove(session->local(), kRecentName);
		}
	}, session->lifetime());
}

void ForgetRecent(not_null<PeerData*> peer) {
	if (Config::KeepDeletedMessages.current()) {
		Vault::ForSession<Recent>(&peer->session()).forgetPeer(peer->id);
	}
}

void Remember(not_null<HistoryItem*> item) {
	if (const auto now = ServerNow(); now && item->date() < now - kRecentAge) {
		return;
	}
	const auto id = item->fullId();
	auto &recent = Vault::ForSession<Recent>(&item->history()->session());
	if (!recent.accepts(id, item->date())) {
		return;
	}
	auto record = Record{
		.id = item->id,
		.date = item->date(),
		.author = item->from()->name(),
		.media = Describe(item),
		.text = { ::Entiny::LocalEdit::ServerText(item).text.left(kMaxRecentText) },
		.copyRestricted = Restrictions::IsCopyRestricted(item),
	};
	if (record.text.empty() && record.media.isEmpty()) {
		Forget(item);
		return;
	}
	if (!record.text.text.isEmpty() && record.text.text.at(record.text.text.size() - 1).isHighSurrogate()) {
		record.text.text.chop(1);
	}
	recent.remember({
		.id = id,
		.sender = Config::ArchiveRulesEnabled.current() ? item->from()->id : PeerId(),
		.record = std::move(record),
	});
}

void Forget(not_null<HistoryItem*> item) {
	if (!IsServerMsgId(item->id)) {
		return;
	}
	Vault::ForSession<Recent>(&item->history()->session()).forget(item->fullId());
}

void Recover(not_null<Main::Session*> session, FullMsgId id) {
	if (!Config::KeepDeletedMessages.current() || !session->entinyReady() || !IsServerMsgId(id.msg)) {
		return;
	}
	auto entry = Vault::ForSession<Recent>(session).take(id);
	const auto now = ServerNow();
	if (!entry || (now && entry->record.date < now - kRecentAge)) {
		return;
	}
	if (!ArchiveRules::AllowsDeleted(session, entry->id.peer, entry->sender)) {
		return;
	}
	auto &chat = Vault::ForSession<Store>(session).chat(entry->id.peer);
	if (!chat.valid()) {
		return;
	}
	entry->record.deleted = ServerNow();
	chat.add(std::move(entry->record));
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
	if (!store.indexValid || !chat.valid()) {
		return;
	}
	auto records = std::vector<Record>();
	auto attachments = std::vector<not_null<HistoryItem*>>();
	for (const auto &block : history->blocks | ranges::views::reverse) {
		for (const auto &view : block->messages | ranges::views::reverse) {
			const auto item = view->data();
			if (item->isRegular() && !item->isService() && !item->isEphemeral()
				&& IsServerMsgId(item->id)) {
				records.push_back(FromItem(item));
				if (attachments.size() < 48 && Config::KeepRemovedChatMedia.current()
					&& item->media()) {
					attachments.push_back(item);
				}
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
	ArchiveMedia::KeepRemoved(&peer->session(), attachments);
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

void ExportJson(not_null<Window::SessionController*> controller) {
	const auto weak = base::make_weak(controller);
	FileDialog::GetWritePath(
		controller->widget().get(),
		tr::lng_entiny_archive_export_json(tr::now),
		u"JSON (*.json)"_q,
		u"entinygram-archive.json"_q,
		[weak](QString &&path) {
			const auto controller = weak.get();
			if (!controller || path.isEmpty()) {
				return;
			}
			struct Row {
				EntryType type;
				FullMsgId id;
				QString chat;
				Record record;
				bool restricted;
			};
			const auto rows = std::make_shared<std::vector<Row>>();
			VisitArchive(&controller->session(), [rows](const ArchiveEntry &entry) {
				rows->push_back({ entry.type, entry.id, entry.chat, entry.record, entry.copyRestricted });
			}, [weak, path = std::move(path), rows] {
				if (!weak.get()) {
					return;
				}
				const auto bypass = Restrictions::CopyBypassed();
				crl::async([weak, path, rows, bypass] {
					auto file = QSaveFile(path);
					const auto write = [&](const QByteArray &bytes) {
						return file.write(bytes) == bytes.size();
					};
					auto saved = file.open(QIODevice::WriteOnly)
						&& write("{\"version\":1,\"entries\":[");
					auto first = true;
					for (const auto &entry : *rows) {
						if (!saved) {
							break;
						}
						if (entry.restricted && !bypass) {
							continue;
						}
						const auto &record = entry.record;
						auto entities = QJsonArray();
						for (const auto &entity : record.text.entities) {
							entities.push_back(QJsonObject{
								{ u"type"_q, int(entity.type()) },
								{ u"offset"_q, entity.offset() },
								{ u"length"_q, entity.length() },
								{ u"data"_q, entity.data() },
							});
						}
						const auto json = QJsonObject{
							{ u"kind"_q, (entry.type == EntryType::Edit) ? u"edit"_q
								: (entry.type == EntryType::Removed) ? u"removed_chat"_q : u"deleted"_q },
							{ u"chat"_q, entry.chat },
							{ u"peer_id"_q, QString::number(quint64(entry.id.peer.value)) },
							{ u"message_id"_q, QString::number(entry.id.msg.bare) },
							{ u"date"_q, record.date },
							{ u"archived_at"_q, record.deleted },
							{ u"author"_q, record.author },
							{ u"media"_q, record.media },
							{ u"text"_q, record.text.text },
							{ u"entities"_q, std::move(entities) },
						};
						saved = (first || write(",")) && write(QJsonDocument(json).toJson(QJsonDocument::Compact));
						first = false;
					}
					saved = saved && write("]}") && file.commit();
					crl::on_main([weak, saved] {
						if (const auto controller = weak.get()) {
							controller->showToast(saved
								? tr::lng_entiny_archive_export_done(tr::now)
								: tr::lng_entiny_archive_export_failed(tr::now));
						}
					});
				});
			});
		});
}

void GlobalSearchBox(
		not_null<Ui::GenericBox*> box,
		not_null<Window::SessionController*> controller) {
	static constexpr auto kSearchPage = 40;
	box->setTitle(tr::lng_entiny_archive_global_search());
	box->setWidth(st::boxWideWidth);
	const auto top = box->setPinnedToTopContent(object_ptr<Ui::VerticalLayout>(box));
	const auto search = top->add(object_ptr<Ui::InputField>(
		top, st::defaultInputField, tr::lng_entiny_deleted_search()), st::boxRowPadding);
	box->setFocusCallback([=] { search->setFocusFast(); });
	const auto rows = box->addRow(object_ptr<Ui::VerticalLayout>(box));
	const auto empty = box->addRow(object_ptr<Ui::FlatLabel>(
		box, tr::lng_entiny_deleted_search_empty(), st::boxLabel));
	empty->hide();
	const auto more = box->addRow(object_ptr<Ui::LinkButton>(box, tr::lng_stories_show_more(tr::now)));
	more->hide();
	struct SearchResult {
		EntryType type;
		QString chat;
		QString author;
		QString media;
		QString text;
		TimeId date = 0;
		TimeId order = 0;
		bool restricted = false;
	};
	struct State {
		std::shared_ptr<std::vector<SearchResult>> snapshot;
		std::vector<size_t> matches;
		std::vector<std::pair<Ui::FlatLabel*, bool>> labels;
		size_t shown = 0;
		uint64 query = 0;
	};
	const auto state = box->lifetime().make_state<State>();
	const auto weak = base::make_weak(box.get());
	const auto copy = [](Ui::FlatLabel *label, bool restricted) {
		const auto allowed = Restrictions::CopyBypassed() || !restricted;
		label->setSelectable(allowed);
		label->setContextMenuHook(allowed
			? Fn<void(Ui::FlatLabel::ContextMenuRequest)>()
			: Fn<void(Ui::FlatLabel::ContextMenuRequest)>([](auto) {}));
	};
	const auto append = [=] {
		const auto end = std::min(state->shown + kSearchPage, state->matches.size());
		while (state->shown < end) {
			const auto &entry = (*state->snapshot)[state->matches[state->shown++]];
			const auto kind = entry.type == EntryType::Edit
				? tr::lng_entiny_edit_history(tr::now)
				: entry.type == EntryType::Removed
				? tr::lng_entiny_keep_removed_chats(tr::now)
				: tr::lng_entiny_deleted_archive(tr::now);
			rows->add(object_ptr<Ui::FlatLabel>(rows, entry.chat + u" · "_q + kind
				+ u" · "_q + langDateTime(base::unixtime::parse(entry.date)), st::defaultSubsectionTitle));
			const auto text = (entry.author.isEmpty() ? QString() : entry.author + u"\n"_q)
				+ (entry.media.isEmpty() ? QString() : entry.media + u"\n"_q) + entry.text;
			if (!text.isEmpty()) {
				const auto label = rows->add(object_ptr<Ui::FlatLabel>(rows, text, st::boxLabel));
				label->setBreakEverywhere(true);
				copy(label, entry.restricted);
				state->labels.emplace_back(label, entry.restricted);
			}
		}
		empty->setVisible(state->matches.empty());
		more->setVisible(state->shown < state->matches.size());
	};
	const auto filter = [=] {
		if (!state->snapshot) {
			return;
		}
		const auto token = ++state->query;
		const auto query = search->getLastText().trimmed();
		more->hide();
		crl::async([=, snapshot = state->snapshot] {
			auto matches = std::vector<size_t>();
			for (auto i = size_t(); i != snapshot->size(); ++i) {
				const auto &entry = (*snapshot)[i];
				if (entry.chat.contains(query, Qt::CaseInsensitive)
					|| entry.author.contains(query, Qt::CaseInsensitive)
					|| entry.media.contains(query, Qt::CaseInsensitive)
					|| entry.text.contains(query, Qt::CaseInsensitive)) {
					matches.push_back(i);
				}
			}
			crl::on_main([=, matches = std::move(matches)]() mutable {
				if (!weak.get() || state->query != token) {
					return;
				}
				state->labels.clear();
				rows->clear();
				state->shown = 0;
				state->matches = std::move(matches);
				append();
			});
		});
	};
	const auto snapshot = std::make_shared<std::vector<SearchResult>>();
	VisitArchive(&controller->session(), [weak, snapshot](const ArchiveEntry &entry) {
		if (weak.get()) {
			const auto &record = entry.record;
			snapshot->push_back({ entry.type, entry.chat, record.author, record.media,
				record.text.text, record.date, record.deleted ? record.deleted : record.date,
				entry.copyRestricted });
		}
	}, [=] {
		if (!weak.get()) {
			return;
		}
		crl::async([=] {
			std::ranges::stable_sort(*snapshot, std::greater<>(), &SearchResult::order);
			crl::on_main([=] {
				if (weak.get()) {
					state->snapshot = snapshot;
					filter();
				}
			});
		});
	});
	const auto timer = box->lifetime().make_state<base::Timer>();
	timer->setCallback(filter);
	search->changes() | rpl::on_next([=] {
		timer->callOnce(kSearchDelay);
	}, box->lifetime());
	more->setClickedCallback(append);
	Config::AllowProtectedCopy.changes() | rpl::on_next([=] {
		for (const auto &[label, restricted] : state->labels) {
			copy(label, restricted);
		}
	}, box->lifetime());
	box->addButton(tr::lng_close(), [=] { box->closeBox(); });
}

void AddAction(
		not_null<::Window::SessionController*> controller,
		PeerData *peer,
		const ::Ui::Menu::MenuCallback &addAction) {
	if (!Config::KeepDeletedMessages.current()
		|| !peer) {
		return;
	}
	addAction(tr::lng_entiny_deleted_archive(tr::now), [=] {
		controller->show(Box(ArchiveBox, controller, &For(peer), QString(), nullptr));
	}, &st::menuIconDelete);
}

} // namespace Entiny::Archive
