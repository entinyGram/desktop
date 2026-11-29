#pragma once

#include "base/basic_types.h"
#include "ui/text/text_entity.h"

#include <vector>

class HistoryItem;

namespace Ui::Text {
class CustomEmojiHelper;
} // namespace Ui::Text

namespace Entiny::Deleted {

void Keep(std::vector<not_null<HistoryItem*>> &items);

[[nodiscard]] bool ShowsMark(not_null<const HistoryItem*> item);

[[nodiscard]] TextWithEntities TimeMark(::Ui::Text::CustomEmojiHelper &helper);

} // namespace Entiny::Deleted
