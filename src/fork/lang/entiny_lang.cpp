#include "entiny/lang/entiny_lang.h"

#include <QtCore/QFile>

namespace Entiny {
namespace {

QString OverlayCode(QString code) {
	code = code.toLower().replace(u'_', u'-');
	if (code == QLatin1String("ku-iq")
		|| code == QLatin1String("ku-ir")
		|| code == QLatin1String("ku-arab")
		|| code.startsWith(QLatin1String("ku-arab-"))) {
		return QStringLiteral("ckb");
	}
	const auto language = code.section(u'-', 0, 0);
	if (language == QLatin1String("tl")) {
		return QStringLiteral("fil");
	}
	if (language.size() < 2 || language.size() > 3) {
		return {};
	}
	for (const auto ch : language) {
		if (ch < u'a' || ch > u'z') {
			return {};
		}
	}
	return language;
}

} // namespace

QByteArray LangContent(const QString &id, const QString &baseId) {
	for (const auto &candidate : { id, baseId }) {
		const auto code = OverlayCode(candidate);
		if (code.isEmpty()) {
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
