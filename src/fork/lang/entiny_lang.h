#pragma once

#include <QtCore/QByteArray>
#include <QtCore/QString>

namespace Entiny {

[[nodiscard]] QByteArray LangContent(
	const QString &id,
	const QString &baseId);

} // namespace Entiny
