#pragma once

#include "settings/settings_type.h"

namespace Settings {
namespace Builder {
class SectionBuilder;
} // namespace Builder

[[nodiscard]] Type EntinyId();
[[nodiscard]] Type EntinyWhatsNewId();
[[nodiscard]] Type EntinyAboutId();
[[nodiscard]] Type EntinySearchId();
void BuildEntinyEntry(Builder::SectionBuilder &builder);

} // namespace Settings
