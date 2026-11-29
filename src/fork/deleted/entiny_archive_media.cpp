#include "entiny/deleted/entiny_archive_media.h"

#include "base/base_file_utilities.h"
#include "core/file_utilities.h"
#include "data/data_document.h"
#include "data/data_document_media.h"
#include "data/data_media_types.h"
#include "data/data_photo_media.h"
#include "entiny/config/entiny_config.h"
#include "entiny/vault/entiny_vault.h"
#include "entiny/vault/entiny_vault_file.h"
#include "history/history.h"
#include "history/history_item.h"
#include "lang/lang_keys.h"
#include "platform/platform_file_utilities.h"
#include "ui/image/image.h"

#include <QtCore/QBuffer>
#include <QtCore/QFile>
#include <QtCore/QMimeDatabase>
#include <QtCore/QSaveFile>
#include <QtWidgets/QWidget>

#include <limits>
#include <map>

namespace Entiny::ArchiveMedia {
namespace {

constexpr auto kSchema = quint32(1);
constexpr auto kMaxBytes = std::numeric_limits<int>::max() / 2;

QString Key(FullMsgId id) {
	return u"archived_media_"_q
		+ QString::number(SerializePeerId(id.peer), 16)
		+ u'_' + QString::number(id.msg.bare, 16);
}

struct Store {
	explicit Store(not_null<Main::Session*> session)
	: index(session, u"archived_media_index"_q, [this](QDataStream &stream) {
		stream << kSchema;
		for (const auto &[id, name] : files) {
			stream << SerializePeerId(id.peer) << qint64(id.msg.bare) << name;
		}
	}) {
		auto stream = QDataStream(index.read());
		stream.setVersion(QDataStream::Qt_5_1);
		auto schema = quint32();
		stream >> schema;
		while (schema == kSchema && !stream.atEnd()) {
			auto peer = quint64();
			auto msg = qint64();
			auto name = QString();
			stream >> peer >> msg >> name;
			if (!peer || !IsServerMsgId(MsgId(msg))
				|| name.isEmpty() || stream.status() != QDataStream::Ok) {
				break;
			}
			files.emplace(
				FullMsgId(DeserializePeerId(peer), MsgId(msg)),
				std::move(name));
		}
	}

	void save() {
		index.save();
	}

	std::map<FullMsgId, QString> files;
	Vault::File index;
};

}

void Keep(not_null<HistoryItem*> item) {
	if (!Config::KeepArchivedMedia.current()) {
		return;
	}
	const auto media = item->media();
	if (!media || media->webpage() || media->ttlSeconds()) {
		return;
	}
	const auto id = item->fullId();
	if (!IsServerMsgId(id.msg)) {
		return;
	}
	const auto session = &item->history()->session();
	auto &store = Vault::ForSession<Store>(session);
	if (store.files.contains(id)) {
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
		name = u"photo.jpg"_q;
	} else if (const auto document = media->document()) {
		if (document->size > kMaxBytes) {
			return;
		}
		name = base::FileNameFromUserString(document->filename());
		if (name.isEmpty()) {
			const auto suffix = QMimeDatabase().mimeTypeForName(
				document->mimeString()).preferredSuffix();
			name = suffix.isEmpty() ? u"media"_q : (u"media."_q + suffix);
		}
		if (const auto view = document->activeMediaView()) {
			bytes = view->bytes();
		}
		if (bytes.isEmpty()) {
			const auto &location = document->location(true);
			if (!location.accessEnable()) {
				return;
			}
			auto file = QFile(location.name());
			if (file.open(QIODevice::ReadOnly) && file.size() <= kMaxBytes) {
				bytes = file.readAll();
				if (bytes.size() != file.size()) {
					bytes.clear();
				}
				file.close();
			}
			location.accessDisable();
		}
	}
	if (bytes.isEmpty() || bytes.size() > kMaxBytes) {
		return;
	}
	Vault::Write(session->local(), Key(id), bytes);
	store.files.emplace(id, std::move(name));
	store.index.changed();
}

void Forget(not_null<Main::Session*> session, FullMsgId id) {
	auto &store = Vault::ForSession<Store>(session);
	if (store.files.erase(id)) {
		Vault::Remove(session->local(), Key(id));
		store.index.changed();
	}
}

bool Has(not_null<Main::Session*> session, FullMsgId id) {
	return Config::KeepArchivedMedia.current()
		&& Vault::ForSession<Store>(session).files.contains(id);
}

void Save(
		not_null<QWidget*> parent,
		not_null<Main::Session*> session,
		FullMsgId id) {
	if (!Config::KeepArchivedMedia.current()) {
		return;
	}
	const auto &files = Vault::ForSession<Store>(session).files;
	const auto i = files.find(id);
	if (i == end(files)) {
		return;
	}
	FileDialog::GetWritePath(
		parent.get(),
		tr::lng_save_file(tr::now),
		FileDialog::AllFilesFilter(),
		i->second,
		crl::guard(parent, [=](QString &&path) {
			if (!Config::KeepArchivedMedia.current()) {
				return;
			}
			const auto bytes = Vault::Read(session->local(), Key(id));
			auto file = QSaveFile(path);
			if (!bytes.isEmpty() && file.open(QIODevice::WriteOnly)
				&& file.write(bytes) == bytes.size() && file.commit()) {
				Platform::File::PostprocessDownloaded(path);
			}
		}));
}

}
