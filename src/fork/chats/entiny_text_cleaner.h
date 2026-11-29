#pragma once

#include "base/basic_types.h"
#include "ui/text/text_entity.h"

class HistoryItem;

namespace Main {
class Session;
}
namespace Ui {
class GenericBox;
}

namespace Entiny::TextCleaner {

[[nodiscard]] TextWithEntities Clean(
	const HistoryItem &item,
	TextWithEntities text);
void PatternsBox(not_null<Ui::GenericBox*> box, not_null<Main::Session*> session);

}
