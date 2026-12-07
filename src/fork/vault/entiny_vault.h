#pragma once

#include "base/basic_types.h"
#include "data/data_peer_id.h"

#include <vector>

#include <QtCore/QByteArray>
#include <QtCore/QMap>
#include <QtCore/QString>
#include <QtCore/QStringList>

#include <utility>
#include <optional>

namespace Main {
class Session;
} // namespace Main

namespace Storage {
class Account;
} // namespace Storage

namespace Entiny::Vault {

[[nodiscard]] QByteArray Read(
	const ::Storage::Account &local,
	const QString &name);
[[nodiscard]] std::optional<QByteArray> ReadChecked(
	const ::Storage::Account &local,
	const QString &name);
void WalkPeerFiles(
	not_null<Main::Session*> session,
	QString prefix,
	std::vector<PeerId> cached,
	Fn<Fn<void()>(PeerId, std::optional<QByteArray>)> prepare,
	Fn<void()> done);
[[nodiscard]] Fn<QByteArray()> PrepareRead(
	const ::Storage::Account &local,
	const QString &name);
[[nodiscard]] Fn<QMap<QString, QByteArray>()> PrepareReadPrefixed(
	const ::Storage::Account &local,
	const QString &prefix,
	int limit = 2048);
[[nodiscard]] Fn<Fn<void()>(QByteArray)> PrepareWrite(
	const ::Storage::Account &local,
	const QString &name);
void Write(
	const ::Storage::Account &local,
	const QString &name,
	const QByteArray &bytes);
[[nodiscard]] Fn<std::pair<qint64, qint64>(const QString&)> PrepareStoredFile(
	const ::Storage::Account &local);
void Remove(const ::Storage::Account &local, const QString &name);
void RemoveFiles(const ::Storage::Account &local, const QStringList &names);
void RemoveFilesLater(const ::Storage::Account &local, const QStringList &names);
void Erase(const QString &accountPath);

} // namespace Entiny::Vault
