#pragma once

#include "base/basic_types.h"

#include <vector>

class PeerData;
class UserData;

namespace Main {
class Session;
} // namespace Main

namespace Entiny::OpenById {

[[nodiscard]] std::vector<not_null<PeerData*>> Find(
	not_null<::Main::Session*> session,
	const QString &query);

[[nodiscard]] UserData *FromMessageNumber(
	not_null<Main::Session*> session,
	const QString &text);

} // namespace Entiny::OpenById
