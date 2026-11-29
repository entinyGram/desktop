#pragma once

#include "base/basic_types.h"

#include "data/data_file_origin.h"

#include <QtCore/QString>

namespace Data {
class Session;
} // namespace Data

namespace Entiny::Saving {

[[nodiscard]] TimeId NameTime(TimeId date);
[[nodiscard]] TimeId MessageDate(
	const Data::Session &owner,
	const Data::FileOrigin &origin);
[[nodiscard]] QString NamedMedia(const QString &name, TimeId date);
[[nodiscard]] QString DefaultName(
	const QString &prefix,
	const QString &name,
	TimeId date);

} // namespace Entiny::Saving
