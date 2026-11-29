#include "entiny/saving/entiny_saving.h"

#include "base/unixtime.h"
#include "data/data_session.h"
#include "history/history_item.h"
#include "entiny/config/entiny_config.h"

#include <QtCore/QDateTime>

namespace Entiny::Saving {

TimeId NameTime(TimeId date) {
	return Config::SavedMediaDate.current() ? date : TimeId(0);
}

TimeId MessageDate(
		const Data::Session &owner,
		const Data::FileOrigin &origin) {
	if (Config::SavedMediaDate.current() && v::is<FullMsgId>(origin.data)) {
		if (const auto item = owner.message(v::get<FullMsgId>(origin.data))) {
			return item->date();
		}
	}
	return 0;
}

QString NamedMedia(const QString &name, TimeId date) {
	const auto stamp = base::unixtime::parse(date)
		.toString(u"_yyyy-MM-dd_HH-mm-ss"_q);
	const auto dot = name.lastIndexOf('.');
	const auto suffixAt = (dot > 0) ? dot : name.size();
	if (QStringView(name).left(suffixAt).endsWith(stamp)) {
		return name;
	}
	return name.left(suffixAt) + stamp + name.mid(suffixAt);
}

QString DefaultName(
		const QString &prefix,
		const QString &name,
		TimeId date) {
	if (!NameTime(date) || !name.startsWith('.')) {
		return name;
	}
	const auto time = base::unixtime::parse(date);
	return prefix + time.toString(u"_yyyy-MM-dd_HH-mm-ss"_q) + name;
}

} // namespace Entiny::Saving
