#include "entiny/restrictions/entiny_restrictions.h"

#include "base/base_file_utilities.h"
#include "core/file_utilities.h"
#include "core/file_location.h"
#include "main/main_session.h"
#include "entiny/vault/entiny_vault.h"
#include "data/data_document.h"
#include "data/data_document_media.h"
#include "data/data_media_types.h"
#include "data/data_photo_media.h"
#include "data/data_peer.h"
#include "entiny/config/entiny_config.h"
#include "history/history_item.h"
#include "history/history.h"
#include "platform/platform_file_utilities.h"
#include "ui/image/image.h"

#include <QtCore/QBuffer>
#include <QtCore/QCryptographicHash>
#include <QtCore/QDir>
#include <QtCore/QDataStream>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QMimeDatabase>
#include <QtCore/QStandardPaths>

namespace Entiny::Restrictions {
namespace {

QString OneTimeKey(const HistoryItem *item) {
	const auto id = item->fullId();
	return u"view_once_download_"_q
		+ QString::number(quint64(id.peer.value), 16)
		+ u'_' + QString::number(id.msg.bare, 16);
}

void RememberOneTimeCopy(const HistoryItem *item, const QString &name, QByteArray contents) {
	const auto info = QFileInfo(name);
	if (contents.isEmpty() || contents.size() > kMaxViewOnceResendBytes
		|| !info.isFile() || info.isSymLink() || info.size() != contents.size()) {
		return;
	}
	const auto session = &item->history()->session();
	auto prepare = Vault::PrepareWrite(session->local(), OneTimeKey(item));
	crl::async([weak = base::make_weak(session), prepare = std::move(prepare),
			name = info.fileName(), size = info.size(), modified = info.lastModified().toMSecsSinceEpoch(),
			contents = std::move(contents)] {
		auto bytes = QByteArray();
		auto stream = QDataStream(&bytes, QIODevice::WriteOnly);
		stream.setVersion(QDataStream::Qt_5_1);
		stream << name << size << modified << QCryptographicHash::hash(contents, QCryptographicHash::Sha256);
		auto publish = prepare(std::move(bytes));
		crl::on_main([weak, publish = std::move(publish)] {
			if (weak.get()) {
				publish();
			}
		});
	});
}

} // namespace

bool CopyBypassed() {
	return Config::AllowProtectedCopy.current();
}

bool ScreenshotsAllowed() {
	return Config::AllowScreenshots.current();
}

bool AllowsCopy(const PeerData *peer) {
	return CopyBypassed() || peer->allowsForwarding();
}

bool IsCopyRestricted(const HistoryItem *item) {
	return item->forbidsForward() || !item->history()->peer->allowsForwarding();
}

bool ForbidsCopy(const HistoryItem *item) {
	return !CopyBypassed() && IsCopyRestricted(item);
}

bool KeepsViewOnce(const HistoryItem *item) {
	if (!Config::SaveViewOnce.current() || item->out()) {
		return false;
	}
	const auto media = item->media();
	return media && media->ttlSeconds();
}

ViewOnceCopy SavedOneTimeCopy(const HistoryItem *item) {
	const auto bytes = Vault::Read(item->history()->session().local(), OneTimeKey(item));
	auto stream = QDataStream(bytes);
	stream.setVersion(QDataStream::Qt_5_1);
	auto name = QString();
	auto size = qint64();
	auto modified = qint64();
	auto hash = QByteArray();
	stream >> name >> size >> modified >> hash;
	if (stream.status() != QDataStream::Ok || !stream.atEnd() || name.isEmpty()
		|| size <= 0 || size > kMaxViewOnceResendBytes || hash.size() != 32
		|| QFileInfo(name).fileName() != name) {
		return {};
	}
	const auto directory = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
	if (directory.isEmpty()) {
		return {};
	}
	const auto info = QFileInfo(QDir(directory).filePath(name));
	return (info.isFile() && !info.isSymLink() && info.size() == size
		&& info.lastModified().toMSecsSinceEpoch() == modified)
		? ViewOnceCopy{ info.absoluteFilePath(), size, modified, std::move(hash) }
		: ViewOnceCopy();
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
			if (!location.accessEnable()) {
				return;
			}
			if (location.size <= kMaxViewOnceResendBytes) {
				auto original = QFile(location.name());
				if (original.open(QIODevice::ReadOnly) && original.size() == location.size) {
					bytes = original.read(kMaxViewOnceResendBytes + 1);
					if (bytes.size() != location.size || original.error() != QFileDevice::NoError) {
						bytes.clear();
					}
				}
				original.close();
				location.accessDisable();
			} else {
				const auto copied = QFile::copy(location.name(), name);
				location.accessDisable();
				if (copied) {
					Platform::File::PostprocessDownloaded(name);
				}
				return;
			}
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
		RememberOneTimeCopy(item, name, std::move(bytes));
	} else {
		file.remove();
	}
}

} // namespace Entiny::Restrictions
