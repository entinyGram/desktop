#include "entiny/restrictions/entiny_restrictions.h"

#include "base/base_file_utilities.h"
#include "core/file_utilities.h"
#include "data/data_document.h"
#include "data/data_document_media.h"
#include "data/data_media_types.h"
#include "data/data_photo_media.h"
#include "data/data_peer.h"
#include "entiny/config/entiny_config.h"
#include "history/history_item.h"
#include "platform/platform_file_utilities.h"
#include "ui/image/image.h"

#include <QtCore/QBuffer>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QMimeDatabase>
#include <QtCore/QStandardPaths>

namespace Entiny::Restrictions {

bool CopyBypassed() {
	return Config::AllowProtectedCopy.current();
}

bool ScreenshotsAllowed() {
	return Config::AllowScreenshots.current();
}

bool AllowsCopy(const PeerData *peer) {
	return CopyBypassed() || peer->allowsForwarding();
}

bool ForbidsCopy(const HistoryItem *item) {
	return item->forbidsForward() && !CopyBypassed();
}

bool KeepsViewOnce(const HistoryItem *item) {
	if (!Config::SaveViewOnce.current() || item->out()) {
		return false;
	}
	const auto media = item->media();
	return media && media->ttlSeconds();
}

void AutoSaveOneTimeCopy(const HistoryItem *item) {
	if (!Config::AutoSaveOneTime.current() || !KeepsViewOnce(item)) {
		return;
	}
	const auto media = item->media();
	if (!media->ttlSecondsSingleView()) {
		return;
	}
	const auto directory = QStandardPaths::writableLocation(
		QStandardPaths::DownloadLocation);
	if (directory.isEmpty() || !QDir().mkpath(directory)) {
		return;
	}
	auto name = QString();
	auto bytes = QByteArray();
	if (const auto photo = media->photo()) {
		const auto view = photo->activeMediaView();
		if (!view || !view->loaded()) {
			return;
		}
		bytes = view->imageBytes(Data::PhotoSize::Large);
		if (bytes.isEmpty()) {
			const auto image = view->image(Data::PhotoSize::Large);
			auto buffer = QBuffer(&bytes);
			if (!image || !buffer.open(QIODevice::WriteOnly)
				|| !image->original().save(&buffer, "JPG")) {
				return;
			}
		}
		name = filedialogDefaultName(u"photo"_q, u".jpg"_q, directory);
	} else if (const auto document = media->document()) {
		const auto filename = base::FileNameFromUserString(document->filename());
		if (filename.isEmpty()) {
			const auto suffix = QMimeDatabase().mimeTypeForName(
				document->mimeString()).preferredSuffix();
			name = filedialogDefaultName(
				u"media"_q,
				suffix.isEmpty() ? QString() : ('.' + suffix),
				directory);
		} else {
			name = filedialogNextFilename(filename, QString(), directory);
		}
		if (const auto view = document->activeMediaView()) {
			bytes = view->bytes();
		}
		if (bytes.isEmpty()) {
			const auto &location = document->location(true);
			if (location.accessEnable()) {
				const auto copied = QFile::copy(location.name(), name);
				location.accessDisable();
				if (copied) {
					Platform::File::PostprocessDownloaded(name);
				}
			}
			return;
		}
	}
	if (bytes.isEmpty() || name.isEmpty()) {
		return;
	}
	auto file = QFile(name);
	if (!file.open(QIODevice::WriteOnly | QIODevice::NewOnly)) {
		return;
	}
	const auto written = file.write(bytes) == bytes.size() && file.flush();
	file.close();
	if (written) {
		Platform::File::PostprocessDownloaded(name);
	} else {
		file.remove();
	}
}

} // namespace Entiny::Restrictions
