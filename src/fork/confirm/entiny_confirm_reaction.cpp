#include "entiny/confirm/entiny_confirm_reaction.h"

#include "data/data_channel.h"
#include "data/data_message_reaction_id.h"
#include "data/data_session.h"
#include "entiny/config/entiny_config.h"
#include "history/history.h"
#include "history/history_item.h"
#include "lang/lang_keys.h"
#include "main/main_session.h"
#include "ui/boxes/confirm_box.h"
#include "window/window_session_controller.h"

namespace Entiny::Confirm {
namespace {

auto ReactionConfirmed = false;

} // namespace

bool HoldsReaction(
		not_null<HistoryItem*> item,
		const Data::ReactionId &reaction,
		HistoryReactionSource source) {
	if (ReactionConfirmed || !Config::ConfirmNonMemberReaction.current()) {
		return false;
	}
	const auto history = item->history();
	const auto channel = history->peer->asChannel();
	if (!channel
		|| !channel->isMegagroup()
		|| channel->isMonoforum()
		|| channel->amIn()
		|| item->isDiscussionPost()) {
		return false;
	}
	const auto session = &history->session();
	const auto controller = session->tryResolveWindow(channel);
	if (!controller) {
		return false;
	}
	const auto itemId = item->fullId();
	const auto weak = base::make_weak(session);
	controller->show(Ui::MakeConfirmBox({
		.text = tr::lng_entiny_confirm_reaction_text(),
		.confirmed = [=](Fn<void()> &&close) {
			if (const auto strong = weak.get()) {
				const auto found = strong->data().message(itemId);
				if (found
					&& !ranges::contains(found->chosenReactions(), reaction)) {
					ReactionConfirmed = true;
					found->toggleReaction(reaction, source);
					ReactionConfirmed = false;
				}
			}
			close();
		},
		.confirmText = tr::lng_send_button(),
	}));
	return true;
}

} // namespace Entiny::Confirm
