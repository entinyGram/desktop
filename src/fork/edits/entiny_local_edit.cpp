#include "entiny/edits/entiny_local_edit.h"

#include "chat_helpers/compose/compose_show.h"
#include "chat_helpers/message_field.h"
#include "data/data_groups.h"
#include "data/data_session.h"
#include "entiny/config/entiny_config.h"
#include "entiny/vault/entiny_vault_file.h"
#include "history/history.h"
#include "history/history_item.h"
#include "lang/lang_keys.h"
#include "ui/layers/generic_box.h"
#include "ui/widgets/fields/input_field.h"
#include "ui/widgets/popup_menu.h"
#include "window/window_session_controller.h"
#include "styles/style_layers.h"
#include "styles/style_menu_icons.h"
#include "styles/style_widgets.h"

namespace Entiny::LocalEdit {
namespace {

constexpr auto kVersion = quint32(1);

struct Entry {
	TextWithEntities original;
	TextWithEntities edited;
};

[[nodiscard]] TextWithEntities WithoutHighlight(TextWithEntities text) {
	// entiny: stored text may come back with syntax highlight entities added.
	text.entities.erase(
		ranges::remove(
			text.entities,
			EntityType::Colorized,
			&EntityInText::type),
		text.entities.end());
	return text;
}

void Show(not_null<HistoryItem*> item, const TextWithEntities &text) {
	item->setText(text);
	item->history()->owner().requestItemTextRefresh(item);
	item->invalidateChatListEntry();
}

class Store final {
public:
	explicit Store(not_null<::Main::Session*> session);

	[[nodiscard]] Entry *find(FullMsgId id);
	void set(FullMsgId id, Entry entry);
	void remove(FullMsgId id);
	void changed();
	void save();

private:
	void load();
	void toggled(not_null<::Main::Session*> session);

	base::flat_map<FullMsgId, Entry> _entries;
	::Entiny::Vault::File _file;
	rpl::lifetime _lifetime;

};

Store::Store(not_null<::Main::Session*> session)
: _file(session, u"local_edits"_q, [=](QDataStream &stream) {
	stream << kVersion << quint32(_entries.size());
	for (const auto &[id, entry] : _entries) {
		stream << quint64(id.peer.value) << qint64(id.msg.bare);
		::Entiny::Vault::WriteText(stream, entry.original);
		::Entiny::Vault::WriteText(stream, entry.edited);
	}
}) {
	load();
	Config::LocalMessageEdit.changes(
	) | rpl::on_next([=] {
		toggled(session);
	}, _lifetime);
}

void Store::toggled(not_null<::Main::Session*> session) {
	// entiny: loaded items must hold the server text while the toggle is off.
	const auto enabled = Config::LocalMessageEdit.current();
	for (auto &pair : _entries) {
		const auto item = session->data().message(pair.first);
		if (!item) {
			continue;
		}
		auto &entry = pair.second;
		if (!enabled) {
			Show(item, entry.original);
			continue;
		}
		auto plain = WithoutHighlight(item->originalText());
		if (plain != entry.edited && plain != entry.original) {
			entry.original = std::move(plain);
			changed();
		}
		Show(item, entry.edited);
	}
}

Entry *Store::find(FullMsgId id) {
	const auto i = _entries.find(id);
	return (i != end(_entries)) ? &i->second : nullptr;
}

void Store::set(FullMsgId id, Entry entry) {
	_entries[id] = std::move(entry);
	_file.changed();
}

void Store::remove(FullMsgId id) {
	if (_entries.remove(id)) {
		_file.changed();
	}
}

void Store::changed() {
	_file.changed();
}

void Store::save() {
	_file.save();
}

void Store::load() {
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
		auto peer = quint64();
		auto msg = qint64();
		stream >> peer >> msg;
		auto entry = Entry{
			.original = ::Entiny::Vault::ReadText(stream),
			.edited = ::Entiny::Vault::ReadText(stream),
		};
		if (stream.status() != QDataStream::Ok) {
			return;
		}
		_entries.emplace(
			FullMsgId(PeerId(PeerIdHelper{ peer }), MsgId(msg)),
			std::move(entry));
	}
}

[[nodiscard]] Store &For(not_null<const HistoryItem*> item) {
	return ::Entiny::Vault::ForSession<Store>(&item->history()->session());
}

[[nodiscard]] bool CanEdit(not_null<HistoryItem*> item) {
	return item->isRegular()
		&& !item->isService()
		&& (!item->originalText().empty() || For(item).find(item->fullId()));
}

[[nodiscard]] HistoryItem *Target(not_null<HistoryItem*> item) {
	if (const auto group = item->history()->owner().groups().find(item)) {
		for (const auto &part : group->items) {
			if (CanEdit(part)) {
				return part.get();
			}
		}
	}
	return CanEdit(item) ? item.get() : nullptr;
}

void Reset(not_null<HistoryItem*> item) {
	auto &store = For(item);
	const auto found = store.find(item->fullId());
	if (!found) {
		return;
	}
	const auto original = found->original;
	store.remove(item->fullId());
	Show(item, original);
}

void EditBox(
		not_null<::Ui::GenericBox*> box,
		not_null<::Window::SessionController*> controller,
		FullMsgId id) {
	const auto item = controller->session().data().message(id);
	if (!item) {
		box->closeBox();
		return;
	}
	const auto &current = item->originalText();
	box->setTitle(tr::lng_entiny_local_edit_title());
	box->setWidth(st::boxWideWidth);
	const auto field = box->addRow(object_ptr<::Ui::InputField>(
		box,
		st::defaultInputField,
		::Ui::InputField::Mode::MultiLine,
		tr::lng_entiny_local_edit_about(),
		TextWithTags{
			current.text,
			TextUtilities::ConvertEntitiesToTextTags(current.entities),
		}));
	InitMessageFieldHandlers(
		controller,
		field,
		::ChatHelpers::PauseReason::Layer,
		[](not_null<DocumentData*>) { return true; });
	box->setFocusCallback([=] {
		field->setFocusFast();
	});
	box->addButton(tr::lng_settings_save(), [=] {
		const auto item = controller->session().data().message(id);
		if (item) {
			const auto value = field->getTextWithAppliedMarkdown();
			auto edited = TextWithEntities{
				value.text,
				TextUtilities::ConvertTextTagsToEntities(value.tags),
			};
			TextUtilities::Trim(edited);
			if (edited.empty()) {
				Reset(item);
			} else {
				auto &store = For(item);
				const auto found = store.find(id);
				const auto original = found
					? found->original
					: WithoutHighlight(item->originalText());
				store.set(id, { original, edited });
				Show(item, edited);
			}
		}
		box->closeBox();
	});
	box->addButton(tr::lng_cancel(), [=] {
		box->closeBox();
	});
}

} // namespace

TextWithEntities Apply(
		not_null<HistoryItem*> item,
		TextWithEntities text) {
	if (!Config::LocalMessageEdit.current() || !item->isRegular()) {
		return text;
	}
	auto &store = For(item);
	const auto found = store.find(item->fullId());
	if (!found) {
		return text;
	}
	auto plain = WithoutHighlight(text);
	if (plain != found->edited && plain != found->original) {
		found->original = std::move(plain);
		store.changed();
	}
	return found->edited;
}

const TextWithEntities &ServerText(not_null<const HistoryItem*> item) {
	if (Config::LocalMessageEdit.current() && item->isRegular()) {
		if (const auto found = For(item).find(item->fullId())) {
			return found->original;
		}
	}
	return item->originalText();
}

void AddAction(
		not_null<::Ui::PopupMenu*> menu,
		not_null<::Window::SessionController*> controller,
		HistoryItem *item) {
	if (!Config::LocalMessageEdit.current()
		|| !item
		|| (&item->history()->session() != &controller->session())) {
		return;
	}
	const auto target = Target(item);
	if (!target) {
		return;
	}
	const auto id = target->fullId();
	menu->addAction(tr::lng_entiny_local_edit(tr::now), [=] {
		controller->show(Box(EditBox, controller, id));
	}, &st::menuIconEdit);
	if (For(target).find(id)) {
		menu->addAction(tr::lng_entiny_local_edit_reset(tr::now), [=] {
			if (const auto item = controller->session().data().message(id)) {
				Reset(item);
			}
		}, &st::menuIconRestore);
	}
}

} // namespace Entiny::LocalEdit
