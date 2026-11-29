#pragma once

#include "data/data_types.h"

namespace Dialogs {
class Row;
}

namespace Entiny::Chats {

[[nodiscard]] bool DialogComesBefore(
	const Dialogs::Row *first,
	const Dialogs::Row *second,
	FilterId filterId);

}
