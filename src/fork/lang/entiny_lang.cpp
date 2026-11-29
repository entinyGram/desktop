#include "entiny/lang/entiny_lang.h"

#include <QtCore/QFile>

namespace Entiny {

QByteArray LangContent(const QString &id, const QString &baseId) {
	for (const auto &code : { id, baseId }) {
		if (code != QLatin1String("uk") && code != QLatin1String("ru")) {
			continue;
		}
		auto file = QFile(
			QStringLiteral(":/entiny/lang/%1.strings").arg(code));
		if (file.open(QIODevice::ReadOnly)) {
			return file.readAll();
		}
	}
	return QByteArray();
}

} // namespace Entiny
