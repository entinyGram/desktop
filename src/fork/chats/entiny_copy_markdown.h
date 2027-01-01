#pragma once

#include "ui/text/text_entity.h"

namespace Entiny {

[[nodiscard]] QString MarkdownText(const TextWithEntities &source);
void CopyMarkdown(const TextForMimeData &source);

}
