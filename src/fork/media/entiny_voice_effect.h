#pragma once

#include <QtCore/QByteArray>
#include <atomic>

namespace Entiny::Voice {

enum class Effect { Original, Echo, Robot, Radio, Tremolo };

[[nodiscard]] QByteArray Render(
	const QByteArray &source,
	Effect effect,
	const std::atomic<bool> &cancelled);

}
