#include "entiny/chats/entiny_silent_broadcast.h"

#include "data/data_chat_participant_status.h"
#include "data/data_peer.h"
#include "data/data_session.h"
#include "data/notify/data_notify_settings.h"
#include "entiny/config/entiny_config.h"
#include "lang/lang_keys.h"
#include "ui/widgets/menu/menu_add_action_callback.h"
#include "styles/style_menu_icons.h"

namespace Entiny::Chats {

void AddSilentBroadcastAction(
		PeerData *peer,
		const Ui::Menu::MenuCallback &addAction) {
	if (!Config::BellInChatMenu.current()
		|| !peer
		|| !peer->isBroadcast()
		|| !Data::CanSendAnything(peer)
		|| peer->owner().notifySettings().silentPostsUnknown(peer)) {
		return;
	}
	const auto silent = peer->owner().notifySettings().silentPosts(peer);
	const auto text = (silent
		? tr::lng_entiny_post_notify
		: tr::lng_entiny_post_silently)(tr::now);
	addAction(text, [=] {
		peer->owner().notifySettings().update(peer, {}, !silent);
	}, silent ? &st::menuIconUnmute : &st::menuIconSilent);
}

} // namespace Entiny::Chats
