#include "entiny/chats/entiny_mention_separator.h"

#include "data/data_peer.h"
#include "entiny/config/entiny_config.h"
#include "entiny/vault/entiny_vault.h"
#include "entiny/vault/entiny_vault_file.h"
#include "lang/lang_keys.h"
#include "ui/layers/generic_box.h"
#include "ui/widgets/checkbox.h"
#include "styles/style_layers.h"
#include "styles/style_widgets.h"
#include "ui/widgets/fields/input_field.h"

#include <QtGui/QTextCursor>
#include <QtGui/QTextDocument>

namespace Entiny::Chats {
namespace {

const auto kKey = u"mention_separator"_q;

struct Separator {
	explicit Separator(not_null<Main::Session*> session)
	: bytes(Vault::Read(session->local(), kKey))
	, text(bytes.isEmpty() ? u","_q : QString::fromUtf8(bytes.mid(1))) {
	}

	void save() {
	}

	QByteArray bytes;
	QString text;
};

} // namespace

void SeparateMention(
		not_null<Ui::InputField*> field,
		not_null<PeerData*> peer) {
	if (!Config::MentionSeparator.current()
		|| (peer->isBot() && !Config::MentionSeparatorBots.current())) {
		return;
	}
	auto separator = Vault::ForSession<Separator>(&peer->session()).text;
	if (separator.endsWith(' ')) {
		separator.chop(1);
	}
	if (separator.isEmpty()) {
		return;
	}
	auto cursor = field->textCursor();
	const auto position = cursor.position();
	if (position < 1
		|| cursor.document()->characterAt(position - 1)
			!= QChar(QChar::Space)) {
		return;
	}
	// entiny: take the space's format so the comma stays out of the mention tag.
	const auto format = cursor.charFormat();
	cursor.setPosition(position - 1);
	cursor.insertText(separator, format);
}

void ChooseMentionSeparator(
		not_null<Ui::GenericBox*> box,
		not_null<Main::Session*> session) {
	box->setTitle(tr::lng_entiny_mention_separator_picker());
	box->setWidth(st::boxWideWidth);
	const auto choices = std::array{
		u","_q, u"."_q, u":"_q, QString(),
	};
	const auto &current = Vault::ForSession<Separator>(session).text;
	const auto i = ranges::find(choices, current);
	const auto selected = int(i - choices.begin());
	const auto custom = int(choices.size());
	const auto group = std::make_shared<Ui::RadiobuttonGroup>(selected);
	const auto labels = std::array{
		tr::lng_entiny_mention_sep_comma,
		tr::lng_entiny_mention_sep_period,
		tr::lng_entiny_mention_sep_colon,
		tr::lng_entiny_mention_sep_space,
		tr::lng_entiny_mention_sep_custom,
	};
	for (auto index = 0; index < int(labels.size()); ++index) {
		box->addRow(object_ptr<Ui::Radiobutton>(
			box,
			group,
			index,
			labels[index](tr::now)));
	}
	const auto input = box->addRow(object_ptr<Ui::InputField>(
		box,
		st::defaultInputField,
		tr::lng_entiny_mention_sep_hint(),
		current));
	group->value() | rpl::on_next([=](int index) {
		input->setVisible(index == custom);
	}, input->lifetime());
	box->addButton(tr::lng_settings_save(), [=] {
		const auto chosen = group->current();
		auto &state = Vault::ForSession<Separator>(session);
		state.text = (chosen == custom) ? input->getLastText() : choices[chosen];
		Vault::Write(session->local(), kKey, QByteArray(1, '1') + state.text.toUtf8());
		box->closeBox();
	});
	box->addButton(tr::lng_cancel(), [=] { box->closeBox(); });
}

} // namespace Entiny::Chats
