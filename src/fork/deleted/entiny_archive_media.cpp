#include "entiny/deleted/entiny_archive_media.h"

#include "base/base_file_utilities.h"
#include "core/file_utilities.h"
#include "core/file_location.h"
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
#include <QtCore/QDateTime>
#include <QtCore/QFile>
#include <QtCore/QMimeDatabase>
#include <QtCore/QJsonArray>
#include <rpl/event_stream.h>
#include <QtCore/QSaveFile>
#include <QtGui/QImage>
#include <QtWidgets/QWidget>

#include <algorithm>
#include <limits>
#include <map>

namespace Entiny::ArchiveMedia {
namespace {

constexpr auto kSchema = quint32(3);
const auto kLimitKey = u"archive_media_limit_gib"_q;
rpl::event_stream<> LimitChanged;
constexpr auto kMaxBytes = std::numeric_limits<int>::max() / 2;
constexpr auto kMaxStoredBytes = qint64(3) * (kMaxBytes + 128);
constexpr auto kMaxEntries = quint32(1'000'000);
constexpr auto kSequenceBase = qint64(1) << 52;
constexpr auto kMaxSequence = qint64(1) << 60;

QString Key(FullMsgId id, bool removed) {
	return (removed ? u"removed_chat_media_"_q : u"archived_media_"_q)
		+ QString::number(SerializePeerId(id.peer), 16)
		+ u'_' + QString::number(id.msg.bare, 16);
}

struct Attachment {
	QString name;
	qint64 bytes = 0;
	qint64 used = 0;
};

template <bool Removed>
struct Store {
	explicit Store(not_null<Main::Session*> session)
	: index(session, Removed ? u"removed_chat_media_index"_q : u"archived_media_index"_q, [this](QDataStream &stream) {
		stream << kSchema << quint32(files.size());
		for (const auto &[id, entry] : files) {
			stream << SerializePeerId(id.peer) << qint64(id.msg.bare)
				<< entry.name << entry.bytes << entry.used;
		}
	}) {
		const auto bytes = index.readChecked();
		if (!bytes || bytes->isEmpty()) {
			valid = bytes.has_value();
			return;
		}
		auto stream = QDataStream(*bytes);
		stream.setVersion(QDataStream::Qt_5_1);
		auto schema = quint32();
		auto remaining = quint32();
		stream >> schema;
		if (schema == kSchema) {
			stream >> remaining;
		}
		if (schema < 1 || schema > kSchema || remaining > kMaxEntries) {
			return;
		}
		auto loaded = std::map<FullMsgId, Attachment>();
		while (!stream.atEnd() && (schema < kSchema || remaining)) {
			auto peer = quint64();
			auto msg = qint64();
			auto entry = Attachment();
			stream >> peer >> msg >> entry.name;
			if (schema >= 2) {
				stream >> entry.bytes >> entry.used;
			}
			if (stream.status() != QDataStream::Ok || !peer || !IsServerMsgId(MsgId(msg))
				|| entry.name.isEmpty() || entry.bytes < 0 || entry.bytes > kMaxStoredBytes
				|| entry.used < 0 || entry.used >= kMaxSequence || loaded.size() >= kMaxEntries
				|| !loaded.emplace(FullMsgId(DeserializePeerId(peer), MsgId(msg)), std::move(entry)).second) {
				return;
			}
			if (schema == kSchema) {
				--remaining;
			}
		}
		valid = !remaining && stream.atEnd() && stream.status() == QDataStream::Ok;
		if (valid) {
			files = std::move(loaded);
		}
	}

	void save() {
		index.save();
	}

	std::map<FullMsgId, Attachment> files;
	std::map<FullMsgId, uint64> pending;
	uint64 capture = 0;
	bool valid = false;
	Vault::File index;
};

bool Enabled(bool removed) {
	return removed ? Config::KeepRemovedChatMedia.current() : Config::KeepArchivedMedia.current();
}

auto &Files(not_null<Main::Session*> session, bool removed) {
	return removed
		? Vault::ForSession<Store<true>>(session).files
		: Vault::ForSession<Store<false>>(session).files;
}

struct TrimState {
	explicit TrimState(not_null<Main::Session*>) {
	}

	uint64 revision = 0;
	qint64 order = 0;
	bool running = false;

	void save() {
	}
};

bool IndexValid(not_null<Main::Session*> session, bool removed) {
	return removed
		? Vault::ForSession<Store<true>>(session).valid
		: Vault::ForSession<Store<false>>(session).valid;
}

qint64 NextUse(not_null<Main::Session*> session) {
	auto &state = Vault::ForSession<TrimState>(session);
	if (!state.order) {
		state.order = kSequenceBase;
		for (const auto removed : { false, true }) {
			for (const auto &[id, entry] : Files(session, removed)) {
				state.order = std::max(state.order, entry.used);
			}
		}
	}
	return ++state.order;
}

void Changed(not_null<Main::Session*> session, bool removed) {
	++Vault::ForSession<TrimState>(session).revision;
	if (removed) {
		Vault::ForSession<Store<true>>(session).index.changed();
	} else {
		Vault::ForSession<Store<false>>(session).index.changed();
	}
}

void Trim(not_null<Main::Session*> session) {
	const auto limit = qint64(LimitGiB()) * 1024 * 1024 * 1024;
	if (!limit || !IndexValid(session, false) || !IndexValid(session, true)) {
		return;
	}
	auto &state = Vault::ForSession<TrimState>(session);
	if (state.running) {
		return;
	}
	struct Candidate {
		FullMsgId id;
		bool removed;
		qint64 bytes;
		qint64 used;
		bool measured = false;
	};
	auto candidates = std::vector<Candidate>();
	auto total = qint64();
	auto legacy = false;
	for (const auto removed : { false, true }) {
		for (const auto &[id, entry] : Files(session, removed)) {
			candidates.push_back({ id, removed, entry.bytes, entry.used });
			total += entry.bytes;
			legacy |= !entry.bytes;
		}
	}
	if (!legacy && total <= limit) {
		return;
	}
	state.running = true;
	auto stat = Vault::PrepareStoredFile(session->local());
	crl::async([weak = base::make_weak(session), token = state.revision,
			stat = std::move(stat), candidates = std::move(candidates), limit, total]() mutable {
		auto valid = true;
		for (auto &entry : candidates) {
			if (!entry.bytes) {
				const auto [bytes, modified] = stat(Key(entry.id, entry.removed));
				if (bytes < 0 || bytes > kMaxStoredBytes) {
					valid = false;
					break;
				}
				entry.bytes = bytes;
				entry.used = std::max(entry.used, std::min(modified, kSequenceBase - 1));
				entry.measured = bytes > 0;
				total += bytes;
			}
		}
		if (valid && total > limit) {
			std::ranges::stable_sort(candidates, [=](const Candidate &a, const Candidate &b) {
				if ((a.bytes > limit) != (b.bytes > limit)) {
					return a.bytes > limit;
				}
				return a.used < b.used;
			});
		}
		crl::on_main([weak, token, candidates = std::move(candidates), limit, total, valid]() mutable {
			const auto session = weak.get();
			if (!session) {
				return;
			}
			auto &state = Vault::ForSession<TrimState>(session);
			state.running = false;
			if (state.revision != token || qint64(LimitGiB()) * 1024 * 1024 * 1024 != limit) {
				Trim(session);
				return;
			}
			if (!valid) {
				return;
			}
			auto keys = QStringList();
			for (const auto &candidate : candidates) {
				if (!candidate.bytes || (!candidate.measured && total <= limit)) {
					continue;
				}
				auto &files = Files(session, candidate.removed);
				const auto i = files.find(candidate.id);
				if (i == files.end()) {
					continue;
				}
				if (total > limit) {
					total -= candidate.bytes;
					keys.push_back(Key(candidate.id, candidate.removed));
					files.erase(i);
				} else {
					i->second.bytes = candidate.bytes;
					i->second.used = candidate.used;
				}
				Changed(session, candidate.removed);
			}
			Vault::RemoveFilesLater(session->local(), keys);
		});
	});
}

struct Source {
	FullMsgId id;
	QString name;
	QByteArray bytes;
	QImage photo;
	Core::FileLocation location;
};

Source Prepare(not_null<HistoryItem*> item, int limit) {
	const auto media = item->media();
	if (!media || media->webpage() || media->ttlSeconds() || item->ttlDestroyAt()
		|| !IsServerMsgId(item->id)) {
		return {};
	}
	auto result = Source{ .id = item->fullId() };
	if (const auto photo = media->photo()) {
		const auto view = photo->activeMediaView();
		if (!view || !view->loaded()) {
			return {};
		}
		result.bytes = view->imageBytes(Data::PhotoSize::Large);
		if (result.bytes.isEmpty()) {
			const auto image = view->image(Data::PhotoSize::Large);
			if (!image) {
				return {};
			}
			result.photo = image->original();
		}
		result.name = u"photo.jpg"_q;
	} else if (const auto document = media->document()) {
		if (document->size > limit) {
			return {};
		}
		result.name = base::FileNameFromUserString(document->filename());
		if (result.name.isEmpty()) {
			const auto suffix = QMimeDatabase().mimeTypeForName(
				document->mimeString()).preferredSuffix();
			result.name = suffix.isEmpty() ? u"media"_q : (u"media."_q + suffix);
		}
		if (const auto view = document->activeMediaView()) {
			result.bytes = view->bytes();
		}
		if (result.bytes.isEmpty()) {
			result.location = document->location(true);
		}
	}
	return result;
}

QByteArray ReadSource(Source &source, int limit) {
	auto bytes = std::move(source.bytes);
	if (bytes.isEmpty() && !source.photo.isNull()) {
		auto buffer = QBuffer(&bytes);
		if (!buffer.open(QIODevice::WriteOnly) || !source.photo.save(&buffer, "JPG")) {
			return {};
		}
	} else if (bytes.isEmpty() && !source.location.inMediaCache()
		&& source.location.accessEnable()) {
		auto file = QFile(source.location.name());
		if (file.open(QIODevice::ReadOnly) && file.size() <= limit) {
			bytes = file.read(qint64(limit) + 1);
			if (bytes.size() != file.size()) {
				bytes.clear();
			}
			file.close();
		}
		source.location.accessDisable();
	}
	return (bytes.size() <= limit) ? std::move(bytes) : QByteArray();
}

} // namespace

int LimitGiB() {
	const auto list = StoredList(kLimitKey);
	const auto value = list.isEmpty() ? 0 : list.first().toInt();
	return (value == 1 || value == 2 || value == 5) ? value : 0;
}

void SetLimitGiB(int limit) {
	StoreList(kLimitKey, QJsonArray{ limit });
	LimitChanged.fire({});
}

void WatchLimit(not_null<Main::Session*> session) {
	const auto schedule = [=] {
		if (LimitGiB()) {
			crl::on_main(session, [=] { Trim(session); });
		}
	};
	LimitChanged.events() | rpl::on_next(schedule, session->lifetime());
	schedule();
}

void Keep(not_null<HistoryItem*> item) {
	if (!Enabled(false)) {
		return;
	}
	const auto session = &item->history()->session();
	if (!IndexValid(session, false)) {
		return;
	}
	auto &files = Files(session, false);
	if (files.contains(item->fullId())) {
		return;
	}
	auto source = Prepare(item, kMaxBytes);
	if (source.name.isEmpty()) {
		return;
	}
	const auto bytes = ReadSource(source, kMaxBytes);
	const auto limit = qint64(LimitGiB()) * 1024 * 1024 * 1024;
	if (!bytes.isEmpty() && (!limit || bytes.size() + 128 <= limit)) {
		Vault::Write(session->local(), Key(source.id, false), bytes);
		files.emplace(source.id, Attachment{
			std::move(source.name), bytes.size() + 128, NextUse(session),
		});
		Changed(session, false);
		Trim(session);
	}
}

void KeepRemoved(
		not_null<Main::Session*> session,
		const std::vector<not_null<HistoryItem*>> &items) {
	if (items.empty() || !Enabled(true) || !IndexValid(session, true)) {
		return;
	}
	static constexpr auto kPerFile = 4 * 1024 * 1024;
	static constexpr auto kPerCapture = 16 * 1024 * 1024;
	static constexpr auto kMaxFiles = 16;
	struct Job {
		Source source;
		Fn<Fn<void()>(QByteArray)> prepareWrite;
		Fn<void()> write;
		qint64 storedBytes = 0;
	};
	auto &store = Vault::ForSession<Store<true>>(session);
	const auto capture = ++store.capture;
	auto jobs = std::vector<Job>();
	for (const auto item : items) {
		auto source = Prepare(item, kPerFile);
		if (!source.name.isEmpty()) {
			const auto id = source.id;
			store.pending.insert_or_assign(id, capture);
			jobs.push_back({
				.source = std::move(source),
				.prepareWrite = Vault::PrepareWrite(session->local(), Key(id, true)),
			});
		}
	}
	if (jobs.empty()) {
		return;
	}
	crl::async([weak = base::make_weak(session), capture, jobs = std::move(jobs)]() mutable {
		auto budget = kPerCapture;
		auto count = 0;
		for (auto &job : jobs) {
			if (budget == 0 || count == kMaxFiles) {
				break;
			}
			auto bytes = ReadSource(job.source, std::min(budget, kPerFile));
			if (!bytes.isEmpty()) {
				budget -= int(bytes.size());
				++count;
				job.storedBytes = bytes.size() + 128;
				job.write = job.prepareWrite(std::move(bytes));
			}
		}
		crl::on_main([weak, capture, jobs = std::move(jobs)]() mutable {
			const auto session = weak.get();
			if (!session) {
				return;
			}
			auto &store = Vault::ForSession<Store<true>>(session);
			const auto enabled = Config::KeepRemovedChats.current() && Enabled(true);
			for (auto &job : jobs) {
				const auto i = store.pending.find(job.source.id);
				if (i == store.pending.end() || i->second != capture) {
					continue;
				}
				store.pending.erase(i);
				if (enabled && job.write) {
					job.write();
					store.files.insert_or_assign(job.source.id, Attachment{
						std::move(job.source.name), job.storedBytes, NextUse(session),
					});
					store.index.changed();
				}
			}
			if (enabled) {
				Trim(session);
			}
		});
	});
}

void Forget(not_null<Main::Session*> session, FullMsgId id, bool removed) {
	if (removed) {
		Vault::ForSession<Store<true>>(session).pending.erase(id);
	}
	if (Files(session, removed).erase(id)) {
		Vault::RemoveFilesLater(session->local(), { Key(id, removed) });
		Changed(session, removed);
	}
}

bool Has(not_null<Main::Session*> session, FullMsgId id, bool removed) {
	return Enabled(removed) && Files(session, removed).contains(id);
}

void Save(
		not_null<QWidget*> parent,
		not_null<Main::Session*> session,
		FullMsgId id,
		bool removed) {
	if (!Enabled(removed)) {
		return;
	}
	const auto &files = Files(session, removed);
	const auto i = files.find(id);
	if (i == end(files)) {
		return;
	}
	FileDialog::GetWritePath(
		parent.get(),
		tr::lng_save_file(tr::now),
		FileDialog::AllFilesFilter(),
		i->second.name,
		crl::guard(parent, [=, weak = base::make_weak(session)](QString &&path) {
			const auto session = weak.get();
			if (!session || !Enabled(removed) || !Files(session, removed).contains(id)) {
				return;
			}
			const auto bytes = Vault::Read(session->local(), Key(id, removed));
			auto file = QSaveFile(path);
			if (!bytes.isEmpty() && file.open(QIODevice::WriteOnly)
				&& file.write(bytes) == bytes.size() && file.commit()) {
				Platform::File::PostprocessDownloaded(path);
				auto &files = Files(session, removed);
				if (const auto i = files.find(id); i != files.end()) {
					i->second.used = NextUse(session);
					Changed(session, removed);
				}
			}
		}));
}

}
