#include "entiny/previews/entiny_previews.h"

#include "entiny/config/entiny_config.h"
#include "ui/text/text_entity.h"

#include <algorithm>

namespace Entiny::Previews {

bool Hidden() {
	return Config::HideChatPreview.current();
}

void Spoil(TextWithEntities &text, int from) {
	const auto start = std::max(from, 0);
	const auto length = int(text.text.size()) - start;
	if (length <= 0) {
		return;
	}
	auto i = text.entities.begin();
	while (i != text.entities.end() && i->offset() <= start) {
		++i;
	}
	text.entities.insert(i, EntityInText(EntityType::Spoiler, start, length));
}

} // namespace Entiny::Previews
