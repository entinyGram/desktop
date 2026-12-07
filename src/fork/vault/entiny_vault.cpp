#include "entiny/vault/entiny_vault.h"

#include "storage/details/storage_file_utilities.h"
#include "storage/storage_account.h"
#include "main/main_session.h"
#include "base/weak_ptr.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QDateTime>

#include <algorithm>

#include <map>
#include <limits>

namespace Entiny::Vault {
namespace {

namespace Details = ::Storage::details;

[[nodiscard]] QString Folder(const QString &accountPath) {
	return accountPath + u"entiny/"_q;
}

[[nodiscard]] QByteArray ReadFile(
		const QString &folder,
		const QString &name,
		const MTP::AuthKeyPtr &key,
		bool checked = false) {
	if (!key) {
		return {};
	}
	auto file = Details::FileReadDescriptor();
	if (!Details::ReadEncryptedFile(file, name, folder, key, checked)) {
		return {};
	}
	auto result = QByteArray();
	file.stream >> result;
	return (Details::CheckStreamStatus(file.stream) && (!checked || file.stream.atEnd()))
		? result : QByteArray();
}

std::optional<QByteArray> ReadCheckedFile(
		const QString &folder,
		const QString &name,
		const MTP::AuthKeyPtr &key) {
	if (!key) {
		return std::nullopt;
	}
	auto result = ReadFile(folder, name, key, true);
	if (!result.isEmpty()) {
		return result;
	}
	for (const auto suffix : { u's', u'0', u'1' }) {
		if (QFileInfo::exists(folder + name + suffix)) {
			return std::nullopt;
		}
	}
	return QByteArray();
}

} // namespace

QByteArray Read(
		const ::Storage::Account &local,
		const QString &name) {
	return ReadFile(Folder(local.basePath()), name, local.peekLegacyLocalKey());
}

std::optional<QByteArray> ReadChecked(
		const ::Storage::Account &local,
		const QString &name) {
	return ReadCheckedFile(Folder(local.basePath()), name, local.peekLegacyLocalKey());
}

void WalkPeerFiles(
		not_null<Main::Session*> session,
		QString prefix,
		std::vector<PeerId> cached,
		Fn<Fn<void()>(PeerId, std::optional<QByteArray>)> prepare,
		Fn<void()> done) {
	struct Walk : std::enable_shared_from_this<Walk> {
		base::weak_ptr<Main::Session> session;
		MTP::AuthKeyPtr key;
		QString folder;
		QString prefix;
		Fn<Fn<void()>(PeerId, std::optional<QByteArray>)> prepare;
		Fn<void()> done;
		std::vector<std::pair<PeerId, QString>> files;
		size_t next = 0;

		void step() {
			if (!session.get()) {
				return;
			}
			if (next == files.size()) {
				done();
				return;
			}
			crl::async([self = shared_from_this()] {
				auto batch = std::vector<Fn<void()>>();
				while (self->next != self->files.size() && batch.size() < 4) {
					const auto &[peer, name] = self->files[self->next++];
					batch.push_back(self->prepare(peer, name.isEmpty()
						? std::optional<QByteArray>()
						: ReadCheckedFile(self->folder, name, self->key)));
				}
				crl::on_main([self, batch = std::move(batch)]() mutable {
					if (!self->session.get()) {
						return;
					}
					for (const auto &apply : batch) {
						apply();
					}
					self->step();
				});
			});
		}
	};
	const auto walk = std::make_shared<Walk>();
	walk->session = base::make_weak(session);
	walk->key = session->local().peekLegacyLocalKey();
	walk->folder = Folder(session->local().basePath());
	walk->prefix = std::move(prefix);
	walk->prepare = std::move(prepare);
	walk->done = std::move(done);
	crl::async([walk, cached = std::move(cached)] {
		auto names = std::map<PeerId, QString>();
		for (const auto peer : cached) {
			names.emplace(peer, QString());
		}
		const auto files = QDir(walk->folder).entryList({ walk->prefix + u'*' }, QDir::Files);
		for (const auto &file : files) {
			if (file.size() <= walk->prefix.size() + 1
				|| (file.back() != u's' && file.back() != u'0' && file.back() != u'1')) {
				continue;
			}
			auto ok = false;
			const auto id = file.mid(walk->prefix.size(), file.size() - walk->prefix.size() - 1).toULongLong(&ok, 16);
			if (ok && id) {
				names.try_emplace(PeerId(id), file.chopped(1));
			}
		}
		walk->files.assign(names.begin(), names.end());
		crl::on_main([walk] { walk->step(); });
	});
}

Fn<QByteArray()> PrepareRead(
		const ::Storage::Account &local,
		const QString &name) {
	return [key = local.peekLegacyLocalKey(), folder = Folder(local.basePath()), name] {
		return ReadFile(folder, name, key);
	};
}

Fn<QMap<QString, QByteArray>()> PrepareReadPrefixed(
		const ::Storage::Account &local,
		const QString &prefix,
		int limit) {
	return [key = local.peekLegacyLocalKey(), folder = Folder(local.basePath()), prefix, limit] {
		auto result = QMap<QString, QByteArray>();
		if (!key) {
			return result;
		}
		const auto files = QDir(folder).entryList({ prefix + u'*' }, QDir::Files);
		for (const auto &file : files) {
			if (file.size() <= prefix.size() + 1 || (limit > 0 && result.size() >= limit)) {
				continue;
			}
			const auto suffix = file.back();
			if (suffix != u's' && suffix != u'0' && suffix != u'1') {
				continue;
			}
			const auto name = file.chopped(1);
			if (!result.contains(name)) {
				result.insert(name, ReadFile(folder, name, key));
			}
		}
		return result;
	};
}

Fn<Fn<void()>(QByteArray)> PrepareWrite(
		const ::Storage::Account &local,
		const QString &name) {
	return [key = local.peekLegacyLocalKey(),
			folder = Folder(local.basePath()), name](QByteArray bytes) -> Fn<void()> {
		if (!key) {
			return [] {};
		}
		auto data = Details::EncryptedDescriptor(
			sizeof(quint32) + uint32(bytes.size()));
		data.stream << bytes;
		auto encrypted = Details::PrepareEncrypted(data, key);
		return [folder, name, encrypted = std::move(encrypted)] {
			Details::FileWriteDescriptor(name, folder).writeData(encrypted);
		};
	};
}

void Write(
		const ::Storage::Account &local,
		const QString &name,
		const QByteArray &bytes) {
	const auto key = local.peekLegacyLocalKey();
	if (!key) {
		return;
	}
	const auto folder = Folder(local.basePath());
	QDir().mkpath(folder);
	auto data = Details::EncryptedDescriptor(
		sizeof(quint32) + uint32(bytes.size()));
	data.stream << bytes;
	auto file = Details::FileWriteDescriptor(name, folder);
	file.writeEncrypted(data, key);
}

Fn<std::pair<qint64, qint64>(const QString&)> PrepareStoredFile(
		const ::Storage::Account &local) {
	return [folder = Folder(local.basePath())](const QString &name) {
		const auto base = folder + name;
		auto bytes = qint64();
		auto modified = qint64();
		for (const auto suffix : { u's', u'0', u'1' }) {
			const auto file = QFileInfo(base + suffix);
			if (file.isFile()) {
				const auto size = file.size();
				if (size < 0 || size > std::numeric_limits<qint64>::max() - bytes) {
					return std::pair(qint64(-1), qint64());
				}
				bytes += size;
				modified = std::max(modified, file.lastModified().toMSecsSinceEpoch());
			}
		}
		return std::pair(bytes, modified);
	};
}

void Remove(const ::Storage::Account &local, const QString &name) {
	RemoveFiles(local, { name });
}

void RemoveFiles(const ::Storage::Account &local, const QStringList &names) {
	if (names.isEmpty()) {
		return;
	}
	const auto folder = Folder(local.basePath());
	Details::Sync();
	for (const auto &name : names) {
		for (const auto suffix : { u's', u'0', u'1' }) {
			QFile::remove(folder + name + suffix);
		}
	}
}

void RemoveFilesLater(const ::Storage::Account &local, const QStringList &names) {
	const auto folder = Folder(local.basePath());
	auto paths = std::vector<QString>();
	for (const auto &name : names) {
		for (const auto suffix : { u's', u'0', u'1' }) {
			paths.push_back(folder + name + suffix);
		}
	}
	Details::ScheduleRemoveFiles(std::move(paths));
}

void Erase(const QString &accountPath) {
	Details::Sync();
	QDir(Folder(accountPath)).removeRecursively();
}

} // namespace Entiny::Vault
