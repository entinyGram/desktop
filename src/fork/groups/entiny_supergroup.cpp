#include "entiny/groups/entiny_supergroup.h"

#include "api/api_chat_participants.h"
#include "apiwrap.h"
#include "chat_helpers/compose/compose_show.h"
#include "data/data_channel.h"
#include "data/data_session.h"
#include "data/data_user.h"
#include "main/main_session.h"
#include "window/window_session_controller.h"

namespace Entiny::Supergroup {

std::vector<not_null<UserData*>> Members(
		const std::vector<not_null<PeerData*>> &peers) {
	auto result = std::vector<not_null<UserData*>>();
	result.reserve(peers.size());
	for (const auto &peer : peers) {
		const auto user = peer->asUser();
		if (user && !user->isSelf()) {
			result.push_back(user);
		}
	}
	return result;
}

void OpenCreated(
		not_null<::Window::SessionNavigation*> navigation,
		not_null<ChannelData*> channel,
		const std::vector<not_null<UserData*>> &members) {
	const auto show = navigation->uiShow();
	navigation->showPeerHistory(channel);
	if (!members.empty()) {
		channel->session().api().chatParticipants().add(
			show,
			channel,
			members);
	}
	channel->owner().addRecentJoinChat({
		.fromPeerId = channel->id,
		.joinedPeerId = channel->id,
	});
}

} // namespace Entiny::Supergroup
