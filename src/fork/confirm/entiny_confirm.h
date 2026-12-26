#pragma once

#include "base/basic_types.h"

#include <QtCore/QString>

class DocumentData;

namespace ChatHelpers {
class Show;
struct FileChosen;
} // namespace ChatHelpers

namespace InlineBots {
struct ResultSelected;
} // namespace InlineBots

namespace Ui {
class Show;
} // namespace Ui

namespace Entiny::Confirm {

[[nodiscard]] bool HoldsDocument(
	std::shared_ptr<ChatHelpers::Show> show,
	not_null<DocumentData*> document,
	Fn<void()> send);
[[nodiscard]] bool HoldsFile(
	std::shared_ptr<ChatHelpers::Show> show,
	const ChatHelpers::FileChosen &chosen,
	Fn<void(ChatHelpers::FileChosen &&)> send);
[[nodiscard]] bool HoldsResult(
	std::shared_ptr<ChatHelpers::Show> show,
	const InlineBots::ResultSelected &selected,
	Fn<void(const InlineBots::ResultSelected &)> send);
[[nodiscard]] bool HoldsBotCommand(
	std::shared_ptr<Ui::Show> show,
	const QString &command,
	Fn<void()> send);

} // namespace Entiny::Confirm
