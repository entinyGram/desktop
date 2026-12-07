#pragma once

#include <algorithm>
#include <cstdlib>

namespace Entiny::Media {

inline void EnhanceVoice(short *samples, int count, double &gain) {
	auto peak = 0;
	for (auto i = 0; i != count; ++i) {
		peak = std::max(peak, std::abs(int(samples[i])));
	}
	const auto target = (peak > 220)
		? std::clamp(12000. / peak, 1., 3.)
		: 1.;
	const auto step = (target - gain) / count;
	for (auto i = 0; i != count; ++i) {
		gain += step;
		const auto boosted = samples[i] * gain;
		const auto magnitude = std::abs(boosted);
		const auto limited = (magnitude < 24000.)
			? magnitude
			: 24000. + 8000. * (magnitude - 24000.) / (magnitude - 16000.);
		samples[i] = short((boosted < 0.) ? -limited : limited);
	}
	gain = target;
}

} // namespace Entiny::Media
