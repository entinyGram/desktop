#include "entiny/chats/entiny_forward_all.h"

#include "chat_helpers/compose/compose_show.h"
#include "data/data_channel.h"
#include "data/data_drafts.h"
#include "data/data_peer.h"
#include "data/data_session.h"
#include "data/data_types.h"
#include "history/history_item.h"
#include "lang/lang_keys.h"
#include "main/main_session.h"
#include "mtproto/sender.h"
#include "ui/boxes/confirm_box.h"
#include "ui/layers/generic_box.h"
#include "window/window_peer_menu.h"

namespace Entiny::Chats {
namespace {

constexpr auto kPageSize = 100;

void Collect(
		not_null<Ui::GenericBox*> box,
		std::shared_ptr<ChatHelpers::Show> show,
		not_null<PeerData*> peer,
		MsgId topicRootId) {
	box->setTitle(tr::lng_entiny_forward_all_started());
	box->addButton(tr::lng_cancel(), [=] { box->closeBox(); });

	struct State {
		explicit State(not_null<PeerData*> peer) : api(&peer->session().mtp()) {
		}

		MTP::Sender api;
		MessageIdsList collected;
		MsgId offset = 0;
		Fn<void()> next;
	};

	const auto state = box->lifetime().make_state<State>(peer);
	const auto owner = &peer->owner();
	state->next = [=] {
		using Flag = MTPmessages_Search::Flag;
		state->api.request(MTPmessages_Search(
			MTP_flags(topicRootId ? Flag::f_top_msg_id : Flag(0)),
			peer->input(),
			MTPstring(),
			MTP_inputPeerEmpty(),
			MTPInputPeer(),
			MTPVector<MTPReaction>(),
			MTP_int(topicRootId),
			MTP_inputMessagesFilterEmpty(),
			MTP_int(0),
			MTP_int(0),
			MTP_int(state->offset),
			MTP_int(0),
			MTP_int(kPageSize),
			MTP_int(0),
			MTP_int(0),
			MTPlong()
		)).done([=](const MTPmessages_Messages &result) {
			const auto messages = result.match(
				[](const MTPDmessages_messagesNotModified &)
					-> const QVector<MTPMessage>* { return nullptr; },
				[](const auto &data) { return &data.vmessages().v; });
			const auto last = state->offset;
			if (messages && !messages->empty()) {
				owner->processExistingMessages(peer->asChannel(), result);
				for (const auto &message : *messages) {
					const auto id = IdFromMessage(message);
					if (id && (!last || id < last)) {
						if (!state->offset || id < state->offset) {
							state->offset = id;
						}
						const auto item = owner->message(FullMsgId(peer->id, id));
						if (item && item->isRegular() && item->allowsForward()) {
							state->collected.push_back(item->fullId());
						}
					}
				}
				if (messages->size() >= kPageSize && state->offset != last) {
					state->next();
					return;
				}
			}
			ranges::reverse(state->collected);
			auto draft = Data::ForwardDraft{ .ids = std::move(state->collected) };
			box->closeBox();
			if (draft.ids.empty()) {
				show->showToast(tr::lng_entiny_forward_all_empty(tr::now));
			} else {
				Window::ShowForwardMessagesBox(show, std::move(draft));
			}
		}).fail([=] {
			box->closeBox();
			show->showToast(tr::lng_entiny_forward_all_failed(tr::now));
		}).send();
	};
	state->next();
}

} // namespace

void ForwardAll(
		std::shared_ptr<ChatHelpers::Show> show,
		not_null<PeerData*> peer,
		MsgId topicRootId) {
	show->showBox(Ui::MakeConfirmBox({
		.text = tr::lng_entiny_forward_all_confirm(),
		.confirmed = [=] {
			show->showBox(Box(Collect, show, peer, topicRootId));
		},
		.confirmText = tr::lng_context_forward_msg(),
		.title = tr::lng_entiny_forward_all_title(),
	}));
}

} // namespace Entiny::Chats
