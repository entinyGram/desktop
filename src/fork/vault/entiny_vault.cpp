#include "entiny/vault/entiny_vault.h"

#include "storage/details/storage_file_utilities.h"
#include "storage/storage_account.h"

#include <QtCore/QDir>
#include <QtCore/QFile>

namespace Entiny::Vault {
namespace {

namespace Details = ::Storage::details;

[[nodiscard]] QString Folder(const QString &accountPath) {
	return accountPath + u"entiny/"_q;
}

} // namespace

QByteArray Read(
		const ::Storage::Account &local,
		const QString &name) {
	const auto key = local.peekLegacyLocalKey();
	if (!key) {
		return {};
	}
	auto file = Details::FileReadDescriptor();
	if (!Details::ReadEncryptedFile(
			file,
			name,
			Folder(local.basePath()),
			key)) {
		return {};
	}
	auto result = QByteArray();
	file.stream >> result;
	return Details::CheckStreamStatus(file.stream) ? result : QByteArray();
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

void Remove(const ::Storage::Account &local, const QString &name) {
	const auto folder = Folder(local.basePath());
	Details::Sync();
	for (const auto suffix : { 's', '0', '1' }) {
		QFile::remove(folder + name + QChar::fromLatin1(suffix));
	}
}

void Erase(const QString &accountPath) {
	Details::Sync();
	QDir(Folder(accountPath)).removeRecursively();
}

} // namespace Entiny::Vault
