#pragma once

#include "base/basic_types.h"

class PeerData;

namespace Ui {
class GenericBox;
class InputField;
} // namespace Ui

namespace Main {
class Session;
} // namespace Main

namespace Entiny::Chats {

void SeparateMention(
	not_null<Ui::InputField*> field,
	not_null<PeerData*> peer);

void ChooseMentionSeparator(
	not_null<Ui::GenericBox*> box,
	not_null<Main::Session*> session);

} // namespace Entiny::Chats
