#include "entiny/edits/entiny_edits.h"

#include "base/unixtime.h"
#include "data/data_groups.h"
#include "data/data_session.h"
#include "entiny/config/entiny_config.h"
#include "entiny/deleted/entiny_archive_rules.h"
#include "entiny/edits/entiny_local_edit.h"
#include "entiny/vault/entiny_vault_file.h"
#include "entiny/vault/entiny_vault.h"
#include "history/history.h"
#include "history/history_item.h"
#include "history/history_item_components.h"
#include "lang/lang_keys.h"
#include "main/main_session.h"
#include "ui/layers/generic_box.h"
#include "ui/widgets/labels.h"
#include "ui/widgets/popup_menu.h"
#include "window/window_session_controller.h"
#include "styles/style_layers.h"
#include "styles/style_menu_icons.h"

#include <QtCore/QRegularExpression>

#include <set>

#include <range/v3/view/reverse.hpp>

namespace Entiny::Edits {
namespace {

constexpr auto kMaxVersions = 100;
constexpr auto kMaxMessages = 1000;
constexpr auto kStoreVersion = quint32(1);

class Chat final {
public:
	using Messages = base::flat_map<MsgId, std::vector<Version>>;
	Chat(not_null<::Main::Session*> session, PeerId peer,
		Fn<std::optional<Messages>()> read = nullptr);
	static std::optional<Messages> Decode(const std::optional<QByteArray> &bytes);

	[[nodiscard]] const std::vector<Version> *find(MsgId id) const;
	void set(MsgId id, const std::vector<Version> &list);
	const auto &messages() const { return _messages; }
	void prune(TimeId cutoff, Fn<void(MsgId, const std::vector<Version>&)> changed);
	void save();

private:
	bool _valid = false;

	Messages _messages;
	::Entiny::Vault::File _file;

};

Chat::Chat(
		not_null<::Main::Session*> session,
		PeerId peer,
		Fn<std::optional<Messages>()> read)
: _file(
	session,
	u"edits_"_q + QString::number(quint64(peer.value), 16),
	[=](QDataStream &stream) {
		stream << kStoreVersion << quint32(_messages.size());
		for (const auto &[id, list] : _messages) {
			stream << qint64(id.bare) << quint32(list.size());
			for (const auto &version : list) {
				stream << qint32(version.date);
				::Entiny::Vault::WriteText(stream, version.text);
			}
		}
	}) {
	auto parsed = read ? read() : Decode(_file.readChecked());
	_valid = parsed.has_value();
	if (parsed) {
		_messages = std::move(*parsed);
	}
}

const std::vector<Version> *Chat::find(MsgId id) const {
	const auto i = _messages.find(id);
	return (i != end(_messages)) ? &i->second : nullptr;
}

void Chat::set(MsgId id, const std::vector<Version> &list) {
	if (!_valid) {
		return;
	}
	if (list.empty()) {
		_messages.remove(id);
	} else {
		if (!_messages.contains(id) && _messages.size() >= kMaxMessages) {
			_messages.erase(_messages.begin());
		}
		_messages[id] = list;
	}
	_file.changed();
}

void Chat::prune(TimeId cutoff, Fn<void(MsgId, const std::vector<Version>&)> changed) {
	if (!_valid) {
		return;
	}
	auto modified = false;
	for (auto i = _messages.begin(); i != _messages.end();) {
		auto &versions = i->second;
		if (std::erase_if(versions, [=](const Version &version) { return version.date < cutoff; })) {
			modified = true;
			changed(i->first, versions);
		}
		if (versions.empty()) {
			i = _messages.erase(i);
		} else {
			++i;
		}
	}
	if (modified) {
		if (_messages.empty()) {
			_file.clear(true);
		} else {
			_file.changed();
			_file.save();
		}
	}
}

void Chat::save() {
	_file.save();
}

std::optional<Chat::Messages> Chat::Decode(const std::optional<QByteArray> &bytes) {
	if (!bytes) {
		return std::nullopt;
	} else if (bytes->isEmpty()) {
		return Messages();
	}
	auto stream = QDataStream(*bytes);
	stream.setVersion(QDataStream::Qt_5_1);
	auto version = quint32();
	auto count = quint32();
	stream >> version >> count;
	if (version != kStoreVersion || count > kMaxMessages) {
		return std::nullopt;
	}
	auto messages = Messages();
	for (auto i = quint32(); i != count; ++i) {
		auto id = qint64();
		auto versions = quint32();
		stream >> id >> versions;
		if (stream.status() != QDataStream::Ok || !id
			|| !versions || versions > kMaxVersions || messages.contains(MsgId(id))) {
			return std::nullopt;
		}
		auto list = std::vector<Version>();
		for (auto j = quint32(); j != versions; ++j) {
			auto date = qint32();
			stream >> date;
			auto text = Vault::ReadText(stream);
			if (stream.status() != QDataStream::Ok) {
				return std::nullopt;
			}
			list.push_back({ .date = date, .text = std::move(text) });
		}
		messages.emplace(MsgId(id), std::move(list));
	}
	if (!stream.atEnd() || stream.status() != QDataStream::Ok) {
		return std::nullopt;
	}
	return messages;
}

class Store final {
public:
	explicit Store(not_null<::Main::Session*> session);

	[[nodiscard]] Chat &chat(PeerId peer);
	void visit(Fn<void(PeerId, Chat&)> callback, Fn<void()> done);
	void save();

private:
	const not_null<::Main::Session*> _session;
	base::flat_map<PeerId, std::unique_ptr<Chat>> _chats;

};

Store::Store(not_null<::Main::Session*> session)
: _session(session) {
}

Chat &Store::chat(PeerId peer) {
	auto i = _chats.find(peer);
	if (i == end(_chats)) {
		i = _chats.emplace(
			peer,
			std::make_unique<Chat>(_session, peer)).first;
	}
	return *i->second;
}

void Store::visit(Fn<void(PeerId, Chat&)> callback, Fn<void()> done) {
	auto cached = std::vector<PeerId>();
	for (const auto &[peer, chat] : _chats) {
		cached.push_back(peer);
	}
	Vault::WalkPeerFiles(_session, u"edits_"_q, std::move(cached),
		[this, callback = std::move(callback)](PeerId peer, std::optional<QByteArray> bytes) -> Fn<void()> {
			return [this, callback, peer, parsed = Chat::Decode(bytes)]() mutable {
				if (const auto i = _chats.find(peer); i != _chats.end()) {
					callback(peer, *i->second);
				} else if (parsed && !parsed->empty()) {
					auto archived = Chat(_session, peer, [&] { return std::move(parsed); });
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

[[nodiscard]] Chat &For(not_null<HistoryItem*> item) {
	return ::Entiny::Vault::ForSession<Store>(
		&item->history()->session()
	).chat(item->history()->peer->id);
}

void Load(not_null<HistoryItem*> item) {
	if (item->entinyEdits || !item->isRegular()) {
		return;
	}
	if (const auto list = For(item).find(item->id)) {
		item->entinyEdits = std::make_shared<Versions>(Versions{ *list });
	}
}

[[nodiscard]] HistoryItem *Find(not_null<HistoryItem*> item) {
	Load(item);
	if (item->entinyEdits) {
		return item.get();
	}
	if (const auto group = item->history()->owner().groups().find(item)) {
		for (const auto &part : group->items) {
			Load(part);
			if (part->entinyEdits) {
				return part.get();
			}
		}
	}
	return nullptr;
}

[[nodiscard]] auto Words(const QString &text) {
	static const auto pattern = QRegularExpression(
		uR"(\s+|[\p{L}\p{N}_]+|.)"_q,
		QRegularExpression::DotMatchesEverythingOption);
	auto result = std::vector<QRegularExpressionMatch>();
	auto matches = pattern.globalMatch(text);
	while (matches.hasNext()) {
		result.push_back(matches.next());
	}
	return result;
}

void MarkChanges(TextWithEntities &older, TextWithEntities &newer) {
	if (older.text == newer.text) {
		return;
	}
	const auto oldWords = Words(older.text);
	const auto newWords = Words(newer.text);
	const auto width = newWords.size() + 1;
	const auto height = oldWords.size() + 1;
	if (height > 1500000 / width) {
		return;
	}
	auto lengths = std::vector<int>(width * height);
	for (auto i = oldWords.size(); i-- > 0;) {
		for (auto j = newWords.size(); j-- > 0;) {
			lengths[i * width + j] =
				(oldWords[i].capturedView() == newWords[j].capturedView())
				? lengths[(i + 1) * width + j + 1] + 1
				: std::max(lengths[(i + 1) * width + j], lengths[i * width + j + 1]);
		}
	}
	const auto mark = [](TextWithEntities &text, const auto &word, EntityType type) {
		if (!word.capturedView().trimmed().isEmpty()) {
			text.entities.emplace_back(
				type,
				int(word.capturedStart()),
				int(word.capturedLength()));
		}
	};
	auto i = size_t(0);
	auto j = size_t(0);
	while (i < oldWords.size() || j < newWords.size()) {
		if (i < oldWords.size() && j < newWords.size()
			&& oldWords[i].capturedView() == newWords[j].capturedView()) {
			++i;
			++j;
		} else if (j == newWords.size() || (i < oldWords.size()
			&& lengths[(i + 1) * width + j] >= lengths[i * width + j + 1])) {
			mark(older, oldWords[i++], EntityType::StrikeOut);
		} else {
			mark(newer, newWords[j++], EntityType::Underline);
		}
	}
}

void HistoryBox(
		not_null<::Ui::GenericBox*> box,
		std::vector<Version> list,
		std::optional<Version> current) {
	box->setTitle(tr::lng_entiny_edit_history());
	box->setWidth(st::boxWideWidth);
	const auto highlight = current.has_value();
	if (highlight) {
		list.push_back(std::move(*current));
		for (auto i = size_t(1); i < list.size(); ++i) {
			MarkChanges(list[i - 1].text, list[i].text);
		}
		for (auto &version : list) {
			ranges::stable_sort(version.text.entities, ranges::less(), &EntityInText::offset);
		}
	}
	for (const auto &version : ranges::views::reverse(list)) {
		box->addRow(object_ptr<::Ui::FlatLabel>(
			box,
			langDateTime(base::unixtime::parse(version.date)),
			st::defaultSubsectionTitle));
		const auto plain = version.text.text.isEmpty()
			? tr::lng_entiny_edit_history_no_text(tr::now)
			: version.text.text;
		const auto text = highlight && !version.text.text.isEmpty()
			? box->addRow(object_ptr<::Ui::FlatLabel>(
				box,
				rpl::single(version.text),
				st::boxLabel))
			: box->addRow(object_ptr<::Ui::FlatLabel>(
				box,
				plain,
				st::boxLabel));
		text->setBreakEverywhere(true);
		text->setSelectable(true);
	}
	box->addButton(tr::lng_close(), [=] {
		box->closeBox();
	});
}

} // namespace

std::optional<Version> Snapshot(not_null<const HistoryItem*> item) {
	if (!Config::KeepEditHistory.current() || !item->isRegular()
		|| !ArchiveRules::Allows(item, true)) {
		return std::nullopt;
	}
	const auto edited = item->Get<HistoryMessageEdited>();
	return Version{
		.date = (edited && edited->date) ? edited->date : item->date(),
		.text = ::Entiny::LocalEdit::ServerText(item),
	};
}

void Remember(not_null<HistoryItem*> item, std::optional<Version> &&was) {
	if (!was
		|| (was->text.text == ::Entiny::LocalEdit::ServerText(item).text)) {
		return;
	}
	Load(item);
	if (!item->entinyEdits) {
		item->entinyEdits = std::make_shared<Versions>();
	}
	auto &list = item->entinyEdits->list;
	if (list.size() >= kMaxVersions) {
		list.erase(list.begin());
	}
	list.push_back(std::move(*was));
	For(item).set(item->id, list);
}

void Restored(not_null<HistoryItem*> item) {
	if (!item->entinyEdits) {
		return;
	}
	auto &list = item->entinyEdits->list;
	if (!list.empty()
		&& (list.back().text.text
			== ::Entiny::LocalEdit::ServerText(item).text)) {
		list.pop_back();
		For(item).set(item->id, list);
	}
	if (list.empty()) {
		item->entinyEdits = nullptr;
	}
}

void PruneArchive(
		not_null<Main::Session*> session,
		TimeId cutoff,
		Fn<bool()> current,
		Fn<void()> done) {
	Vault::ForSession<Store>(session).visit([=](PeerId peer, Chat &chat) {
		if (!current()) {
			return;
		}
		chat.prune(cutoff, [=](MsgId msg, const std::vector<Version> &list) {
			if (const auto item = session->data().message(FullMsgId(peer, msg))) {
				item->entinyEdits = list.empty() ? nullptr : std::make_shared<Versions>(Versions{ list });
			}
		});
	}, std::move(done));
}

void VisitArchive(
		not_null<Main::Session*> session,
		Fn<void(FullMsgId, const Version&)> visit,
		Fn<void()> done) {
	Vault::ForSession<Store>(session).visit([visit = std::move(visit)](PeerId peer, const Chat &chat) {
		for (const auto &[id, versions] : chat.messages()) {
			for (const auto &version : versions) {
				visit(FullMsgId(peer, id), version);
			}
		}
	}, std::move(done));
}

void AddAction(
		not_null<::Ui::PopupMenu*> menu,
		not_null<::Window::SessionController*> controller,
		HistoryItem *item) {
	if (!Config::KeepEditHistory.current()
		|| !item
		|| (&item->history()->session() != &controller->session())) {
		return;
	}
	const auto found = Find(item);
	if (!found) {
		return;
	}
	const auto itemId = found->fullId();
	menu->addAction(tr::lng_entiny_edit_history(tr::now), [=] {
		const auto item = controller->session().data().message(itemId);
		if (item && item->entinyEdits) {
			controller->show(Box(
				HistoryBox,
				item->entinyEdits->list,
				Config::ShowEditHistoryDiff.current()
					? Snapshot(item)
					: std::nullopt));
		}
	}, &st::menuIconRestore);
}

} // namespace Entiny::Edits
