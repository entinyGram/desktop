#pragma once

#include "base/basic_types.h"

#include <QtCore/QByteArray>
#include <QtCore/QString>

namespace Storage {
class Account;
} // namespace Storage

namespace Entiny::Vault {

[[nodiscard]] QByteArray Read(
	const ::Storage::Account &local,
	const QString &name);
void Write(
	const ::Storage::Account &local,
	const QString &name,
	const QByteArray &bytes);
void Remove(const ::Storage::Account &local, const QString &name);
void Erase(const QString &accountPath);

} // namespace Entiny::Vault
