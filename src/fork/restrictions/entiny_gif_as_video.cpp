#include "entiny/restrictions/entiny_gif_as_video.h"

#include "data/data_chat_participant_status.h"
#include "data/data_document.h"
#include "data/data_document_media.h"
#include "data/data_peer.h"
#include "entiny/config/entiny_config.h"
#include "storage/localimageloader.h"

namespace Entiny::Restrictions {

bool CanSendGifAsVideo(not_null<PeerData*> peer) {
	return Config::BypassGifRestrictions.current()
		&& (peer->isChat() || peer->isMegagroup())
		&& (!Data::CanSend(peer, ChatRestriction::SendGifs, false)
			|| !Data::CanSend(peer, ChatRestriction::SendStickers, false))
		&& Data::CanSend(peer, ChatRestriction::SendVideos, false);
}

std::optional<Ui::PreparedList> PrepareGifAsVideo(
		not_null<PeerData*> peer,
		not_null<DocumentData*> document,
		const TextWithTags &caption) {
	if (!document->isGifv() || !CanSendGifAsVideo(peer)) {
		return std::nullopt;
	}
	const auto media = document->activeMediaView();
	auto bytes = media ? media->bytes() : QByteArray();
	const auto &location = document->location(true);
	const auto path = bytes.isEmpty() && location.check()
		? location.name()
		: QString();
	if (bytes.isEmpty() && path.isEmpty()) {
		return std::nullopt;
	}
	auto information = FileLoadTask::ReadMediaInformation(
		path,
		bytes,
		document->mimeString());
	const auto video = std::get_if<Ui::PreparedFileInformation::Video>(
		&information->media);
	if (!video
		|| video->isWebmSticker
		|| video->thumbnail.isNull()) {
		return std::nullopt;
	}
	video->isGifv = false;
	video->modifications.gif = false;

	auto list = Ui::PreparedList();
	auto &file = list.files.emplace_back(path);
	file.content = std::move(bytes);
	file.information = std::move(information);
	file.type = Ui::PreparedFile::Type::Video;
	file.displayName = document->filename();
	file.caption = caption;
	return list;
}

}
