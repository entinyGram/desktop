#pragma once

struct TextWithEntities;

namespace Entiny::Previews {

[[nodiscard]] bool Hidden();
void Spoil(TextWithEntities &text, int from);

} // namespace Entiny::Previews
