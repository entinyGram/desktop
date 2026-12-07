#include "entiny/restrictions/entiny_media_resend.h"

#include "api/api_common.h"
#include "api/api_sending.h"
#include "apiwrap.h"
#include "core/file_location.h"
#include "data/data_chat_participant_status.h"
#include "data/data_document.h"
#include "data/data_document_media.h"
#include "data/data_media_types.h"
#include "data/data_peer.h"
#include "data/data_photo.h"
#include "data/data_photo_media.h"
#include "data/data_session.h"
#include "data/data_thread.h"
#include "data/data_user.h"
#include "data/data_web_page.h"
#include "entiny/config/entiny_config.h"
#include "entiny/restrictions/entiny_restrictions.h"
#include "history/history.h"
#include "history/history_item.h"
#include "lang/lang_keys.h"
#include "main/main_session.h"
#include "storage/localimageloader.h"
#include "ui/widgets/popup_menu.h"
#include "ui/image/image.h"
#include "window/window_peer_menu.h"
#include "window/window_session_controller.h"
#include "styles/style_menu_icons.h"

#include <QtCore/QBuffer>
#include <QtCore/QCryptographicHash>
#include <QtCore/QDateTime>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>

namespace Entiny::MediaResend {
namespace {

[[nodiscard]] WebPageData *Preview(HistoryItem *item) {
	if (!item || !item->isRegular() || Restrictions::ForbidsCopy(item)) {
		return nullptr;
	}
	const auto media = item->media();
	const auto page = media ? media->webpage() : nullptr;
	return (page && (page->photo || page->document)) ? page : nullptr;
}

constexpr auto kMaxResendBytes = Restrictions::kMaxViewOnceResendBytes;

[[nodiscard]] Data::Media *EligibleViewOnce(HistoryItem *item) {
	if (!Config::ResendViewOnce.current() || !item
		|| !Restrictions::KeepsViewOnce(item)
		|| Restrictions::ForbidsCopy(item)) {
		return nullptr;
	}
	const auto media = item->media();
	return media->ttlSecondsSingleView() ? media : nullptr;
}

[[nodiscard]] Data::Media *LocalViewOnce(HistoryItem *item) {
	const auto media = EligibleViewOnce(item);
	if (!media) {
		return nullptr;
	}
	if (const auto photo = media->photo()) {
		const auto view = photo->activeMediaView();
		return ((view && view->loaded()) || !Restrictions::SavedOneTimeCopy(item).isEmpty())
			? media : nullptr;
	}
	if (const auto document = media->document()) {
		if (document->size > kMaxResendBytes) {
			return nullptr;
		}
		if (const auto view = document->activeMediaView(); view && !view->bytes().isEmpty()) {
			return media;
		}
		const auto &location = document->location(true);
		return ((!location.isEmpty() && !location.inMediaCache())
			|| !Restrictions::SavedOneTimeCopy(item).isEmpty())
			? media : nullptr;
	}
	return nullptr;
}

struct ViewOnceSource {
	QByteArray bytes;
	QImage picture;
	Core::FileLocation location;
	Restrictions::ViewOnceCopy fallback;
};

[[nodiscard]] ViewOnceSource PrepareViewOnce(not_null<HistoryItem*> item, not_null<Data::Media*> media) {
	if (const auto photo = media->photo()) {
		const auto view = photo->activeMediaView();
		if (view && view->loaded()) {
			auto bytes = view->imageBytes(Data::PhotoSize::Large);
			const auto image = bytes.isEmpty() ? view->image(Data::PhotoSize::Large) : nullptr;
			return { .bytes = std::move(bytes), .picture = image ? image->original() : QImage() };
		}
	}
	if (const auto document = media->document()) {
		if (const auto view = document->activeMediaView()) {
			if (const auto bytes = view->bytes(); !bytes.isEmpty()) {
				return { .bytes = bytes };
			}
		}
		const auto &location = document->location(true);
		if (!location.isEmpty() && !location.inMediaCache()) {
			return { .location = location, .fallback = Restrictions::SavedOneTimeCopy(item) };
		}
	}
	return { .fallback = Restrictions::SavedOneTimeCopy(item) };
}

[[nodiscard]] QByteArray ReadViewOnce(ViewOnceSource source) {
	if (!source.bytes.isEmpty()) {
		return std::move(source.bytes);
	}
	if (!source.picture.isNull()) {
		auto bytes = QByteArray();
		auto buffer = QBuffer(&bytes);
		return (buffer.open(QIODevice::WriteOnly) && source.picture.save(&buffer, "JPG"))
			? bytes
			: QByteArray();
	}
	if (source.location.check() && source.location.accessEnable()) {
		const auto &path = source.location.name();
		auto file = QFile(path);
		auto bytes = QByteArray();
		if (!QFileInfo(path).isSymLink() && file.open(QIODevice::ReadOnly)
			&& file.size() == source.location.size && file.size() <= kMaxResendBytes) {
			bytes = file.read(kMaxResendBytes + 1);
			if (bytes.size() != source.location.size || file.error() != QFileDevice::NoError
				|| QFileInfo(path).isSymLink() || !source.location.check()) {
				bytes.clear();
			}
		}
		file.close();
		source.location.accessDisable();
		if (!bytes.isEmpty()) {
			return bytes;
		}
	}
	const auto &copy = source.fallback;
	if (copy.isEmpty()) {
		return {};
	}
	const auto matches = [&] {
		const auto info = QFileInfo(copy.path);
		return info.isFile() && !info.isSymLink() && info.size() == copy.size
			&& info.lastModified().toMSecsSinceEpoch() == copy.modified;
	};
	auto file = QFile(copy.path);
	if (!matches() || !file.open(QIODevice::ReadOnly) || file.size() != copy.size) {
		return {};
	}
	auto bytes = file.read(copy.size + 1);
	return (bytes.size() == copy.size && file.error() == QFileDevice::NoError && matches()
		&& QCryptographicHash::hash(bytes, QCryptographicHash::Sha256) == copy.sha256)
		? std::move(bytes) : QByteArray();
}

[[nodiscard]] bool CanResend(
		not_null<Data::Thread*> thread,
		ChatRestriction permission) {
	const auto peer = thread->peer();
	const auto user = peer->asUser();
	return Data::CanSend(thread, permission)
		&& !peer->slowmodeSecondsLeft()
		&& !peer->starsPerMessageChecked()
		&& (!user || !user->hasStarsPerMessage() || user->messageMoneyRestrictionsKnown());
}

[[nodiscard]] Api::SendAction ResendAction(not_null<Data::Thread*> thread) {
	auto action = Api::SendAction(thread);
	action.replyTo.monoforumPeerId = thread->monoforumPeerId();
	action.clearDraft = false;
	return action;
}

bool SendPreview(
		not_null<Window::SessionController*> controller,
		not_null<Data::Thread*> thread,
		FullMsgId source) {
	const auto item = controller->session().data().message(source);
	const auto page = Preview(item);
	if (!Config::SendLinkPreviewMedia.current() || !page
		|| controller->showFrozenError()) {
		return false;
	}
	const auto permission = page->document
		? page->document->requiredSendRight()
		: ChatRestriction::SendPhotos;
	if (!CanResend(thread, permission)) {
		controller->showToast(tr::lng_entiny_send_preview_failed(tr::now));
		return false;
	}
	auto message = Api::MessageToSend(ResendAction(thread));
	const auto origin = Data::FileOrigin(source);
	if (const auto document = page->document) {
		Api::SendExistingDocument(std::move(message), document, std::nullopt, origin);
	} else {
		Api::SendExistingPhoto(std::move(message), page->photo, std::nullopt, origin);
	}
	return true;
}

bool SendViewOnce(
		not_null<Window::SessionController*> controller,
		not_null<Data::Thread*> thread,
		FullMsgId source) {
	const auto item = controller->session().data().message(source);
	const auto media = LocalViewOnce(item);
	if (controller->showFrozenError()) {
		return false;
	}
	const auto document = media ? media->document() : nullptr;
	const auto rights = document
		? document->requiredSendRight()
		: ChatRestriction::SendPhotos;
	if (!media || !CanResend(thread, rights)) {
		controller->showToast(tr::lng_entiny_resend_view_once_failed(tr::now));
		return false;
	}
	const auto type = media->photo() ? SendMediaType::Photo : SendMediaType::File;
	const auto voice = document && document->isVoiceMessage();
	const auto round = document && document->isVideoMessage();
	const auto duration = document ? document->duration() : crl::time();
	const auto waveform = voice && document->voice()
		? document->voice()->waveform
		: VoiceWaveform();
	crl::async([weak = base::make_weak(controller), target = base::make_weak(thread),
			source, type, rights, voice, round, duration, waveform, input = PrepareViewOnce(item, media)]() mutable {
		auto bytes = ReadViewOnce(std::move(input));
		crl::on_main([=, bytes = std::move(bytes)] {
			const auto strong = weak.get();
			const auto thread = target.get();
			if (!strong || !thread || strong->showFrozenError()) {
				return;
			}
			if (bytes.isEmpty() || bytes.size() > kMaxResendBytes
				|| !EligibleViewOnce(strong->session().data().message(source))
				|| !CanResend(thread, rights)) {
				strong->showToast(tr::lng_entiny_resend_view_once_failed(tr::now));
				return;
			}
			auto &api = strong->session().api();
			auto action = ResendAction(thread);
			if (voice || round) {
				api.sendVoiceMessage(bytes, waveform, duration, round, nullptr, action);
			} else {
				api.sendFile(bytes, type, action);
			}
		});
	});
	return true;
}

using Send = bool(*)(
	not_null<Window::SessionController*>,
	not_null<Data::Thread*>,
	FullMsgId);

void AddRecipientAction(
		not_null<Ui::PopupMenu*> menu,
		not_null<Window::SessionController*> controller,
		FullMsgId id,
		tr::phrase<> label,
		Send send) {
	menu->addAction(label(tr::now), [=] {
		const auto weak = base::make_weak(controller);
		Window::ShowChooseRecipientBox(controller, [=](not_null<Data::Thread*> thread) {
			const auto strong = weak.get();
			return strong && send(strong, thread, id);
		}, label());
	}, &st::menuIconForward);
}

} // namespace

void AddViewOnceAction(
		not_null<Ui::PopupMenu*> menu,
		not_null<Window::SessionController*> controller,
		HistoryItem *item) {
	if (item && &item->history()->session() == &controller->session()
		&& LocalViewOnce(item)) {
		AddRecipientAction(menu, controller, item->fullId(),
			tr::lng_entiny_resend_view_once, SendViewOnce);
	}
}

void AddPreviewAction(
		not_null<Ui::PopupMenu*> menu,
		not_null<Window::SessionController*> controller,
		HistoryItem *item) {
	if (!item || &item->history()->session() != &controller->session()
		|| !Config::SendLinkPreviewMedia.current() || !Preview(item)) {
		return;
	}
	AddRecipientAction(menu, controller, item->fullId(),
		tr::lng_entiny_send_preview_media, SendPreview);
}

} // namespace Entiny::MediaResend
