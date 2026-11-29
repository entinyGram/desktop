#include "entiny/ghost/entiny_story_alert.h"

#include "core/application.h"
#include "data/data_peer.h"
#include "data/data_session.h"
#include "data/data_stories.h"
#include "data/data_story.h"
#include "entiny/config/entiny_config.h"
#include "entiny/ghost/entiny_ghost.h"
#include "lang/lang_keys.h"
#include "main/main_session.h"
#include "media/view/media_view_open_common.h"
#include "ui/boxes/confirm_box.h"
#include "window/window_controller.h"
#include "window/window_session_controller.h"

namespace Entiny::Ghost {
namespace {

auto ReopeningStory = false;

} // namespace

bool HoldsStory(const Media::View::OpenRequest &request) {
	const auto story = request.story();
	const auto controller = request.controller();
	if (ReopeningStory
		|| !story
		|| !controller
		|| !Config::GhostStoryAlert.current()) {
		return false;
	}
	const auto peer = story->peer();
	if (peer->isSelf() || Hides(Kind::StoryViews, peer)) {
		return false;
	}
	auto &stories = story->owner().stories();
	const auto source = stories.source(peer->id);
	if (source
		? (story->id() <= source->readTill)
		: !stories.isUnread(story)) {
		return false;
	}
	const auto id = story->fullId();
	const auto context = request.storiesContext();
	const auto weak = base::make_weak(controller);
	Core::App().hideMediaView();
	controller->show(Ui::MakeConfirmBox({
		.text = tr::lng_entiny_story_alert_text(),
		.confirmed = [=](Fn<void()> &&close) {
			if (const auto strong = weak.get()) {
				const auto found = strong->session().data().stories().lookup(
					id);
				if (found) {
					ReopeningStory = true;
					strong->window().openInMediaView(
						Media::View::OpenRequest(strong, *found, context));
					ReopeningStory = false;
				}
			}
			close();
		},
		.confirmText = tr::lng_entiny_story_alert_open(),
	}));
	return true;
}

} // namespace Entiny::Ghost
