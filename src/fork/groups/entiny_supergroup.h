#pragma once

#include "base/basic_types.h"

#include <vector>

class ChannelData;
class PeerData;
class UserData;

namespace Window {
class SessionNavigation;
} // namespace Window

namespace Entiny::Supergroup {

[[nodiscard]] std::vector<not_null<UserData*>> Members(
	const std::vector<not_null<PeerData*>> &peers);

void OpenCreated(
	not_null<::Window::SessionNavigation*> navigation,
	not_null<ChannelData*> channel,
	const std::vector<not_null<UserData*>> &members);

} // namespace Entiny::Supergroup
