#include "entiny/chats/entiny_sticker_pack_zip.h"

#include "base/invoke_queued.h"
#include "chat_helpers/compose/compose_show.h"
#include "core/file_utilities.h"
#include "data/data_document.h"
#include "data/data_document_media.h"
#include "data/data_file_origin.h"
#include "data/data_session.h"
#include "lang/lang_keys.h"
#include "main/main_session.h"
#include "storage/storage_folder_archive.h"
#include "ui/emoji_config.h"
#include "ui/layers/generic_box.h"

#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QSaveFile>
#include <QtCore/QTemporaryDir>

#include <atomic>
#include <limits>

namespace Entiny::Chats {
namespace {

struct Entry {
	DocumentData *document = nullptr;
	QString name;
};

[[nodiscard]] QString Extension(not_null<DocumentData*> document) {
	if (document->hasMimeType(u"application/x-tgsticker"_q)) {
		return u"tgs"_q;
	} else if (document->hasMimeType(u"video/webm"_q)) {
		return u"webm"_q;
	} else if (document->hasMimeType(u"image/webp"_q)) {
		return u"webp"_q;
	}
	const auto suffix = QFileInfo(document->filename()).suffix();
	return suffix.isEmpty() ? u"dat"_q : suffix;
}

[[nodiscard]] bool WriteEntry(const QString &path, const QByteArray &bytes) {
	auto file = QFile(path);
	return file.open(QIODevice::WriteOnly)
		&& file.write(bytes) == bytes.size()
		&& file.flush();
}

[[nodiscard]] bool SaveArchive(
		Storage::ArchiveEntries &&entries,
		const QString &path,
		Fn<bool(float64)> progress) {
	const auto archive = Storage::WriteArchive(
		std::move(entries),
		std::numeric_limits<int64>::max(),
		progress);
	if (archive.status != Storage::ArchiveWriteResult::Status::Done) {
		return false;
	}
	const auto cleanup = gsl::finally([&] { QFile::remove(archive.path); });
	auto input = QFile(archive.path);
	auto output = QSaveFile(path);
	if (!input.open(QIODevice::ReadOnly) || !output.open(QIODevice::WriteOnly)) {
		return false;
	}
	while (!input.atEnd()) {
		const auto bytes = input.read(256 * 1024);
		if (bytes.isEmpty() || output.write(bytes) != bytes.size()) {
			return false;
		}
	}
	return progress(1.) && output.commit();
}

void Download(
		not_null<Ui::GenericBox*> box,
		std::shared_ptr<ChatHelpers::Show> show,
		std::vector<Entry> files,
		QByteArray info,
		Data::FileOrigin origin,
		QString destination) {
	box->setTitle(tr::lng_entiny_download_sticker_pack_zip());
	box->addButton(tr::lng_cancel(), [=] { box->closeBox(); });

	struct State {
		std::shared_ptr<QTemporaryDir> temp = std::make_shared<QTemporaryDir>();
		Storage::ArchiveEntries archive;
		int index = 0;
		std::shared_ptr<Data::DocumentMedia> media;
		rpl::lifetime download;
		Fn<void()> next;
	};
	const auto state = box->lifetime().make_state<State>();
	const auto fail = [=] {
		show->showToast(tr::lng_entiny_sticker_pack_zip_failed(tr::now));
		box->closeBox();
	};
	const auto append = [=](const QString &name) {
		const auto path = state->temp->filePath(name);
		const auto file = QFileInfo(path);
		const auto size = file.size();
		state->archive.list.push_back({
			.absolute = path,
			.name = name,
			.modified = file.lastModified(),
			.size = size,
		});
		state->archive.total += size;
	};
	const auto infoName = u"info.txt"_q;
	if (!state->temp->isValid()
		|| !WriteEntry(state->temp->filePath(infoName), info)) {
		InvokeQueued(box.get(), fail);
		return;
	}
	const auto cancelled = std::make_shared<std::atomic<bool>>(false);
	box->lifetime().add([=] { cancelled->store(true); });
	state->next = [=] {
		while (state->index < files.size()) {
			const auto &entry = files[state->index];
			const auto document = entry.document;
			if (!state->media) {
				state->media = document->createMediaView();
				if (!state->media->loaded(true)) {
					state->download.destroy();
					show->session().data().documentLoadProgress(
					) | rpl::filter([=](not_null<DocumentData*> changed) {
						return changed == document && !document->loading();
					}) | rpl::take(1) | rpl::on_next([=] {
						InvokeQueued(box.get(), [=] { state->next(); });
					}, state->download);
					if (!document->loading()) {
						document->save(origin, {});
					}
					if (document->loading()) {
						return;
					}
				}
			}
			const auto path = state->temp->filePath(entry.name);
			const auto bytes = state->media->bytes();
			const auto ready = !bytes.isEmpty()
				? WriteEntry(path, bytes)
				: QFile::copy(document->filepath(true), path);
			if (!ready) {
				fail();
				return;
			}
			append(entry.name);
			state->media.reset();
			++state->index;
		}
		append(infoName);
		auto entries = std::move(state->archive);
		const auto temp = state->temp;
		const auto done = crl::guard(box, [=](bool ok) {
			if (!ok) {
				fail();
			} else {
				box->closeBox();
			}
		});
		crl::async([=, entries = std::move(entries)]() mutable {
			const auto ok = temp->isValid()
				&& SaveArchive(std::move(entries), destination, [=](float64) {
					return !cancelled->load();
				});
			crl::on_main([=] { done(ok); });
		});
	};
	InvokeQueued(box.get(), [=] { state->next(); });
}

} // namespace

void SaveStickerPackZip(
		QWidget *parent,
		std::shared_ptr<ChatHelpers::Show> show,
		QString title,
		QString shortName,
		uint64 setId,
		uint64 accessHash,
		const QVector<DocumentData*> &documents,
		const base::flat_map<EmojiPtr, QVector<DocumentData*>> &byEmoji) {
	if (documents.empty()) {
		return;
	}
	const auto origin = Data::FileOriginStickerSet(setId, accessHash);
	auto files = std::vector<Entry>();
	files.reserve(documents.size());
	const auto digits = int(QString::number(documents.size()).size());
	auto info = title + '\n';
	auto labels = base::flat_map<DocumentData*, QString>();
	for (const auto &[emoji, entries] : byEmoji) {
		for (const auto document : entries) {
			labels[document] += emoji->text();
		}
	}
	for (const auto document : documents) {
		const auto name = QString::number(files.size() + 1)
			.rightJustified(digits, QChar('0')) + '.' + Extension(document);
		files.push_back({ document, name });
		info += name + ' ' + labels[document] + '\n';
	}
	FileDialog::GetWritePath(
		parent,
		tr::lng_entiny_download_sticker_pack_zip(tr::now),
		u"ZIP (*.zip)"_q,
		shortName + u".zip"_q,
		crl::guard(parent, [=, files = std::move(files)](QString &&path) {
			if (!path.isEmpty()) {
				show->showBox(Box([=](not_null<Ui::GenericBox*> box) {
					Download(box, show, files, info.toUtf8(), origin, path);
				}), Ui::LayerOption::KeepOther);
			}
		}));
}

} // namespace Entiny::Chats
