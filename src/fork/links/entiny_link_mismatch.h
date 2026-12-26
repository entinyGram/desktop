#pragma once

#include "base/basic_types.h"

#include <QtCore/QString>
#include <QtCore/QVariant>

namespace Entiny::Links {

[[nodiscard]] bool IsSuspicious(const QString &label, const QString &target);

[[nodiscard]] bool WarnIfMisleading(
	const QString &shown,
	const QString &target,
	const QVariant &context,
	Fn<void(QVariant)> proceed);

} // namespace Entiny::Links
