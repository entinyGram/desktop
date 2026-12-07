#include "entiny/ghost/entiny_typing_spoof.h"
#include "data/data_thread.h"

#include "apiwrap.h"
#include "base/flat_map.h"
#include "base/flat_set.h"
#include "base/timer.h"
#include "data/data_chat_participant_status.h"
#include "data/data_peer.h"
#include "data/data_session.h"
#include "dialogs/dialogs_key.h"
#include "entiny/config/entiny_config.h"
#include "entiny/ghost/entiny_ghost.h"
#include "entiny/vault/entiny_vault_file.h"
#include "lang/lang_keys.h"
#include "main/main_session.h"
#include "ui/boxes/single_choice_box.h"
#include "ui/widgets/menu/menu_add_action_callback.h"
#include "window/window_session_controller.h"
#include "styles/style_menu_icons.h"

namespace Entiny::TypingSpoof {
namespace {

constexpr auto kInterval = crl::time(4500);

enum class Mode {
	Off,
	Typing,
	Voice,
	Round,
	Photo,
	Video,
	File,
	Sticker,
	Game,
};

base::flat_map<const Main::Session*, std::pair<PeerData*, MsgId>> ActivePeers;

[[nodiscard]] bool Available(Dialogs::Key key) {
	const auto thread = key.thread();
	const auto peer = key.peer();
	return peer && thread && Config::TypingStatusSpoof.current()
		&& !peer->isSelf()
		&& !peer->asBot()
		&& !peer->isBroadcast()
		&& (!peer->isForum() || key.topic())
		&& !peer->isMonoforum()
		&& Data::CanSendTexts(thread)
		&& !Ghost::Hides(Ghost::Kind::Typing, peer);
}

class State final : public base::has_weak_ptr {
public:
	explicit State(not_null<Main::Session*> session)
	: _session(session)
	, _timer([this] { update(); }) {
		Config::TypingStatusSpoof.changes() | rpl::on_next([=] {
			if (!Config::TypingStatusSpoof.current()) {
				stop();
			}
		}, _lifetime);
		Ghost::TypingChanges() | rpl::on_next([=] {
			if (_peer && Ghost::Hides(Ghost::Kind::Typing, _peer)) {
				stop();
			}
		}, _lifetime);
		session->data().sessionDataAboutToBeCleared() | rpl::on_next([=] {
			stop();
		}, _lifetime);
	}

	void start(
			not_null<Window::SessionController*> controller,
			not_null<PeerData*> peer,
			Mode mode) {
		stop();
		const auto key = controller->activeChatCurrent();
		if (mode == Mode::Off || key.peer() != peer || !Available(key)) {
			return;
		}
		_controller = controller;
		_peer = peer;
		_key = key;
		_thread = base::make_weak(key.thread());
		_top = key.thread()->topicRootId();
		_mode = mode;
		ActivePeers.emplace(_session.get(), std::pair(peer.get(), _top));
		if (_watched.emplace(controller).second) {
			controller->lifetime().add([weak = base::make_weak(this), controller] {
				if (const auto strong = weak.get()) {
					if (strong->_controller == controller) {
						strong->stop();
					}
					strong->_watched.remove(controller);
				}
			});
		}
		controller->activeChatValue() | rpl::skip(1) | rpl::on_next(
				[=](Dialogs::Key current) {
			if (current != key) {
				stop();
			}
		}, _chatLifetime);
		_timer.callEach(kInterval);
		update();
	}

	[[nodiscard]] Mode mode(Dialogs::Key key) const {
		return (_peer && _key == key) ? _mode : Mode::Off;
	}

	void save() {
		stop();
	}

	void stop() {
		const auto peer = base::take(_peer);
		const auto canCancel = !_top || bool(_thread);
		_timer.cancel();
		_thread = nullptr;
		_chatLifetime.destroy();
		_controller = nullptr;
		ActivePeers.remove(_session.get());
		cancelRequest();
		if (peer && canCancel && !Ghost::Hides(Ghost::Kind::Typing, peer)) {
			send(peer, MTP_sendMessageCancelAction());
		}
		_top = 0;
	}

private:
	void cancelRequest() {
		if (const auto id = base::take(_request)) {
			_session->api().request(id).cancel();
		}
	}

	void update() {
		if (!_thread || !_peer || !Available(_key)) {
			stop();
			return;
		}
		const auto action = [&]() -> MTPsendMessageAction {
			switch (_mode) {
			case Mode::Typing: return MTP_sendMessageTypingAction();
			case Mode::Voice: return MTP_sendMessageRecordAudioAction();
			case Mode::Round: return MTP_sendMessageRecordRoundAction();
			case Mode::Photo: return MTP_sendMessageUploadPhotoAction(MTP_int(0));
			case Mode::Video: return MTP_sendMessageUploadVideoAction(MTP_int(0));
			case Mode::File: return MTP_sendMessageUploadDocumentAction(MTP_int(0));
			case Mode::Sticker: return MTP_sendMessageChooseStickerAction();
			case Mode::Game: return MTP_sendMessageGamePlayAction();
			case Mode::Off: Unexpected("Inactive typing status.");
			}
			Unexpected("Typing status.");
		}();
		cancelRequest();
		_request = send(_peer, action);
	}

	mtpRequestId send(not_null<PeerData*> peer, const MTPsendMessageAction &action) {
		return _session->api().request(MTPmessages_SetTyping(
			MTP_flags(_top ? MTPmessages_SetTyping::Flag::f_top_msg_id
				: MTPmessages_SetTyping::Flag(0)), peer->input(), MTP_int(_top), action)).send();
	}

	const not_null<Main::Session*> _session;
	base::Timer _timer;
	base::flat_set<not_null<Window::SessionController*>> _watched;
	Window::SessionController *_controller = nullptr;
	PeerData *_peer = nullptr;
	Dialogs::Key _key;
	base::weak_ptr<Data::Thread> _thread;
	MsgId _top = 0;
	Mode _mode = Mode::Off;
	mtpRequestId _request = 0;
	rpl::lifetime _chatLifetime;
	rpl::lifetime _lifetime;
};

} // namespace

bool ActiveFor(not_null<PeerData*> peer, MsgId top) {
	const auto i = ActivePeers.find(&peer->session());
	return i != ActivePeers.end() && i->second == std::pair(peer.get(), top);
}

void Stop(not_null<Main::Session*> session) {
	if (ActivePeers.contains(session.get())) {
		Vault::ForSession<State>(session).stop();
	}
}

void AddAction(
		not_null<Window::SessionController*> controller,
		Dialogs::Key key,
		const Ui::Menu::MenuCallback &add) {
	const auto peer = key.peer();
	if (!peer || controller->activeChatCurrent() != key || !Available(key)) {
		return;
	}
	add(tr::lng_entiny_typing_status_spoof(tr::now), [=] {
		controller->show(Box([=](not_null<Ui::GenericBox*> box) {
			SingleChoiceBox(box, {
				.title = tr::lng_entiny_typing_status_spoof(),
				.options = {
					tr::lng_entiny_typing_spoof_off(tr::now),
					tr::lng_entiny_typing_spoof_typing(tr::now),
					tr::lng_entiny_typing_spoof_voice(tr::now),
					tr::lng_entiny_typing_spoof_round(tr::now),
					tr::lng_entiny_typing_spoof_photo(tr::now),
					tr::lng_entiny_typing_spoof_video(tr::now),
					tr::lng_entiny_typing_spoof_file(tr::now),
					tr::lng_entiny_typing_spoof_sticker(tr::now),
					tr::lng_entiny_typing_spoof_game(tr::now),
				},
				.initialSelection = int(Vault::ForSession<State>(
					&controller->session()).mode(key)),
				.callback = [=](int index) {
					if (controller->activeChatCurrent() != key) {
						return;
					}
					Vault::ForSession<State>(&controller->session()).start(
						controller, peer, Mode(index));
				},
			});
		}));
	}, &st::menuIconStealth);
}

} // namespace Entiny::TypingSpoof
