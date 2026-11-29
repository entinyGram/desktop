#include "entiny/chats/entiny_message_details.h"

#include "base/unixtime.h"
#include "data/data_document.h"
#include "data/data_media_types.h"
#include "data/data_peer.h"
#include "data/data_photo.h"
#include "data/data_session.h"
#include "entiny/config/entiny_config.h"
#include "history/history.h"
#include "history/history_item.h"
#include "history/history_item_components.h"
#include "lang/lang_keys.h"
#include "main/main_session.h"
#include "ui/layers/generic_box.h"
#include "ui/text/format_values.h"
#include "ui/widgets/labels.h"
#include "ui/widgets/popup_menu.h"
#include "window/window_session_controller.h"
#include "styles/style_layers.h"
#include "styles/style_menu_icons.h"

#include <QtGui/QClipboard>
#include <QtGui/QGuiApplication>

namespace Entiny::MessageDetails {
namespace {

[[nodiscard]] QString Line(const QString &label, const QString &value) {
	return label + u": "_q + value;
}

[[nodiscard]] QString Date(TimeId date) {
	return langDateTimeFull(base::unixtime::parse(date));
}

[[nodiscard]] QString PeerLine(
		const QString &label,
		not_null<PeerData*> peer) {
	return Line(
		label,
		u"%1 (%2)"_q.arg(
			peer->name(),
			QString::number(peer->id.value & PeerId::kChatTypeMask)));
}

[[nodiscard]] QString Resolution(int width, int height) {
	return Line(
		tr::lng_entiny_details_resolution(tr::now),
		u"%1x%2"_q.arg(width).arg(height));
}

[[nodiscard]] QStringList Collect(not_null<HistoryItem*> item) {
	auto result = QStringList();
	result.push_back(Line(
		tr::lng_entiny_details_message_id(tr::now),
		QString::number(item->id.bare)));
	result.push_back(Line(
		tr::lng_entiny_details_chat_id(tr::now),
		QString::number(
			item->history()->peer->id.value & PeerId::kChatTypeMask)));
	result.push_back(PeerLine(
		tr::lng_entiny_details_sender(tr::now),
		item->from()));
	result.push_back(Line(
		tr::lng_entiny_details_date(tr::now),
		Date(item->date())));
	if (const auto edited = item->Get<HistoryMessageEdited>()) {
		if (edited->date) {
			result.push_back(Line(
				tr::lng_entiny_details_edited(tr::now),
				Date(edited->date)));
		}
	}
	if (const auto forwarded = item->Get<HistoryMessageForwarded>()) {
		const auto from = tr::lng_entiny_details_forwarded_from(tr::now);
		if (const auto sender = forwarded->originalSender) {
			result.push_back(PeerLine(from, sender));
		} else if (const auto &hidden = forwarded->originalHiddenSenderInfo) {
			result.push_back(Line(from, hidden->name));
		}
		if (forwarded->originalDate) {
			result.push_back(Line(
				tr::lng_entiny_details_forwarded_date(tr::now),
				Date(forwarded->originalDate)));
		}
	}
	if (const auto views = item->viewsCount(); views > 0) {
		result.push_back(Line(
			tr::lng_entiny_details_views(tr::now),
			QString::number(views)));
	}
	if (const auto group = item->groupId()) {
		result.push_back(Line(
			tr::lng_entiny_details_album(tr::now),
			QString::number(group.value)));
	}
	const auto media = item->media();
	if (const auto document = media ? media->document() : nullptr) {
		if (const auto name = document->filename(); !name.isEmpty()) {
			result.push_back(Line(
				tr::lng_entiny_details_file_name(tr::now),
				name));
		}
		result.push_back(Line(
			tr::lng_entiny_details_file_type(tr::now),
			document->mimeString()));
		result.push_back(Line(
			tr::lng_entiny_details_file_size(tr::now),
			::Ui::FormatSizeText(document->size)));
		if (!document->dimensions.isEmpty()) {
			result.push_back(Resolution(
				document->dimensions.width(),
				document->dimensions.height()));
		}
		result.push_back(Line(
			tr::lng_entiny_details_media_id(tr::now),
			QString::number(document->id)));
	} else if (const auto photo = media ? media->photo() : nullptr) {
		result.push_back(Resolution(photo->width(), photo->height()));
		result.push_back(Line(
			tr::lng_entiny_details_media_id(tr::now),
			QString::number(photo->id)));
	}
	return result;
}

void DetailsBox(not_null<::Ui::GenericBox*> box, QString text) {
	box->setTitle(tr::lng_entiny_message_details());
	box->setWidth(st::boxWideWidth);
	const auto label = box->addRow(object_ptr<::Ui::FlatLabel>(
		box,
		text,
		st::boxLabel));
	label->setBreakEverywhere(true);
	label->setSelectable(true);
	box->addButton(tr::lng_close(), [=] {
		box->closeBox();
	});
	box->addLeftButton(tr::lng_group_invite_context_copy(), [=] {
		QGuiApplication::clipboard()->setText(text);
	});
}

} // namespace

void Show(
		not_null<::Window::SessionController*> controller,
		not_null<HistoryItem*> item) {
	controller->show(Box(DetailsBox, Collect(item).join(QChar('\n'))));
}

void AddAction(
		not_null<::Ui::PopupMenu*> menu,
		not_null<::Window::SessionController*> controller,
		HistoryItem *item) {
	if (!Config::MessageDetails.current()
		|| !item
		|| !item->isRegular()
		|| (&item->history()->session() != &controller->session())) {
		return;
	}
	const auto itemId = item->fullId();
	menu->addAction(tr::lng_entiny_message_details(tr::now), [=] {
		if (const auto item = controller->session().data().message(itemId)) {
			Show(controller, item);
		}
	}, &st::menuIconInfo);
}

} // namespace Entiny::MessageDetails
